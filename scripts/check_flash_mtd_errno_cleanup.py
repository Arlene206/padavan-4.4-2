#!/usr/bin/env python3
"""Check first-error preservation around the MTD metadata ioctl cleanup."""
from pathlib import Path
import re

SOURCE = Path("trunk/user/shared/src/flash_mtd.c").read_text(encoding="utf-8")
start = SOURCE.index("mtd_dev_open(")
brace = SOURCE.index("{", start)
depth = 0
end = None
for pos in range(brace, len(SOURCE)):
    if SOURCE[pos] == "{":
        depth += 1
    elif SOURCE[pos] == "}":
        depth -= 1
        if depth == 0:
            end = pos
            break
assert end is not None, "mtd_dev_open() body is unbalanced"
body = SOURCE[brace + 1:end]
match = re.search(
    r"errno = 0;\s*if\s*\(\s*ioctl\s*\(\s*(\w+)\s*,\s*MEMGETINFO\s*,\s*&\s*(\w+)\s*\)\s*<\s*0\s*\)\s*\{([^}]*)\}",
    body,
)
assert match, "MEMGETINFO ioctl must clear errno immediately before the call"
fd, info, failure = match.groups()
saved = failure.index("int saved_errno = errno;")
closed = failure.index(f"(void)close({fd});", saved)
restored = failure.index("errno = flash_mtd_errno_after_cleanup(saved_errno);", closed)
returned = failure.index("return -1;", restored)
assert saved < closed < restored < returned
assert f"&{info}" in body
assert '#include "flash_mtd_errno_policy.h"' in SOURCE
print("flash MTD MEMGETINFO errno-preservation source contract: PASS")
