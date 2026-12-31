#!/usr/bin/env python3
"""Require direct visibility of RC lifecycle/status helpers in every caller TU."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "trunk/user/rc/src"
HEADER = '#include "service_start_status.h"'
HEADER_SOURCE = (SRC / "service_start_status.h").read_text(encoding="utf-8")
STATUS_HELPERS = set(
    re.findall(r"\b(rc_service_[A-Za-z0-9_]+)\s*\(", HEADER_SOURCE)
)
if not STATUS_HELPERS:
    raise SystemExit("service_start_status.h exposes no recognized RC status helpers")

problems = []
for path in sorted(SRC.glob("*.c")):
    content = path.read_text(encoding="utf-8")
    referenced_helpers = {
        name for name in STATUS_HELPERS
        if re.search(r"\b" + re.escape(name) + r"\s*\(", content)
    }
    if not referenced_helpers:
        continue
    count = content.count(HEADER)
    if count != 1:
        problems.append(
            f"{path.relative_to(ROOT)}: uses {', '.join(sorted(referenced_helpers))} "
            f"and requires exactly one {HEADER} (found {count})"
        )

if problems:
    raise SystemExit("\n".join(problems))

print("service_start_status.h direct-include checks passed for all status-helper callers")
