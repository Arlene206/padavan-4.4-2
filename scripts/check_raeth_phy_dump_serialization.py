#!/usr/bin/env python3
"""Guard the RAETH PHY dump against interleaved page-select MDIO operations."""

from pathlib import Path


RAETH = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
RAETHER = (RAETH / "raether.c").read_text(encoding="utf-8")
SWITCH = (RAETH / "ra_switch.c").read_text(encoding="utf-8")
HEADER = (RAETH / "ra_switch.h").read_text(encoding="utf-8")
WORKFLOW = Path(".github/workflows/switch-cli-stability.yml").read_text(
    encoding="utf-8"
)


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    end = source.index("\n}", start)
    return source[start:end + 2]


dump = function_body(
    RAETHER,
    "int dump_phy_reg(int port_no, int from, int to, int is_local, int page_no)",
)
assert "port_no > 31" in dump and "page_no > 7" in dump
assert "(is_local != 0 && is_local != 1)" in dump
assert "from < 0 || to > 31 || from > to" in dump
assert "for (i = (u32)from; i <= (u32)to; i++)" in dump
assert "ra_switch_phy_read_page_reg_checked(" in dump
assert "mii_mgr_write(" not in dump and "mii_mgr_read(" not in dump
assert "if (status != 0)\n\t\t\treturn status;" in dump

public_read = function_body(
    SWITCH,
    "int ra_switch_phy_read_page_reg_checked(u8 port, u8 page, u8 reg,",
)
assert "tc_phy_read_page_reg_checked(port, page, reg, local, value)" in public_read

locked_read = function_body(
    SWITCH,
    "static int tc_phy_read_page_reg_checked(u8 port, u8 page, u8 reg,",
)
lock_at = locked_read.index("spin_lock_irqsave(&ra_switch_phy_page_lock")
page_read_at = locked_read.index("ra_switch_mdio_page_read(")
unlock_at = locked_read.index("spin_unlock_irqrestore(&ra_switch_phy_page_lock")
assert lock_at < page_read_at < unlock_at
assert "ra_switch_phy_read_page_reg_checked" in HEADER

policy_test = (RAETH / "tests/ra_switch_mdio_policy.c").read_text(
    encoding="utf-8"
)
assert "test_page_read_selects_global_and_local_bank" in policy_test
assert "test_page_select_failure_stops_second_access" in policy_test

filters = WORKFLOW.split("jobs:", 1)[0]
push, pull_request = filters.split("  pull_request:", 1)
for event, block in (("push", push), ("pull_request", pull_request)):
    assert block.count('"scripts/check_raeth_phy_dump_serialization.py"') == 1, event
assert "python3 scripts/check_raeth_phy_dump_serialization.py" in WORKFLOW

print("RAETH PHY dump reselects and reads each page register under the shared page lock: PASS")
