#!/usr/bin/env python3
"""Guard RTL8367C SVLAN setter loops against one-past-end array reads."""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
SOURCE_PATH = ROOT / "trunk/linux-4.4.x/drivers/net/ethernet/raeth/rtl8367c/rtl8367c_asicdrv_svlan.c"
HEADER_PATH = ROOT / "trunk/linux-4.4.x/drivers/net/ethernet/raeth/rtl8367c/include/rtl8367c_asicdrv_svlan.h"


def fail(message: str) -> None:
    print(f"RTL8367C SVLAN bounds regression: FAIL: {message}", file=sys.stderr)
    raise SystemExit(1)


def function_body(source: str, name: str) -> str:
    signature = re.search(
        r"\bret_t\s+" + re.escape(name) + r"\s*\([^;]*?\)\s*\{",
        source,
        re.DOTALL,
    )
    if not signature:
        fail(f"missing function {name}")
    opening = source.find("{", signature.start(), signature.end())
    depth = 0
    for pos in range(opening, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1 : pos]
    fail(f"unterminated function {name}")
    return ""


def macro_value(header: str, name: str) -> int:
    match = re.search(
        r"^\s*#define\s+" + re.escape(name) + r"\s+(\d+)\s*$",
        header,
        re.MULTILINE,
    )
    if not match:
        fail(f"missing numeric definition for {name}")
    value = int(match.group(1))
    if value <= 0:
        fail(f"{name} must be positive")
    return value


def check_setter(source: str, header: str, function: str, array: str,
                 length_macro: str, base_macro: str, expected_length: int) -> None:
    length = macro_value(header, length_macro)
    if length != expected_length:
        fail(f"{length_macro} changed from the reviewed {expected_length}-word layout")
    body = function_body(source, function)
    compact = re.sub(r"\s+", "", body)
    if f"rtk_uint16{array}[{length_macro}];" not in compact:
        fail(f"{function} array no longer matches {length_macro}")
    if f"for(i=0;i<{length_macro};i++)" not in compact:
        fail(f"{function} loop must be bounded by {length_macro}")
    expected_write = (
        f"rtl8367c_setAsicReg({base_macro}(index)+i,{array}[i])"
    )
    if expected_write not in compact:
        fail(f"{function} must write only {array}[i] within the bounded loop")
    if "accessPtr" in body or "regData" in body:
        fail(f"{function} must not post-increment a pointer beyond its final array element")
    if "returnRT_ERR_OK;" not in compact:
        fail(f"{function} must return success after all bounded writes")


def main() -> int:
    source = SOURCE_PATH.read_text(encoding="utf-8")
    header = HEADER_PATH.read_text(encoding="latin-1")
    check_setter(
        source, header,
        "rtl8367c_setAsicSvlanMC2SConf",
        "smiSvlanMC2S",
        "RTL8367C_SVLAN_MC2S_LEN",
        "RTL8367C_SVLAN_MCAST2S_ENTRY_BASE_REG",
        5,
    )
    check_setter(
        source, header,
        "rtl8367c_setAsicSvlanSP2CConf",
        "smiSvlanSP2C",
        "RTL8367C_SVLAN_SP2C_LEN",
        "RTL8367C_SVLAN_S2C_ENTRY_BASE_REG",
        2,
    )
    print("RTL8367C SVLAN bounded setter regression: PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
