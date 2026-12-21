# ESPHome Midea UART para Home Assistant

<img src="brand/icon.png" alt="Midea y ESPHome" width="96" align="right">

*[English](README.md) · [Nederlands](README.nl.md) · Español*

Controla un **aire acondicionado fabricado por Midea** desde Home Assistant, de forma totalmente local, a través del
puerto serie (UART) de un pequeño dongle wifi como el **SMLIGHT SLWF-01Pro**. El dongle sustituye al dongle en la nube
de Midea: sin cuenta de Midea, sin app, sin nube. Además de calentar y enfriar, ves lo que sabe el propio equipo:
energía, temperaturas del compresor y del refrigerante, velocidades de los ventiladores, lamas, códigos de error y el
aviso de filtro.

Es un *componente externo* de ESPHome, con la biblioteca C++ detrás. Funciona en el dongle, no en Home Assistant.

**Estado:** la versión 0.1.1 funciona en una unidad interior de un multi-split Mitsui Triple (fabricado por Midea) con
un SLWF-01Pro v2.1 (ESP8266). El control, el estado, las temperaturas y los datos del compresor y de los ventiladores
se han visto en directo en ese equipo. Las funciones más nuevas (calefacción auxiliar, Fahrenheit, sonido, cascada,
aire fresco, texto de error, número de serie) solo se han probado con tramas grabadas y al compilar, porque el equipo
probado no las tiene. Ver [COMPATIBILITY.md](COMPATIBILITY.md) (en inglés).

> Proyecto comunitario independiente, **sin relación con Midea ni respaldado por ella** (ni por Mitsui, SMLIGHT,
> ESPHome ni las demás marcas citadas). Úsalo bajo tu propia responsabilidad. Las marcas y logotipos pertenecen a sus
> dueños. Lee [DISCLAIMER.md](DISCLAIMER.md) (en inglés) antes de usarlo.

Es un fork de [76cb/MideaUART](https://github.com/76cb/MideaUART), que a su vez es un fork de
[MideaUART](https://github.com/dudanov/MideaUART) de Sergey Dudanov. En [CREDITS.md](CREDITS.md) se explica qué ha
cambiado y en qué trabajo se basa.

<p align="center"><img src="docs/images/header.png" alt="ESPHome Midea UART" width="720"></p>

## Qué hace

- **Clima:** modo, temperatura deseada, ventilador (también *Silent* y *Turbo*), lamas, los preajustes eco, boost,
  sueño y protección antiheladas, y la temperatura de la habitación que mide el equipo.
- **Lo que sabe el equipo:** temperatura exterior, potencia y energía, el compresor (frecuencia, corriente, tensión),
  las temperaturas del refrigerante T1 a T4 y la de descarga, velocidades de los ventiladores interior y exterior,
  posición de las lamas, desescarche y bomba de condensados.
- **Averías:** el código de error del equipo con un texto cuando se conoce, un sensor de problema que se enciende
  durante una avería, y el aviso de filtro.
- **Controles adicionales**, si el equipo los tiene: exterior silencioso, autolimpieza, modos breeze, flash cool,
  ionizador, iECO, cascada, aire fresco, límite de potencia, posiciones fijas de las lamas, purificador y calefacción
  auxiliar.
- **Primero pregunta al equipo:** al arrancar, el equipo indica qué funciones tiene (su *informe de capacidades*).
  Solo esas se consultan y se activan; un interruptor de una función que el equipo no indica se rechaza, con un aviso
  en el registro.
- **Vigila su propio enlace:** cuánto hace que el equipo respondió por última vez y cuántas peticiones quedaron sin
  respuesta, para que un cable suelto o un equipo sin corriente se vea en Home Assistant.

Cada valor, con los bytes de los que sale y su fuente, está en [FIELDS.md](FIELDS.md) (en inglés).

## Qué equipos

**Probado:** Mitsui Triple 10-MTXT30HP24 multi-split (vendido en los Países Bajos, fabricado por Midea), unidad de
pared, con un SMLIGHT SLWF-01Pro v2.1.

**Debería funcionar:** equipos que hablan el protocolo UART de Midea. Una buena señal es que el equipo traía, o admite
como opción, un dongle wifi USB de Midea (OSK102, OSK103, SK-105, US-OSK…). La documentación de ESPHome cita Midea,
Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville y Cooper & Hunter ("algunos modelos, y quizá otros");
los usuarios también citan Durastar, Dimstal/Simando, MrCool y Fisher. Los equipos con otro módulo wifi (Tuya
integrado, Gree, etc.) usan otro protocolo y no funcionan.

¿Lo has probado en otro equipo? Cuéntalo con el
[formulario de compatibilidad](../../issues/new?template=compatibility.yml), también si no funcionó.

## Qué necesitas

- Un dongle wifi UART con ESP8266 o ESP32 que encaje en el puerto de servicio con forma de USB del equipo. El
  SLWF-01Pro es el probado; va donde estaba el dongle original. Su UART está en GPIO12 (TX) y GPIO14 (RX). Otros
  dongles suelen usar GPIO1 y GPIO3 y necesitan lógica de 5 V; ver [COMPATIBILITY.md](COMPATIBILITY.md).
- ESPHome (probado con 2026.12.2), por ejemplo la app **ESPHome Device Builder** en Home Assistant.
- Una forma de grabar el dongle la primera vez, como indica su fabricante (un adaptador USB o pines de programación);
  después, las actualizaciones van por wifi.

## Instalación

Es un componente externo de ESPHome, no una integración de Home Assistant, así que **no se instala con HACS**: ESPHome
lo descarga al compilar el firmware. Añade esto al YAML de tu dispositivo:

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.1
    components: [midea]

climate:
  - platform: midea
    name: None   # la entidad de clima toma el nombre del dispositivo
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.1"
```

`library_source` hace que el componente tome la biblioteca C++ de la misma versión (por defecto `#main`). Dos
dispositivos completos para empezar: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) (clima y código
de error) y [`examples/esphome/full.yaml`](examples/esphome/full.yaml) (todas las entidades, las poco comunes
desactivadas por defecto).

### Instalación manual

Clona este repositorio junto a tu configuración y apunta ESPHome a él:

```yaml
external_components:
  - source: {type: local, path: /config/esphome/esphome-midea-uart/components}
    components: [midea]
climate:
  - platform: midea
    library_source: "file:///config/esphome/esphome-midea-uart"
```

## Configuración

1. En Home Assistant instala la app **ESPHome Device Builder**, o usa la línea de comandos de ESPHome.
2. Crea un dispositivo, pega uno de los ejemplos y rellena `secrets.yaml` (wifi, clave de la API, contraseña OTA).
3. Grábalo en el dongle: la primera vez con cable, después por wifi.
4. Conecta el dongle a la unidad interior. Home Assistant lo encuentra; añádelo en *Ajustes › Dispositivos y servicios
   › ESPHome*.
5. Abre una vez el registro del dispositivo. El `CAPABILITIES REPORT` (también en el sensor *Capabilities*) indica lo
   que tiene tu equipo. Quita del YAML las entidades que no aparecen: ESPHome fija las entidades al compilar, así que
   las sobrantes se quedarían en *desconocido*.

En el equipo probado el informe dice `auto, cool, heat, dry, turbo, frost, swing_v, swing_h`: lo básico, sin controles
adicionales. Es normal en muchos split; los equipos con funciones breeze o de aire fresco indican más.

Sin Home Assistant, añade un bloque `mqtt:` (ver el ejemplo completo). Pon siempre una contraseña OTA y una contraseña
fuerte para el punto de acceso de respaldo, y protege `web_server:` con `auth:` si lo activas.

## Qué obtienes

Todas las entidades son opcionales; solo obtienes lo que pones en tu YAML.

**Sensores**

| Entidad (clave YAML) | Qué |
|---|---|
| clima | modo, temperatura deseada, ventilador (incl. silent/turbo), lamas, eco/boost/sueño/antiheladas, temperatura de la habitación |
| `outdoor_temperature`, `humidity_setpoint` | del estado que el equipo envía cada segundo |
| `power_usage`, `total_energy`, `current_energy` | el informe de energía del equipo; ver *Limitaciones conocidas* |
| `compressor_power` | potencia de la unidad exterior |
| `filter_alert`, `defrost`, `water_pump`, `compressor_running` | encendido/apagado |
| `measured_indoor_humidity` | solo en equipos con sensor de humedad |

**Controles**

| Entidad (clave YAML) | Qué |
|---|---|
| `out_silent`, `self_clean`, `sound`, `anion`, `flash_cool`, `ieco` | interruptores |
| `breezeless`, `breeze_away`, `breeze_mode`, `breeze_away_direction` | modos de flujo de aire |
| `cascade` / `cascade_mode`, `fresh_air` / `fresh_air_fan_speed` | encendido/apagado y nivel |
| `rate_select`, `vertical_swing_angle`, `horizontal_swing_angle` | límite de potencia y posiciones fijas de las lamas |
| `purifier`, `aux_heat`, `aux_heat_mode`, `fahrenheit`, `fan_speed` | controles del comando principal del equipo |
| botones y acciones | pantalla, pitido, Follow Me (desde Home Assistant o por el IR del mando), lama un paso |

**Diagnóstico**

| Entidad (clave YAML) | Qué |
|---|---|
| `error_code`, `error`, `error_description`, `appliance_error` | número de avería, sensor de problema, texto (sin verificar), indicador de avería del propio equipo |
| frecuencia, corriente y tensión del compresor; T1–T4, TP; velocidades de ventiladores; ángulos de lamas | los datos de servicio del equipo |
| `power_on_time`, `total_operating_time`, `current_operating_time` | horas de funcionamiento |
| `follow_me_active`, `aux_heat_active`, `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` | indicadores de estado |
| `capabilities`, `serial_number` (experimental) | lo que el equipo dice de sí mismo |
| `uart_timeouts`, `uart_failed_requests`, `last_status_age` | salud del enlace con el equipo |
| señal wifi (dBm y %), BSSID, IP, SSID, MAC, tiempo encendido, versión de ESPHome | los sensores propios de ESPHome, en el ejemplo completo |

La tarjeta del dispositivo en Home Assistant muestra *Espressif* como fabricante, la placa y la versión de ESPHome. El
modelo y el firmware del propio aire acondicionado no se pueden leer con este protocolo.

## Averías y filtro en tu móvil

[![Importar el blueprint](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/ac_notification.yaml)

El blueprint [ac_notification.yaml](blueprints/automation/midea/ac_notification.yaml) envía una notificación a los
móviles que elijas (app de Home Assistant en iPhone o Android) cuando:

- **el equipo indica una avería:** con el texto de *Error description*, que siempre incluye el código, por ejemplo
  *Aire dormitorio reports a fault: Code 7: Outdoor ambient sensor T4 open or short circuit, display EC 53 / F1
  (unverified)*;
- **hay que limpiar el filtro;**
- **el equipo deja de responder al dongle:** *Time since last status* supera un límite (60 segundos por defecto), por
  ejemplo porque el equipo se quedó sin corriente o el conector del dongle se soltó;
- **el propio dongle lleva unos minutos desconectado** (wifi o corriente).

Cuando el problema termina, llega un mensaje breve (se puede desactivar). Las averías y la pérdida de enlace atraviesan
un modo de concentración del iPhone (*time-sensitive*); el aviso de filtro es una notificación normal. Todos los textos
se pueden cambiar, por ejemplo al español.

El texto de avería sale de una tabla que no se ha comprobado en hardware, y el número no es el código de la pantalla
del equipo. Compáralo con la pantalla o con la lectura de errores del mando antes de llamar a un técnico; ver
[ERRORS.md](ERRORS.md) (en inglés).

### Silencio por la noche

[![Importar el blueprint](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/quiet_night.yaml)

El blueprint [quiet_night.yaml](blueprints/automation/midea/quiet_night.yaml) pone el ventilador interior en *Silent* a
la hora que elijas y lo devuelve por la mañana, los días que elijas, y pone la unidad exterior en modo silencioso si tu
equipo lo tiene. Un equipo apagado sigue apagado.

### Apagar al abrir una ventana

No es un blueprint, porque depende de tus propios sensores de ventana. Basta una automatización normal:

```yaml
alias: Aire del dormitorio apagado con la ventana abierta
triggers:
  - trigger: state
    entity_id: binary_sensor.ventana_dormitorio
    to: "on"
    for: {minutes: 2}
actions:
  - action: climate.turn_off
    target: {entity_id: climate.aire_dormitorio}
```

### Usar los datos de servicio

Los sensores de servicio ayudan a entender qué hace el equipo, sin técnico:

- **Frecuencia del compresor** por encima de 0 Hz significa que la unidad exterior trabaja de verdad; a 0 Hz la unidad
  interior solo mueve el ventilador.
- **T2 (batería interior)** queda bastante por debajo de la temperatura de la habitación al enfriar y bastante por
  encima al calentar. Si el equipo funciona pero T2 se queda cerca de la temperatura ambiente, no le llega
  refrigerante (o la unidad exterior está desescarchando: ver *Defrost*).
- **T4 (exterior)** la mide el propio equipo; una bomba de calor pierde potencia al bajar T4 y desescarcha más a menudo
  con tiempo frío y húmedo, entre 0 y 5 °C.
- **Temperatura de descarga (TP)** es el gas caliente que sale del compresor; solo tiene sentido con el compresor en
  marcha.

En un multi-split varias unidades interiores comparten una unidad exterior, así que muestran los mismos valores del
compresor y del exterior.

## Conviene saber

- **Consultas:** estado cada segundo, energía cada 30 s, un bloque de datos de servicio cada 10 s y un control adicional
  cada 15 s, cada uno solo si alguna entidad lo necesita. Así un ESP8266 sigue ágil.
- **Solo lo que indica el equipo:** `capability_gating: true` (por defecto) rechaza los interruptores que el equipo no
  indica. Ponlo en `false` solo para experimentar.
- **Asistentes de voz:** todas las entidades tienen nombres claros y clases de dispositivo de Home Assistant, así que
  Assist puede leerlas y usarlas si las expones (*Ajustes › Asistentes de voz › Exponer*). Útiles para exponer: la
  entidad de clima, *Error description*, *Filter alert*, *Defrost* y *Time since last status*. No expongas controles
  que cambian cómo funciona el equipo (calefacción auxiliar, límite de potencia) salvo que quieras manejarlos por voz.
- **ESPHome:** dos pull requests abiertos de frankyhun,
  [esphome/esphome#22836](https://github.com/esphome/esphome/pull/22836) y
  [#22837](https://github.com/esphome/esphome/pull/22837), llevan parte de esto a ESPHome. Si se integran, parte de
  esto estará disponible sin componente externo. Donde tenía sentido usamos los mismos nombres (por ejemplo
  `aux_heat_mode` con *Off / Aux Heat / Aux Only*). Las claves YAML de 76cb se mantienen, así que los dispositivos
  existentes conservan sus entidades.
- **Pasar desde 76cb/MideaUART:** cambia las líneas `source:` y `library_source:`; tus claves siguen funcionando.

## Limitaciones conocidas

- **El texto de error no está verificado.** `error_code` es un número del equipo, no el código de su pantalla; el texto
  sale de una tabla no comprobada en hardware. Ver [ERRORS.md](ERRORS.md).
- **Energía en un multi-split.** En el multi-split probado el contador de energía parece ser de la unidad exterior (dos
  unidades interiores dan casi el mismo total), y su escala no está confirmada. No sumes los contadores de unidades
  interiores de una misma unidad exterior.
- **Horas de funcionamiento:** marcan 0 h en el equipo probado; todavía no está claro si ese equipo las registra.
- **Un bit discutido.** El byte 8 bit 6 del estado es "aux only" en msmart-ng y "smart eye" en midea-local; solo se
  trata como aux-only en equipos cuyo informe de capacidades incluye modos aux-only.
- **Probado solo con tramas grabadas:** modo de calefacción auxiliar, Fahrenheit, sonido, niveles de cascada y aire
  fresco, el texto de error, el número de serie y los sensores de enlace (ver [COMPATIBILITY.md](COMPATIBILITY.md)).
- Sin modelo ni versión de firmware del aire acondicionado; la consulta del número de serie es experimental.

## Más (en inglés)

Cómo funciona el protocolo en [PROTOCOL.md](PROTOCOL.md), cada campo en [FIELDS.md](FIELDS.md), los códigos de error en
[ERRORS.md](ERRORS.md), equipos y dongles probados en [COMPATIBILITY.md](COMPATIBILITY.md), desarrollo en
[DEVELOPERS.md](DEVELOPERS.md), cambios en [CHANGELOG.md](CHANGELOG.md), fuentes en [CREDITS.md](CREDITS.md). La
historia de upstream está en [docs/INTEGRATION.md](docs/INTEGRATION.md).

## Licencia

La biblioteca tiene licencia MIT ([LICENSE](LICENSE), © Sergey Dudanov y colaboradores). El componente de ESPHome en
`components/midea/` deriva de ESPHome y conserva la [licencia de ESPHome](components/midea/LICENSE) (C++ bajo GPLv3,
Python bajo MIT). Los blueprints tienen licencia MIT.
