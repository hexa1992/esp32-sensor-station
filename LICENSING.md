# Lizenzierung des Projekts

Copyright (c) 2026 hexa1992 and contributors

Dieses Repository verwendet bewusst getrennte Lizenzen für Software, Hardware-Unterlagen und Dokumentation. Die Zuordnung gilt auch dann, wenn eine einzelne Datei keinen eigenen Lizenzkopf enthält. Maschinenlesbar ist dieselbe Zuordnung in [`.reuse/dep5`](.reuse/dep5) hinterlegt.

## Software – MIT

Die Firmware, die eingebettete Weboberfläche, Build- und Testwerkzeuge, CI-Konfigurationen, maschinenlesbare Schemas sowie importierbare Integrationsbeispiele stehen unter der [MIT-Lizenz](LICENSE).

Dazu gehören insbesondere:

- `src/`, `tools/`, `tests/`, `web-installer/` und `.github/`
- `platformio.ini`, `partitions_ota.csv`, `VERSION` und `SOURCE_DATE_EPOCH`
- JSON-Schemas unter `docs/mqtt/`
- YAML- und JSON-Beispiele unter `examples/`

## Hardware – CERN-OHL-P-2.0

Stücklisten, CAD-Modelle, 3D-Druckdateien und andere bearbeitbare oder exportierte Hardware-Konstruktionsdaten unter `hardware/` stehen unter der [CERN Open Hardware Licence Version 2 – Permissive](LICENSES/CERN-OHL-P-2.0.txt).

Ausgenommen davon sind die dort abgelegten beschreibenden Markdown-Dateien und Bilder; diese stehen wie die übrige Dokumentation unter CC BY 4.0.

## Dokumentation und Medien – CC BY 4.0

Die beschreibenden Markdown-Dokumente, Screenshots und Fotos stehen unter [Creative Commons Attribution 4.0 International](LICENSES/CC-BY-4.0.txt).

Dazu gehören insbesondere:

- `README.md`, `CHANGELOG.md` und die Markdown-Dateien unter `docs/`
- die `README.md`-Dateien und Bilder unter `examples/`
- `hardware/enclosure/README.md` und `hardware/enclosure/images/`

Bei einer Weitergabe genügt als Namensnennung beispielsweise:

> ESP32 Sensor Station by hexa1992 and contributors, licensed under CC BY 4.0, https://github.com/hexa1992/esp32-sensor-station

Änderungen an Dokumenten oder Medien müssen als solche kenntlich gemacht werden.

Die Lizenzfreigaben gelten nur für Material, an dem hexa1992 beziehungsweise die jeweiligen Beitragenden die erforderlichen Rechte besitzen. Namen, Marken und in Screenshots erkennbare Inhalte Dritter bleiben den jeweiligen Rechteinhabern zugeordnet.

## Fremdkomponenten

Die Projektlizenzen ändern keine Rechte an eingebundenen Fremdkomponenten. Hinweise zu Framework, SDK und Build-Plattform stehen in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md); die zugehörigen Lizenztexte liegen unter [`LICENSES/`](LICENSES/). Release-Pakete enthalten diese Hinweise und Lizenztexte ebenfalls. Die für ein konkretes Firmwarepaket geltenden Lizenzkennungen sind zusätzlich in dessen `build-info.json` maschinenlesbar hinterlegt.
