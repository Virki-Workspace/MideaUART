# ESPHome Midea UART voor Home Assistant

<img src="brand/icon.png" alt="Midea en ESPHome" width="96" align="right">

*[English](README.md) · Nederlands · [Español](README.es.md)*

Bedien een **airco van Midea-makelij** vanuit Home Assistant, volledig lokaal, via de seriële poort (UART) van een
kleine wifi-dongle zoals de **SMLIGHT SLWF-01Pro**. De dongle vervangt de clouddongle van Midea: geen Midea-account,
geen app, geen cloud. Naast verwarmen en koelen zie je wat de airco zelf weet: energie, compressor- en
koelmiddeltemperaturen, ventilatortoerentallen, lamellen, foutcodes en de filtermelding.

Dit is een *externe component* voor ESPHome, met de C++-bibliotheek erachter. Hij draait op de dongle, niet in Home
Assistant.

**Status:** versie 0.1.1 draait op een binnendeel van een Mitsui Triple multi-split (gemaakt door Midea) met een
SLWF-01Pro v2.1 (ESP8266). Bediening, status, temperaturen, compressor- en ventilatorgegevens zijn op die airco live
gezien. Nieuwere functies (bijverwarming, Fahrenheit, geluid, cascade, verse lucht, fouttekst, serienummer) zijn
alleen met opgenomen berichten en bij het bouwen getest, omdat de geteste airco ze niet heeft. Zie
[COMPATIBILITY.md](COMPATIBILITY.md) (Engels).

> Onafhankelijk gemeenschapsproject, **niet verbonden aan of goedgekeurd door Midea** (of Mitsui, SMLIGHT, ESPHome
> en de andere genoemde merken). Gebruik op eigen risico. Merknamen en logo's zijn van hun eigenaars. Lees
> [DISCLAIMER.md](DISCLAIMER.md) (Engels) voor gebruik.

Dit is een fork van [76cb/MideaUART](https://github.com/76cb/MideaUART), op zijn beurt een fork van
[MideaUART](https://github.com/dudanov/MideaUART) van Sergey Dudanov. In [CREDITS.md](CREDITS.md) staat wat er
veranderd is en op wiens werk het voortbouwt.

<p align="center"><img src="docs/images/header.png" alt="ESPHome Midea UART" width="720"></p>

## Wat het doet

- **Klimaat:** stand, gewenste temperatuur, ventilator (ook *Silent* en *Turbo*), lamellen, de presets eco, boost,
  slaap en vorstbeveiliging, en de kamertemperatuur die de airco meet.
- **Wat de airco weet:** buitentemperatuur, vermogen en energie, de compressor (frequentie, stroom, spanning), de
  koelmiddeltemperaturen T1 tot en met T4 en de persgastemperatuur, toerentallen van de ventilatoren binnen en
  buiten, lamelstanden, ontdooien en de condenspomp.
- **Storingen:** de foutcode van de airco met een tekst waar die bekend is, een probleemsensor die aan staat tijdens
  een storing, en de filtermelding.
- **Extra bediening**, als de airco die heeft: buitendeel stil, zelfreiniging, breeze-standen, flash cool, ionisator,
  iECO, cascade, verse lucht, vermogensbegrenzing, vaste lamelstanden, luchtreiniger en bijverwarming.
- **Vraagt eerst wat de airco kan:** bij het opstarten meldt de airco welke functies hij heeft (het
  *capaciteitenrapport*). Alleen die worden opgevraagd en geschakeld; een schakelaar voor een functie die de airco
  niet meldt wordt geweigerd, met een waarschuwing in de log.
- **Bewaakt de eigen verbinding:** hoe lang geleden de airco voor het laatst antwoordde en hoeveel vragen
  onbeantwoord bleven, zodat een losse stekker of een airco zonder stroom in Home Assistant zichtbaar wordt.

Elke waarde, met de bytes waar hij vandaan komt en de bron, staat in [FIELDS.md](FIELDS.md) (Engels).

## Welke airco's

**Getest:** Mitsui Triple 10-MTXT30HP24 multi-split (verkocht in Nederland, gemaakt door Midea), wandmodel, met een
SMLIGHT SLWF-01Pro v2.1.

**Werkt naar verwachting:** airco's die het Midea-UART-protocol spreken. Een goed teken is dat de airco een
Midea-USB-wifidongle had of als optie heeft (OSK102, OSK103, SK-105, US-OSK…). ESPHome noemt Midea, Electrolux,
Qlima, Artel, Carrier, Comfee, Inventor, Senville en Cooper & Hunter ("sommige modellen, en misschien andere");
gebruikers melden ook Durastar, Dimstal/Simando, MrCool en Fisher. Airco's met een andere wifimodule (ingebouwd
Tuya, Gree enzovoort) gebruiken een ander protocol en werken niet.

Heb je het op een andere airco geprobeerd? Meld het met het
[compatibiliteitsformulier](../../issues/new?template=compatibility.yml), ook als het niet werkte.

## Wat je nodig hebt

- Een UART-wifidongle met een ESP8266 of ESP32 die in de USB-vormige servicepoort van de airco past. De SLWF-01Pro
  is de geteste; hij komt op de plek van de oorspronkelijke dongle. Zijn UART zit op GPIO12 (TX) en GPIO14 (RX).
  Andere dongles gebruiken meestal GPIO1 en GPIO3 en hebben 5 V-logica nodig; zie
  [COMPATIBILITY.md](COMPATIBILITY.md).
- ESPHome (getest met 2026.12.2), bijvoorbeeld de app **ESPHome Device Builder** in Home Assistant.
- Een manier om de dongle de eerste keer te flashen zoals de maker beschrijft (een USB-adapter of
  programmeerpinnen); daarna gaan updates via wifi.

## Installeren

Dit is een externe ESPHome-component, geen Home Assistant-integratie, dus **niet via HACS**: ESPHome haalt hem op
bij het bouwen van de firmware. Zet dit in de YAML van je apparaat:

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.1
    components: [midea]

climate:
  - platform: midea
    name: None   # de klimaatentiteit krijgt de naam van het apparaat
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.1"
```

`library_source` zorgt dat de component de C++-bibliotheek uit dezelfde release haalt (standaard `#main`). Twee
complete apparaten om mee te beginnen: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) (klimaat en
foutcode) en [`examples/esphome/full.yaml`](examples/esphome/full.yaml) (alle entiteiten, de zeldzame standaard
uitgeschakeld).

### Handmatig installeren

Kloon deze repository naast je configuratie en verwijs ESPHome ernaar:

```yaml
external_components:
  - source: {type: local, path: /config/esphome/esphome-midea-uart/components}
    components: [midea]
climate:
  - platform: midea
    library_source: "file:///config/esphome/esphome-midea-uart"
```

## Instellen

1. Installeer in Home Assistant de app **ESPHome Device Builder**, of gebruik de ESPHome-opdrachtregel.
2. Maak een apparaat, plak een van de voorbeelden en vul `secrets.yaml` in (wifi, API-sleutel, OTA-wachtwoord).
3. Zet het op de dongle: de eerste keer met een kabel, daarna draadloos.
4. Steek de dongle in het binnendeel. Home Assistant vindt hem; voeg hem toe onder *Instellingen › Apparaten en
   diensten › ESPHome*.
5. Open één keer de log van het apparaat. Het `CAPABILITIES REPORT` (ook in de sensor *Capabilities*) zegt wat je
   airco heeft. Haal de entiteiten die er niet in staan uit je YAML: ESPHome legt de entiteiten vast bij het bouwen,
   dus overbodige blijven *onbekend*.

Op de geteste airco staat in het rapport `auto, cool, heat, dry, turbo, frost, swing_v, swing_h`: de basis, zonder
extra bediening. Dat is normaal voor veel splitunits; airco's met breeze- of verse-luchtfuncties melden meer.

Zonder Home Assistant kan het via een `mqtt:`-blok (zie het volledige voorbeeld). Zet altijd een OTA-wachtwoord en
een sterk wachtwoord voor het noodnetwerk, en beveilig `web_server:` met `auth:` als je die aanzet.

## Wat je krijgt

Elke entiteit is optioneel; je krijgt alleen wat je in je YAML zet.

**Sensoren**

| Entiteit (YAML-sleutel) | Wat |
|---|---|
| klimaat | stand, gewenste temperatuur, ventilator (ook silent/turbo), lamellen, eco/boost/slaap/vorstbeveiliging, kamertemperatuur |
| `outdoor_temperature`, `humidity_setpoint` | uit de status die de airco elke seconde stuurt |
| `power_usage`, `total_energy`, `current_energy` | het energierapport van de airco; zie *Bekende beperkingen* |
| `compressor_power` | vermogen van het buitendeel |
| `filter_alert`, `defrost`, `water_pump`, `compressor_running` | aan/uit |
| `measured_indoor_humidity` | alleen bij airco's met een vochtsensor |

**Bediening**

| Entiteit (YAML-sleutel) | Wat |
|---|---|
| `out_silent`, `self_clean`, `sound`, `anion`, `flash_cool`, `ieco` | schakelaars |
| `breezeless`, `breeze_away`, `breeze_mode`, `breeze_away_direction` | luchtstroomstanden |
| `cascade` / `cascade_mode`, `fresh_air` / `fresh_air_fan_speed` | aan/uit en stand |
| `rate_select`, `vertical_swing_angle`, `horizontal_swing_angle` | vermogensbegrenzing en vaste lamelstanden |
| `purifier`, `aux_heat`, `aux_heat_mode`, `fahrenheit`, `fan_speed` | bediening in het hoofdcommando van de airco |
| knoppen en acties | display aan/uit, piep, Follow Me (vanuit Home Assistant of via de IR van de afstandsbediening), lamel één stap |

**Diagnose**

| Entiteit (YAML-sleutel) | Wat |
|---|---|
| `error_code`, `error`, `error_description`, `appliance_error` | foutnummer, probleemsensor, tekst (niet geverifieerd), de eigen foutvlag van de airco |
| compressorfrequentie, -stroom en -spanning; T1–T4, TP; ventilatortoerentallen; lamelhoeken | de servicegegevens van de airco |
| `power_on_time`, `total_operating_time`, `current_operating_time` | bedrijfsuren |
| `follow_me_active`, `aux_heat_active`, `natural_wind`, `smart_eye`, `comfort_mode`, `pmv` | statusvlaggen |
| `capabilities`, `serial_number` (experimenteel) | wat de airco over zichzelf meldt |
| `uart_timeouts`, `uart_failed_requests`, `last_status_age` | gezondheid van de verbinding met de airco |
| wifisignaal (dBm en %), BSSID, IP, SSID, MAC, uptime, ESPHome-versie | de eigen sensoren van ESPHome, in het volledige voorbeeld |

Op de apparaatkaart in Home Assistant staan *Espressif* als fabrikant, het bord en de ESPHome-versie. Het
modelnummer en de firmware van de airco zelf zijn via dit protocol niet te lezen.

## Storingen en het filter op je telefoon

[![Blueprint importeren](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/ac_notification.yaml)

De blueprint [ac_notification.yaml](blueprints/automation/midea/ac_notification.yaml) stuurt een pushbericht naar de
telefoons die je kiest (Home Assistant-app op iPhone of Android) als:

- **de airco een storing meldt:** met de tekst uit *Error description*, waar de ruwe code altijd in staat, bijvoorbeeld
  *Airco slaapkamer reports a fault: Code 7: Outdoor ambient sensor T4 open or short circuit, display EC 53 / F1
  (unverified)*;
- **het filter schoongemaakt moet worden;**
- **de airco de dongle niet meer antwoordt:** *Time since last status* komt boven een grens (standaard 60 seconden),
  bijvoorbeeld omdat de airco geen stroom meer heeft of de stekker van de dongle los zit;
- **de dongle zelf een paar minuten offline is** (wifi of stroom).

Als het probleem voorbij is, volgt een kort bericht (dat kun je uitzetten). Storingen en een verbroken verbinding
komen op een iPhone door een focus heen (*time-sensitive*); de filtermelding is een gewoon bericht. Alle teksten zijn
aan te passen, bijvoorbeeld naar het Nederlands.

De fouttekst komt uit een tabel die niet op hardware is gecontroleerd, en het getal is niet de code op het display
van de airco. Vergelijk hem met het display of de foutuitlezing van de afstandsbediening voordat je een monteur
belt; zie [ERRORS.md](ERRORS.md) (Engels).

### Stil 's nachts

[![Blueprint importeren](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/create-link/?redirect=blueprint_import&blueprint_url=https://raw.githubusercontent.com/Virki-Workspace/esphome-midea-uart/main/blueprints/automation/midea/quiet_night.yaml)

De blueprint [quiet_night.yaml](blueprints/automation/midea/quiet_night.yaml) zet de ventilator binnen op een tijd die
je kiest op *Silent* en 's ochtends terug, op de dagen die je kiest, en zet het buitendeel in de stille stand als je
airco die heeft. Een airco die uit staat, blijft uit.

### Uit als een raam opengaat

Geen blueprint, omdat het van je eigen raamsensoren afhangt. Een gewone automatisering doet het:

```yaml
alias: Airco slaapkamer uit als het raam open is
triggers:
  - trigger: state
    entity_id: binary_sensor.raam_slaapkamer
    to: "on"
    for: {minutes: 2}
actions:
  - action: climate.turn_off
    target: {entity_id: climate.airco_slaapkamer}
```

### De servicegegevens gebruiken

Met de servicesensoren zie je wat de airco doet, zonder monteur:

- **Compressorfrequentie** boven 0 Hz betekent dat het buitendeel echt werkt; bij 0 Hz draait binnen alleen de
  ventilator.
- **T2 (binnenspiraal)** ligt bij koelen ruim onder de kamertemperatuur en bij verwarmen ruim erboven. Draait de airco
  maar blijft T2 rond kamertemperatuur, dan krijgt hij geen koelmiddel (of het buitendeel ontdooit: zie *Defrost*).
- **T4 (buiten)** meet de airco zelf; een warmtepomp verliest vermogen als T4 daalt en ontdooit vaker bij nat, koud
  weer rond 0 tot 5 °C.
- **Persgastemperatuur (TP)** is het hete gas dat uit de compressor komt; alleen zinvol terwijl de compressor draait.

Bij een multi-split delen meerdere binnendelen één buitendeel; ze tonen dus dezelfde compressor- en buitenwaarden.

## Goed om te weten

- **Opvragen:** status elke seconde, energie elke 30 s, één blok servicegegevens per 10 s en één extra bediening per
  15 s, steeds alleen als een entiteit het nodig heeft. Zo blijft een ESP8266 vlot.
- **Alleen wat de airco meldt:** `capability_gating: true` (standaard) weigert schakelaars die de airco niet meldt.
  Zet het alleen op `false` om te experimenteren.
- **Spraakassistenten:** alle entiteiten hebben gewone namen en apparaatklassen, dus Assist kan ze lezen en gebruiken
  als je ze vrijgeeft (*Instellingen › Spraakassistenten › Vrijgeven*). Handig om vrij te geven: de klimaatentiteit,
  *Error description*, *Filter alert*, *Defrost* en *Time since last status*. Geef bediening die de werking van de
  airco verandert (bijverwarming, vermogensbegrenzing) alleen vrij als je die met je stem wilt schakelen.
- **ESPHome zelf:** twee openstaande pull requests van frankyhun,
  [esphome/esphome#22836](https://github.com/esphome/esphome/pull/22836) en
  [#22837](https://github.com/esphome/esphome/pull/22837), nemen een deel hiervan op in ESPHome. Worden ze
  samengevoegd, dan komt een deel zonder externe component beschikbaar. Waar het kon gebruiken we dezelfde namen
  (bijvoorbeeld `aux_heat_mode` met *Off / Aux Heat / Aux Only*). De YAML-sleutels van 76cb zijn gebleven, dus
  bestaande apparaten houden hun entiteiten.
- **Overstappen van 76cb/MideaUART:** pas de regels `source:` en `library_source:` aan; je bestaande sleutels
  blijven werken.

## Bekende beperkingen

- **De fouttekst is niet geverifieerd.** `error_code` is een getal uit de airco, niet de code op het display; de tekst
  komt uit een tabel die niet op hardware is gecontroleerd. Zie [ERRORS.md](ERRORS.md).
- **Energie bij een multi-split.** Op de geteste multi-split lijkt de energieteller bij het buitendeel te horen (twee
  binnendelen melden bijna hetzelfde totaal), en de schaal is niet bevestigd. Tel de tellers van binnendelen op één
  buitendeel niet bij elkaar op.
- **Bedrijfsuren** staan op de geteste airco op 0 h; of die airco ze bijhoudt, is nog niet duidelijk.
- **Eén omstreden bit.** Statusbyte 8 bit 6 is "aux only" in msmart-ng en "smart eye" in midea-local; het geldt
  alleen als aux-only op airco's waarvan het capaciteitenrapport aux-only-standen noemt.
- **Alleen met opgenomen berichten getest:** stand van de bijverwarming, Fahrenheit, geluid, cascade- en
  verse-luchtstanden, de fouttekst, het serienummer en de verbindingssensoren (zie
  [COMPATIBILITY.md](COMPATIBILITY.md)).
- Geen modelnummer of firmwareversie van de airco; het opvragen van het serienummer is experimenteel.

## Meer (Engels)

Hoe het protocol werkt in [PROTOCOL.md](PROTOCOL.md), elk veld in [FIELDS.md](FIELDS.md), de foutcodes in
[ERRORS.md](ERRORS.md), geteste airco's en dongles in [COMPATIBILITY.md](COMPATIBILITY.md), ontwikkeling in
[DEVELOPERS.md](DEVELOPERS.md), wijzigingen in [CHANGELOG.md](CHANGELOG.md), bronnen in [CREDITS.md](CREDITS.md).
De geschiedenis van upstream staat in [docs/INTEGRATION.md](docs/INTEGRATION.md).

## Licentie

De bibliotheek valt onder MIT ([LICENSE](LICENSE), © Sergey Dudanov en bijdragers). De ESPHome-component in
`components/midea/` is afgeleid van ESPHome en houdt de [ESPHome-licentie](components/midea/LICENSE) (C++ onder GPLv3,
Python onder MIT). De blueprints vallen onder MIT.
