#!/usr/bin/env python3
"""Check that get_eeprom_params never treats a partial MTD read as complete."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/common_ex.c"
POLICY = ROOT / "trunk/user/rc/src/eeprom_mtd_read_policy.h"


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

    print("get_eeprom_params exact-length MTD read contract: PASS")


if __name__ == "__main__":
    main()
