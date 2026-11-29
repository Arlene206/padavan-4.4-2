#!/usr/bin/env python3
"""Check that get_eeprom_params never treats a partial MTD read as complete."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/common_ex.c"
POLICY = ROOT / "trunk/user/rc/src/eeprom_mtd_read_policy.h"
MTD_SOURCE = ROOT / "trunk/user/shared/src/flash_mtd.c"
MTD_POLICY = ROOT / "trunk/user/shared/src/flash_mtd_read_status_policy.h"
MTD_TEST = ROOT / "trunk/user/shared/src/tests/flash_mtd_read_status_policy.c"


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    body = function_body(source, "get_eeprom_params(void)")
    policy = POLICY.read_text(encoding="utf-8")
    mtd_source = MTD_SOURCE.read_text(encoding="utf-8")
    mtd_policy = MTD_POLICY.read_text(encoding="utf-8")
    mtd_test = MTD_TEST.read_text(encoding="utf-8")

    assert '#include "eeprom_mtd_read_policy.h"' in source
    assert "return read_status == 0;" in policy

    # Ignore the intentionally disabled boot-version block; all live MTD reads
    # in this function must use the exact-zero completion predicate.
    live_body = re.sub(r"#if 0.*?#endif", "", body, flags=re.DOTALL)
    assert live_body.count("flash_mtd_read(") == 11
    assert live_body.count("eeprom_mtd_read_complete(i_ret)") == 13
    assert "i_ret >= 0" not in live_body
    assert "i_ret < 0" not in live_body

    # The two radio MACs, wired LAN/WAN addresses and optional factory repair
    # writes may only consume or persist bytes from complete reads.
    assert live_body.count(
        "if (eeprom_mtd_read_complete(i_ret) && !(buffer[0] & 0x01))"
    ) == 2
    assert "if (!eeprom_mtd_read_complete(i_ret) || (buffer[0] & 0x01)) {" in live_body
    assert "if (!eeprom_mtd_read_complete(i_ret) || (buffer[0] & 0x01)" in live_body
    assert live_body.count("if (eeprom_mtd_read_complete(i_ret))") == 2

    # Short factory/header reads use conservative fallbacks. Unreadable TXBF
    # calibration must remain disabled instead of trusting zeroed bytes.
    assert live_body.count("if (!eeprom_mtd_read_complete(i_ret))") == 7
    assert live_body.count(
        "count_0xff = 33; /* Unknown EEPROM data must not enable TXBF. */"
    ) == 2

    mtd_read = function_body(mtd_source, "flash_mtd_read(const char *mtd_part")
    assert '#include "flash_mtd_read_status_policy.h"' in mtd_source
    assert "flash_mtd_read_seek_status((long)lseek(fd, offset, SEEK_SET))" in mtd_read
    assert "flash_mtd_read_length_status((long)r_len, count)" in mtd_read
    assert "ret = 3;" not in mtd_read and "ret = 1;" not in mtd_read
    assert "FLASH_MTD_READ_STATUS_SEEK = -5" in mtd_policy
    assert "FLASH_MTD_READ_STATUS_SHORT = -6" in mtd_policy
    assert "return FLASH_MTD_READ_STATUS_INVALID;" in mtd_read
    assert "return FLASH_MTD_READ_STATUS_OPEN;" in mtd_read
    assert "ret = FLASH_MTD_READ_STATUS_RANGE;" in mtd_read
    assert "flash_mtd_read_length_status(32L, 33)" in mtd_test
    assert "flash_mtd_read_seek_status(-1L)" in mtd_test

    # Both workflow triggers must run the same source and regression checks.
    workflow = (ROOT / ".github/workflows/eeprom-mtd-read-policy.yml").read_text()
    push_paths, pull_paths = workflow.split("  pull_request:", 1)
    pull_paths = pull_paths.split("\\npermissions:", 1)[0]
    for path in ("trunk/user/shared/src/flash_mtd.c",
                 "trunk/user/shared/src/flash_mtd_read_status_policy.h",
                 "trunk/user/shared/src/tests/flash_mtd_read_status_policy.c"):
        assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
    assert "Compile and run shared MTD read result regression" in workflow

    print("shared MTD negative-only read status and EEPROM exact-read contracts: PASS")


if __name__ == "__main__":
    main()
