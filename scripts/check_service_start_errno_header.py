#!/usr/bin/env python3
"""Require direct visibility of the RC lifecycle errno helper in every caller TU."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
HEADER = '#include "service_start_status.h"'

problems = []
for path in sorted(SRC.glob("*.c")):
    content = path.read_text(encoding="utf-8")
    if "rc_service_lifecycle_restore_errno(" not in content:
        continue
    count = content.count(HEADER)
    if count != 1:
        problems.append(
            f"{path.relative_to(ROOT)}: requires exactly one {HEADER} "
            f"(found {count})"
        )

if problems:
    raise SystemExit("\n".join(problems))

print("service_start_status.h direct-include checks passed")
