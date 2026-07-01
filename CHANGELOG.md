# Changelog

Alle wichtigen Änderungen an diesem Projekt werden hier dokumentiert.

Das Projekt nutzt Versionen nach dem Schema `MAJOR.MINOR.PATCH`:

- `MAJOR`: inkompatible Änderungen oder großer Umbau
- `MINOR`: neue Funktionen
- `PATCH`: Bugfixes und kleine Verbesserungen

## [0.1.0] - 2026-07-01

### Added

- Erste öffentliche Version der ESP32 Sensor Station.
- Weboberfläche mit Setup-Assistent, Dashboard und Menüführung.
- WLAN-Einrichtung mit eigenem Setup-Access-Point und mDNS-Adresse.
- Zentraler Login für geschützte Einstellungen.
- MQTT-Anbindung mit Home Assistant Discovery.
- Energiesparender Messbetrieb mit Deep Sleep.
- OTA-Update über die Weboberfläche.
- Unterstützung für SHT45 und LM75 inklusive konfigurierbarer I2C-Adresse.
- Akku-Spannungskalibrierung.
- Laufzeitmodell mit einstellbarer Akkukapazität, nutzbarer Kapazität, Wachstrom, Wachzeit und Deep-Sleep-Strom.
- Mehrfachmessung mit robuster Mittelwertbildung für Sensorwerte, Akkuspannung und WLAN-Signal.
- Debug-Log, Geräteinformationen, RAM-/Flash-Anzeige und I2C-Scanner in der Weboberfläche.
- Factory Mode für frisch geflashte Geräte.

