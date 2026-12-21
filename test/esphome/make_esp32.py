"""Write test/esphome/full-esp32.yaml: the ESP8266 CI config moved to an ESP32 (ESP-IDF) board."""
from pathlib import Path

here = Path(__file__).resolve().parent
s = (here / "full.yaml").read_text()
s = s.replace("esp8266:\n  board: esp12e\n", "esp32:\n  board: esp32dev\n  framework:\n    type: esp-idf\n", 1)
s = s.replace("  name: ${name}\n", "  name: ${name}-esp32\n", 1)
s = s.replace("tx_pin: GPIO12\n  rx_pin: GPIO14", "tx_pin: GPIO17\n  rx_pin: GPIO16")
(here / "full-esp32.yaml").write_text(s.replace("(ESP8266)", "(ESP32, ESP-IDF)", 1))
