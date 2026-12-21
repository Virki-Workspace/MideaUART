<p align="center">
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_brands/midea/logo.png" alt="Midea" height="72">
  &nbsp;&nbsp;&nbsp;
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_integrations/esphome/logo.png" alt="ESPHome" height="56">
</p>
<p align="center"><b>UART · local · no cloud</b></p>

# ESPHome Midea UART – control local de aires acondicionados Midea

*[English](README.md) · [Nederlands](README.nl.md) · Español*

Un componente externo de ESPHome y una biblioteca C++ que controlan, de forma totalmente local, aires
acondicionados fabricados por Midea a través del puerto serie (UART) de un dongle wifi como el
SMLIGHT SLWF-01Pro.

> Proyecto comunitario independiente, **sin relación con Midea ni respaldado por ella** (ni por Mitsui,
> SMLIGHT, ESPHome u otras marcas citadas). Las marcas pertenecen a sus propietarios. Lea
> **DISCLAIMER.md** (en inglés) antes de usarlo.
>
> Código escrito con Claude (Anthropic), revisado y probado en hardware por Virki (en un multi-split
> fabricado por Midea y vendido como Mitsui).

## Qué hace

- Sustituye el dongle de la nube: ESPHome habla con la unidad interior por su puerto serie; sin nube de
  Midea ni cuenta de aplicación, y Home Assistant se conecta mediante la API cifrada de ESPHome.
- Control del clima y lo que msmart-ng y midea-local saben del protocolo: energía, compresor y
  temperaturas del refrigerante, ventiladores, horas de funcionamiento, lamas, códigos de error y
  controles como modo silencioso exterior, autolimpieza, modos breeze, límite de potencia, calefacción
  auxiliar y aire fresco.
- Lee el informe de capacidades (0xB5) y solo usa lo que el equipo declara.
- Muestra si el enlace serie con el equipo funciona bien.

**Probado** con un multi-split Mitsui Triple 10-MTXT30HP24 (fabricado por Midea) y un SMLIGHT SLWF-01Pro
v2.1 (ESP8266). **Debería funcionar** con otros equipos con el protocolo UART de Midea: según ESPHome,
Midea, Electrolux, Qlima, Artel, Carrier, Comfee, Inventor, Senville y Cooper & Hunter; los usuarios
citan también Durastar, Dimstal/Simando, MrCool y Fisher. Vea [COMPATIBILITY.md](COMPATIBILITY.md).

## Instalación

Es un componente externo de ESPHome, no una integración de Home Assistant, así que no se instala con
HACS: ESPHome lo descarga al compilar.

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.0
    components: [midea]

climate:
  - platform: midea
    name: None
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.0"
```

Ejemplos completos: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) y
[`examples/esphome/full.yaml`](examples/esphome/full.yaml).

### Instalación manual

Clone este repositorio junto a su configuración y use `type: local` y
`library_source: "file:///ruta/a/esphome-midea-uart"` (vea el README en inglés).

## Configuración

1. En Home Assistant instale la aplicación **ESPHome Device Builder** (o use la línea de órdenes).
2. Cree un dispositivo, pegue un ejemplo, complete `secrets.yaml` e instálelo (la primera vez por USB).
3. Home Assistant descubre el dispositivo; añádalo en *Ajustes › Dispositivos y servicios › ESPHome*.
4. Mire el registro una vez: el `CAPABILITIES REPORT` (también en el sensor `capabilities`) indica lo que
   admite su equipo. Quite de su YAML lo que no aparezca.

Sin Home Assistant puede usar `mqtt:`. Ponga siempre una contraseña OTA y proteja `web_server:`.

## Qué obtiene

Todas las entidades son opcionales; las poco comunes están marcadas con `disabled_by_default: true`.

| Grupo | Entidades |
|---|---|
| Sensores | clima, temperatura exterior, potencia y energía, potencia de la unidad exterior, filtro, desescarche, bomba de condensados, compresor |
| Controles | silencio exterior, autolimpieza, sonido, ionizador, flash cool, iECO, modos breeze, cascade, aire fresco, límite de potencia, posición de lamas, purificador, calefacción auxiliar (modo), Fahrenheit, velocidad del ventilador |
| Diagnóstico | código de error, avería, descripción (no verificada), indicador de error, compresor, T1–T4, TP, ventiladores, ángulos de lamas, horas de funcionamiento, capacidades, número de serie (experimental), estado del enlace UART, señal wifi (dBm y %), BSSID, IP, MAC, tiempo encendido, versión de ESPHome |

La lista completa con bytes y fuentes está en [FIELDS.md](FIELDS.md).

## Para asistentes de IA

Las entidades tienen nombres claros y clases de dispositivo, así que Assist y otros asistentes pueden
usarlas si las expone (*Ajustes › Asistentes de voz › Exponer*). Útiles: la entidad de clima,
`error_description`, `filter_alert`, `defrost` y `last_status_age` (segundos desde la última respuesta del
equipo). Exponga los controles que cambian el funcionamiento solo si lo desea.

## Conviene saber

- Sondeo: estado cada segundo, energía cada 30 s, un grupo de diagnóstico cada 10 s y una propiedad cada
  15 s, solo para entidades configuradas.
- ESPHome tiene dos pull requests abiertos (#22836 y #22837, frankyhun) que incorporan parte de esto a
  ESPHome; usamos los mismos nombres donde fue posible.

## Limitaciones conocidas

- **Descripción de errores no verificada:** `error_code` es un número del equipo, no el código de su
  pantalla. Vea [ERRORS.md](ERRORS.md).
- **Energía en multi-split:** el contador parece ser de la unidad exterior; la escala no está confirmada.
- Algunas funciones nuevas solo tienen pruebas unitarias (vea COMPATIBILITY.md).
- Sin número de modelo ni versión de firmware del equipo; el número de serie es experimental.

## Documentación (en inglés)

[README.md](README.md) · [FIELDS.md](FIELDS.md) · [PROTOCOL.md](PROTOCOL.md) · [ERRORS.md](ERRORS.md) ·
[COMPATIBILITY.md](COMPATIBILITY.md) · [DEVELOPERS.md](DEVELOPERS.md) · [CHANGELOG.md](CHANGELOG.md) ·
[CREDITS.md](CREDITS.md) · [DISCLAIMER.md](DISCLAIMER.md)
