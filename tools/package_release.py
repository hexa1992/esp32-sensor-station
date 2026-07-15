"""Create deterministic release and web-installer artifacts after a build."""

from __future__ import annotations

import hashlib
import json
from pathlib import Path


Import("env")

ROOT = Path(env.subst("$PROJECT_DIR"))
DIST = ROOT / "dist"
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
PROJECT_NAME = "esp32-sensor-station"
FLASH_SIZE = 4 * 1024 * 1024
OTA_SLOT_SIZE = 0x1E0000
OFFSETS = {
    "bootloader": 0x1000,
    "partitions": 0x8000,
    "boot_app0": 0xE000,
    "firmware": 0x10000,
}
RELEASE_LEGAL_FILES = {
    "LICENSE-MIT.txt": ROOT / "LICENSE",
    "LICENSE-CERN-OHL-P-2.0.txt": ROOT / "LICENSES" / "CERN-OHL-P-2.0.txt",
    "LICENSE-CC-BY-4.0.txt": ROOT / "LICENSES" / "CC-BY-4.0.txt",
    "LICENSE-LGPL-2.1-or-later.txt": ROOT / "LICENSES" / "LGPL-2.1-or-later.txt",
    "LICENSE-Apache-2.0.txt": ROOT / "LICENSES" / "Apache-2.0.txt",
    "LICENSING.md": ROOT / "LICENSING.md",
    "THIRD_PARTY_NOTICES.md": ROOT / "THIRD_PARTY_NOTICES.md",
}
RELEASE_INPUT_FILES = {
    ROOT / "VERSION",
    ROOT / "SOURCE_DATE_EPOCH",
    ROOT / "partitions_ota.csv",
    ROOT / "tools" / "package_release.py",
    *RELEASE_LEGAL_FILES.values(),
}


def write_if_changed(path: Path, payload: bytes) -> None:
    if not path.exists() or path.read_bytes() != payload:
        path.write_bytes(payload)


def merge_factory_image(parts: list[tuple[int, bytes]]) -> bytes:
    image = bytearray()
    previous_end = 0
    for offset, payload in sorted(parts):
        if offset < previous_end:
            raise RuntimeError(f"Release-Image überlappt bei 0x{offset:x}")
        if len(image) < offset:
            image.extend(b"\xff" * (offset - len(image)))
        image.extend(payload)
        previous_end = offset + len(payload)
    return bytes(image)


def package_release(source, target, env) -> None:
    build_dir = Path(env.subst("$BUILD_DIR"))
    framework_dir = Path(
        env.PioPlatform().get_package_dir("framework-arduinoespressif32")
    )
    sources = {
        "bootloader": build_dir / "bootloader.bin",
        "partitions": build_dir / "partitions.bin",
        "boot_app0": framework_dir / "tools" / "partitions" / "boot_app0.bin",
        "firmware": build_dir / "firmware.bin",
    }
    missing = [str(path) for path in sources.values() if not path.is_file()]
    if missing:
        raise RuntimeError("Release-Datei fehlt: " + ", ".join(missing))

    payloads = {name: path.read_bytes() for name, path in sources.items()}
    if payloads["bootloader"][:1] != b"\xe9":
        raise RuntimeError("Bootloader besitzt keinen gültigen ESP32-Imagekopf")
    if payloads["firmware"][:1] != b"\xe9":
        raise RuntimeError("Firmware besitzt keinen gültigen ESP32-Imagekopf")
    if OFFSETS["partitions"] + len(payloads["partitions"]) > 0x9000:
        raise RuntimeError("Partitionstabelle überschreitet den reservierten Bereich")
    if OFFSETS["boot_app0"] + len(payloads["boot_app0"]) > OFFSETS["firmware"]:
        raise RuntimeError("OTA-Bootdaten überschreiten den reservierten Bereich")

    DIST.mkdir(parents=True, exist_ok=True)
    for old_file in DIST.iterdir():
        if old_file.is_file():
            old_file.unlink()

    missing_legal_files = [
        str(path) for path in RELEASE_LEGAL_FILES.values() if not path.is_file()
    ]
    if missing_legal_files:
        raise RuntimeError(
            "Lizenz- oder Hinweisdatei fehlt: " + ", ".join(missing_legal_files)
        )
    for release_name, source_path in RELEASE_LEGAL_FILES.items():
        write_if_changed(DIST / release_name, source_path.read_bytes())

    artifact_names = {
        "ota": f"{PROJECT_NAME}-{VERSION}-ota.bin",
        "factory": f"{PROJECT_NAME}-{VERSION}-factory.bin",
        "bootloader": f"{PROJECT_NAME}-{VERSION}-bootloader.bin",
        "partitions": f"{PROJECT_NAME}-{VERSION}-partitions.bin",
        "boot_app0": f"{PROJECT_NAME}-{VERSION}-boot-app0.bin",
    }
    write_if_changed(DIST / artifact_names["ota"], payloads["firmware"])
    for key in ("bootloader", "partitions", "boot_app0"):
        write_if_changed(DIST / artifact_names[key], payloads[key])

    factory_image = merge_factory_image(
        [(OFFSETS[name], payloads[name]) for name in OFFSETS]
    )
    if len(factory_image) > FLASH_SIZE:
        raise RuntimeError("Factory-Image ist größer als der 4-MiB-Flash")
    write_if_changed(DIST / artifact_names["factory"], factory_image)

    manifest = {
        "name": "ESP32 Sensor Station",
        "version": VERSION,
        "new_install_prompt_erase": True,
        "builds": [
            {
                "chipFamily": "ESP32",
                "parts": [
                    {"path": artifact_names["bootloader"], "offset": OFFSETS["bootloader"]},
                    {"path": artifact_names["partitions"], "offset": OFFSETS["partitions"]},
                    {"path": artifact_names["boot_app0"], "offset": OFFSETS["boot_app0"]},
                    {"path": artifact_names["ota"], "offset": OFFSETS["firmware"]},
                ],
            }
        ],
    }
    write_if_changed(
        DIST / "manifest.json",
        (json.dumps(manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8"),
    )

    build_info = {
        "schema_version": 1,
        "project": PROJECT_NAME,
        "version": VERSION,
        "source_date_epoch": int((ROOT / "SOURCE_DATE_EPOCH").read_text(encoding="ascii").strip()),
        "environment": "featheresp32",
        "board": "Adafruit ESP32 Feather HUZZAH32",
        "chip_family": "ESP32",
        "flash_size": FLASH_SIZE,
        "ota_slot_size": OTA_SLOT_SIZE,
        "firmware_size": len(payloads["firmware"]),
        "ota_headroom": OTA_SLOT_SIZE - len(payloads["firmware"]),
        "platform": "platformio/espressif32@6.13.0",
        "platformio_core": "6.1.19",
        "framework": "framework-arduinoespressif32@3.20017.241212+sha.dcc1105b",
        "toolchain": "toolchain-xtensa-esp32@8.4.0+2021r2-patch5",
        "licenses": {
            "software": "MIT",
            "hardware": "CERN-OHL-P-2.0",
            "documentation": "CC-BY-4.0",
            "arduino_esp32": "LGPL-2.1-or-later",
            "platformio_espressif32": "Apache-2.0",
        },
        "offsets": OFFSETS,
        "artifacts": artifact_names,
    }
    write_if_changed(
        DIST / "build-info.json",
        (json.dumps(build_info, ensure_ascii=False, indent=2) + "\n").encode("utf-8"),
    )

    checksum_lines = []
    for path in sorted(DIST.iterdir(), key=lambda item: item.name):
        if path.is_file() and path.name != "SHA256SUMS.txt":
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            checksum_lines.append(f"{digest}  {path.name}")
    write_if_changed(
        DIST / "SHA256SUMS.txt",
        ("\n".join(checksum_lines) + "\n").encode("ascii"),
    )
    print(
        f"Release package: {artifact_names['factory']} ({len(factory_image)} bytes), "
        f"{artifact_names['ota']} ({len(payloads['firmware'])} bytes)"
    )


release_target = "$BUILD_DIR/${PROGNAME}.bin"
env.Depends(release_target, [str(path) for path in sorted(RELEASE_INPUT_FILES)])
env.AddPostAction(release_target, package_release)
