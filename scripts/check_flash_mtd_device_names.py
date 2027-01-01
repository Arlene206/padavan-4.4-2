#!/usr/bin/env python3
"""Keep MTD device/path buffers large enough for every signed int index."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/shared/src/flash_mtd.c").read_text()
POLICY = (ROOT / "trunk/user/shared/src/flash_mtd_device_name_policy.h").read_text()
TEST = (ROOT / "trunk/user/shared/src/tests/flash_mtd_device_name_policy.c").read_text()

assert '#include "flash_mtd_device_name_policy.h"' in SOURCE
assert "char dev[FLASH_MTD_DEVICE_NAME_SIZE];" in SOURCE
assert "char mtd_dev[FLASH_MTD_DEVICE_PATH_SIZE];" in SOURCE
assert "sizeof(int) * CHAR_BIT" in POLICY
assert "FLASH_MTD_DEVICE_PATH_SIZE" in TEST
assert "FLASH_MTD_DEVICE_NAME_SIZE" in TEST
for marker in ("check_index_format(INT_MAX)", "check_index_format(INT_MIN)",
               "check_index_format(0)"):
    assert marker in TEST

print("flash MTD device-name capacity contract: PASS")
