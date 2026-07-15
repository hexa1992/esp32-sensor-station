"""Use a stable source timestamp for reproducible firmware builds."""

from __future__ import annotations

import os
import subprocess
from pathlib import Path


Import("env")

ROOT = Path(env.subst("$PROJECT_DIR"))


def git_commit_epoch() -> str:
    configured = os.environ.get("SOURCE_DATE_EPOCH", "").strip()
    if configured.isdigit() and int(configured) > 0:
        return configured

    timestamp_file = ROOT / "SOURCE_DATE_EPOCH"
    if timestamp_file.is_file():
        tracked = timestamp_file.read_text(encoding="ascii").strip()
        if tracked.isdigit() and int(tracked) > 0:
            return tracked

    result = subprocess.run(
        ["git", "log", "-1", "--format=%ct"],
        cwd=ROOT,
        check=False,
        capture_output=True,
        text=True,
    )
    detected = result.stdout.strip()
    if result.returncode == 0 and detected.isdigit():
        return detected

    # A deterministic fallback is preferable to the current wall-clock time.
    return "0"


source_date_epoch = git_commit_epoch()
os.environ["SOURCE_DATE_EPOCH"] = source_date_epoch
env["ENV"]["SOURCE_DATE_EPOCH"] = source_date_epoch
print(f"Reproducible build epoch: {source_date_epoch}")
