<p align="center">
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_brands/midea/logo.png" alt="Midea" height="72">
  &nbsp;&nbsp;&nbsp;
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_integrations/esphome/logo.png" alt="ESPHome" height="56">
</p>
<p align="center"><b>UART · local · no cloud</b></p>

# ESPHome Midea UART – local control for Midea air conditioners

*English · [Nederlands](README.nl.md) · [Español](README.es.md)*

An ESPHome external component and C++ library that controls Midea-made air conditioners through the
UART port of a Wi-Fi dongle such as the SMLIGHT SLWF-01Pro, fully local.

> Independent community project, **not affiliated with or endorsed by Midea** (or Mitsui, SMLIGHT,
> ESPHome or the other brands named). Trademarks belong to their owners. Read **DISCLAIMER.md** before use.
>
> Code written with Claude (Anthropic), reviewed and tested on hardware by Virki (on a Midea-made
> multi-split sold as Mitsui).

## What it does

- Replaces the cloud Wi-Fi dongle: ESPHome talks to the indoor unit over its serial port; no Midea
  cloud or app account, and Home Assistant connects through ESPHome's encrypted native API.
- Climate control (modes, setpoint, fan, swing, presets) plus everything msmart-ng and midea-local know
  about the protocol: energy, compressor and refrigerant temperatures, fan speeds, operating hours,
  louver positions, error codes, and controls such as outdoor silent, self clean, breeze modes, power
  limit, aux heat and fresh air.
- Reads the unit's own capability report (0xB5) and only polls and writes features the unit reports.
- Shows whether the serial link to the unit is healthy.

It is a fork of [76cb/MideaUART](https://github.com/76cb/MideaUART), itself a community fork of Sergey
Dudanov's [MideaUART](https://github.com/dudanov/MideaUART). Every field is listed in [FIELDS.md](FIELDS.md).

**Tested** on a Mitsui Triple 10-MTXT30HP24 multi-split (sold in the Netherlands, made by Midea) with an
SMLIGHT SLWF-01Pro v2.1 (ESP8266). **Expected to work** on other units that speak the Midea UART protocol,
i.e. that came with or accept a Midea USB Wi-Fi dongle (OSK102/OSK103/SK-105/US-OSK…). ESPHome's
documentation names Midea, Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville and Cooper &
Hunter ("some models, and maybe others"); others report Durastar, Dimstal/Simando, MrCool and Fisher.
See [COMPATIBILITY.md](COMPATIBILITY.md) and please report your model through an
[issue](../../issues/new?template=compatibility.yml).

## Install

This is an ESPHome external component, not a Home Assistant integration, so it is not installed through
HACS: ESPHome downloads it while compiling. Add to your device YAML:

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.0
    components: [midea]

climate:
  - platform: midea
    name: None
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.0"
```

`library_source` makes the component fetch the C++ library from the same release (it defaults to
`#main`). Complete devices: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) and
[`examples/esphome/full.yaml`](examples/esphome/full.yaml).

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

1. In Home Assistant install the **ESPHome Device Builder** app (add-on), or use the ESPHome command line.
2. Create a device, paste an example, fill in `secrets.yaml` (Wi-Fi, API key, OTA password) and install
   it on the dongle: the first time over USB, after that over the air.
3. Home Assistant discovers the device; add it under *Settings › Devices & services › ESPHome*.
4. Open the device log once: the `CAPABILITIES REPORT` (also in the `capabilities` sensor) lists what
   your unit supports. Delete the entities it does not list from your YAML; ESPHome fixes entities at
   compile time.

Without Home Assistant, add an `mqtt:` block (see the full example). Always set an OTA password and a
strong fallback hotspot password; protect `web_server:` with `auth:` if you enable it. No MCP or other
bridge is needed in the firmware.

## What you get

Every entity is optional. The full example marks rarely supported ones `disabled_by_default: true`.

**Sensors**

| Entity (YAML key) | What |
|---|---|
| climate | mode, setpoint, fan (incl. silent/turbo), swing, eco/boost/sleep/freeze protection, room temperature |
| `outdoor_temperature`, `humidity_setpoint` | from the status frame |
| `power_usage`, `total_energy`, `current_energy` | energy report (group 4); see Known limitations |
| `compressor_power` | outdoor unit power (group 7) |
| `filter_alert`, `defrost`, `water_pump`, `compressor_running` | states |
| `measured_indoor_humidity` | only on units with a humidity sensor |

**Controls**

| Entity (YAML key) | What |
|---|---|
| `out_silent`, `self_clean`, `sound`, `anion`, `flash_cool`, `ieco` | switches (properties) |
| `breezeless`, `breeze_away`, `breeze_mode`, `breeze_away_direction` | airflow modes |
| `cascade` / `cascade_mode`, `fresh_air` / `fresh_air_fan_speed` | on/off and level |
| `rate_select`, `vertical_swing_angle`, `horizontal_swing_angle` | power limit and fixed louver positions |
| `purifier`, `aux_heat`, `aux_heat_mode`, `fahrenheit`, `fan_speed` | status-frame controls |
| actions | display toggle, beeper, Follow Me (UART and IR), power, diagnostic query |

**Diagnostics**

| Entity (YAML key) | What |
|---|---|
| `error_code`, `error`, `error_description`, `appliance_error` | fault number, problem flag, unverified text, raw error flag |
| compressor frequency/current/voltage, T1–T4, TP, fan speeds, louver angles | groups 1, 2, 3, 5, 11 |
| `power_on_time`, `total_operating_time`, `current_operating_time` | operating hours (group 0) |
| `follow_me_active`, `aux_heat_active`, `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` | status bits |
| `capabilities`, `serial_number` (experimental) | what the unit reports about itself |
| `uart_timeouts`, `uart_failed_requests`, `last_status_age` | health of the serial link |
| Wi-Fi signal (dBm and %), BSSID, IP, SSID, MAC, uptime, ESPHome version | ESPHome's own sensors in the full example |

The Home Assistant device card shows manufacturer *Espressif*, the board, ESPHome version, and with
`project:` set the project name and version as model and firmware; the MAC address appears as a
connection. The appliance's own model number and firmware are not available over this protocol.

## For AI assistants

All entities have plain names and Home Assistant device classes, so Assist and other LLM-based
assistants can read and use them once you expose them (*Settings › Voice assistants › Expose*). Useful
ones to expose: the climate entity, `error_description` ("Code 0" means no error; otherwise the text says
which part is affected and that the mapping is unverified), `filter_alert`, `defrost`, `out_silent` and
`last_status_age` (seconds since the unit last answered; a large value means the dongle lost contact).
Keep controls that change hardware behaviour (aux heat, power limit) unexposed unless you want the
assistant to switch them.

## Good to know

- Polling: status every second, energy every 30 s, one diagnostic group every 10 s and one property every
  15 s, each only when an entity needs it. This keeps the ESP8266 responsive.
- `capability_gating: true` (default) refuses writes the unit does not report, with a log warning.
- ESPHome core has two open pull requests by frankyhun,
  [esphome/esphome#22836](https://github.com/esphome/esphome/pull/22836) and
  [#22837](https://github.com/esphome/esphome/pull/22837), that bring much of this into ESPHome itself as
  separate platforms. If they are merged, part of this component becomes available without an external
  component. Where it made sense we used the same names (for example `aux_heat_mode` with *Off / Aux Heat
  / Aux Only*); existing keys of 76cb were kept so existing devices keep their entities.

## Known limitations

- **Error text is unverified.** `error_code` is a number from the unit, not the code on its display; the
  text in `error_description` comes from a table that has not been checked on hardware. See
  [ERRORS.md](ERRORS.md).
- **Multi-split energy.** On the tested multi-split the energy counter seems to belong to the outdoor
  unit (both indoor units report almost the same total); its scale is not confirmed.
- **Disputed bits.** Status byte 8 bit 6 is "aux only" in msmart-ng and "smart eye" in midea-local; it is
  only treated as aux-only on units whose capability report lists aux-only modes.
- **Unit-tested only:** aux heat mode, Fahrenheit, sound, cascade and fresh-air levels, error text,
  serial number and link health were not yet exercised on hardware (see COMPATIBILITY.md).
- No model number or firmware version of the appliance; the serial number query is experimental.

## Documentation

[FIELDS.md](FIELDS.md) (every field) · [PROTOCOL.md](PROTOCOL.md) (the protocol) ·
[ERRORS.md](ERRORS.md) (error codes) · [COMPATIBILITY.md](COMPATIBILITY.md) ·
[DEVELOPERS.md](DEVELOPERS.md) · [CHANGELOG.md](CHANGELOG.md) · [CREDITS.md](CREDITS.md) ·
[DISCLAIMER.md](DISCLAIMER.md) · upstream history in [docs/INTEGRATION.md](docs/INTEGRATION.md)

## Licence

The library is MIT licensed ([LICENSE](LICENSE), © Sergey Dudanov and contributors). The ESPHome
component in `components/midea/` is derived from ESPHome and keeps the
[ESPHome licence](components/midea/LICENSE) (C++ under GPLv3, Python under MIT).
