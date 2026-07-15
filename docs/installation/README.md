# Bau und Installation

Diese Anleitung beschreibt die unterstützte Referenzhardware und den einfachsten Weg von den Einzelteilen bis zur Home-Assistant-Einbindung. Die Sensor Station ist ein DIY-Projekt; für den Nachbau sind Lötarbeiten und ein sinnvoll geschützter LiPo-Akku erforderlich.

## Unterstützte Referenzhardware

- Adafruit ESP32 Feather HUZZAH32 mit 4 MiB Flash
- SHT45-Sensormodul für Temperatur und Luftfeuchte oder LM75-Sensormodul für Temperatur
- LiPo-Akku mit passendem JST-Stecker und integrierter Schutzschaltung
- USB-Datenkabel für Erstinstallation und Diagnose
- vier Leitungen beziehungsweise eine geeignete Steck- oder Lötverbindung für 3,3 V, GND, SDA und SCL

Die vorhandene detaillierte Stückliste liegt unter [`hardware/bom/BOM SHT45 Station.xlsx`](../../hardware/bom/BOM%20SHT45%20Station.xlsx). Gehäusedateien für 3D-Druck und CAD befinden sich unter [`hardware/enclosure/`](../../hardware/enclosure/).

Andere ESP32-Boards sind nicht Bestandteil der getesteten Release-Konfiguration. Pinbelegung, Akkumessung, Bootloader, Flashgröße und USB-Verhalten können abweichen.

## Verdrahtung

| Sensor | ESP32 Feather | Bedeutung |
|---|---|---|
| VIN | 3V | Sensorversorgung mit 3,3 V |
| GND | GND | gemeinsame Masse |
| SDA | SDA | I²C-Datenleitung |
| SCL | SCL | I²C-Taktleitung |

Der SHT45 besitzt die feste I²C-Adresse `0x44`. Der LM75 verwendet standardmäßig `0x48`; abhängig von A0, A1 und A2 sind meist Adressen bis `0x4F` möglich.

Vor dem Einsetzen des Akkus Verdrahtung, Polarität und mögliche Kurzschlüsse prüfen. Niemals einen beschädigten oder aufgeblähten LiPo-Akku verwenden.

## Empfohlen: Installation im Browser

Voraussetzungen:

- ESP32 Feather HUZZAH32
- USB-Datenkabel, kein reines Ladekabel
- Desktop-Browser mit Web-Serial-Unterstützung
- HTTPS-Zugriff auf den Web-Installer

1. [Web-Installer öffnen](https://hexa1992.github.io/esp32-sensor-station/).
2. ESP32 per USB anschließen.
3. **Firmware installieren** wählen und den seriellen Port des ESP32 freigeben.
4. Bei einem neuen Board oder beim Wechsel von einer anderen Firmware das Löschen der bisherigen Gerätedaten bestätigen.
5. Installation vollständig abwarten und das USB-Kabel nicht abziehen.
6. Nach Abschluss einmal Reset drücken oder die Stromversorgung kurz trennen und wieder verbinden.

Der Web-Installer wird nach Veröffentlichung eines GitHub-Releases automatisch mit dessen geprüften Bootloader-, Partitions-, OTA-Start- und Firmwaredateien aktualisiert. Bei einer Wiederinstallation ohne Löschen bleibt der dazwischenliegende NVS-Konfigurationsbereich unangetastet. Auf iPhone und iPad steht die USB-Installation nicht zur Verfügung; dort kann anschließend aber der normale Setup-Assistent verwendet werden.

## Alternative: Fertige Release-Datei

Unter [GitHub Releases](https://github.com/hexa1992/esp32-sensor-station/releases) werden zwei Hauptdateien angeboten:

- `esp32-sensor-station-<version>-factory.bin`: vollständige Erstinstallation bei Flash-Offset `0x0`; enthält Bootloader, Partitionstabelle, OTA-Startdaten und Firmware.
- `esp32-sensor-station-<version>-ota.bin`: Update für bereits eingerichtete Geräte über die Gerätewebseite.

`SHA256SUMS.txt` enthält die Prüfsummen aller Release-Dateien. Unter Windows kann eine heruntergeladene Datei beispielsweise so geprüft werden:

```powershell
Get-FileHash .\esp32-sensor-station-0.5.0-factory.bin -Algorithm SHA256
```

Der ausgegebene Hash muss exakt mit der passenden Zeile in `SHA256SUMS.txt` übereinstimmen.

## Alternative: Selbst bauen und per USB übertragen

1. Repository klonen und in VS Code mit PlatformIO öffnen.
2. Adafruit ESP32 Feather HUZZAH32 per USB verbinden.
3. `PlatformIO: Upload` ausführen oder im Projektordner `pio run --target upload` starten.
4. Nach dem ersten Upload einmal Reset drücken.

Das Projekt fixiert die PlatformIO-Plattform auf `platformio/espressif32@6.13.0`. Ein erfolgreicher Build erzeugt zusätzlich unter `dist/` dieselben Factory-, OTA-, Manifest- und Prüfsummendateien wie die Release-Automation.

## Ersteinrichtung

Nach einer frischen Installation startet das Gerät einmal im Auslieferungsmodus und schläft sofort. Erst Reset oder ein erneutes Einschalten aktiviert die Einrichtung.

1. Mit dem WLAN `SHT45-XXXXXX` verbinden.
2. WLAN-Passwort `sht45-setup` eingeben.
3. `http://192.168.4.1` öffnen.
4. Gerätename, Sensor, Heim-WLAN und persönliches Loginpasswort festlegen.
5. Einrichtung abschließen und die angezeigte `.local`-Adresse beziehungsweise IP notieren.

Der ESP32 unterstützt ausschließlich 2,4-GHz-WLAN. Smartphone und Sensor sollten sich während der Einrichtung in demselben normalen Heimnetz befinden; Gastnetze und getrennte VLANs können lokalen Zugriff und mDNS verhindern.

## MQTT und Home Assistant

Voraussetzungen:

- erreichbarer MQTT-Broker
- in Home Assistant eingerichtete MQTT-Integration
- Home Assistant Discovery in der Sensor Station aktiviert

1. In der Gerätewebseite **MQTT & Betrieb** öffnen.
2. Brokeradresse, Port und gegebenenfalls Benutzername sowie Passwort eintragen.
3. **MQTT testen** ausführen.
4. Nach erfolgreichem Test **Betrieb starten** wählen.

Home Assistant übernimmt das Gerät anschließend automatisch über MQTT Discovery. Der bei der Einrichtung gewählte Name bleibt in den sichtbaren Entitätsnamen erhalten; die technische Kennung bleibt bei Umbenennen, Updates und erneuter Einrichtung stabil.

## Updates

Für ein eingerichtetes Gerät ausschließlich die `-ota.bin` verwenden:

1. Neue OTA-Datei aus dem GitHub-Release laden.
2. Gerätewebseite öffnen und anmelden.
3. **Firmware** öffnen, OTA-Datei auswählen und Update starten.
4. Neustart abwarten und Version sowie aktiven OTA-Slot kontrollieren.

Ein Factory-Image überschreibt beim Flashen ab Offset `0x0` auch die Lücken zwischen seinen Komponenten und kann dadurch Einstellungen sowie Partitionierung zurücksetzen. Es ist deshalb nicht das normale Updateformat.

## Fehlerbehebung

| Problem | Prüfung |
|---|---|
| Kein serieller Port sichtbar | anderes USB-Datenkabel und anderen USB-Port testen; Programme mit geöffnetem Serial Monitor schließen |
| Web-Installer bleibt deaktiviert | aktuellen Desktop-Browser mit Web Serial und die HTTPS-Seite verwenden |
| Setup-WLAN erscheint nicht | Reset drücken; bei frischer Installation beendet erst dieser den einmaligen Auslieferungsmodus |
| Heim-WLAN wird nicht gefunden | 2,4-GHz-Netz aktivieren; Distanz reduzieren; Gastnetz- und Routerisolation prüfen |
| `.local`-Adresse funktioniert nicht | die im Router oder Setup angezeigte IP verwenden; mDNS/Bonjour und VLAN-Regeln prüfen |
| Home Assistant findet das Gerät nicht | MQTT-Test, Brokerzugang und aktivierte Home-Assistant-Discovery kontrollieren |
| OTA-Datei wird abgewiesen | die zum Board gehörende `-ota.bin`, nicht das Factory-Image, verwenden |

Ausführlichere MQTT- und Zuverlässigkeitsdiagnosen stehen in [`docs/mqtt/`](../mqtt/) und [`docs/reliability/`](../reliability/).
