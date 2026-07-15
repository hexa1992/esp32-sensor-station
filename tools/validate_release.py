"""Validate generated release artifacts without third-party dependencies."""

from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / "dist"
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
PREFIX = f"esp32-sensor-station-{VERSION}"
LEGAL_FILES = {
    "LICENSE-MIT.txt": ROOT / "LICENSE",
    "LICENSE-CERN-OHL-P-2.0.txt": ROOT / "LICENSES" / "CERN-OHL-P-2.0.txt",
    "LICENSE-CC-BY-4.0.txt": ROOT / "LICENSES" / "CC-BY-4.0.txt",
    "LICENSE-LGPL-2.1-or-later.txt": ROOT / "LICENSES" / "LGPL-2.1-or-later.txt",
    "LICENSE-Apache-2.0.txt": ROOT / "LICENSES" / "Apache-2.0.txt",
    "LICENSING.md": ROOT / "LICENSING.md",
    "THIRD_PARTY_NOTICES.md": ROOT / "THIRD_PARTY_NOTICES.md",
}
EXPECTED = {
    f"{PREFIX}-ota.bin",
    f"{PREFIX}-factory.bin",
    f"{PREFIX}-bootloader.bin",
    f"{PREFIX}-partitions.bin",
    f"{PREFIX}-boot-app0.bin",
    "manifest.json",
    "build-info.json",
    "SHA256SUMS.txt",
    *LEGAL_FILES,
}


def fail(message: str) -> None:
    print(f"RELEASE VALIDATION FAILED: {message}")
    sys.exit(1)


missing = sorted(name for name in EXPECTED if not (DIST / name).is_file())
if missing:
    fail("Fehlende Dateien: " + ", ".join(missing))

manifest = json.loads((DIST / "manifest.json").read_text(encoding="utf-8"))
if manifest.get("version") != VERSION or manifest.get("name") != "ESP32 Sensor Station":
    fail("Manifest-Version oder Produktname ist falsch")
if manifest.get("new_install_prompt_erase") is not True:
    fail("Web-Installer bietet keine bewusste Löschentscheidung an")
builds = manifest.get("builds", [])
if len(builds) != 1 or builds[0].get("chipFamily") != "ESP32":
    fail("Manifest enthält nicht genau einen ESP32-Build")
parts = builds[0].get("parts", [])
expected_manifest_parts = [
    {"path": f"{PREFIX}-bootloader.bin", "offset": 0x1000},
    {"path": f"{PREFIX}-partitions.bin", "offset": 0x8000},
    {"path": f"{PREFIX}-boot-app0.bin", "offset": 0xE000},
    {"path": f"{PREFIX}-ota.bin", "offset": 0x10000},
]
if parts != expected_manifest_parts:
    fail("Manifest enthält nicht die vier erwarteten ESP32-Flash-Komponenten")

info = json.loads((DIST / "build-info.json").read_text(encoding="utf-8"))
ota = (DIST / f"{PREFIX}-ota.bin").read_bytes()
factory = (DIST / f"{PREFIX}-factory.bin").read_bytes()
if ota[:1] != b"\xe9" or factory[0x10000:0x10001] != b"\xe9":
    fail("ESP32-Imagekopf fehlt im OTA- oder Factory-Image")
if factory[0x10000 : 0x10000 + len(ota)] != ota:
    fail("Factory-Image enthält bei 0x10000 nicht das OTA-Image")
factory_parts = {
    f"{PREFIX}-bootloader.bin": 0x1000,
    f"{PREFIX}-partitions.bin": 0x8000,
    f"{PREFIX}-boot-app0.bin": 0xE000,
}
for name, offset in factory_parts.items():
    payload = (DIST / name).read_bytes()
    if factory[offset : offset + len(payload)] != payload:
        fail(f"Factory-Image enthält bei 0x{offset:x} nicht {name}")
if info.get("firmware_size") != len(ota):
    fail("Build-Metadaten enthalten eine falsche Firmwaregröße")
if info.get("ota_headroom") != 0x1E0000 - len(ota):
    fail("Build-Metadaten enthalten eine falsche OTA-Reserve")
if info.get("source_date_epoch") != int((ROOT / "SOURCE_DATE_EPOCH").read_text(encoding="ascii")):
    fail("Build-Metadaten enthalten einen falschen Quellzeitstempel")
expected_licenses = {
    "software": "MIT",
    "hardware": "CERN-OHL-P-2.0",
    "documentation": "CC-BY-4.0",
    "arduino_esp32": "LGPL-2.1-or-later",
    "platformio_espressif32": "Apache-2.0",
}
if info.get("licenses") != expected_licenses:
    fail("Build-Metadaten enthalten eine unvollständige Lizenzzuordnung")
for release_name, source_path in LEGAL_FILES.items():
    if (DIST / release_name).read_bytes() != source_path.read_bytes():
        fail(f"Lizenz- oder Hinweisdatei weicht von der Quelle ab: {release_name}")

checksum_pattern = re.compile(r"^([0-9a-f]{64})  (.+)$")
checksum_lines = (DIST / "SHA256SUMS.txt").read_text(encoding="ascii").splitlines()
checksums = {}
for line in checksum_lines:
    match = checksum_pattern.fullmatch(line)
    if not match:
        fail(f"Ungültige Prüfsummenzeile: {line}")
    checksums[match.group(2)] = match.group(1)
for name in sorted(EXPECTED - {"SHA256SUMS.txt"}):
    expected_digest = hashlib.sha256((DIST / name).read_bytes()).hexdigest()
    if checksums.get(name) != expected_digest:
        fail(f"SHA-256 stimmt nicht für {name}")

print(
    "RELEASE VALIDATION OK: "
    f"Version {VERSION}, {len(ota)} Byte OTA, {len(factory)} Byte Factory, "
    f"{info['ota_headroom']} Byte OTA-Reserve"
)
