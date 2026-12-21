# For developers: how a Midea unit talks, and how this component uses it

This repository holds two things that are built together:

1. **The MideaUART library** (`include/`, `src/`): a C++ protocol library for Midea air conditioners on a UART,
   originally by Sergey Dudanov, extended by 76cb and in this fork. It has no ESPHome dependency and also builds with
   PlatformIO for Arduino (ESP8266/ESP32) and ESP-IDF.
2. **The ESPHome external component `midea`** (`components/midea/`): a copy of ESPHome's own `midea` climate
   component, extended with the entities in [FIELDS.md](FIELDS.md). It pulls the library from this repository
   (`library_source`).

The frames themselves are described in [PROTOCOL.md](PROTOCOL.md). This page explains how the code uses them, how
to debug a unit, how to add a field, and what we learned on real hardware.

## 1. The way in

A Midea-made indoor unit has a USB-A shaped socket for its Wi-Fi dongle. It is not USB: it carries a 5 V serial link
at 9600 baud, 8N1, plus 5 V power. The cloud dongle (OSK102/OSK103/SK-105/US-OSK) is a small computer that forwards
the unit's frames to Midea's cloud. A UART dongle with an ESP8266 or ESP32 does the same job locally.

| Way | What it gives | Used here |
|---|---|---|
| UART on the dongle socket | every frame the unit speaks: status, groups, capabilities, properties | yes |
| LAN (port 6444) of a cloud dongle | the same frames inside a token/key handshake and AES (msmart-ng, midea-local) | no |
| Midea cloud | the same data, through Midea's servers | no |
| Infrared | commands only, no answers | only for Follow Me (optional) |

Because UART is the bottom layer, everything the network libraries know about the payloads applies here too. That is
why msmart-ng and midea-local are the main sources for field meanings, and their published sample frames are used as
test vectors.

## 2. Repository layout

| Path | What |
|---|---|
| `include/Appliance/…`, `src/Appliance/…` | the library |
| `components/midea/` | the ESPHome component (`climate.py`, `air_conditioner.*`, `ac_adapter.*`, `ir_transmitter.h`) |
| `examples/esphome/` | `minimal.yaml` and `full.yaml`, also built in CI |
| `blueprints/automation/midea/` | Home Assistant blueprints for notifications and night mode |
| `test/` | host tests (no hardware), ESPHome CI configurations, frame fixtures |
| `brand/`, `docs/images/` | icon, logo and header images |
| `docs/INTEGRATION.md` | history of the upstream pull requests in this code |

## 3. Library architecture

| File | Role |
|---|---|
| `Frame/Frame.*` | Frame header, length, sync byte and checksum |
| `Frame/FrameData.*` | Payload helpers, CRC-8, message counter, network notify payload |
| `Appliance/ApplianceBase.*` | Request queue with priorities, retries and timeouts; frame receiver with resynchronisation; network notify; link-health counters |
| `AirConditioner/StatusData.*` | 0x40/0xC0 status layout: getters and setters per bit, energy decoding (BCD, lenient BCD, binary) |
| `AirConditioner/AirConditioner.*` | Control merge (`Control` struct), status parsing, group/property/serial requests, Follow Me |
| `AirConditioner/Capabilities.*` | 0xB5 parser, `dump()` and `summary()` |
| `AirConditioner/DiagnosticData.h` | Group (C1) decoders for groups 0, 1, 2, 3, 5, 11 |
| `AirConditioner/Properties.h` | Property IDs, `encodeProperty` / `decodeProperty`, 0xB0/0xB1 frames and reply parser |
| `AirConditioner/ErrorCodes.h` | The unverified numeric error code table (`describeErrorCode`) |

### The request queue

Everything the dongle sends goes through one queue in `ApplianceBase`. Only one request is in flight at a time,
because the unit answers in order and does not tag its replies.

```
m_queueRequest(type, frame, onData, onSuccess, onError, attempts)
```

- `onData` gets every received frame of the same frame type while the request waits, and returns `RESPONSE_OK`,
  `RESPONSE_PARTIAL` (wait for more, used by the two-page capability report) or `RESPONSE_WRONG` (not mine).
- After a transmission the next request waits `period` (1 s). A request waits `timeout` (2 s) for its reply and is
  repeated up to `num_attempts` (3) times. Group, property and serial-number queries are sent once: if they fail,
  the next round will ask again.
- Writes (0x40 set status, 0xB0 set property) go to the front of the queue. While a 0x40 is in flight, new climate
  commands are merged into one and sent afterwards (76cb), so a slider in Home Assistant does not flood the unit.
- When the queue is empty, the status is polled. That is why status arrives about once per second.

Every timeout increases `uart_timeouts`; a request that used all its attempts increases `uart_failed_requests`.
`last_status_age` is the time since the last valid 0xC0. Together they show whether the link is healthy.

### The receiver

The receiver reads bytes into a buffer and looks for `0xAA`. When the length byte, appliance type and sync byte make
sense, it waits for the full frame and checks the sum. A frame that fails is dropped and the search starts again one
byte later, so one bad byte costs one frame, not the link. The parser tests replay recorded byte streams and a
1 million byte random stream against it.

Status replies get one more check: the payload must have a valid CRC-8 **or** a valid payload checksum (some units
send a sum, see midea-ac-py issue 11), and its values must be plausible. Twelve frames recorded on a Carrier unit
include two that pass the outer checksum but carry garbage (a 39.5 °C target, or *off* with a negative room
temperature); those are rejected before anything is published.

### Status and control

`StatusData` mirrors the 0xC0 payload byte by byte. A control (0x40) is built by copying bytes 1–10 of the last
status and changing only what was asked, so settings the library does not know about are kept. `Control` holds
`Optional<>` fields; only the set ones are applied.

### Groups and properties

Groups (0xC1) and properties (0xB1) are only requested when an entity needs them. Groups go round robin, one every
10 s, with group 4 (energy) and group 7 (outdoor power) every 30 s; a group that fails three times is paused for five
minutes. Properties are read one per request every `property_interval` (15 s), because some units answer an empty
list when one ID in a request is unknown (midea-local).

### Capabilities

At start-up the library asks for the capability report (0xB5, sometimes two pages). `Capabilities` decodes it with
msmart-ng's rules and prints it as `CAPABILITIES REPORT` in the log; `summary()` feeds the *Capabilities* sensor.
Every property write is checked against it (`property_supported`); with `capability_gating: true` a write the unit
does not report is refused with a warning.

## 4. ESPHome component architecture

- `climate.py` defines all YAML keys. Tables near the top (`DIAGNOSTIC_SENSORS`, `PROPERTY_SWITCHES`,
  `PROPERTY_SELECTS`, `PROPERTY_NUMBERS`, `STATUS_SWITCHES`) generate schema and code, so a new field is mostly a
  new table row.
- `air_conditioner.*` publishes values in `on_status_change()`, polls groups (`poll_diagnostics_`), properties
  (`poll_properties_`), group 7 power and the serial number with ESPHome timers, and checks every write against the
  capability report.
- Property entities are *bindings* (`id` + entity pointer). Several entities may share one property (for example the
  `cascade` switch and the `cascade_mode` select); a reply is published to all of them.
- Entities are fixed when ESPHome builds the firmware. An entity the unit never fills stays *unknown*; that is why
  the README asks users to remove what the capability report does not list.

## 5. Debugging a unit

**See the frames.** Set the log level to `DEBUG` (the example does). The library logs every frame as `TX:` and `RX:`
with the tag `ApplianceBase`, and each timeout and retry. To see only the frames:

```yaml
logger:
  baud_rate: 0          # the UART belongs to the air conditioner
  level: DEBUG
  logs:
    AirConditioner: INFO
    Capabilities: INFO
```

Logs come over Wi-Fi (Home Assistant's ESPHome log view or `esphome logs`), never over the serial port.

**Read a frame.** Take an `RX:` line such as `AA 23 AC 8F 00 00 00 00 00 03 C0 …`: byte 9 is the frame type
(`03` = reply to a query), byte 10 the message ID (`C0` = status). Byte 10 is "byte 0" in the tables of
[PROTOCOL.md](PROTOCOL.md), so the error code (status byte 16) is frame byte 26.

**Common symptoms.**

| What you see | Likely cause |
|---|---|
| Only `TX:` lines, `uart_timeouts` rising | TX/RX swapped, wrong pins for the dongle, no 5 V logic level, or the unit is not on the dongle socket |
| `RX:` lines but nothing in Home Assistant | appliance type is not `AC` (not an air conditioner), or every status fails the plausibility check |
| Climate works, group sensors stay *unknown* | the unit does not answer that group; check for `C1` replies in the log |
| Property switch refused in the log | not in the capability report; expected on many units |
| `last_status_age` jumps every few minutes | weak link or a unit that sleeps; compare with `uart_failed_requests` |

**Report a unit.** The compatibility issue form asks for the capability report and which entities have values. A
`RX:` line of a status (`C0`) and of each group that answers is the most useful thing to attach; it contains no
personal data.

## 6. Adding a field

1. Find the byte and encoding in at least one maintained source (msmart-ng, midea-local) and note any disagreement.
   Add a test vector from that source if it has one.
2. **Status bit:** add a getter (and setter if writable) to `StatusData.h`; track it in `AirConditioner::m_readStatus`;
   for a write add an `Optional<>` to `Control` and apply it in `AirConditioner::control` (and merge it in the
   deferred-control path).
3. **Group field:** add a `DiagnosticField`, decode it in `DiagnosticReadings::decode`, and add the key to
   `DIAGNOSTIC_SENSORS` and `DIAGNOSTIC_FIELDS` in `climate.py`.
4. **Property:** add the ID to `PropertyId`, its encoding to `encodeProperty`/`decodeProperty`, its capability to
   `Capabilities`, the gating rule to `property_supported`, and the key to the property tables in `climate.py`.
5. Add the key to `examples/esphome/full.yaml` and `test/esphome/full.yaml` (`disabled_by_default: true` if rare), to
   [FIELDS.md](FIELDS.md), [PROTOCOL.md](PROTOCOL.md) and the CHANGELOG.
6. Never rename an existing YAML key or entity: Home Assistant ties history to it.
7. Mark the field *tests* in FIELDS.md until someone has seen it on hardware, and say on which unit when it is.

## 7. Tests

| Command | What |
|---|---|
| `python3 test/run_new_fields.py` (`SANITIZE=1` for ASan/UBSan) | msmart-ng / midea-local frames: groups 0/2/4/5/11, status extras, capabilities, properties, aux mode, Fahrenheit, Follow Me, error table, serial query |
| `python3 test/run_status_validation.py` | captured status frames, retries, control and display replies |
| `python3 test/run_group7_power.py --compiler g++` | group 7 queue, timeouts, total energy |
| `SANITIZE=1 bash test/parser/run.sh` | frame receiver replays and a 1 M byte stress test |
| `esphome -s lib_src file://$PWD config test/esphome/full.yaml` | YAML validation of every entity |
| `esphome -s lib_src file://$PWD compile test/esphome/full.yaml` | ESP8266 (esp12e) build |
| `python test/esphome/make_esp32.py && esphome -s lib_src file://$PWD compile test/esphome/full-esp32.yaml` | ESP32 (ESP-IDF) build |
| `pio run -e esp8266-arduino -e esp32-arduino -e esp32-idf` | library-only builds |

All of these run in GitHub Actions (`.github/workflows/build.yml`, `parser-tests.yml`); `validate.yml` also builds
both example YAMLs for ESP8266 and ESP32 against the checkout. The host tests use small Arduino stubs, a fake serial
stream and a clock that the test advances, so they test the parser and the queue, not real UART timing or Wi-Fi.

Last results (ESPHome 2026.12.2, all entities): ESP8266 esp12e RAM 46.2 %, flash 46.8 %; ESP32 esp32dev (ESP-IDF)
RAM 28.8 %, flash 50.1 %.

## 8. Using a local checkout

```yaml
external_components:
  - source: {type: local, path: /path/to/esphome-midea-uart/components}
    components: [midea]
climate:
  - platform: midea
    library_source: "file:///path/to/esphome-midea-uart"
```

## 9. Releases

Versions follow `MAJOR.MINOR.PATCH` for the component; the library inside keeps its own line in `library.json` and
`idf_component.yml`. A release gets a tag `vX.Y.Z`, a CHANGELOG section and a GitHub release with the same text. The
README pins the latest tag in its install example, so users who copy it get a reproducible build.

## 10. Lessons learned

What the tested unit (Mitsui Triple 10-MTXT30HP24 multi-split, Midea-made, SLWF-01Pro v2.1) taught us. Measured on
21 December 2026 unless stated otherwise.

- **Ask before you poll.** The unit's capability report lists only `auto, cool, heat, dry, turbo, frost, swing_v,
  swing_h`: no outdoor silent, breeze, self clean or any other property. Without the report every property entity
  would sit at *unknown* and writes would go nowhere. The capability gating came from this.
- **A multi-split shares more than you expect.** Several indoor units on one outdoor unit report the same compressor
  data, the same T3/T4 and almost the same energy total (147 584.5 on this indoor unit, 147 840 on another read
  through the cloud integration). The energy counter is probably the outdoor unit's, and its scale is not confirmed.
  Never add them up.
- **Some values only mean something while running.** With the unit off we read an indoor fan *target* of 1024 rpm
  (the raw byte 128 × 8) while the actual speed was 0, and a compressor voltage of 146 V with the compressor at
  0 Hz. Use the compressor frequency, not the voltage, to tell whether the outdoor unit works.
- **Not every unit fills every group.** Group 0 (operating hours) answers on this unit but reads 0 h for power-on,
  total and current time. Whether this unit keeps them, or keeps them elsewhere, is open.
- **The error number is not the display code.** Status byte 16 is a number; the display shows codes such as `E5` or
  `EC 53`, and the mapping differs per family. The table in `ErrorCodes.h` comes from reneklootwijk/midea-uart and a
  service manual and is marked unverified in every text it produces.
- **Sources disagree, and both can be right.** Status byte 8 bit 6 is "aux only" in msmart-ng and "smart eye" in
  midea-local. They describe different families. The library only treats it as aux-only when the capability report
  lists aux-only modes.
- **Frames can pass the checksum and still be wrong.** The recorded Carrier frames show it; the plausibility check
  catches them.
- **One property per request.** Asking several property IDs at once makes some units answer an empty list.
- **The model number is not on the bus.** Over UART the unit gives neither its model nor its firmware version; the
  serial-number query (frame type 0x07) is what the cloud dongle uses at start-up, and its reply format is not
  documented.
- **The dongle sits inside the unit.** On the tested unit the SLWF-01Pro reports −73 dBm (54 %) from inside the
  indoor unit's housing. That is enough, but a unit on the far side of a concrete wall may need an access point
  nearby.
- **The serial port is taken.** `logger: baud_rate: 0` is required: logging to the UART would put text on the
  unit's bus.

## 11. Licences

Library: MIT (see LICENSE). `components/midea/` is derived from ESPHome and keeps the ESPHome licence (C++ GPLv3,
Python MIT; see `components/midea/LICENSE`); changes in that folder fall under the same terms. The blueprints are
MIT licensed.
