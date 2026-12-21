# Developer guide

This repository holds two things that are built together:

1. **The MideaUART library** (`include/`, `src/`): a C++ protocol library for Midea air conditioners on a
   UART, originally by Sergey Dudanov, extended by 76cb and in this fork. It has no ESPHome dependency
   and also builds with PlatformIO for Arduino (ESP8266/ESP32) and ESP-IDF.
2. **The ESPHome external component `midea`** (`components/midea/`): a copy of ESPHome's own `midea`
   climate component, extended with the entities in [FIELDS.md](FIELDS.md). It pulls the library from
   this repository (`library_source`).

The protocol itself is described in [PROTOCOL.md](PROTOCOL.md).

## Library architecture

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

Requests are queued with `m_queueRequest(type, frame, onData, onSuccess, onError, attempts)`. `onData`
gets every received frame of the same frame type while the request waits and returns `RESPONSE_OK`,
`RESPONSE_PARTIAL` (wait for more) or `RESPONSE_WRONG` (not mine). Only one request is in flight.

## ESPHome component architecture

- `climate.py` defines all YAML keys. Tables near the top (`DIAGNOSTIC_SENSORS`, `PROPERTY_SWITCHES`,
  `PROPERTY_SELECTS`, `PROPERTY_NUMBERS`, `STATUS_SWITCHES`) generate schema and code.
- `air_conditioner.*` publishes values in `on_status_change()`, polls groups (`poll_diagnostics_`),
  properties (`poll_properties_`), group 7 power and the serial number with ESPHome timers, and checks
  every write against the B5 capabilities (`property_supported`, `capability_gating`).
- Property entities are *bindings* (`id` + entity pointer). Several entities may share one property
  (e.g. `cascade` switch and `cascade_mode` select); a reply is published to all of them.

## Adding a field

1. Find the byte and encoding in at least one maintained source (msmart-ng, midea-local) and note any
   disagreement. Add a test vector from that source if it has one.
2. **Status bit:** add a getter (and setter if writable) to `StatusData.h`; track it in
   `AirConditioner::m_readStatus`; for a write add an `Optional<>` to `Control` and apply it in
   `AirConditioner::control` (and merge it in the deferred-control path).
3. **Group field:** add a `DiagnosticField`, decode it in `DiagnosticReadings::decode`, and add the key to
   `DIAGNOSTIC_SENSORS` and `DIAGNOSTIC_FIELDS` in `climate.py`.
4. **Property:** add the ID to `PropertyId`, its encoding to `encodeProperty`/`decodeProperty`, its B5
   capability to `Capabilities`, the gating rule to `property_supported`, and the key to the property
   tables in `climate.py`.
5. Add the key to `examples/esphome/full.yaml` and `test/esphome/full.yaml` (`disabled_by_default: true`
   if rare), to [FIELDS.md](FIELDS.md), [PROTOCOL.md](PROTOCOL.md) and the CHANGELOG.
6. Never rename an existing YAML key or entity: Home Assistant ties history to it.

## Tests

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

All of these run in GitHub Actions (`.github/workflows/build.yml`, `parser-tests.yml`); `validate.yml` also builds both example YAMLs for ESP8266 and ESP32 against the checkout.

Last results (ESPHome 2026.12.2, all entities): ESP8266 esp12e RAM 46.2 %, flash 46.8 %;
ESP32 esp32dev (ESP-IDF) RAM 28.8 %, flash 50.1 %.

## Using a local checkout

```yaml
external_components:
  - source: {type: local, path: /path/to/esphome-midea-uart/components}
    components: [midea]
climate:
  - platform: midea
    library_source: "file:///path/to/esphome-midea-uart"
```

## Licences

Library: MIT (see LICENSE). `components/midea/` is derived from ESPHome and keeps the ESPHome licence
(C++ GPLv3, Python MIT; see `components/midea/LICENSE`); changes in that folder fall under the same terms.
