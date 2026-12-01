#!/usr/bin/env python3
"""Guard the RT3352 MII config generator against legacy mode-read fallback."""

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/ralink.c"
POLICY = ROOT / "trunk/user/rc/src/ralink_config_mode_policy.h"
TEST = ROOT / "trunk/user/rc/src/tests/ralink_config_mode_policy.c"


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    opening = source.find("{", start)
    if opening < 0:
        raise AssertionError("missing function body: " + signature)

    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError("unterminated function: " + signature)


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")
    generator = function_body(
        source,
        "gen_ralink_config(int is_soc_ap, int is_aband, int disable_autoscan)",
    )

    mode_read = "ap_mode_status = get_ap_mode_status(&is_ap_mode);"
    mode_resolve = "ralink_config_mii_vlan_enabled_status("
    mode_error = "if (ap_mode_status != 0)"
    open_config = "ralink_config_open_atomic(dat_file"
    sku_update = "symlink_sku_file("
    vlan_gate = "if (mii_vlan_enabled)"

    assert "get_ap_mode()" not in generator, "legacy AP fallback remains in config generator"
    assert mode_read in generator and mode_resolve in generator
    assert mode_error in generator and vlan_gate in generator
    assert generator.index(mode_read) < generator.index(mode_resolve)
    assert generator.index(mode_resolve) < generator.index(mode_error)
    assert generator.index(mode_error) < generator.index(open_config)
    assert generator.index(mode_error) < generator.index(sku_update)
    assert generator.index(mode_error) < generator.index(vlan_gate)
    assert "return mode_status;" in policy
    assert "test_unknown_mode_fails_closed_and_clears_output" in test
    assert "test_router_mode_enables_mii_vlan" in test
    assert "test_ap_mode_omits_mii_router_vlan" in test


if __name__ == "__main__":
    main()
