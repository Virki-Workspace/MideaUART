# Compatibility

Which air conditioners and dongles this has been used with, what was checked on them, and how to report yours.

## Tested

| Brand | Model | Dongle | ESPHome | Status | Reporter |
|---|---|---|---|---|---|
| Mitsui (made by Midea) | Triple 10-MTXT30HP24 multi-split (outdoor M3O… family, R32), wall indoor unit | SMLIGHT SLWF-01Pro v2.1, ESP8266 (esp12e) | 2026.12.2 | works | Virki |

### What the tested unit reports

Capability report: `auto, cool, heat, dry, turbo, frost, swing_v, swing_h`. So the basics only: no outdoor silent,
self clean, breeze, fresh air, aux heat, ionizer or other property controls. Their entities stay *unknown* on this
unit, and the capability gating refuses to switch them.

Climate entity on this unit: modes off, heat/cool (auto), cool, heat, fan only, dry; fan auto, low, medium, high,
Silent, Turbo; presets eco, boost, sleep, freeze protection; swing off, both, vertical, horizontal; 17–30 °C in steps
of 0.5 °C.

A snapshot with the unit switched off (21 December 2026, about 23:00, 7 °C outside):

| Value | Reading | Note |
|---|---|---|
| Room temperature (T1) | 22.0 °C | |
| Indoor coil (T2) | 21.5 °C | close to room temperature: unit off |
| Outdoor coil (T3) / outdoor (T4) | 7.0 / 7.0 °C | |
| Compressor frequency | 0 Hz | outdoor unit idle |
| Compressor voltage | 146 V | not 0 while idle; do not use it as a running indicator |
| Indoor fan target / actual | 1024 / 0 rpm | the target is not meaningful while off |
| Error code / description | 0 / *No error* | |
| Filter alert, defrost, condensate pump | off | |
| Operating hours (power-on, total, current) | 0 h | answered, but 0; not confirmed |
| Energy total | 147 584.5 | see *Multi-split energy* |
| Time since last status | about 1 s | healthy link |
| Wi-Fi | −73 dBm (54 %) | dongle inside the indoor unit housing |

### Verified on hardware, and tested only

| Verified on hardware | Unit-tested and compile-tested only |
|---|---|
| Climate control, status, error code 0, outdoor temperature | `error_description` text for codes other than 0, `appliance_error` |
| Group 1 (compressor, T1–T4, TP), group 2 fans, group 3 outdoor fan | `aux_heat_mode`, `fahrenheit`, `sound`, `breeze_away_direction` |
| Group 5 outdoor fan / defrost, group 11 louver angles | `cascade_mode`, `fresh_air_fan_speed`, all other property controls |
| Group 4 power and energy (lenient BCD), group 7 outdoor power | `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` |
| Capability report | `serial_number`, capability gating of writes |
| Link-health sensors (`last_status_age` about 1 s) | group 0 operating hours (answers, reads 0 h) |

**Multi-split energy.** `total_energy` of one indoor unit (147 584.5) almost equals the counter of a second indoor
unit on the same outdoor unit read through the cloud integration (147 840). The counter therefore seems to belong to
the outdoor unit, not the indoor unit; its scale is not confirmed. Do not add the counters of indoor units on one
outdoor unit together. The same goes for compressor data and T3/T4: all indoor units on one outdoor unit show the
outdoor unit's values.

Build sizes with every entity (ESPHome 2026.12.2): ESP8266 esp12e RAM 46.2 %, flash 46.8 %; ESP32 esp32dev (ESP-IDF)
RAM 28.8 %, flash 50.1 %. The configuration on the tested unit uses about 42 % RAM and 46 % flash.

## Reported by others (untested by us)

| Brand | Model | Dongle | Source |
|---|---|---|---|
| Durastar | DRAW12F1B | SLWF-01Pro | 76cb/MideaUART README (group 1–3 and 7) |
| Carrier | 40MPHAQ09XA3 | SLWF-01Pro | 76cb/MideaUART README (group 7); recorded status frames in `test/fixtures` |
| MrCool | two-head multi-split | ESP-12E bridge | juchong/esphome-midea README |
| Fisher | Nordic 3.5 kW split | SLWF-01Pro | esphome/esphome#22836 |
| Qlima | S 52xx (no group 4 reply) | – | juchong/MideaUART PATCHES.md |

## Brands that use the protocol

ESPHome's Midea documentation lists Midea, Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville and Cooper &
Hunter ("some models, and maybe others"); 76cb adds Dimstal/Simando and Durastar. A unit is a good candidate when it
came with, or offers as an option, a Midea USB Wi-Fi dongle (OSK102, OSK103, SK-105, US-OSK…). Units with a different
Wi-Fi module (built-in Tuya, Gree, …) do not use this protocol.

Midea builds for many brands, and the same brand may sell Midea-made and other units side by side. The dongle socket
is the best test: a USB-A shaped socket on the indoor unit's display board, or a cloud dongle that plugs into one.

## Dongles

| Dongle | Chip | UART pins | Notes |
|---|---|---|---|
| SMLIGHT SLWF-01Pro v2.x | ESP8266 | TX GPIO12, RX GPIO14, IR GPIO13 | tested |
| SMLIGHT SLWF-01 / IoT Uni Dongle / DIY | ESP8266 / ESP32 | usually GPIO1 / GPIO3 | 5 V logic needed; see ESPHome docs |

On GPIO1/GPIO3 the UART is the ESP's own serial port: keep `logger: baud_rate: 0` so no log text reaches the unit.

## Report your unit

Please open an issue with the **Compatibility report** template: brand, model (indoor and outdoor), dongle, ESPHome
version, the `CAPABILITIES REPORT` from the boot log, which entities give values, and any error code compared with
the unit's display. A few `RX:` lines from the log (one status `C0` and the group replies `C1`) help most; they hold
no personal data. Reports of units that did not work are just as useful.
