# Disclaimer

**No affiliation.** ESPHome Midea UART is an independent community project. It is not made, sponsored,
endorsed, reviewed or supported by Midea Group or any of its subsidiaries, distributors or service
partners, nor by Mitsui (the Dutch brand under which the tested unit is sold), SMLIGHT, Espressif,
ESPHome / the Open Home Foundation, or any other brand named here. Do not contact them about this software.

**Trademarks and logos.** Midea, Mitsui, SMLIGHT, ESPHome, Home Assistant and the other names and logos
are trademarks or registered trademarks of their owners. They are used only to say which devices and
software this works with (nominative use). The logos shown in the README are loaded from the public
Home Assistant brands repository (see CREDITS.md).

**Copyright.** The library is MIT licensed (see LICENSE); `components/midea/` keeps the ESPHome licence.
This project contains no Midea firmware or documentation. Protocol details and error code facts are
described only as far as needed for interoperability with equipment you own.

**No warranty, own risk.** The software is provided "as is", without warranty of any kind. Flashing a
dongle can fail and may need a USB recovery. Commands sent to an air conditioner can change how it runs,
switch it off or put it in a mode it does not support. Features are gated by the unit's own capability
report, but that report can be wrong. Error code descriptions are **unverified** and must not be used to
decide on repairs: always check the unit's display and its service manual, and leave work on the
refrigerant circuit and mains wiring to a qualified technician.

**Not for professional or critical use.** This is a home project. It is not certified for safety,
building management, medical or other critical uses and does not replace the manufacturer's controls,
service or warranty. Replacing the original Wi-Fi dongle may affect your warranty; check first.

**Privacy and security.** The firmware runs locally and sends nothing to the authors or third parties.
Use the encrypted ESPHome API, an OTA password and a strong fallback access point password. Keep
`secrets.yaml` out of repositories.
