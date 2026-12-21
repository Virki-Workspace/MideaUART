<p align="center">
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_brands/midea/logo.png" alt="Midea" height="72">
  &nbsp;&nbsp;&nbsp;
  <img src="https://raw.githubusercontent.com/home-assistant/brands/master/core_integrations/esphome/logo.png" alt="ESPHome" height="56">
</p>
<p align="center"><b>UART · local · no cloud</b></p>

# ESPHome Midea UART – lokale bediening van Midea-airco's

*[English](README.md) · Nederlands · [Español](README.es.md)*

Een ESPHome-component en C++-bibliotheek die airco's van Midea-makelij volledig lokaal bedient via de
seriële poort (UART) van een wifi-dongle zoals de SMLIGHT SLWF-01Pro.

> Onafhankelijk gemeenschapsproject, **niet verbonden aan of goedgekeurd door Midea** (of Mitsui,
> SMLIGHT, ESPHome en de andere genoemde merken). Merknamen zijn van hun eigenaars. Lees
> **DISCLAIMER.md** (Engels) voor gebruik.
>
> Code geschreven met Claude (Anthropic), nagekeken en op hardware getest door Virki (op een multi-split
> van Midea-makelij, verkocht als Mitsui).

## Wat het doet

- Vervangt de cloud-wifidongle: ESPHome praat via de seriële poort met het binnendeel; geen Midea-cloud
  of app-account, en Home Assistant verbindt via de versleutelde API van ESPHome.
- Bediening (modus, setpoint, ventilator, lamellen, presets) plus wat msmart-ng en midea-local van het
  protocol weten: energie, compressor- en koelmiddeltemperaturen, ventilatortoerentallen, bedrijfsuren,
  lamelstanden, foutcodes, en bediening zoals buitendeel stil, zelfreiniging, breeze-standen,
  vermogensbegrenzing, bijverwarming en verse lucht.
- Leest het capaciteitenrapport (0xB5) van de airco en gebruikt alleen wat die meldt.
- Laat zien of de seriële verbinding met de airco gezond is.

**Getest** op een Mitsui Triple 10-MTXT30HP24 multi-split (gemaakt door Midea) met een SMLIGHT
SLWF-01Pro v2.1 (ESP8266). **Werkt naar verwachting** ook op andere airco's met het Midea-UART-protocol
(met een Midea-USB-wifidongle): volgens ESPHome onder meer Midea, Electrolux, Qlima, Artel, Carrier, Comfee,
Inventor, Senville en Cooper & Hunter; gebruikers melden ook Durastar, Dimstal/Simando, MrCool en Fisher.
Zie [COMPATIBILITY.md](COMPATIBILITY.md) en meld je model via een issue.

## Installeren

Dit is een externe ESPHome-component, geen Home Assistant-integratie, dus niet via HACS: ESPHome haalt
hem op bij het compileren.

```yaml
external_components:
  - source: github://Virki-Workspace/esphome-midea-uart@v0.1.0
    components: [midea]

climate:
  - platform: midea
    name: None
    library_source: "https://github.com/Virki-Workspace/esphome-midea-uart.git#v0.1.0"
```

Complete voorbeelden: [`examples/esphome/minimal.yaml`](examples/esphome/minimal.yaml) en
[`examples/esphome/full.yaml`](examples/esphome/full.yaml).

### Handmatig installeren

Kloon deze repository naast je configuratie en verwijs ernaar met `type: local` en
`library_source: "file:///pad/naar/esphome-midea-uart"` (zie de Engelse README).

## Instellen

1. Installeer in Home Assistant de app **ESPHome Device Builder** (of gebruik de ESPHome-opdrachtregel).
2. Maak een apparaat, plak een voorbeeld, vul `secrets.yaml` in en installeer (eerste keer via USB).
3. Home Assistant vindt het apparaat; voeg het toe onder *Instellingen › Apparaten en diensten › ESPHome*.
4. Bekijk één keer de log: het `CAPABILITIES REPORT` (ook in de sensor `capabilities`) zegt wat je airco
   kan. Haal entiteiten die daar niet in staan uit je YAML.

Zonder Home Assistant kan het via `mqtt:`. Zet altijd een OTA-wachtwoord en beveilig `web_server:`.

## Wat je krijgt

Elke entiteit is optioneel; zeldzame functies staan in het volledige voorbeeld op
`disabled_by_default: true`.

| Groep | Entiteiten |
|---|---|
| Sensoren | klimaat, buitentemperatuur, vermogen en energie, vermogen buitendeel, filter, ontdooien, condenspomp, compressor |
| Bediening | buitendeel stil, zelfreiniging, geluid, ionisator, flash cool, iECO, breeze-standen, cascade, verse lucht, vermogensbegrenzing, lamelstanden, luchtreiniger, bijverwarming (stand), Fahrenheit, ventilatorsnelheid |
| Diagnose | foutcode, storing, foutomschrijving (niet geverifieerd), foutvlag, compressor, T1–T4, TP, ventilatoren, lamelhoeken, bedrijfsuren, capaciteiten, serienummer (experimenteel), UART-gezondheid, wifi-signaal (dBm en %), BSSID, IP, MAC, uptime, ESPHome-versie |

De volledige lijst met bytes en bronnen staat in [FIELDS.md](FIELDS.md).

## Voor AI-assistenten

Alle entiteiten hebben gewone namen en apparaatklassen, dus Assist en andere assistenten kunnen ze lezen
als je ze vrijgeeft (*Instellingen › Spraakassistenten › Vrijgeven*). Handig: de klimaatentiteit,
`error_description`, `filter_alert`, `defrost` en `last_status_age` (seconden sinds de airco laatst
antwoordde). Geef bediening die de werking van de airco verandert alleen vrij als je dat wilt.

## Goed om te weten

- Polling: status elke seconde, energie elke 30 s, één diagnosegroep per 10 s, één property per 15 s,
  alleen voor geconfigureerde entiteiten.
- ESPHome heeft twee openstaande pull requests (#22836 en #22837, frankyhun) die een deel hiervan in
  ESPHome zelf opnemen; waar het kon gebruiken we dezelfde namen.

## Bekende beperkingen

- **Foutomschrijving niet geverifieerd:** `error_code` is een getal uit de airco, niet de code op het
  display. Zie [ERRORS.md](ERRORS.md).
- **Energie bij multi-split:** de teller lijkt bij het buitendeel te horen; de schaal is niet bevestigd.
- Een aantal nieuwe functies is alleen met unittests gecontroleerd (zie COMPATIBILITY.md).
- Geen modelnummer of firmwareversie van de airco; het serienummer is experimenteel.

## Documentatie (Engels)

[README.md](README.md) · [FIELDS.md](FIELDS.md) · [PROTOCOL.md](PROTOCOL.md) · [ERRORS.md](ERRORS.md) ·
[COMPATIBILITY.md](COMPATIBILITY.md) · [DEVELOPERS.md](DEVELOPERS.md) · [CHANGELOG.md](CHANGELOG.md) ·
[CREDITS.md](CREDITS.md) · [DISCLAIMER.md](DISCLAIMER.md)
