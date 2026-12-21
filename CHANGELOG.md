# Changelog

## 0.1.1 – 2026-12-21

Documentation release; the firmware code is unchanged from 0.1.0.

### Added
- Blueprints for Home Assistant: `ac_notification.yaml` (faults, filter alert, lost link and offline dongle on your
  phone) and `quiet_night.yaml` (Silent fan and outdoor silent at night).
- README: what you need, which units, notifications, night mode, an automation for open windows, and how to read the
  service data; the same in Dutch and Spanish, now in full.
- DEVELOPERS: how a unit is reached, the request queue and receiver, debugging a unit from the log, releases, and
  lessons learned on the tested unit.
- COMPATIBILITY: the capability report and a snapshot of readings from the tested unit.

### Changed
- README header uses the project's own icon and header image from the repository.
- Group 0 (operating hours) is no longer marked verified: it answers on the tested unit but reads 0 h.
- Install examples point to `v0.1.1`.

## 0.1.0 – 2026-12-21 (Virki-Workspace/esphome-midea-uart)

First release of this fork, based on 76cb/MideaUART commit `4a907b4`. The C++ library inside keeps its own
version line (`library.json` 1.4.0, after 76cb's 1.3.0).

### Added
- Status: `error_code`, `error_description` (unverified table, always with the raw number), `error`,
  `appliance_error` (byte 1 bit 7), `filter_alert`, `aux_heat_active`, `follow_me_active`,
  `natural_wind`, `smart_eye`, `comfort_mode`, `pmv`.
- Energy: `current_energy` (group 4 bytes 12–15) and the `LENIENT_BCD` format for power and energy.
- Diagnostics: group 0 operating hours, group 2 condensate pump, group 5 humidity / outdoor fan /
  defrost, group 11 louver angles.
- New-protocol properties (0xB0/0xB1), one at a time and gated by the B5 report: `out_silent`,
  `self_clean`, `sound`, `breezeless`, `breeze_away`, `breeze_mode`, `breeze_away_direction`,
  `flash_cool`, `cascade`, `cascade_mode`, `anion`, `ieco`, `fresh_air`, `fresh_air_fan_speed`,
  `rate_select`, `vertical_swing_angle`, `horizontal_swing_angle`.
- Status-frame controls: `purifier`, `aux_heat`, `aux_heat_mode` (Off / Aux Heat / Aux Only),
  `fahrenheit`, `fan_speed` (1–100 %).
- Device information: `capabilities` (B5 summary), `serial_number` (experimental 0x07 query).
- Link health: `uart_timeouts`, `uart_failed_requests`, `last_status_age`.
- B5: aux modes, breeze away direction, sound, Fahrenheit and the full msmart-ng mode table.
- Options `capability_gating`, `property_interval`, `library_source`.
- Tests with msmart-ng sample frames (`test/run_new_fields.py`, also with sanitizers) and CI builds of
  every entity for ESP8266 and ESP32 (ESP-IDF).
- Documentation: FIELDS, PROTOCOL, ERRORS, DEVELOPERS, COMPATIBILITY; README in English, Dutch and Spanish.

### Changed
- The component fetches the library from this repository by default.
- MODES capability values 4–15 are now decoded (values 0–3 unchanged).

### Verified on hardware
- 2026-12-21: flashed to a Mitsui Triple multi-split indoor unit (SLWF-01Pro v2.1): error code 0,
  T1–T4, compressor data, fan speeds, louvers and operating hours report correctly. Later additions
  (aux mode, Fahrenheit, sound, cascade/fresh-air levels, error text, link health, serial number) are
  unit-tested and compile-tested only.
