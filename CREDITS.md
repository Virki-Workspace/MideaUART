# Credits and sources

This project builds on other people's protocol work. Thank you. From the projects below we took facts
(byte positions, encodings, sample frames) unless a line says otherwise; their licences are respected.

## Projects

- **dudanov/MideaUART** by Sergey Dudanov (MIT): the original C++ library and ESPHome `midea` component.
  This repository is a fork of it (through 76cb); its code is the base of `include/` and `src/`.
  https://github.com/dudanov/MideaUART
- **76cb/MideaUART** by 76cb and contributors (MIT): the direct fork parent, with ESP-IDF support, group
  1–3 and 7 sensors, power formats, UART Follow Me, frame recovery, queued controls and the test suite.
  Upstream pull requests and authors (aalkon, maxd2s, salaman, maiksprenger, gcormier, ketanc1011, arturzx,
  pomeloy, rrelande, bonvga) are listed in [docs/INTEGRATION.md](docs/INTEGRATION.md).
  https://github.com/76cb/MideaUART
- **ESPHome** `midea` climate component (ESPHome licence): the base of `components/midea/`.
  https://github.com/esphome/esphome
- **msmart-ng** by Tucker Kern (mill1000) (MIT): status and group 4/5/11 layouts, property IDs and
  encodings, capability rules (aux modes, breeze away direction, cascade, sound, Fahrenheit), set-status
  layout, and the sample frames used as test vectors. No code copied. https://github.com/mill1000/midea-msmart
- **midea-local** by George Zhao and the midea-lan contributors (MIT): groups 0, 1, 2, 3 and 7, condensate
  pump, one property per query, extended status bits (natural wind, smart eye, comfort mode, PMV). No
  code copied. https://github.com/midea-lan/midea-local
- **reneklootwijk/midea-uart** by Rene Klootwijk (MIT): the numeric error code list, the byte 1 error flag
  and the 0x07 start-up query. No code copied. https://github.com/reneklootwijk/midea-uart
- **juchong/MideaUART** and **juchong/esphome-midea** by Juan Chong: the appliance-error flag and the
  multi-head observation. No code copied. https://github.com/juchong/MideaUART
- **frankyhun**, ESPHome pull requests #22836 and #22837: entity names and option labels we aligned with.
  https://github.com/esphome/esphome/pull/22836
- **Mac Zhou** (midea-msmart) and **NeoAcheron** (midea-ac-py): early protocol research, credited upstream.

## Sources

- Midea, *Service manual, Super DC inverter multi type, DC multi outdoor units* (Europe, R32), section 10:
  display codes in [ERRORS.md](ERRORS.md), restructured; no text reproduced.
- [home-assistant/brands](https://github.com/home-assistant/brands): the Midea logo (`core_brands/midea`)
  and the ESPHome logo (`core_integrations/esphome`) shown in the README. Midea and its logo are
  trademarks of Midea Group, shown only to identify the product; the ESPHome mark belongs to the Open
  Home Foundation.
- ESPHome documentation, *Midea Air Conditioner*: the list of brands that use the protocol.
- SMLIGHT: the SLWF-01Pro dongle and its open ESPHome configuration (pins).

## Built and tested by

Virki, with an SMLIGHT SLWF-01Pro v2.1 on a Midea-made multi-split sold as Mitsui (2026).

Code written with Claude (Anthropic), reviewed and tested on hardware by Virki.
