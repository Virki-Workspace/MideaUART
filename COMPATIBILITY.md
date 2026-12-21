# Compatibility

## Tested

| Brand | Model | Dongle | ESPHome | Status | Reporter |
|---|---|---|---|---|---|
| Mitsui (made by Midea) | Triple 10-MTXT30HP24 multi-split (outdoor M3O… family, R32), wall indoor unit | SMLIGHT SLWF-01Pro v2.1, ESP8266 (esp12e) | 2026.12.2 | works | Virki |

What was checked on that unit (21 December 2026):

| Verified on hardware | Unit-tested and compile-tested only |
|---|---|
| Climate control, status, error code 0, outdoor temperature | `error_description` text, `appliance_error` |
| Group 1 (compressor, T1–T4, TP), group 2 fans, group 3 outdoor fan | `aux_heat_mode`, `fahrenheit`, `sound`, `breeze_away_direction` |
| Group 0 operating hours, group 5 outdoor fan / defrost, group 11 louver angles | `cascade_mode`, `fresh_air_fan_speed` |
| Group 4 power and energy (lenient BCD), group 7 outdoor power | `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` |
| | `serial_number`, `capabilities`, link-health sensors, property controls and capability gating |

**Multi-split energy.** `total_energy` of one indoor unit (147 584.5) almost equals the counter of a
second indoor unit on the same outdoor unit read through the cloud integration (147 840). The counter
therefore seems to belong to the outdoor unit, not the indoor unit; its scale is not confirmed. Do not
add the counters of indoor units on one outdoor unit together.

Build sizes with every entity (ESPHome 2026.12.2): ESP8266 esp12e RAM 46.2 %, flash 46.8 %;
ESP32 esp32dev (ESP-IDF) RAM 28.8 %, flash 50.1 %. The configuration on the tested unit uses about 42 %
RAM and 46 % flash.

## Reported by others (untested by us)

| Brand | Model | Dongle | Source |
|---|---|---|---|
| Durastar | DRAW12F1B | SLWF-01Pro | 76cb/MideaUART README (group 1–3 and 7) |
| Carrier | 40MPHAQ09XA3 | SLWF-01Pro | 76cb/MideaUART README (group 7) |
| MrCool | two-head multi-split | ESP-12E bridge | juchong/esphome-midea README |
| Fisher | Nordic 3.5 kW split | SLWF-01Pro | esphome/esphome#22836 |
| Qlima | S 52xx (no group 4 reply) | – | juchong/MideaUART PATCHES.md |

## Brands that use the protocol

ESPHome's Midea documentation lists Midea, Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville
and Cooper & Hunter ("some models, and maybe others"); 76cb adds Dimstal/Simando and Durastar. A unit is a
good candidate when it came with, or offers as an option, a Midea USB Wi-Fi dongle (OSK102, OSK103,
SK-105, US-OSK…). Units with a different Wi-Fi module (built-in Tuya, Gree, …) do not use this protocol.

## Dongles

| Dongle | Chip | UART pins | Notes |
|---|---|---|---|
| SMLIGHT SLWF-01Pro v2.x | ESP8266 | TX GPIO12, RX GPIO14, IR GPIO13 | tested |
| SMLIGHT SLWF-01 / IoT Uni Dongle / DIY | ESP8266 / ESP32 | usually GPIO1 / GPIO3 | 5 V logic needed; see ESPHome docs |

## Report your unit

Please open an issue with the **Compatibility report** template: brand, model (indoor and outdoor),
dongle, ESPHome version, the `CAPABILITIES REPORT` from the boot log, which entities give values, and
any error code compared with the unit's display.
