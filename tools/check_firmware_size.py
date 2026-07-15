"""Report OTA headroom and preserve compatibility with legacy partitions."""

from pathlib import Path


Import("env")

LEGACY_OTA_SLOT_SIZE = 0x140000
CURRENT_OTA_SLOT_SIZE = 0x1E0000
MINIMUM_LEGACY_RESERVE = 128 * 1024


def check_firmware_size(source, target, env):
    firmware_path = Path(str(target[0]))
    firmware_size = firmware_path.stat().st_size
    legacy_reserve = LEGACY_OTA_SLOT_SIZE - firmware_size
    current_reserve = CURRENT_OTA_SLOT_SIZE - firmware_size
    print(
        "OTA size check: "
        f"{firmware_size} bytes, legacy reserve {legacy_reserve} bytes, "
        f"current reserve {current_reserve} bytes"
    )
    if legacy_reserve < 0:
        raise RuntimeError(
            "Firmware exceeds the legacy 0x140000-byte OTA slot. "
            "Existing installations could no longer update wirelessly."
        )
    if legacy_reserve < MINIMUM_LEGACY_RESERVE:
        print(
            "Warning: legacy OTA reserve is below 128 KiB; "
            "reduce firmware size before adding more features."
        )


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", check_firmware_size)
