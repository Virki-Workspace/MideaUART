# The Midea UART protocol, as this library uses it

Midea-made air conditioners talk to their Wi-Fi dongle over a 9600 baud, 8N1, **5 V** serial link on the
dongle's USB-A connector. The cloud dongle forwards the same frames over the network; local network
libraries (msmart-ng, midea-local) wrap them in an encrypted LAN envelope. This page describes the frames
themselves, the way this library builds and reads them.

Every section names its sources. **[verified]** means we saw it on our own hardware (Mitsui Triple
10-MTXT30HP24, Midea-made multi-split, SLWF-01Pro v2.1); everything else is taken from the cited sources
and covered by unit tests with their sample frames where those exist.

Sources: dudanov/MideaUART (MIT), 76cb/MideaUART fork (MIT), mill1000/midea-msmart = msmart-ng (MIT),
midea-lan/midea-local (MIT), reneklootwijk/midea-uart (MIT), juchong/MideaUART and juchong/esphome-midea,
esphome/esphome pull requests #22836 and #22837 (frankyhun).

## 1. Frame layout

```
 0    1    2    3    4    5    6    7    8    9    10 ............. n-2   n-1
 AA   LEN  AC   SYNC 00   00   ID?  00   PROT TYPE  payload ... CRC8   CS
```

| Offset | Meaning |
|---:|---|
| 0 | Start byte `0xAA` |
| 1 | Length: number of bytes after the start byte (total frame length − 1) |
| 2 | Appliance type: `0xAC` air conditioner (`0xFF` = broadcast in some dongle start-up queries) |
| 3 | Sync: length XOR appliance type |
| 4–7 | Reserved, 0 |
| 8 | Protocol version, echoed from the last received frame |
| 9 | Frame (message) type, see section 2 |
| 10 … n−2 | Payload. Its first byte is the message ID (e.g. `0x41`, `0xC0`). Most payloads end with a **CRC-8** over the payload (table `CRC8_854_TABLE` in `FrameData.cpp`), and their second-to-last byte is a rolling message counter |
| n−1 | Checksum: two's complement of the sum of bytes 1 … n−2 |

The receiver accepts a frame only when the appliance type matches, the length is plausible and the
checksum is right. Status replies are accepted with either a valid CRC or a valid payload checksum (some
units send a sum instead of a CRC; msmart-ng issue 11). [verified for 0xC0 and 0xC1]

Source: dudanov, msmart-ng `frame.py`.

## 2. Frame types and messages

| Frame type (byte 9) | Direction | Payload ID | Meaning |
|---|---|---|---|
| `0x02` control | dongle → unit | `0x40` | Set status (full state) |
| | | `0xB0` | Set properties ("new protocol") |
| `0x03` query | dongle → unit | `0x41` + `0x81 …` | Get status |
| | | `0x41 0x21 0x01 0x4X` | Get group (diagnostic page) X |
| | | `0x41 0x21 0x01 0x44` | Get group 4 (energy) |
| | | `0x41 0x61 …` | Display toggle |
| | | `0x41 0x21/0x61 … 0x01 T` | Follow Me temperature report (`T` = °C × 2 + 50) |
| | | `0xB1` | Get properties |
| | | `0xB5 0x01 0x11` / `0xB5 0x01 0x01 0x00` | Get capabilities (first / second page) |
| `0x02`/`0x03` replies | unit → dongle | `0xC0` | Status |
| | | `0xC1` | Group reply (byte 3 = `0x40 | group`) |
| | | `0xB0` / `0xB1` | Property replies |
| | | `0xB5` | Capabilities |
| `0x04` | unit → dongle | `0xA1` | Unsolicited energy/status report (not used by this library) |
| `0x05` | unit → dongle | `0xA0` | Unsolicited status report (same content as C0, other bit layout); the cloud dongle echoes it (not used by this library) |
| `0x07` | dongle → unit | – | Query electronic ID / serial number (cloud dongle at start-up). The unit answers with type `0x07`. Layout of the reply is not documented; this library keeps the longest printable ASCII run (experimental) |
| `0x0D` | dongle → unit | – | Network notify: Wi-Fi state, signal strength (1–4), IP address. Sent every 2 minutes |
| `0x63` | unit → dongle | – | Network query; answered with a network notify |

The *network notify* is what makes many units show the Wi-Fi icon. The network dongle protocol (LAN,
port 6444) adds a token/key handshake and AES encryption around these same frames; that is not needed on
UART. Source: dudanov, reneklootwijk, msmart-ng, midea-local.

## 3. Status (0xC0) byte map

Byte 0 = `0xC0`. Bits are numbered 7 (MSB) … 0.

| Byte | Bits | Meaning | Source |
|---:|---|---|---|
| 1 | 0 | Power | dudanov [verified] |
| 1 | 7 | "In error" flag (`appliance_error`) | reneklootwijk, juchong |
| 2 | 0–3, 4 | Setpoint − 16, +0.5 °C | dudanov [verified] |
| 2 | 5–7 | Mode: 1 auto, 2 cool, 3 dry, 4 heat, 5 fan | dudanov [verified] |
| 3 | 0–6 | Fan: 0–100 %, 102 auto; 20/40/60/80/100 = silent/low/medium/high/turbo (some units 30/50) | dudanov, msmart-ng [verified] |
| 4–6 | | On/off timers | reneklootwijk |
| 7 | 0–1 / 2–3 | Horizontal / vertical swing | dudanov [verified] |
| 8 | 5 | Turbo | dudanov |
| 8 | 3 | Power saving | midea-local |
| 8 | 6 | Independent aux heat ("aux only", msmart-ng) **or** smart eye (midea-local) | both; see note |
| 8 | 7 | Follow Me active | msmart-ng |
| 9 | 1 | Natural wind | midea-local, reneklootwijk |
| 9 | 2 | "Dry" / dry-clean (disputed) | midea-local, reneklootwijk |
| 9 | 3 | Aux (electric) heat | msmart-ng, midea-local |
| 9 | 4 | Eco | dudanov [verified] |
| 9 | 5 | Purifier / anion | msmart-ng, midea-local |
| 10 | 0 | Sleep | dudanov |
| 10 | 1 | Turbo (alternative bit) | dudanov |
| 10 | 2 | Fahrenheit display unit | dudanov, msmart-ng |
| 10 | 5 | Prevent cold ("catch cold") | reneklootwijk |
| 11 | | Indoor temperature: (v − 50) / 2 °C | dudanov [verified] |
| 12 | | Outdoor temperature: (v − 50) / 2 °C, `0xFF` = none | dudanov [verified] |
| 13 | 0–4 | Extended setpoint (v + 12) | dudanov |
| 13 | 5 | Filter alert | msmart-ng [verified: off] |
| 14 | 0–3 | PMV: n × 0.5 − 3.5, 0 = off | midea-local, reneklootwijk |
| 14 | 4–6 | Display state (polarity disputed) | dudanov, juchong |
| 15 | 0–3 / 4–7 | Tenths of indoor / outdoor temperature | msmart-ng [verified] |
| 16 | | **Error code**, 0 = none (see ERRORS.md) | msmart-ng, midea-local [verified: 0] |
| 19 | 0–6 | Humidity setpoint | dudanov |
| 21 | 7 | Frost (freeze) protection | dudanov |
| 22 | 0 | Comfort mode | midea-local |

**Set status (0x40)** uses the same positions for the writable bits, with these differences
(msmart-ng `SetStateCommand`): byte 1 bit 6 = beep, bit 1 = "control source"; byte 18 = alternative
setpoint; byte 22 bit 3 = independent aux heat (aux only). This library copies bytes 1–10 of the last
status into each 0x40 frame and changes only what was asked. Byte 22 bit 3 is kept set while the unit
reports aux-only, and only on units whose B5 report lists aux-only, because on other models byte 8 bit 6
means smart eye (midea-local) and byte 22 bit 3 means fresh-filter reset.

## 4. Group pages (0xC1)

Query: `41 21 01 (0x40 | group) 00 01` + counter + CRC. Reply: `C1 21 01 (0x40 | group) …`; some units
clear the 0x40 bit, so the low nibble is compared. This library polls only groups that have a configured
entity, one request at a time, round robin every 10 s (group 4 and group 7 every 30 s), and pauses a
group for five minutes after three failures.

| Group | Bytes | Meaning | Source |
|---:|---|---|---|
| 0 | 4–5, 6, 7, 8 | Power-on time: days (16 bit), hours, minutes, seconds | midea-local XC140 [answered; 0 on our unit] |
| 0 | 9–13 | Total operating time, same layout | midea-local [answered; 0 on our unit] |
| 0 | 14–18 | Current operating time, same layout | midea-local [answered; 0 on our unit] |
| 1 | 4 / 5 | Compressor frequency / target frequency (Hz) | midea-local XC141, msmart-ng [verified] |
| 1 | 7 / 8 | Compressor current (A) / voltage (V) | midea-local [verified] |
| 1 | 10 / 11 | T1 indoor ambient / T2 indoor coil: (v − 30) / 2 °C | midea-local [verified] |
| 1 | 12 / 13 | T3 outdoor coil / T4 outdoor ambient: (v − 50) / 2 °C | midea-local [verified] |
| 1 | 14 | TP discharge temperature (°C) | midea-local [verified] |
| 2 | 4 / 5 | Indoor fan target / actual: v × 8 rpm | midea-local XC142 [verified] |
| 2 | 8 bit 4 | Condensate pump running | midea-local [verified: off] |
| 3 | 10 | Outdoor fan: v × 8 rpm | midea-local XC143 [verified] |
| 4 | 4–7 | Total energy | msmart-ng [verified, scale see below] |
| 4 | 12–15 | Current-run energy | msmart-ng [verified] |
| 4 | 16–18 | Real-time power | dudanov, msmart-ng [verified] |
| 5 | 4 | Measured indoor humidity (0 = no sensor) | msmart-ng Group5Response |
| 5 | 8 | Outdoor fan: v × 8 rpm | msmart-ng [verified] |
| 5 | 10 | Defrost active | msmart-ng [verified: off] |
| 7 | 10–11 | Outdoor unit power (W, little-endian) | midea-local [verified] |
| 11 | 9 / 12 | Horizontal / vertical louver angle | msmart-ng Group11Response [verified] |

### Energy formats (group 4)

| Format | Total energy | Power |
|---|---|---|
| `BCD` (strict) | 4 BCD bytes × 0.01 kWh; a non-decimal nibble gives "unknown" | 3 BCD bytes × 0.1 W |
| `LENIENT_BCD` | each byte read as 10 × high + low without a digit check (msmart-ng `decode_bcd`), × 0.01 kWh | same rule |
| `BINARY` | 32 bit big-endian × 0.1 kWh | 24 bit × 0.1 W |

msmart-ng's sample `00 56 4A 02` reads 5650.02 kWh only in lenient mode. On our multi-split the total
counter of one indoor unit (147 584.5) is almost the same as the other indoor unit's counter read through
the cloud integration (147 840), so it appears to count for the whole outdoor unit; its scale is not yet
confirmed.

## 5. Capabilities (0xB5)

Query `B5 01 11`; the reply is a list of records `id_lo id_hi type len value…`. When the last record
leaves two bytes with a non-zero first byte, a second page is requested with `B5 01 01 00`.

| ID | Meaning | Value rule (msmart-ng) |
|---|---|---|
| 0x0009 / 0x000A | Vertical / horizontal swing angle | = 1 |
| 0x0015 | Indoor humidity sensor | ≠ 0 |
| 0x0018 | Breezeless ("no wind sense") | = 1 |
| 0x0039 | Self clean | = 1 |
| 0x0042 | Breeze away ("prevent straight wind") | = 1 |
| 0x0043 | Breeze control | = 1 |
| 0x0048 | Rate select | 1 → 2 levels, 2/3 → 5 levels |
| 0x004B | Fresh air | = 1 |
| 0x0058 | Breeze away direction | 1, 2 or 3 |
| 0x0059 | Cascade ("wind around") | = 1 |
| 0x0067 | Flash / jet cool | 1–4 |
| 0x00CD | Outdoor silent | 1 or 3 |
| 0x00E3 | iECO; second byte gives the iECO number (8 / 1–3 → 3 / else 1) | ≠ 0 |
| 0x0210 | Fan speeds; 1 = custom 1–100 % | table |
| 0x0212 | Eco | 1 or 2 |
| 0x0213 | Freeze protection | = 1 |
| 0x0214 | Modes: heat {1,2,4,6,7,9–13}, cool {0,1,3–9,11,13–15}, dry {0,1,5,6,9,11,13–15}, auto {0,1,2,7,8,9,13,14}, aux heat = 9, aux only {9,10,11,13,14,15} | table |
| 0x0215 | Swing modes | table |
| 0x0216 | Energy statistics / settings / BCD | table |
| 0x0217 | Filter notice / clean | table |
| 0x0219 | Electric aux heat | = 1 |
| 0x021A | Turbo heat / cool | table |
| 0x021E | Anion | = 1 |
| 0x021F | Humidity auto / manual set | table |
| 0x0222 | Fahrenheit selectable | **= 0** |
| 0x0224 | Display control | 1, 2 or 100 |
| 0x0225 | Temperature ranges (cool/auto/heat min/max × 0.5 °C, decimals) | – |
| 0x022C | Sound | = 1 |

The decoded report is printed in the boot log (`CAPABILITIES REPORT`) and by the `capabilities` sensor.

## 6. Properties (0xB0 / 0xB1)

Get: `B1 count (id_lo id_hi)…` + counter + CRC. Set: `B0 count (id_lo id_hi len value…)…` + counter +
CRC. Reply records: `id_lo id_hi result len value…`; result bit 4 set = not supported. midea-local notes
that some units answer an empty list when *any* requested ID is unknown, so this library asks one
property per request, one at a time, every `property_interval` (default 15 s); writes go first.

| ID | Name | Encoding (write) | Decoding (read) |
|---|---|---|---|
| 0x0009 / 0x000A | Vertical / horizontal swing angle | 0, 1, 25, 50, 75, 100 | byte 0 |
| 0x0018 | Breezeless | 0/1 | bool |
| 0x001A | Buzzer | – | not decoded |
| 0x0039 | Self clean | 0/1 | bool |
| 0x0042 | Breeze away | 2 on / 1 off | = 2 |
| 0x0043 | Breeze control | 1 off, 2 away, 3 mild, 4 breezeless | byte 0 |
| 0x0048 | Rate select | 100 off, 50/75 gear, 1/20/40/60/80 levels | byte 0 |
| 0x004B | Fresh air | `[on, speed 0–100, 0xFF]` | speed if on, else 0 |
| 0x0058 | Breeze away direction | 0 off, 2 up, 3 down | byte 0 |
| 0x0059 | Cascade | `[on, direction 1 up / 2 down]` | direction if on |
| 0x0067 | Flash / jet cool | 0/1 | bool |
| 0x00CD | Outdoor silent | 3 on / 0 off | = 3 |
| 0x00E3 | iECO | `[0, number, on]` + 10 × 0 | byte 1 |
| 0x021E | Anion | 0/1 | bool |
| 0x022C | Sound | 0/1 | bool |

Source: msmart-ng `PropertyId.encode/decode` and its tests (used verbatim as unit-test vectors here).

## 7. Timing

- One request at a time; the next request waits `period` (default 1 s) after a transmission.
- Each request waits `timeout` (default 2 s) for its reply and is retried up to `num_attempts` (3).
  Group, property and serial-number queries are sent once.
- Status is polled whenever the queue is idle; group 4 (energy) every 30 s.
- Writes (0x40, 0xB0) go to the front of the queue. While a 0x40 is in flight, new climate commands are
  merged and sent afterwards (76cb).
- A network notify is sent every two minutes.

The `uart_timeouts`, `uart_failed_requests` and `last_status_age` sensors make a weak link visible.
