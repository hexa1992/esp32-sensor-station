# ESP32 Sensor Station

PlatformIO-Projekt für ein Adafruit ESP32 Feather HUZZAH32 mit SHT45- oder LM75-Sensor und LiPo-Akku.

## Hardware

- Sensor VIN -> 3V
- Sensor GND -> GND
- Sensor SDA -> SDA am Feather
- Sensor SCL -> SCL am Feather
- LiPo-Akku -> JST-Buchse am Feather

Der SHT45 verwendet die feste I²C-Adresse `0x44`. Beim LM75 ist `0x48` die Standardadresse; über A0, A1 und A2 sind üblicherweise `0x48` bis `0x4F` möglich.

Beim Adafruit ESP32 Feather HUZZAH32 liegt die Akkumessung üblicherweise auf `A13`/GPIO35 über einen 1:2-Spannungsteiler. Falls du ein anderes Board verwendest, passe `VBATPIN` und `BATTERY_DIVIDER` in `src/main.cpp` an.

## Gehäusedateien

Die 3D-Dateien für das Gehäuse liegen unter `hardware/enclosure/`.

Empfohlene Ablage:

- `hardware/enclosure/fusion/` für Fusion-360-Dateien (`.f3d` oder `.f3z`)
- `hardware/enclosure/step/` für universelle CAD-Dateien (`.step`)
- `hardware/enclosure/stl/` für einzelne Druckteile (`.stl`)
- `hardware/enclosure/3mf/` für komplette Druckprojekte (`.3mf`)
- `hardware/enclosure/images/` für Fotos, Renderings oder Einbauansichten

Firmware-Binaries sollten nicht direkt ins Repository committed werden. Für fertige Versionen eignet sich der Bereich `Releases` auf GitHub.

## Akku-Kalibrierung

Die Akkuspannung kann ueber die Webseite kalibriert werden.

1. Akku mit einem Multimeter direkt messen.
2. Webseite oeffnen.
3. Im Akku-Bereich die reale Spannung eintragen, z.B. `4.18`.
4. `Kalibrieren` druecken.

Der ESP berechnet daraus einen Korrekturfaktor aus `reale Spannung / ADC Spannung` und speichert ihn dauerhaft. Da die Kalibrierung bei vollständig geladenem Akku erfolgt, wird die eingetragene Spannung außerdem als individueller 100-Prozent-Vollpunkt gespeichert. Anzeige, Akku-Prozent und MQTT-Werte nutzen danach die kalibrierte Spannung und diesen Vollpunkt.

Kalibrierung und automatischer Messzyklus verwenden jeweils sieben Messpunkte. Bei mindestens fünf gültigen Punkten werden der höchste und niedrigste Wert verworfen und aus den verbleibenden Messungen der Mittelwert gebildet.

## Nutzung

1. Ordner in VS Code mit PlatformIO oeffnen.
2. Board per USB verbinden.
3. `PlatformIO: Upload` ausfuehren.
4. Bei einem frisch beschriebenen Geraet einmal den Reset-Taster druecken, um den Auslieferungsmodus zu verlassen.
5. Nach dem Start mit dem WLAN `SHT45-XXXXXX` verbinden.
6. Passwort: `sht45-setup`
7. Webseite oeffnen: `http://192.168.4.1`
8. Beim ersten Start den Setup-Assistenten abschliessen.

Der Setup-Access-Point bleibt während der Einrichtung aktiv. Ohne Webseitenanfragen und ohne verbundenes Gerät am Setup-WLAN wechselt die Station nach der eingestellten Inaktivitätszeit in Deep-Sleep. Der Werkswert beträgt 30 Minuten.

Die sechs Zeichen im Setup-WLAN und im automatisch vorgeschlagenen `.local` Namen stammen aus dem individuellen Teil der EFuse-MAC des ESP32. Dadurch erhalten mehrere Geräte unterschiedliche Standardnamen. Unter `Zugriff` wird zusätzlich die vollständige zwölfstellige EFuse-ID angezeigt.

## Auslieferungsmodus nach dem ersten Flash

Wenn die Firmware auf ein frisch geloeschtes oder neues Geraet geschrieben wird, startet der ESP nach dem Upload einmalig im Auslieferungsmodus. In diesem Zustand werden WLAN, Setup-Access-Point und I2C-Sensor nicht gestartet; der ESP geht direkt in Deep-Sleep und bleibt deaktiviert. Erst ein Druck auf den Reset-Taster oder ein Aus- und Einschalten startet den normalen Setup-Assistenten.

Dieser Modus greift nur bei leerer Konfiguration. OTA-Updates und bereits eingerichtete Geraete starten weiter normal. Auch `Werkseinstellungen` in der Weboberflaeche fuehrt direkt zur Einrichtung zurueck und nicht erneut in den Auslieferungsmodus.

Im Heimnetz ist die Station zusaetzlich per mDNS erreichbar:

- Adresse aus dem Setup, z.B. `http://sht45-wohnzimmer.local`

Falls dein Rechner `.local` nicht aufloest, nutze weiterhin die angezeigte lokale IP-Adresse. Auf manchen Windows-Systemen ist dafuer Bonjour oder aktiviertes mDNS noetig.

Wichtig fuer `sht45.local`:

- Der ESP muss mit deinem Heim-WLAN verbunden sein.
- Dein Handy/PC muss im gleichen Netzwerk sein.
- Manche Router blockieren mDNS zwischen WLAN-Gaesten, VLANs oder Repeatern.
- Wenn Chrome `sht45.local` nicht findet, teste zuerst weiter mit der in der Webseite angezeigten IP-Adresse.

Die WLAN-Suche läuft asynchron, damit die Webseite während des Scans bedienbar bleibt. Der ESP führt zunächst einen schnellen aktiven Scan aus. Bleibt dieser leer, startet er selbstständig einen gründlicheren passiven zweiten Durchlauf mit längerer Kanalzeit. Parallele Browseranfragen verwenden denselben Scan und das Ergebnis wird kurz zwischengespeichert. Kurze Funkpausen während eines Scans sind bei einem ESP32 normal, weil Setup-Access-Point und WLAN-Suche dasselbe Funkmodul verwenden.

Der ESP32 unterstützt ausschließlich 2,4-GHz-WLAN. Ein reines 5-GHz-Netz kann daher nicht gefunden oder verwendet werden.

## Erstes Setup

Beim ersten Oeffnen zeigt der ESP einen Setup-Assistenten.

Dort legst du fest:

- Gerätename, z.B. `Sensor Wohnzimmer`
- lokale Adresse, z.B. `sht45-wohnzimmer.local`
- Sensortyp und I²C-Adresse
- WLAN-Netzwerk und WLAN-Passwort
- Loginpasswort

Die WLAN-Suche startet erst beim Öffnen des Netzwerkschritts. Beim Abschluss beendet die Firmware eine eventuell noch laufende Suche und lässt das Setup-WLAN acht Sekunden unverändert aktiv, bevor sie den Funkkanal für das Heimnetz wechselt. Der Browser wiederholt eine verlorene Abschlussanfrage automatisch; dadurch funktioniert der Ablauf auch mit iPadOS deutlich zuverlässiger.

WLAN-Zugangsdaten werden zunächst nur im Arbeitsspeicher gehalten. Die Firmware trennt eine bestehende Verbindung, meldet sich mit den neuen Daten am ausgewählten WLAN an und speichert sie erst nach einer bestätigten Verbindung dauerhaft. Bei einem falschen Passwort oder einem Timeout bleibt das Setup offen. Auf der späteren WLAN-Seite gilt derselbe Test; dort verbindet sich die Station nach einem Fehlschlag automatisch wieder mit dem bisher gespeicherten Netzwerk.

Nach einem fehlgeschlagenen Verbindungstest wird der Funkteil vor der nächsten Netzwerksuche in den `AP+STA`-Modus zurückgesetzt. Ein fehlgeschlagener oder leerer Scan wird automatisch erneut gestartet; auch der Browser fordert nach einem Scanfehler aktiv einen neuen Durchlauf an.

Das Loginpasswort wird spaeter fuer geschuetzte Aktionen genutzt, z.B. WLAN aendern, MQTT speichern, Akku kalibrieren, Batterie-Betrieb starten und OTA Updates.

Im Wartungsbereich der Webseite gibt es `Werkseinstellungen`. Damit werden alle gespeicherten Einstellungen geloescht, inklusive WLAN, MQTT, Akku-Kalibrierung, Geraetename, `.local` Adresse und Loginpasswort. Nach dem Neustart startet wieder der Setup-Assistent.

Fuer mehrere Stationen empfiehlt sich ein Namensschema wie:

- `sht45-wohnzimmer.local`
- `sht45-schlafzimmer.local`
- `sht45-keller.local`

## Geräteeinstellungen

Im Menü `Einstellungen` kannst du Sensortyp, I²C-Adresse, WLAN-Sendeleistung, Bereitschaftszeit und Status-LED ändern. Die Sendeleistung reicht von `-1 dBm` für kurze Entfernungen und geringeren Energiebedarf bis `19,5 dBm` für maximale Reichweite.

Nach einem Sensorwechsel prüft die Firmware den neuen Sensor sofort. Beim LM75 blendet die Weboberfläche Luftfeuchte und Taupunkt aus; auch MQTT und Home Assistant Discovery veröffentlichen dann nur die verfügbaren Messwerte.

Die Bereitschaftszeit kann deaktiviert oder auf 5 Minuten bis 24 Stunden eingestellt werden. Nach Ablauf werden WLAN, Setup-Access-Point und Status-LED abgeschaltet. Dieser Schlafmodus besitzt absichtlich keinen Timer-Wakeup: Zum erneuten Einrichten muss die Station über Reset oder durch Aus- und Einschalten geweckt werden.

Im Setup-Modus blinkt die LED an GPIO 13, solange keine Verbindung zum Heim-WLAN besteht. Nach erfolgreicher Verbindung leuchtet sie dauerhaft. Im energiesparenden Messbetrieb gelten die Einstellungen der Webseite: Die LED kann deaktiviert werden und leuchtet beim WLAN-Ereignis höchstens für die eingestellte Dauer beziehungsweise bis zum Deep-Sleep. Sie kann außerdem über die Webseite getestet werden.

## OTA Updates

Nach dem ersten USB-Upload kannst du neue Firmware direkt ueber die Webseite einspielen.

1. In PlatformIO `Build` ausfuehren.
2. Die erzeugte Datei auswaehlen: `.pio/build/featheresp32/firmware.bin`
3. In der Webseite unter `Firmware / OTA Update` hochladen.
4. Standard-Updatepasswort eingeben: `sht45-update`

Das Updatepasswort steht in `src/main.cpp` als `OTA_PASSWORD` und kann dort geaendert werden.

## MQTT und Batterie-Betrieb

Die Webseite hat eine Sektion `MQTT / Batterie-Betrieb`.

Dort kannst du einstellen:

- MQTT Broker Host/IP
- MQTT Port, Standard `1883`
- MQTT Benutzer und Passwort
- Topic Basis, z.B. `sht45/wohnzimmer`
- Client ID
- Messintervall in Sekunden
- Home Assistant MQTT Discovery
- Retained MQTT Werte

Mit `MQTT testen` sendet der ESP einmal sofort Messwerte an den Broker.

Mit `Betrieb starten` wird die Konfiguration gespeichert, ein Messwert gesendet und der ESP geht in Deep Sleep. Danach wacht er nur noch per Timer auf, verbindet sich kurz mit dem WLAN, sendet MQTT und geht wieder schlafen.

Nach jedem Aufwachen bleiben WLAN und Setup-Access-Point zunächst ausgeschaltet. Nach einer kurzen Beruhigungszeit misst die Firmware Temperatur, Luftfeuchte und Akkuspannung siebenmal und veröffentlicht robuste Mittelwerte. Erst danach wird WLAN aktiviert. Auch die WLAN-Signalstärke wird aus mehreren Messungen gemittelt.

Bei einem manuellen Reset oder Power-On startet der ESP weiter im Setup-Modus mit Weboberflaeche. So kommst du immer wieder an die Einstellungen, ohne einen Spezialknopf druecken zu muessen.

## MQTT Topics

Bei Topic Basis `sht45/wohnzimmer` sendet der ESP:

- `sht45/wohnzimmer/state` als JSON mit allen Werten
- `sht45/wohnzimmer/temperature`
- `sht45/wohnzimmer/humidity` (nur SHT45)
- `sht45/wohnzimmer/battery_percent`
- `sht45/wohnzimmer/battery_voltage`

Der JSON-State enthält zusätzlich technische Werte wie `awake_seconds`, `firmware_version`, Sample-Anzahlen, rohe Akkuspannung, Sensormodell und I²C-Adresse.

Wenn Home Assistant Discovery aktiv ist, erzeugt der ESP passende Discovery-Topics unter `homeassistant/sensor/.../config`.

Home Assistant erhält folgende Entitäten:

- Temperatur
- Luftfeuchte und Taupunkt (nur SHT45)
- Akkuladung und Akkuspannung
- WLAN-Signalstärke
- Wachzeit pro Messzyklus

Die Discovery-Nachrichten werden retained veröffentlicht und bei jedem Messzyklus aktualisiert. Dadurch ersetzt eine neue Firmware auch fehlerhafte ältere Discovery-Daten automatisch.

## Laufzeit

Die Laufzeitprognose in der Webseite ist eine Näherung für den Akku und kann im Bereich `MQTT & Betrieb` kalibriert werden. Standardmäßig rechnet die Firmware mit 500 mAh Nennkapazität, 85 Prozent nutzbarer Kapazität, 140 mA Wachstrom, 2 Sekunden Wachzeit pro Messung und 0,26 mA Deep-Sleep-Strom. Die echte Wachzeit wird im MQTT-State als `awake_seconds` veröffentlicht und kann zur Feinabstimmung übernommen werden. Für mehrere Wochen Laufzeit solltest du mit größeren Intervallen arbeiten, z.B. 15 bis 60 Minuten, und den ESP im Batterie-Betrieb lassen.

## Versionierung

Die aktuelle Projektversion steht in `VERSION` und in `src/version.h`. Änderungen werden in `CHANGELOG.md` dokumentiert.

Neue öffentliche Versionen sollten zusätzlich als Git-Tag markiert werden:

```powershell
git tag -a v0.1.0 -m "Version 0.1.0"
git push origin v0.1.0
```

Die Firmware zeigt die Version in der Weboberfläche unter `Firmware` und `Zugriff / Geräteinformationen`. Außerdem wird sie im MQTT-State als `firmware_version` und in Home Assistant Discovery als `sw_version` veröffentlicht.

## Entwicklung und Tests

Der statische Projektvalidator prüft Home-Assistant-Discovery, MQTT-Templates, NVS-Schlüssel, Akku-Kennlinie, Webseiten-IDs, HTTP-Routen und den asynchronen WLAN-Scan:

```powershell
python tools\validate_firmware.py
```

Für Browser- und Layouttests kann die Weboberfläche mit simulierten Gerätedaten gestartet werden:

```powershell
python tools\preview_server.py
```

Danach sind Dashboard und Setup unter `http://127.0.0.1:8765/` beziehungsweise `http://127.0.0.1:8765/setup` erreichbar.
