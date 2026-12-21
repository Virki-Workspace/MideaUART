# Error and protection codes

This page collects what is known about Midea error codes, for people who see a fault on their air
conditioner and want to know what the `error_code` and `error_description` entities mean.

> **Read this first.** The number in `error_code` (status byte 16) is **not** the code on the unit's
> display. The text in `error_description` comes from a mapping that is **not verified on hardware**.
> It always shows the raw number and the word *unverified*. Check the unit's own display (or the
> outdoor unit's check function, below) and the service manual of your model before acting on it.

## 1. The numeric code in the status frame

Status (0xC0) byte 16 carries a number; 0 means no error. Byte 1 bit 7 is a separate "in error" flag
(`appliance_error`). On at least one MRCOOL multi-head system that flag was seen set with byte 16 = 0
when an indoor unit was blocked by a mode conflict with another indoor unit (juchong/esphome-midea), so
treat the flag as model specific.

The table below is what the firmware uses for `error_description`. Column *numeric* and *meaning* come
from the comment table in reneklootwijk/midea-uart (`C0_Airco_parser.cpp`, MIT), which itself came from
the Midea app plugin. Column *display code* is our match with the service manual (section 2); it is only
filled in where both describe the same fault.

| Numeric | Meaning | Display code (new / old style) |
|---:|---|---|
| 0 | No error | – |
| 1 | Indoor PCB and display board communication error | EH 0b / Eb |
| 2 | Indoor EEPROM parameter error | EH 00 (EH 0A) / E0 (EA) |
| 3 | Indoor and outdoor unit communication error | EL 01 / E1 (outdoor: E2) |
| 4 | Zero-crossing signal detection error | EH 02 |
| 5 | Indoor fan speed out of range | EH 03 / E3 |
| 6 | Condenser coil sensor T3 open or short | EC 52 / F2 |
| 7 | Outdoor ambient sensor T4 open or short | EC 53 / F1 |
| 8 | Compressor discharge sensor TP open or short | EC 54 / F3 |
| 9 | Outdoor EEPROM parameter error | EC 51 / F4 |
| 10 | Indoor room sensor T1 open or short | EH 60 / E4 |
| 11 | Evaporator coil sensor T2 open or short | EH 61 / E5 |
| 12 | Outdoor fan speed out of range | EC 07 / F5 |
| 13 | IPM malfunction or IGBT over-current protection | PC 00 / P0 |
| 14 | Over or under voltage protection | PC 01 / P1 |
| 15 | Compressor top or IPM high temperature protection | PC 02 / P2 |
| 16 | Low ambient temperature protection | PC 0L / P3 |
| 17 | Inverter compressor drive error ("compressor position") | PC 04 / P4 |
| 18 | Display board EEPROM error | – |
| 21 | Outdoor coil (pipe) temperature protection | – (compare PC 0A) |
| 23 | Compressor discharge high temperature protection | PC 06 |
| 25 | Heating anti-cold-air ("cold wind") protection | – |
| 26 | Current overload protection | PC 08 / F0 |
| 29 | Evaporator high or low temperature protection | – |
| 30 | Condenser high or low temperature frequency limit | – |
| 31 | Discharge high or low temperature protection | – |
| 32 | Indoor and outdoor communication protocol mismatch | – |
| 33 | Refrigerant leakage detection | EL 0C / EC |

Numbers not in the table are shown as `Code N: not in table (unverified)`.

### How to verify a code

1. Note `error_code` and the time in Home Assistant.
2. Read the code on the indoor unit's display (or count the lamp blinks, section 2.1).
3. On a multi-split, press the check button on the outdoor PCB until the display shows "last error or
   protection code" (section 3).
4. Open an issue with the three values; we will mark the row as verified for that model.

## 2. Display codes on the indoor unit

Facts from the Midea DC inverter multi-split (R32) service manual, Europe market, section 10.1,
restructured. Midea uses two schemes: an older two-character code (E0, F1, P0 …) and a newer one with a
prefix and a hexadecimal number (EH/EL/EC/PC + two characters). The lamp pattern is shown on units
without a numeric display: *run blinks* is how often the operation lamp blinks, *timer lamp* is off,
on or flashing (2 Hz).

### 2.1 Newer indoor units (EH / EL / EC / PC)

| Display | Run blinks | Timer lamp | Fault |
|---|---:|---|---|
| EH 00 / EH 0A | 1 | off | Indoor EEPROM parameter error |
| EL 01 | 2 | off | Indoor / outdoor communication error |
| EH 02 | 3 | off | Zero-crossing signal detection error |
| EH 03 | 4 | off | Indoor fan speed out of range |
| EH 31 / EH 32 | 4 | off | Upper / lower indoor fan out of range (console type) |
| EH 3A / EH 3b | 4 | off | External or fresh-air fan DC bus voltage too low / too high |
| EH 3C | 4 | off | Fresh-air fan motor fault (GAIA type) |
| EC 51 | 5 | off | Outdoor EEPROM parameter error |
| EC 52 | 5 | off | T3 condenser coil sensor open or short |
| EC 53 | 5 | off | T4 outdoor ambient sensor open or short |
| EC 54 | 5 | off | TP discharge sensor open or short |
| EC 55 | 5 | off | TH IGBT temperature sensor open or short |
| EC 56 | 5 | off | T2B evaporator outlet sensor open or short (free-match units) |
| EH 60 | 6 | off | T1 room sensor open or short |
| EH 61 | 6 | off | T2 evaporator coil sensor open or short |
| EH 62 | 6 | off | TO fresh-air sensor open or short (GAIA type) |
| EL 0C | 8 | off | Refrigerant leakage detected |
| EH 0b | 9 | off | Indoor PCB / display board (or two-chip) communication error |
| EC 07 | 12 | off | Outdoor fan speed out of range |
| EH 0E | 13 | off | Water level alarm |
| EH bA | – | – | Communication error with external / fresh-air fan module |
| PC 08 | 1 | flashing | Current overload protection |
| PC 01 | 2 | flashing | Over or under voltage protection |
| PC 02 | 3 | flashing | Compressor top, IPM or high-pressure temperature protection |
| PC 0L | 4 | flashing | Low ambient temperature protection |
| PC 04 | 5 | flashing | Inverter compressor drive error |
| PC 00 | 7 | flashing | IPM malfunction or IGBT over-current |
| PC 03 | 7 | flashing | High or low pressure protection |
| – | 1 | on | Mode conflict between indoor units (multi-split) |

### 2.2 Older indoor units (E / F / P)

| Display | Run blinks | Timer lamp | Fault |
|---|---:|---|---|
| E0 (EA) | 1 | off | Indoor EEPROM error |
| E1 | 2 | off | Indoor / outdoor communication error |
| E3 | 4 | off | Indoor fan speed out of control |
| E4 | 5 | off | T1 sensor open or short |
| E5 | 6 | off | T2 sensor open or short |
| EC | 7 | off | Refrigerant leakage detected |
| EE | 8 | off | Water level alarm |
| Eb / EH 0b | – | – | Indoor PCB / display board communication error |
| F0 | 1 | on | Over-current protection |
| F1 | 2 | on | T4 sensor open or short |
| F2 | 3 | on | T3 sensor open or short |
| F3 | 4 | on | TP sensor open or short |
| F4 | 5 | on | Outdoor EEPROM error |
| F5 | 6 | on | Outdoor fan speed out of control |
| F6 | 7 | on | T2B sensor open or short |
| FA | 11 | on | Communication error between indoor two chips (A6 duct) |
| P0 | 1 | flashing | IPM module malfunction |
| P1 | 2 | flashing | Over or under voltage protection |
| P2 | – | – | High temperature protection of IPM module |
| P3 | 4 | flashing | Low ambient temperature protection |
| P4 | 5 | flashing | Inverter compressor drive protection |
| P6 | 7 | flashing | Low pressure protection |
| -- | 6 | flashing | Mode conflict between indoor units |

## 3. Outdoor unit (multi-split)

The outdoor PCB has a two-digit display and a check switch (SW1). Each press shows the next value; one of
them (press 45 on the M2/M3/M4 models in the manual) is **the last error or protection code**, 00 meaning
none. Other pages show the number of connected indoor units, the running mode, temperatures T2B/T1/T2 per
indoor unit, T3, T4, TP, EXV openings and the frequency-limit flags.

### 3.1 Outdoor display codes, newer models

(M2OF-18, M3OC-27, M3OA-18, M3OG-21, M3OA-27, M4OA-24, M3OB-27, M4OC-36, M5OE-42 …HFN8-Q)

| Display | Fault |
|---|---|
| EC 51 | Outdoor EEPROM malfunction |
| EL 01 | Indoor / outdoor communication error |
| EC 07 | Outdoor fan speed out of control |
| EC 50 | T3, T4 or TP sensor open or short |
| EC 52 / EC 53 / EC 54 / EC 56 | T3 / T4 / TP / T2B sensor open or short |
| EC 71 / EC 72 | Outdoor DC fan motor over-current / phase loss |
| PC 00 | IPM module protection |
| PC 02 | Compressor top temperature protection |
| PC 06 | Compressor discharge temperature protection |
| PC 08 | Outdoor over-current protection |
| PC 0A | Condenser high temperature protection |
| PC 0F | PFC module protection |
| PC 0L | Low ambient temperature protection |
| PC 10 | Low AC voltage protection |
| PC 11 / PC 12 | DC bus high voltage protection (PC 12 also "341 MCE error") |
| PC 30 / PC 31 | High / low pressure protection (some models) |
| PC 40 | Communication error between IPM board and main board |
| PC 43 / PC 44 / PC 45 / PC 46 / PC 49 | Compressor phase loss / zero speed / IR chip drive / speed out of control / over-current |
| PC 61, PC 64, PC 65, LC 12–14 | Air-to-water models only |

### 3.2 Outdoor display codes, other models

| Display | Fault |
|---|---|
| E0 | Outdoor EEPROM malfunction |
| E2 | Indoor / outdoor communication error |
| E3 | Communication error between IPM board and main board |
| E4 | T3, T4 or TP sensor open or short |
| E5 | Voltage protection |
| E6 | PFC module protection |
| E8 | Outdoor fan or compressor speed out of control |
| E9 | Wiring error (24k indoor unit) |
| F1 … F5 | Coil outlet sensor of indoor unit A … E defective |
| P0 | Compressor top temperature protection |
| P1 / P2 | High / low pressure protection (some models) |
| P3 | Compressor current protection |
| P4 | Compressor discharge temperature protection |
| P5 | Condenser high temperature protection |
| P6 | IPM module protection |
| LP | Low ambient temperature protection |

The manual notes that these codes clear by themselves at least 30 seconds after the unit returns to
normal, except E2 and E3.

## Sources

- Midea, *Service manual, Super DC inverter multi type, DC multi outdoor units, Europe market* (R32),
  section 10 Troubleshooting. Facts restructured here; no text reproduced.
- reneklootwijk/midea-uart, `src/C0_Airco_parser.cpp` (MIT), numeric code comments.
- juchong/MideaUART and juchong/esphome-midea: byte 1 bit 7 and the multi-head observation.
