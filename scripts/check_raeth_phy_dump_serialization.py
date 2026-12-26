#!/usr/bin/env python3
"""Guard the RAETH PHY dump against interleaved page-select MDIO operations."""

from pathlib import Path


RAETH = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
RAETHER = (RAETH / "raether.c").read_text(encoding="utf-8")
SWITCH = (RAETH / "ra_switch.c").read_text(encoding="utf-8")
HEADER = (RAETH / "ra_switch.h").read_text(encoding="utf-8")
RAETHER_HEADER = (RAETH / "raether.h").read_text(encoding="utf-8")
MDIO_SOURCE = (RAETH / "mii_mgr.c").read_text(encoding="utf-8")
PAGE_POLICY = (RAETH / "mii_mgr_page_policy.h").read_text(encoding="utf-8")
PAGE_TEST = (RAETH / "tests/mii_mgr_page_policy.c").read_text(encoding="utf-8")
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
read_page_lock = locked_read.index("spin_lock_irqsave(&ra_switch_phy_page_lock")
read_page_api = locked_read.index("mii_mgr_read_page(")
read_page_unlock = locked_read.index("spin_unlock_irqrestore(&ra_switch_phy_page_lock")
assert read_page_lock < read_page_api < read_page_unlock

locked_write = function_body(
    SWITCH,
    "static int tc_phy_write_page_reg_checked(u8 port, u8 page, u8 reg,",
)
write_page_lock = locked_write.index("spin_lock_irqsave(&ra_switch_phy_page_lock")
write_page_api = locked_write.index("mii_mgr_write_page(")
write_page_unlock = locked_write.index("spin_unlock_irqrestore(&ra_switch_phy_page_lock")
assert write_page_lock < write_page_api < write_page_unlock
assert "ra_switch_phy_read_page_reg_checked" in HEADER

for name, signature, operation in (
    ("read", "u32 mii_mgr_read_page(", "mii_mgr_page_read_locked("),
    ("write", "u32 mii_mgr_write_page(", "mii_mgr_page_write_locked("),
):
    body = function_body(MDIO_SOURCE, signature)
    lock_at = body.index("spin_lock_irqsave(&ei_local->mdio_lock")
    page_at = body.index(operation)
    unlock_at = body.index("spin_unlock_irqrestore(&ei_local->mdio_lock")
    assert lock_at < page_at < unlock_at, name
    assert "mii_mgr_page_bus_" in body, name

assert "mii_mgr_read_page(" in RAETHER_HEADER
assert "mii_mgr_write_page(" in RAETHER_HEADER
assert "phy_addr == 31U" not in PAGE_POLICY
assert "page > 7U" in PAGE_POLICY and "local > 1U" in PAGE_POLICY
assert "test_phy_31_is_preserved_for_legacy_indirect_dispatch" in PAGE_TEST
for signature, operation in (
    ("static unsigned int\nmii_mgr_page_bus_read(", "mii_mgr_indirect_read("),
    ("static unsigned int\nmii_mgr_page_bus_write(", "mii_mgr_indirect_write("),
):
    body = function_body(MDIO_SOURCE, signature)
    assert "page_context->use_indirect" in body and operation in body
for signature in ("u32 mii_mgr_read_page(", "u32 mii_mgr_write_page("):
    body = function_body(MDIO_SOURCE, signature)
    assert "phy_addr == 31U" in body
    assert "GE1_RGMII_FORCE_1000" in body
    assert "GE1_TRGMII_FORCE_2000" in body
    assert "GE1_TRGMII_FORCE_2600" in body
    assert "set_an_polling(0)" in body and "set_an_polling(1)" in body
assert "write(context, phy_addr, 31U, page_select) != 1U" in PAGE_POLICY
assert "read(context, phy_addr, phy_register, &sample) != 1U" in PAGE_POLICY
assert "test_failed_page_select_stops_read_and_clears_output" in PAGE_TEST
assert "test_write_failures_stop_later_transactions" in PAGE_TEST

filters = WORKFLOW.split("jobs:", 1)[0]
push, pull_request = filters.split("  pull_request:", 1)
for event, block in (("push", push), ("pull_request", pull_request)):
    assert block.count('"scripts/check_raeth_phy_dump_serialization.py"') == 1, event
    assert block.count('"trunk/linux-4.4.x/drivers/net/ethernet/raeth/mii_mgr_page_policy.h"') == 1, event
    assert block.count('"trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/mii_mgr_page_policy.c"') == 1, event
assert "python3 scripts/check_raeth_phy_dump_serialization.py" in WORKFLOW
assert '"$RAETH/tests/mii_mgr_page_policy.c"' in WORKFLOW

print("RAETH PHY dump and all MDIO clients share one atomic page-select/read transaction: PASS")
