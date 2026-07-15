# Release-Prozess

Der Release-Prozess trennt Entwicklung, automatischen Build, kontrollierte Veröffentlichung und Web-Installer. Ein Versions-Tag veröffentlicht nicht sofort ungeprüfte Dateien, sondern erzeugt zunächst einen GitHub-Release-Entwurf.

## Automatisch erzeugte Dateien

| Datei | Zweck |
|---|---|
| `esp32-sensor-station-<version>-factory.bin` | vollständige Erstinstallation bei Offset `0x0` |
| `esp32-sensor-station-<version>-ota.bin` | Update über die Gerätewebseite |
| `*-bootloader.bin` | Bootloader für Diagnose und manuelle Mehrdatei-Installation |
| `*-partitions.bin` | OTA-Partitionstabelle |
| `*-boot-app0.bin` | initiale OTA-Auswahldaten |
| `manifest.json` | ESP-Web-Tools-Manifest |
| `build-info.json` | maschinenlesbare Board-, Größen- und Offsetdaten |
| `SHA256SUMS.txt` | SHA-256-Prüfsummen aller übrigen Release-Dateien |
| `LICENSE-*.txt` | Projekt- und Fremdlizenztexte für die ausgelieferten Bestandteile |
| `LICENSING.md` | genaue Zuordnung der Projektdateien zu MIT, CERN-OHL-P-2.0 und CC BY 4.0 |
| `THIRD_PARTY_NOTICES.md` | Framework-, SDK- und Build-Abhängigkeiten mit Quellverweisen |

`pio run` erzeugt diese Dateien lokal unter `dist/`. Der Ordner ist absichtlich nicht versioniert.

## Vorbereitung

1. Gewünschte Version in `VERSION` und `src/version.h` eintragen.
2. `SOURCE_DATE_EPOCH` auf einen festen positiven Unix-Zeitstempel für diesen Quellstand aktualisieren. Derselbe Wert muss für alle Neubauten desselben Releases erhalten bleiben.
3. Passenden Abschnitt in `CHANGELOG.md` vervollständigen.
4. Validator und vollständigen Build ausführen:

   ```powershell
   python tools\validate_firmware.py
   pio run --target clean
   pio run
   python tools\validate_release.py
   ```

5. `dist/build-info.json`, Firmwaregröße, OTA-Reserve sowie Lizenzzuordnung kontrollieren.
6. Factory-Installation auf einem leeren Testgerät und OTA-Update auf einem eingerichteten Testgerät durchführen.
7. Home-Assistant-Gerät, Entitäten, MQTT-State und Konfigurationserhalt prüfen.

## GitHub-Ablauf

1. Änderungen committen und `main` vollständig durch **Firmware CI** prüfen lassen.
2. Einen annotierten Tag passend zu `VERSION` erstellen, beispielsweise `v0.5.0`.
3. Tag pushen. **Prepare firmware release** prüft Tag und Version, baut erneut und erzeugt einen Release-Entwurf mit allen Artefakten.
4. Im Entwurf Release Notes, Dateiliste und `SHA256SUMS.txt` prüfen.
5. Entwurf manuell veröffentlichen.
6. Das Ereignis `release: published` startet **Publish web installer**. Dieser baut denselben Tag erneut und veröffentlicht Installer, Manifest und Factory-Image gemeinsam über GitHub Pages.
7. Web-Installer auf einem leeren Testgerät abschließend prüfen.

GitHub Pages muss im Repository einmalig unter **Settings → Pages → Source: GitHub Actions** aktiviert werden.

## Sicherheitsregeln

- Keine Firmwaredateien manuell an einen Release anhängen, ohne `tools/validate_release.py` und passende Prüfsummen auszuführen.
- Das Release-Manifest muss relativ auf Bootloader, Partitionstabelle, OTA-Startdaten und OTA-Firmware desselben Builds zeigen; der NVS-Bereich darf nur durch die ausdrückliche Löschoption verändert werden.
- Der Tag muss exakt `v` plus dem Inhalt von `VERSION` entsprechen.
- Die Lizenztexte und `THIRD_PARTY_NOTICES.md` müssen im Release enthalten und von `SHA256SUMS.txt` abgedeckt sein.
- Release-Entwurf erst veröffentlichen, wenn USB-Erstinstallation, OTA und Home-Assistant-Wiederanbindung bestanden sind.
- Bei einem fehlerhaften Release eine neue Patchversion erzeugen; veröffentlichte Binärdateien nicht stillschweigend austauschen.
