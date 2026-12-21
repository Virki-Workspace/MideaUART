# ESPHome Midea UART for Home Assistant

<img src="brand/icon.png" alt="Midea and ESPHome" width="96" align="right">

*English · [Nederlands](README.nl.md) · [Español](README.es.md)*

Control a **Midea-made air conditioner** from Home Assistant, fully local, through the serial port (UART) of a small
Wi-Fi dongle such as the **SMLIGHT SLWF-01Pro**. The dongle replaces Midea's cloud dongle: no Midea account, no app,
no cloud. Besides heating and cooling you see what the unit itself knows: energy, compressor and refrigerant
temperatures, fan speeds, louvers, error codes and the filter alert.

This is an ESPHome *external component* with the C++ library behind it. It runs on the dongle, not in Home
Assistant.

**Status:** version 0.1.1 runs on a Mitsui Triple multi-split indoor unit (made by Midea) with an SLWF-01Pro v2.1
(ESP8266). Climate control, status, temperatures, compressor and fan data are seen live on that unit. Newer
functions (aux heat mode, Fahrenheit, sound, cascade, fresh air, error text, serial number) have been tested with
recorded frames and in builds only, because the tested unit does not have them. See
[COMPATIBILITY.md](COMPATIBILITY.md).

> Independent community project, **not affiliated with or endorsed by Midea** (or Mitsui, SMLIGHT, ESPHome or the
> other brands named). Use at your own risk. Brand names and logos belong to their owners. Read
> [DISCLAIMER.md](DISCLAIMER.md) before use.

This is a fork of [76cb/MideaUART](https://github.com/76cb/MideaUART), itself a fork of Sergey Dudanov's
[MideaUART](https://github.com/dudanov/MideaUART). See [CREDITS.md](CREDITS.md) for what changed and whose work it
builds on.

<p align="center"><img src="docs/images/header.png" alt="ESPHome Midea UART" width="720"></p>

## What it does

- **Climate:** modes, setpoint, fan (including *Silent* and *Turbo*), swing, the presets eco, boost, sleep and freeze
  protection, and the room temperature the unit measures.
- **What the unit knows:** outdoor temperature, power and energy, the compressor (frequency, current, voltage), the
  refrigerant temperatures T1 to T4 and the discharge temperature, indoor and outdoor fan speeds, louver positions,
  defrost and the condensate pump.
- **Faults:** the unit's error code with a text where one is known, a problem sensor that is on during a fault, and
  the filter alert.
- **Extra controls**, when the unit has them: outdoor silent, self clean, breeze modes, flash cool, ionizer, iECO,
  cascade, fresh air, power limit, fixed louver positions, purifier and aux heat.
- **Asks the unit first:** at start-up the unit reports which functions it has (its *capability report*). Only
  those are polled and switched; a switch for a function the unit does not report is refused, with a warning in
  the log.
- **Watches its own link:** how long ago the unit last answered, and how many requests went unanswered, so a loose
  cable or a sleeping unit shows up in Home Assistant.

Every value, with the bytes it comes from and its source, is listed in [FIELDS.md](FIELDS.md).

## Which air conditioners

**Tested:** Mitsui Triple 10-MTXT30HP24 multi-split (sold in the Netherlands, made by Midea), wall indoor unit, with
an SMLIGHT SLWF-01Pro v2.1.

**Expected to work:** units that speak the Midea UART protocol. A good sign is that the unit came with, or offers as
an option, a Midea USB Wi-Fi dongle (OSK102, OSK103, SK-105, US-OSK…). ESPHome's documentation names Midea,
Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville and Cooper & Hunter ("some models, and maybe others");
users also report Durastar, Dimstal/Simando, MrCool and Fisher. Units with another Wi-Fi module (built-in Tuya, Gree
and so on) use a different protocol and will not work.

Did you try it on another unit? Please report it with the
[compatibility form](../../issues/new?template=compatibility.yml), also when it did not work.

## What you need

- A UART Wi-Fi dongle with an ESP8266 or ESP32 that fits the unit's USB-shaped service port. The SLWF-01Pro is the
  tested one; it plugs in where the original dongle sat. Its UART is on GPIO12 (TX) and GPIO14 (RX). Other
  dongles usually use GPIO1 and GPIO3 and need 5 V logic; see [COMPATIBILITY.md](COMPATIBILITY.md).
- ESPHome (tested with 2026.12.2), for example the **ESPHome Device Builder** app in Home Assistant.
- A way to flash the dongle the first time, as its maker describes (a USB adapter or programming pins); after
  that, updates go over Wi-Fi.

## Install

This is an ESPHome external component, not a Home Assistant integration, so it is **not installed through HACS**:
ESPHome downloads it while it builds the firmware. Add this to your device YAML:

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.1
    components: [midea]

climate:
  - platform: midea
    name: None   # the climate entity takes the device name
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.1"
```

`library_source` makes the component fetch the C++ library from the same release (it defaults to `#main`). Two
complete devices to start from: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) (climate and
error code) and [`examples/esphome/full.yaml`](examples/esphome/full.yaml) (every entity, the rare ones disabled
by default).

### Install by hand

Clone this repository next to your configuration and point ESPHome at it:

```yaml
external_components:
  - source: {type: local, path: /config/esphome/esphome-midea-uart/components}
    components: [midea]
climate:
  - platform: midea
    library_source: "file:///config/esphome/esphome-midea-uart"
```

## Set-up

1. In Home Assistant install the **ESPHome Device Builder** app, or use the ESPHome command line.
2. Create a device, paste one of the examples, and fill in `secrets.yaml` (Wi-Fi, API key, OTA password).
3. Install it on the dongle: the first time with a wired connection, after that over the air.
4. Plug the dongle into the indoor unit. Home Assistant discovers it; add it under *Settings › Devices & services ›
   ESPHome*.
5. Open the device log once. The `CAPABILITIES REPORT` (also in the *Capabilities* sensor) lists what your unit
   has. Remove the entities it does not list from your YAML: ESPHome fixes the entities when it builds the
   firmware, so unused ones would stay *unknown*.

On the tested unit the report reads `auto, cool, heat, dry, turbo, frost, swing_v, swing_h`: the basics, without any
of the extra controls. That is normal for many split units; units with breeze or fresh-air functions report more.

Without Home Assistant, add an `mqtt:` block (see the full example). Always set an OTA password and a strong
fallback hotspot password, and protect `web_server:` with `auth:` if you enable it.

## What you get

Every entity is optional; you only get what you put in your YAML.

**Sensors**

| Entity (YAML key) | What |
|---|---|
| climate | mode, setpoint, fan (incl. silent/turbo), swing, eco/boost/sleep/freeze protection, room temperature |
| `outdoor_temperature`, `humidity_setpoint` | from the status the unit sends every second |
| `power_usage`, `total_energy`, `current_energy` | the unit's energy report; see *Known limitations* |
| `compressor_power` | power of the outdoor unit |
| `filter_alert`, `defrost`, `water_pump`, `compressor_running` | on/off states |
| `measured_indoor_humidity` | only on units with a humidity sensor |

**Controls**

| Entity (YAML key) | What |
|---|---|
| `out_silent`, `self_clean`, `sound`, `anion`, `flash_cool`, `ieco` | switches |
| `breezeless`, `breeze_away`, `breeze_mode`, `breeze_away_direction` | airflow modes |
| `cascade` / `cascade_mode`, `fresh_air` / `fresh_air_fan_speed` | on/off and level |
| `rate_select`, `vertical_swing_angle`, `horizontal_swing_angle` | power limit and fixed louver positions |
| `purifier`, `aux_heat`, `aux_heat_mode`, `fahrenheit`, `fan_speed` | controls in the unit's main command |
| buttons and actions | display on/off, beeper, Follow Me (from Home Assistant or the remote's IR), swing step |

**Diagnostics**

| Entity (YAML key) | What |
|---|---|
| `error_code`, `error`, `error_description`, `appliance_error` | fault number, problem sensor, text (not verified), the unit's own fault flag |
| compressor frequency, current and voltage; T1–T4, TP; fan speeds; louver angles | the unit's service data |
| `power_on_time`, `total_operating_time`, `current_operating_time` | operating hours |
| `follow_me_active`, `aux_heat_active`, `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` | status flags |
| `capabilities`, `serial_number` (experimental) | what the unit reports about itself |
| `uart_timeouts`, `uart_failed_requests`, `last_status_age` | health of the link with the unit |
| Wi-Fi signal (dBm and %), BSSID, IP, SSID, MAC, uptime, ESPHome version | ESPHome's own sensors, in the full example |

The device card in Home Assistant shows *Espressif* as manufacturer, the board and the ESPHome version. The
air conditioner's own model number and firmware cannot be read over this protocol.

## Faults and the filter on your phone

[![Import the blueprint](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/ac_notification.yaml)

The blueprint [ac_notification.yaml](blueprints/automation/midea/ac_notification.yaml) sends a push notification to
the phones you choose (Home Assistant app on iPhone or Android) when:

- **the unit reports a fault:** with the text from *Error description*, which always includes the raw code, for
  example *Bedroom air conditioner reports a fault: Code 7: Outdoor ambient sensor T4 open or short circuit,
  display EC 53 / F1 (unverified)*;
- **the filter needs cleaning;**
- **the unit stops answering the dongle:** *Time since last status* goes above a limit (default 60 seconds), for
  example because the unit lost power or the dongle's plug came loose;
- **the dongle itself is offline** for a few minutes (Wi-Fi or power).

When the problem is over, a short message says so (you can switch that off). Faults and a lost link break through
an iPhone focus (*time-sensitive*); the filter alert is a normal notification. All texts can be changed, for example
into Dutch.

The fault text comes from a table that has not been checked on hardware, and the number is not the code on the
unit's display. Compare it with the display or the remote's error read-out before calling a technician; see
[ERRORS.md](ERRORS.md).

### Quiet at night

[![Import the blueprint](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/quiet_night.yaml)

The blueprint [quiet_night.yaml](blueprints/automation/midea/quiet_night.yaml) sets the indoor fan to *Silent* at a
time you choose and back in the morning, on the days you choose, and switches the outdoor unit to silent mode if
your unit has it. A unit that is off stays off.

### Off when a window opens

Not a blueprint, because it depends on your own window sensors. A plain automation does it:

```yaml
alias: Bedroom air conditioner off when the window is open
triggers:
  - trigger: state
    entity_id: binary_sensor.bedroom_window
    to: "on"
    for: {minutes: 2}
actions:
  - action: climate.turn_off
    target: {entity_id: climate.bedroom_air_conditioner}
```

### Using the service data

The service sensors help you understand what the unit is doing, without a technician:

- **Compressor frequency** above 0 Hz means the outdoor unit is really working; at 0 Hz the indoor unit only runs its
  fan.
- **T2 (indoor coil)** is well below the room temperature when cooling and well above it when heating. If the unit
  runs but T2 stays near room temperature, it is not getting refrigerant (or the outdoor unit is defrosting: see
  *Defrost*).
- **T4 (outdoor)** is what the unit itself measures; heat pumps lose capacity as T4 drops and defrost more often in
  wet, cold weather around 0 to 5 °C.
- **Discharge temperature (TP)** is the hot gas leaving the compressor; only meaningful while the compressor runs.

On a multi-split several indoor units share one outdoor unit, so they show the same compressor and outdoor values.

## Good to know

- **Polling:** status every second, energy every 30 s, one block of service data every 10 s and one extra control
  every 15 s, each only when an entity needs it. This keeps an ESP8266 responsive.
- **Capability gating:** `capability_gating: true` (the default) refuses switches the unit does not report. Set it
  to `false` only to experiment.
- **Voice assistants:** all entities have plain names and Home Assistant device classes, so Assist can read and use
  them once you expose them (*Settings › Voice assistants › Expose*). Useful to expose: the climate entity,
  *Error description*, *Filter alert*, *Defrost* and *Time since last status*. Keep controls that change how the
  unit works (aux heat, power limit) unexposed unless you want them switched by voice.
- **ESPHome itself:** two open ESPHome pull requests by frankyhun,
  [esphome/esphome#22836](https://github.com/esphome/esphome/pull/22836) and
  [#22837](https://github.com/esphome/esphome/pull/22837), bring part of this into ESPHome. If they are merged, part
  of this component becomes available without an external component. Where it made sense we used the same names
  (for example `aux_heat_mode` with *Off / Aux Heat / Aux Only*). The YAML keys of 76cb were kept, so existing
  devices keep their entities.
- **Updating from 76cb/MideaUART:** change the `source:` and `library_source:` lines; your existing keys keep working.

## Known limitations

- **The error text is not verified.** `error_code` is a number from the unit, not the code on its display; the text
  comes from a table that has not been checked on hardware. See [ERRORS.md](ERRORS.md).
- **Energy on a multi-split.** On the tested multi-split the energy counter seems to belong to the outdoor unit
  (two indoor units report almost the same total), and its scale is not confirmed. Do not add up the counters of
  indoor units on one outdoor unit.
- **Operating hours** read 0 h on the tested unit; whether that unit fills them in is not yet clear.
- **One disputed bit.** Status byte 8 bit 6 is "aux only" in msmart-ng and "smart eye" in midea-local; it is only
  treated as aux-only on units whose capability report lists aux-only modes.
- **Tested with recorded frames only:** aux heat mode, Fahrenheit, sound, cascade and fresh-air levels, the error
  text, the serial number and the link-health sensors (see [COMPATIBILITY.md](COMPATIBILITY.md)).
- No model number or firmware version of the air conditioner; the serial number query is experimental.

## More

How the protocol works in [PROTOCOL.md](PROTOCOL.md), every field in [FIELDS.md](FIELDS.md), the error codes in
[ERRORS.md](ERRORS.md), tested units and dongles in [COMPATIBILITY.md](COMPATIBILITY.md), development in
[DEVELOPERS.md](DEVELOPERS.md), changes in [CHANGELOG.md](CHANGELOG.md), sources in [CREDITS.md](CREDITS.md). The
upstream history is in [docs/INTEGRATION.md](docs/INTEGRATION.md).

## Licence

The library is MIT licensed ([LICENSE](LICENSE), © Sergey Dudanov and contributors). The ESPHome component in
`components/midea/` is derived from ESPHome and keeps the [ESPHome licence](components/midea/LICENSE) (C++ under
GPLv3, Python under MIT). The blueprints are MIT licensed.
