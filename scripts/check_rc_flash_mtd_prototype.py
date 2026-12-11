#!/usr/bin/env python3
"""Keep rc.c's flash MTD call covered by the installed public prototype."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC_SOURCE = (ROOT / "trunk/user/rc/src/rc.c").read_text()
HEADER = (ROOT / "trunk/user/shared/src/flash_mtd.h").read_text()
RC_MAKEFILE = (ROOT / "trunk/user/rc/Makefile").read_text()
SHARED_MAKEFILE = (ROOT / "trunk/user/shared/src/Makefile").read_text()

assert "#include <flash_mtd.h>" in RC_SOURCE, (
    "rc.c must include the declaration for flash_mtd_read"
)
assert "#include <stddef.h>" in HEADER, (
    "flash_mtd.h must define size_t before using it"
)
assert (
    "extern int flash_mtd_read(const char *mtd_part, int offset, "
    "unsigned char *buf, size_t count);" in HEADER
), "flash_mtd.h must declare the implementation's exact flash_mtd_read signature"
assert "flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, 2)" in RC_SOURCE
assert "-I$(STAGING_DIR)/include/shared" in RC_MAKEFILE, (
    "the RC package must see the staged shared-library public headers"
)
assert "HEADERS := $(shell ls *.h)" in SHARED_MAKEFILE, (
    "flash_mtd.h must be installed with the shared-library public headers"
)

print("RC flash MTD public prototype visibility: PASS")
