# ESP32 Sensor Station

PlatformIO-Projekt für ein Adafruit ESP32 Feather HUZZAH32 mit SHT45- oder LM75-Sensor und LiPo-Akku.

[![Firmware CI](https://github.com/hexa1992/esp32-sensor-station/actions/workflows/firmware-ci.yml/badge.svg)](https://github.com/hexa1992/esp32-sensor-station/actions/workflows/firmware-ci.yml)
[![GitHub Release](https://img.shields.io/github/v/release/hexa1992/esp32-sensor-station?display_name=tag)](https://github.com/hexa1992/esp32-sensor-station/releases)
[![Software-Lizenz: MIT](https://img.shields.io/badge/Software-MIT-yellow.svg)](LICENSE)

## Schnellstart für Nachbauer

- **Ohne Entwicklungsumgebung:** [Web-Installer öffnen](https://hexa1992.github.io/esp32-sensor-station/)
- **Fertige Dateien:** [GitHub Releases](https://github.com/hexa1992/esp32-sensor-station/releases)
- **Bau, Verdrahtung und Einrichtung:** [vollständige Installationsanleitung](docs/installation/README.md)

Der Web-Installer und die Release-Downloads werden erst nach Veröffentlichung eines geprüften Releases bereitgestellt. Unterstützte Referenzhardware ist das Adafruit ESP32 Feather HUZZAH32 mit 4 MiB Flash.

## Hardware

- Sensor VIN -> 3V
- Sensor GND -> GND
- Sensor SDA -> SDA am Feather
- Sensor SCL -> SCL am Feather
- LiPo-Akku -> JST-Buchse am Feather

Der SHT45 verwendet die feste I²C-Adresse `0x44`. Beim LM75 ist `0x48` die Standardadresse; über A0, A1 und A2 sind üblicherweise `0x48` bis `0x4F` möglich.

Beim Adafruit ESP32 Feather HUZZAH32 liegt die Akkumessung üblicherweise auf `A13`/GPIO35 über einen 1:2-Spannungsteiler. Falls du ein anderes Board verwendest, passe `VBATPIN` und `BATTERY_DIVIDER` in `src/main.cpp` an.

## Gehäuse

CAD- und 3D-Druckdateien für das Gehäuse befinden sich im Ordner `hardware/enclosure/`.

## Akku-Kalibrierung

Die Akkuspannung kann über die Webseite kalibriert werden.

1. Akku mit einem Multimeter direkt messen.
2. Webseite öffnen.
3. Im Akku-Bereich die reale Spannung eintragen, z.B. `4.18`.
4. `Kalibrieren` drücken.

Der ESP berechnet daraus einen Korrekturfaktor aus `reale Spannung / ADC Spannung` und speichert ihn dauerhaft. Da die Kalibrierung bei vollständig geladenem Akku erfolgt, wird die eingetragene Spannung außerdem als individueller 100-Prozent-Vollpunkt gespeichert. Anzeige, Akku-Prozent und MQTT-Werte nutzen danach die kalibrierte Spannung und diesen Vollpunkt.

Kalibrierung und automatischer Messzyklus verwenden jeweils sieben Messpunkte. Bei mindestens fünf gültigen Punkten werden der höchste und niedrigste Wert verworfen und aus den verbleibenden Messungen der Mittelwert gebildet.

## Nutzung

1. Firmware über den [Web-Installer](https://hexa1992.github.io/esp32-sensor-station/) installieren oder den Ordner in VS Code mit PlatformIO öffnen.
2. Board per USB-Datenkabel verbinden.
3. Bei lokaler Entwicklung `PlatformIO: Upload` ausführen.
4. Bei einem frisch beschriebenen Gerät einmal den Reset-Taster drücken, um den Auslieferungsmodus zu verlassen.
5. Nach dem Start mit dem WLAN `SHT45-XXXXXX` verbinden.
6. Passwort: `sht45-setup`
7. Webseite öffnen: `http://192.168.4.1`
8. Beim ersten Start den Setup-Assistenten abschließen.

Der Setup-Access-Point bleibt während der Einrichtung aktiv. Ohne Webseitenanfragen und ohne verbundenes Gerät am Setup-WLAN wechselt die Station nach der eingestellten Inaktivitätszeit in Deep-Sleep. Der Werkswert beträgt 30 Minuten.

Die sechs Zeichen im Setup-WLAN und im automatisch vorgeschlagenen `.local` Namen stammen aus dem individuellen Teil der EFuse-MAC des ESP32. Dadurch erhalten mehrere Geräte unterschiedliche Standardnamen. Unter `Zugriff` wird zusätzlich die vollständige zwölfstellige EFuse-ID angezeigt.

## Auslieferungsmodus nach dem ersten Flash

Wenn die Firmware auf ein frisch gelöschtes oder neues Gerät geschrieben wird, startet der ESP nach dem Upload einmalig im Auslieferungsmodus. In diesem Zustand werden WLAN, Setup-Access-Point und I2C-Sensor nicht gestartet; der ESP geht direkt in Deep-Sleep und bleibt deaktiviert. Erst ein Druck auf den Reset-Taster oder ein Aus- und Einschalten startet den normalen Setup-Assistenten.

Dieser Modus greift nur bei leerer Konfiguration. OTA-Updates und bereits eingerichtete Geräte starten weiter normal. Auch `Werkseinstellungen` in der Weboberfläche führt direkt zur Einrichtung zurück und nicht erneut in den Auslieferungsmodus.

Im Heimnetz ist die Station zusätzlich per mDNS erreichbar:

- Adresse aus dem Setup, z.B. `http://sht45-wohnzimmer.local`

Falls dein Rechner `.local` nicht auflöst, nutze weiterhin die angezeigte lokale IP-Adresse. Auf manchen Windows-Systemen ist dafür Bonjour oder aktiviertes mDNS nötig.

Wichtig für `sht45.local`:

- Der ESP muss mit deinem Heim-WLAN verbunden sein.
- Dein Handy/PC muss im gleichen Netzwerk sein.
- Manche Router blockieren mDNS zwischen WLAN-Gästen, VLANs oder Repeatern.
- Wenn Chrome `sht45.local` nicht findet, teste zuerst weiter mit der in der Webseite angezeigten IP-Adresse.

Die WLAN-Suche läuft asynchron, damit die Webseite während des Scans bedienbar bleibt. Der ESP führt zunächst einen schnellen aktiven Scan aus. Bleibt dieser leer, startet er selbstständig einen gründlicheren passiven zweiten Durchlauf mit längerer Kanalzeit. Parallele Browseranfragen verwenden denselben Scan und das Ergebnis wird kurz zwischengespeichert. Kurze Funkpausen während eines Scans sind bei einem ESP32 normal, weil Setup-Access-Point und WLAN-Suche dasselbe Funkmodul verwenden.

Der ESP32 unterstützt ausschließlich 2,4-GHz-WLAN. Ein reines 5-GHz-Netz kann daher nicht gefunden oder verwendet werden.

## Erstes Setup

Beim ersten Öffnen zeigt der ESP einen Setup-Assistenten.

Dort legst du fest:

- Gerätename, z.B. `Sensor Wohnzimmer`
- lokale Adresse, z.B. `sht45-wohnzimmer.local`
- Sensortyp und I²C-Adresse
- WLAN-Netzwerk und WLAN-Passwort
- Loginpasswort

Die WLAN-Suche startet erst beim Öffnen des Netzwerkschritts. Beim Abschluss beendet die Firmware eine eventuell noch laufende Suche und lässt das Setup-WLAN acht Sekunden unverändert aktiv, bevor sie den Funkkanal für das Heimnetz wechselt. Der Browser wiederholt eine verlorene Abschlussanfrage automatisch; dadurch funktioniert der Ablauf auch mit iPadOS deutlich zuverlässiger.

WLAN-Zugangsdaten werden zunächst nur im Arbeitsspeicher gehalten. Die Firmware trennt eine bestehende Verbindung, meldet sich mit den neuen Daten am ausgewählten WLAN an und speichert sie erst nach einer bestätigten Verbindung dauerhaft. Bei einem falschen Passwort oder einem Timeout bleibt das Setup offen. Auf der späteren WLAN-Seite gilt derselbe Test; dort verbindet sich die Station nach einem Fehlschlag automatisch wieder mit dem bisher gespeicherten Netzwerk.

Nach einem fehlgeschlagenen Verbindungstest wird der Funkteil vor der nächsten Netzwerksuche in den `AP+STA`-Modus zurückgesetzt. Ein fehlgeschlagener oder leerer Scan wird automatisch erneut gestartet; auch der Browser fordert nach einem Scanfehler aktiv einen neuen Durchlauf an.

Das Loginpasswort wird später für geschützte Aktionen genutzt, z.B. WLAN ändern, MQTT speichern, Akku kalibrieren, Batterie-Betrieb starten und OTA-Updates.

Im Wartungsbereich der Webseite gibt es `Werkseinstellungen`. Damit werden die Benutzereinstellungen gelöscht, inklusive WLAN, MQTT, Akku-Kalibrierung, Gerätename, `.local` Adresse und Loginpasswort. Die unveränderliche Home-Assistant-Integrationskennung bleibt erhalten, damit ein erneut eingerichtetes Gerät seine bisherigen Entitäten wiederverwenden kann. Nach dem Neustart startet wieder der Setup-Assistent.

Für mehrere Stationen empfiehlt sich ein Namensschema wie:

- `sht45-wohnzimmer.local`
- `sht45-schlafzimmer.local`
- `sht45-keller.local`

## Geräteeinstellungen

Im Menü `Einstellungen` kannst du Sensortyp, I²C-Adresse, WLAN-Sendeleistung, Bereitschaftszeit und Status-LED ändern. Die Sendeleistung reicht von `-1 dBm` für kurze Entfernungen und geringeren Energiebedarf bis `19,5 dBm` für maximale Reichweite.

Nach einem Sensorwechsel prüft die Firmware den neuen Sensor sofort. Beim LM75 blendet die Weboberfläche Luftfeuchte und Taupunkt aus; auch MQTT und Home Assistant Discovery veröffentlichen dann nur die verfügbaren Messwerte.

Die Bereitschaftszeit kann deaktiviert oder auf 5 Minuten bis 24 Stunden eingestellt werden. Nach Ablauf werden WLAN, Setup-Access-Point und Status-LED abgeschaltet. Dieser Schlafmodus besitzt absichtlich keinen Timer-Wakeup: Zum erneuten Einrichten muss die Station über Reset oder durch Aus- und Einschalten geweckt werden.

Im Setup-Modus blinkt die LED an GPIO 13, solange keine Verbindung zum Heim-WLAN besteht. Nach erfolgreicher Verbindung leuchtet sie dauerhaft. Im energiesparenden Messbetrieb gelten die Einstellungen der Webseite: Die LED kann deaktiviert werden und leuchtet beim WLAN-Ereignis höchstens für die eingestellte Dauer beziehungsweise bis zum Deep-Sleep. Sie kann außerdem über die Webseite getestet werden.

## OTA Updates

Nach dem ersten USB-Upload kannst du neue Firmware direkt über die Webseite einspielen.

1. Aus dem passenden [GitHub-Release](https://github.com/hexa1992/esp32-sensor-station/releases) die Datei `esp32-sensor-station-<version>-ota.bin` laden. Bei einem lokalen Build entspricht sie `dist/esp32-sensor-station-<version>-ota.bin` beziehungsweise `.pio/build/featheresp32/firmware.bin`.
2. Die OTA-Datei auswählen.
3. In der Webseite unter `Firmware / OTA Update` hochladen.
4. Mit dem persönlichen Loginpasswort bestätigen oder zuvor an der Weboberfläche anmelden.

Nach abgeschlossener Einrichtung existiert kein universelles Updatepasswort. Geschützte Requests übertragen das persönliche Loginpasswort im `Authorization`-Header und nicht in der URL. Die Firmware prüft vor dem Schreiben Dateiendung, angekündigte Größe, verfügbaren OTA-Speicher und den ESP32-Imagekopf. Ein unvollständiger oder abgebrochener Upload wird verworfen.

Neue USB-Installationen verwenden `partitions_ota.csv` mit zwei 1.875-MiB-Firmware-Slots. NVS und OTA-Metadaten behalten ihre bisherigen Adressen, sodass ein USB-Upload des neuen Layouts vorhandene Einstellungen nicht löscht. Ein normales OTA-Update kann die Partitionstabelle technisch nicht ersetzen; ältere Installationen behalten daher zunächst ihre bisherigen 1.25-MiB-Slots. Der Build bricht ab, sobald eine Firmware für diese älteren Slots zu groß würde. Für die einmalige Umstellung auf das größere Layout ist ein USB-Upload erforderlich.

## MQTT und Batterie-Betrieb

Die Webseite hat eine Sektion `MQTT / Batterie-Betrieb`.

Dort kannst du einstellen:

- MQTT Broker Host/IP
- MQTT Port, Standard `1883`
- MQTT Benutzer und Passwort
- Topic-Basis; bei Neuinstallationen automatisch `sensor-station/<hardware_id>`
- automatisch erzeugte, unveränderliche technische MQTT-ID
- schreibgeschützte Anzeige des JSON-State- und Meta-Topics
- Messintervall in Sekunden
- Home Assistant MQTT Discovery
- optionale retained Messwerte für erweiterte generische MQTT-Anwendungen

Mit `MQTT testen` sendet der ESP einmal sofort Messwerte an den Broker.

Mit `Betrieb starten` wird die Konfiguration gespeichert, ein Messwert gesendet und der ESP geht in Deep Sleep. Danach wacht er nur noch per Timer auf, verbindet sich kurz mit dem WLAN, sendet MQTT und geht wieder schlafen.

Nach jedem Aufwachen bleiben WLAN und Setup-Access-Point zunächst ausgeschaltet. Nach einer kurzen Beruhigungszeit misst die Firmware Temperatur, Luftfeuchte und Akkuspannung siebenmal und veröffentlicht robuste Mittelwerte. Erst danach wird WLAN aktiviert. Auch die WLAN-Signalstärke wird aus mehreren Messungen gemittelt.

Ein autonomer Zyklus besitzt ein gemeinsames Wachzeitbudget von 45 Sekunden. DNS-, Broker- und MQTT-Schritte können dieses Budget nicht durch unbeschränkte Wiederholungen verlängern. Vorübergehende MQTT-Fehler werden höchstens einmal wiederholt; falsche Anmeldedaten und andere dauerhafte Fehler nicht. Danach geht das Gerät regulär bis zum nächsten Messintervall schlafen und versucht selbstständig erneut.

Bei einem manuellen Reset oder Power-On startet der ESP weiter im Setup-Modus mit Weboberfläche. So kommst du immer wieder an die Einstellungen, ohne einen Spezialknopf drücken zu müssen.

## MQTT Topics

Bei der Topic-Basis `sensor-station/esp32ss_a1b2c3d4e5f6` sendet der ESP:

- `sensor-station/esp32ss_a1b2c3d4e5f6/state` als kanonischen JSON-Messzustand
- `sensor-station/esp32ss_a1b2c3d4e5f6/meta` als retained Geräte- und Schema-Beschreibung
- `sensor-station/esp32ss_a1b2c3d4e5f6/temperature`
- `sensor-station/esp32ss_a1b2c3d4e5f6/humidity` (nur SHT45)
- `sensor-station/esp32ss_a1b2c3d4e5f6/battery_percent`
- `sensor-station/esp32ss_a1b2c3d4e5f6/battery_voltage`

Bestehende Geräte behalten beim Update ihre konfigurierte Topic-Basis, beispielsweise `sht45/wohnzimmer`. Neue Integrationen sollen das `state`-Topic verwenden; die Einzeltopics bleiben für bestehende Anwendungen erhalten.

Der offene MQTT-Vertrag Version 1 enthält unter anderem `schema_version`, eine über Deep Sleep fortlaufende `sequence`, `hardware_id`, `sensor_ok`, `error_code`, `awake_seconds`, Firmwareversion, Sample-Anzahlen, rohe Akkuspannung, Sensormodell und I²C-Adresse. Ungültige Messgrößen werden als JSON `null` veröffentlicht.

Zusätzlich meldet der State den Erfolg des vorherigen Batteriezyklus, einen differenzierten Verbindungsfehler und über Deep Sleep erhaltene Erfolgs- und Fehlerzähler. Damit lassen sich WLAN-, DNS-, Broker- und PUBACK-Probleme unterscheiden, ohne Home-Assistant-spezifische Logik zu benötigen.

Messwerte sind bei neuen Installationen standardmäßig nicht retained. Damit erscheint nach einem Broker- oder Home-Assistant-Neustart kein alter Messwert erneut als aktuell. Die erweiterte Retain-Option kann für generische Anwendungen eingeschaltet werden; vorhandene gespeicherte Einstellungen bleiben bei einem Update erhalten.

Die vollständige Feld- und Topic-Referenz, JSON-Schemas, Beispiel-Payloads und Mosquitto-Befehle stehen in der [MQTT-Vertragsdokumentation](docs/mqtt/README.md). Ein direkt importierbarer [Node-RED-Beispielflow](examples/node-red/esp32-sensor-station-flow.json) zeigt die systemneutrale Verarbeitung.

Der [Zuverlässigkeits- und Hardwaretest-Leitfaden](docs/reliability/README.md) beschreibt Ausfalltests für WLAN, DNS, Broker, CONNACK und PUBACK. Für reproduzierbare MQTT-Fehler liegt ein kleiner lokaler Testserver unter `tools/mqtt_fault_server.py` bei.

Wenn Home Assistant Discovery aktiv ist, erzeugt der ESP passende Discovery-Topics unter `homeassistant/sensor/.../config`.

Home Assistant erhält folgende Entitäten:

- Temperatur
- Luftfeuchte und Taupunkt (nur SHT45)
- Akkuladung und Akkuspannung
- WLAN-Signalstärke
- Wachzeit pro Messzyklus

Die Discovery-Nachrichten werden retained veröffentlicht und bei Power-On, Firmware- oder Konfigurationsänderungen, einem manuellen MQTT-Test sowie spätestens einmal täglich aktualisiert. Das reduziert die Wachzeit und hält die Home-Assistant-Konfiguration trotzdem selbstheilend.

Der im Setup vergebene Gerätename bleibt als sichtbares Präfix erhalten. Ein Gerät namens `Wohnzimmer` erscheint deshalb beispielsweise mit `Wohnzimmer Temperatur`, `Wohnzimmer Luftfeuchte` und `Wohnzimmer Akku`. Die unsichtbaren technischen Kennungen bleiben unabhängig davon stabil, sodass Umbenennen oder ein Firmwareupdate keine doppelten Entitäten erzeugt. Bestehende Installationen übernehmen beim Update ihre bisherige Home-Assistant-Kennung automatisch.

Nach drei ausgebliebenen Messintervallen, mindestens jedoch nach fünf Minuten, markiert Home Assistant die Messwerte als nicht verfügbar. Technische Werte wie WLAN-Signal, Akkuspannung und Wachzeit werden als optionale Diagnoseentitäten angelegt.

## Home Assistant Dashboard

Ein Beispiel-Dashboard für zwei Sensorstationen liegt unter [`examples/home-assistant/two-sensor-dashboard.yaml`](examples/home-assistant/two-sensor-dashboard.yaml).

![Home Assistant Dashboard Vorschau](examples/home-assistant/images/two-sensor-dashboard-preview.png)

[Vollständigen Screenshot öffnen](examples/home-assistant/images/two-sensor-dashboard-full.png)

## Laufzeit

Die Laufzeitprognose in der Webseite ist eine Näherung für den Akku und kann im Bereich `MQTT & Betrieb` kalibriert werden. Standardmäßig rechnet die Firmware mit 500 mAh Nennkapazität, 85 Prozent nutzbarer Kapazität, 140 mA Wachstrom, 2 Sekunden Wachzeit pro Messung und 0,26 mA Deep-Sleep-Strom. Die echte Wachzeit wird im MQTT-State als `awake_seconds` veröffentlicht und kann zur Feinabstimmung übernommen werden. Für mehrere Wochen Laufzeit solltest du mit größeren Intervallen arbeiten, z.B. 15 bis 60 Minuten, und den ESP im Batterie-Betrieb lassen.

## Entwicklung und Tests

Der statische Projektvalidator prüft Home-Assistant-Discovery, den MQTT-Vertrag samt JSON-Schemas und Beispiel-Payloads, NVS-Schlüssel, Akku-Kennlinie, Webseiten-IDs, HTTP-Routen und den asynchronen WLAN-Scan:

```powershell
python tools\validate_firmware.py
```

Vor jedem PlatformIO-Build erzeugt `tools/generate_web_assets.py` deterministisch komprimierte Webressourcen aus dem lesbaren Quelltext in `src/web_page.h`. `tools/check_firmware_size.py` meldet die Reserve des neuen OTA-Layouts und verhindert Builds, die nicht mehr drahtlos auf ältere Installationen passen.

Die Build-Plattform ist versionsfest konfiguriert. `tools/configure_reproducible_build.py` setzt einen stabilen Quellzeitstempel; `tools/package_release.py` erzeugt anschließend unter `dist/` Factory- und OTA-Images, Web-Installer-Manifest, Build-Metadaten und SHA-256-Prüfsummen. Die Dateien lassen sich separat prüfen:

```powershell
python tools\validate_release.py
```

GitHub Actions validiert jeden Branch und Pull Request. Ein Tag wie `v0.5.0` erzeugt einen kontrollierbaren Release-Entwurf; die genaue Freigabefolge steht in der [Release-Dokumentation](docs/releasing/README.md).

Für Browser- und Layouttests kann die Weboberfläche mit simulierten Gerätedaten gestartet werden:

```powershell
python tools\preview_server.py
```

Danach sind Dashboard und Setup unter `http://127.0.0.1:8765/` beziehungsweise `http://127.0.0.1:8765/setup` erreichbar.

Der erzeugte Web-Installer lässt sich nach einem Build separat prüfen:

```powershell
python tools\preview_installer.py
```

Er ist anschließend unter `http://127.0.0.1:8766/` erreichbar. Die echte USB-Installation benötigt bei der Veröffentlichung weiterhin HTTPS.

## Lizenzen

Das Projekt verwendet getrennte, freizügige Lizenzen:

- Firmware, Weboberfläche, Werkzeuge, Schemas und Integrationsbeispiele: [MIT](LICENSE)
- Stückliste, CAD- und 3D-Druckdateien: [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)
- Dokumentation, Screenshots und Fotos: [CC BY 4.0](LICENSES/CC-BY-4.0.txt)

Die genaue pfadbezogene Zuordnung, ein Attributionsbeispiel und Hinweise zu Fremdkomponenten stehen in [`LICENSING.md`](LICENSING.md) und [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md). Veröffentlichte Firmwarepakete enthalten die Lizenztexte und Fremdlizenzhinweise gemeinsam mit den Binärdateien.
