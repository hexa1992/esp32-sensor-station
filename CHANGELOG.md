# Changelog

Alle wichtigen Änderungen an diesem Projekt werden hier dokumentiert.

Das Projekt nutzt Versionen nach dem Schema `MAJOR.MINOR.PATCH`:

- `MAJOR`: inkompatible Änderungen oder großer Umbau
- `MINOR`: neue Funktionen
- `PATCH`: Bugfixes und kleine Verbesserungen

## [0.5.0] - 2026-07-15

### Added

- Deterministisch erzeugte, Gzip-komprimierte Webressourcen mit automatischer Aktualisierung vor jedem PlatformIO-Build.
- OTA-optimiertes Zwei-Slot-Partitionslayout mit jeweils 1.875 MiB pro Firmware-Slot und unveränderten NVS-Adressen.
- Build-Prüfung, die zusätzlich zum neuen Layout die OTA-Kompatibilität mit bisherigen 1.25-MiB-Installationen schützt.
- Exakte OTA-Größenprüfung, ESP32-Imageprüfung und Erkennung unvollständiger beziehungsweise abgebrochener Uploads.
- Explizite Anzeige der tatsächlich verbleibenden OTA-Reserve in der Geräteoberfläche und Status-API.
- Reproduzierbare GitHub-Actions-Builds mit versionsfixierter ESP32-Plattform und PlatformIO-Core-Version.
- Automatisch erzeugte Factory- und OTA-Images, ESP-Web-Tools-Manifest, Build-Metadaten und SHA-256-Prüfsummen.
- GitHub-Release-Entwürfe aus Versionstags sowie ein GitHub-Pages-Web-Installer für Nachbauer.
- Vollständige Bau-, Erstinstallations-, Update-, Home-Assistant- und Release-Anleitungen.
- Klare Mehrfachlizenzierung mit MIT für Software, CERN-OHL-P-2.0 für Hardwaredaten und CC BY 4.0 für Dokumentation und Medien sowie vollständige Fremdlizenzhinweise in jedem Release-Paket.

### Changed

- Die Weboberfläche wird mit `Content-Encoding: gzip` ausgeliefert; der lesbare HTML-, CSS- und JavaScript-Quelltext bleibt unverändert im Repository.
- Geschützte Requests übertragen das Loginpasswort im HTTP-Authorization-Header statt als URL-Parameter.
- OTA akzeptiert nach der Einrichtung ausschließlich das persönliche Loginpasswort; das universelle Updatepasswort wurde entfernt.
- Die Firmware belegt im neuen Layout rund 58 statt 96 Prozent eines OTA-Slots.

## [0.4.0] - 2026-07-15

### Added

- Globales 45-Sekunden-Wachzeitbudget für autonome Messzyklen mit höchstens einer gezielten MQTT-Wiederholung.
- Maschinenlesbare Fehlerklassifikation für WLAN, DNS, Brokerverbindung, MQTT-Anmeldung, Protokoll, Schreibvorgang, PUBACK und ausgeschöpftes Zeitbudget.
- Über Deep Sleep erhaltene Erfolgs-, Fehler- und Ausfallzähler im MQTT-State und in der Status-API.
- Versionierter, CRC-geprüfter Zwei-Slot-Konfigurationsspeicher mit automatischer Migration bestehender NVS-Einzeleinstellungen.
- Prüfablauf für Hardware-in-the-Loop-Ausfalltests von WLAN, DNS, Broker und Wiederanlauf.

### Changed

- Der kanonische JSON-State wird nach der MQTT-Verbindung zuerst übertragen; optionale Metadaten, Discovery und Kompatibilitätstopics folgen innerhalb desselben Budgets.
- Nach einem fehlenden oder ungültigen PUBACK bricht der Zyklus sofort ab, statt weitere Nachrichten in eine unsichere Verbindung zu schreiben.
- Der manuelle MQTT-Test liefert bei Verbindungsfehlern zusätzlich einen stabilen `error_code`.

## [0.3.0] - 2026-07-15

### Added

- Offener MQTT-Vertrag Version 1 mit `schema_version`, Deep-Sleep-fester `sequence`, Hardware-ID, Sensorstatus und maschinenlesbaren Fehlercodes.
- Retained `meta`-Topic mit Geräte-, Firmware-, Sensor-, Fähigkeits- und Topic-Informationen.
- JSON-Schemas, geprüfte Beispiel-Payloads, vollständige MQTT-Referenz und importierbarer Node-RED-Beispielflow.
- Schreibgeschützte Anzeige der kanonischen State- und Meta-Topics in der Geräteoberfläche.

### Changed

- Neue Installationen verwenden `sensor-station/<hardware_id>` als MQTT-Topic-Basis; vorhandene Installationen behalten ihre konfigurierte Basis.
- Messwerte sind bei neuen Installationen standardmäßig nicht retained. Bestehende gespeicherte Einstellungen bleiben erhalten.
- Die Retain-Option erklärt nun ausdrücklich das Risiko veralteter Brokerwerte.
- `battery_state` verwendet im versionierten MQTT-Vertrag die systemneutralen Codes `unknown`, `critical`, `low`, `good` und `full`; die deutsche Anzeige in der Weboberfläche bleibt erhalten.

## [0.2.1] - 2026-07-15

### Fixed

- Der erste Batterie-Messzyklus startet nach einem kurzen Übergangs-Deep-Sleep aus einem sauberen WLAN-Zustand. Dadurch tritt beim Wechsel vom Einrichtungsmodus in den Batteriebetrieb kein `ESP_ERR_WIFI_STOP_STATE` mehr auf und der erste Zyklus nutzt dieselben Messbedingungen wie alle späteren Timer-Zyklen.

## [0.2.0] - 2026-07-14

### Added

- Dauerhafte hardwarebasierte Gerätekennung und unveränderliche Home-Assistant-Integrationskennung.
- Migrationspfad, der die bisherigen MQTT-Client-IDs bestehender Installationen als Home-Assistant-ID erhält.
- `expire_after`, Origin-Metadaten, Seriennummer und Konfigurations-URL in MQTT Discovery.
- Diagnoseklassifizierung für Akkuspannung, WLAN-Signal und Wachzeit.
- Gezieltes Discovery-Cleanup beim Deaktivieren und beim Wechsel auf einen Sensor ohne Luftfeuchte.

### Changed

- Sichtbarer Gerätename und lokaler Hostname sind vollständig von MQTT- und Home-Assistant-IDs entkoppelt.
- MQTT-Client-ID wird automatisch aus der Hardware erzeugt und ist in der Oberfläche nur noch lesbar.
- Discovery wird bei relevanten Änderungen, Firmwareupdates, manuellen MQTT-Tests und spätestens täglich statt bei jedem Messzyklus veröffentlicht.
- Werkseinstellungen erhalten die unveränderliche Integrationsidentität, damit vorhandene Home-Assistant-Entitäten wiederverwendet werden können.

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
