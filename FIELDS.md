# Field matrix

Every value this component reads or writes, with the frame and bytes it comes from, the source of the
mapping and its status. YAML keys are options of the `midea` climate platform; every one is optional.

**Status:** *upstream* = already in 76cb/MideaUART; *new* = added in this fork. **verified** = checked on
real hardware (Mitsui Triple 10-MTXT30HP24, a Midea-made multi-split, with an SMLIGHT SLWF-01Pro v2.1,
ESP8266); *tests* = covered by unit tests with frames from the cited source, not yet seen on hardware.

Byte numbers count from the first payload byte (the message ID, e.g. `0xC0` = byte 0). See
[PROTOCOL.md](PROTOCOL.md) for the frame layout.

## Read

| YAML key | Frame / bytes | Source | Status |
|---|---|---|---|
| climate: mode, setpoint, fan, swing, preset, indoor temperature | C0 status | dudanov | upstream, verified |
| `outdoor_temperature` | C0 byte 12 (+ byte 15 high nibble) | dudanov | upstream, verified |
| `humidity_setpoint` | C0 byte 19 | dudanov | upstream |
| `power_usage` | C1 group 4 bytes 16–18 | dudanov / msmart-ng | upstream, verified |
| `total_energy` | C1 group 4 bytes 4–7 | msmart-ng (via bonvga's PR) | upstream, verified (value present; scale and per-unit meaning unverified, see COMPATIBILITY.md) |
| `current_energy` | C1 group 4 bytes 12–15 | msmart-ng `current_energy` | new, verified |
| `energy_format: LENIENT_BCD` | 10·hi+lo per byte, no digit check | msmart-ng `decode_bcd` | new, verified |
| `compressor_power` | C1 group 7 bytes 10–11 (little-endian, W) | midea-local | upstream, verified |
| `error_code` | C0 byte 16 | msmart-ng, midea-local | new, verified (0) |
| `error` (problem) | C0 byte 16 ≠ 0 | – | new, verified |
| `error_description` | text for C0 byte 16, **unverified table** | reneklootwijk/midea-uart + service manual | new, tests |
| `appliance_error` | C0 byte 1 bit 7 | reneklootwijk, juchong/MideaUART | new, tests |
| `filter_alert` | C0 byte 13 bit 5 | msmart-ng | new, verified (off) |
| `aux_heat_active` | C0 byte 9 bit 3 or byte 8 bit 6 | msmart-ng | new |
| `follow_me_active` | C0 byte 8 bit 7 | msmart-ng `follow_me` | new, tests |
| `natural_wind` | C0 byte 9 bit 1 | midea-local, reneklootwijk | new, tests |
| `smart_eye` | C0 byte 8 bit 6 (msmart-ng reads the same bit as aux-only) | midea-local | new, tests |
| `comfort_mode` | C0 byte 22 bit 0 | midea-local | new, tests |
| `pmv` | C0 byte 14 low nibble: n × 0.5 − 3.5, 0 = off | midea-local, reneklootwijk | new, tests |
| `compressor_frequency`, `target_compressor_frequency`, `compressor_current`, `compressor_voltage` | C1 group 1 | midea-local / msmart-ng | upstream, verified |
| `indoor_ambient_temperature`, `indoor_coil_temperature`, `outdoor_coil_temperature`, `outdoor_ambient_temperature`, `discharge_temperature` (T1, T2, T3, T4, TP) | C1 group 1 | midea-local / msmart-ng | upstream, verified |
| `compressor_running` | group 1 frequency > 0 | – | upstream, verified |
| `target_indoor_fan_speed`, `indoor_fan_speed` | C1 group 2 bytes 4 / 5 × 8 rpm | midea-local | upstream, verified |
| `water_pump` | C1 group 2 byte 8 bit 4 | midea-local | new, verified (off) |
| `outdoor_fan_speed` | C1 group 3 byte 10 × 8 rpm | midea-local | upstream, verified |
| `power_on_time`, `total_operating_time`, `current_operating_time` | C1 group 0 (days, hours, minutes, seconds) | midea-local | new, answered on hardware but reads 0 h on the tested unit (not confirmed) |
| `measured_indoor_humidity` | C1 group 5 byte 4 (0 = no sensor) | msmart-ng | new, tests |
| `defrost` | C1 group 5 byte 10 | msmart-ng | new, verified (off) |
| `outdoor_fan_speed_group5` | C1 group 5 byte 8 × 8 rpm | msmart-ng | new, verified |
| `horizontal_louver_angle`, `vertical_louver_angle` | C1 group 11 bytes 9 / 12 | msmart-ng / midea-local | new, verified |
| `capabilities` | B5 report, short text | msmart-ng `CapabilitiesResponse` | new, tests |
| `serial_number` | frame type 0x07 reply, longest printable ASCII run | dongle start-up query (reneklootwijk) | new, **experimental** |
| `uart_timeouts`, `uart_failed_requests`, `last_status_age` | library counters | – | new, tests |

## Write

| YAML key | How | Gated by B5 | Source | Status |
|---|---|---|---|---|
| mode, setpoint, fan, swing, eco, turbo (boost), sleep, freeze protection | 0x40 set status | autoconf | dudanov | upstream, verified |
| display toggle, beeper, Follow Me (IR and `midea_ac.follow_me_uart`) | 0x41 / IR | – | dudanov / 76cb | upstream |
| `out_silent` | property 0x00CD, on = 3 | 0x00CD ∈ {1, 3} | msmart-ng | new |
| `self_clean` | property 0x0039 | 0x0039 = 1 | msmart-ng | new |
| `ieco` | property 0x00E3 `[0, n, on]` + 10 × 0 | 0x00E3 ≠ 0; n = 8/3/1 | msmart-ng | new |
| `breezeless`, `breeze_away`, `breeze_mode` | 0x0018 / 0x0042 (2 on, 1 off) / 0x0043 (1–4) | same IDs | msmart-ng | new |
| `breeze_away_direction` | property 0x0058: Off 0, Up 2, Down 3 | 0x0058 ∈ {1, 2, 3} | msmart-ng | new, tests |
| `flash_cool` | property 0x0067 | 0x0067 ∈ {1..4} | msmart-ng | new |
| `cascade` (switch) | property 0x0059 `[on, 1]` | 0x0059 = 1 | msmart-ng | new |
| `cascade_mode` (select) | property 0x0059 `[on, direction]`: Off 0, Up 1, Down 2 | 0x0059 = 1 | msmart-ng `CascadeMode` | new, tests |
| `anion` | property 0x021E | 0x021E = 1 | msmart-ng | new |
| `fresh_air` (switch) | property 0x004B `[on, speed, 0xFF]` | 0x004B = 1 | msmart-ng | new |
| `fresh_air_fan_speed` (number 0–100) | property 0x004B `[on, speed, 0xFF]` | 0x004B = 1 | msmart-ng `FreshAirFanSpeed` | new, tests |
| `sound` | property 0x022C | 0x022C = 1 | msmart-ng | new, tests |
| `rate_select` | 0x0048: Off 100, Gear 50/75, Level 1/20/40/60/80 | 1 → 2 levels, 2/3 → 5 levels | msmart-ng | new |
| `vertical_swing_angle`, `horizontal_swing_angle` | 0x0009 / 0x000A: 0/1/25/50/75/100 | same IDs | msmart-ng | new |
| `purifier`, `aux_heat` | 0x40 byte 9 bits 5 / 3 | – | msmart-ng | new |
| `aux_heat_mode` (Off / Aux Heat / Aux Only) | 0x40 byte 9 bit 3 / byte 22 bit 3 | 0x0214 = 9 or 0x0219 = 1 / 0x0214 ∈ {9, 10, 11, 13, 14, 15} | msmart-ng `AuxHeatMode` | new, tests |
| `fahrenheit` (display unit) | 0x40 byte 10 bit 2 | 0x0222 = 0 | msmart-ng | new, tests |
| `fan_speed` (1–100 %) | 0x40 byte 3 | 0x0210 = 1 | msmart-ng | new |
| `midea_ac.query_diagnostic_group` | groups 0, 1, 2, 3, 5, 11 | – | – | extended |

## Not built, and why

- **Error code text as a fact.** No maintained library has a verified table; the shipped text is
  explicitly marked *unverified* and always shows the raw number. See [ERRORS.md](ERRORS.md).
- **IPM temperature, EEV position, outdoor fan target.** Not reliably mapped in any source (group 5
  byte 9 "EEV" is an unverified claim in midea-local #424).
- **Target humidity write, display-state sensor, writes for PMV / comfort / natural wind / smart eye,
  prevent-cold, wind-on-me / wind-off-me, property 0x0233 (second fresh-air variant), 0x0068 (re-warming
  dry).** Encodings differ between sources or are model specific; reading is offered where two sources agree.
- **Force aux heat** (msmart-ng byte 9 bit 4) is defined in msmart-ng but never sent by it.
- **Model number / firmware of the appliance.** The UART protocol has no documented model query; the
  0xA0 frame is a status report, not device information.
- **Hiding entities the unit does not report.** ESPHome fixes entities at compile time. Unsupported
  features are not polled and writes are refused with a log warning (`capability_gating: true`).
