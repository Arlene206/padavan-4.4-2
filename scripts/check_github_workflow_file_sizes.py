#!/usr/bin/env python3
"""Fail early when a GitHub Actions workflow approaches GitHub's hard size cap."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
WORKFLOW_DIR = ROOT / ".github" / "workflows"
# GitHub documents a 500 KB maximum per workflow file. Keep 25 KiB of headroom
# so a workflow remains runnable while its checks and comments are extended.
MAX_WORKFLOW_BYTES = 475 * 1024


def main() -> int:
    workflows = sorted(
        path
        for pattern in ("*.yml", "*.yaml")
        for path in WORKFLOW_DIR.glob(pattern)
        if path.is_file()
    )
    oversized = []
    for path in workflows:
        size = path.stat().st_size
        if size > MAX_WORKFLOW_BYTES:
            oversized.append((path.relative_to(ROOT), size))
    if oversized:
        for path, size in oversized:
            print(
                f"{path}: {size} bytes exceeds the "
                f"{MAX_WORKFLOW_BYTES}-byte workflow safety budget",
                file=sys.stderr,
            )
        return 1

    print(
        f"Workflow size guard passed for {len(workflows)} files "
        f"(maximum {MAX_WORKFLOW_BYTES} bytes each)."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
