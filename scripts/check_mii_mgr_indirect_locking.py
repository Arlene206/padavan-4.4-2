#!/usr/bin/env python3
"""Bind indirect RAETH MMD operations to one uninterrupted MDIO lock."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RAETH = ROOT / "trunk/linux-4.4.x/drivers/net/ethernet/raeth"
SOURCE = (RAETH / "mii_mgr.c").read_text()
RAETHER_SOURCE = (RAETH / "raether.c").read_text()
POLICY = (RAETH / "mii_mgr_indirect_policy.h").read_text()
TEST = (RAETH / "tests/mii_mgr_indirect_policy.c").read_text()
SWITCH_MDIO_TEST = (RAETH / "tests/ra_switch_mdio_policy.c").read_text()
TIMEOUT_POLICY = (RAETH / "mii_mgr_timeout_policy.h").read_text()
TIMEOUT_TEST = (RAETH / "tests/mii_mgr_timeout_policy.c").read_text()
PHY_ADDRESS_POLICY = (RAETH / "mii_mgr_phy_address_policy.h").read_text()
PHY_ADDRESS_TEST = (RAETH / "tests/mii_mgr_phy_address_policy.c").read_text()
WORKFLOW = (ROOT / ".github/workflows/switch-cli-stability.yml").read_text()


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


assert '#include "mii_mgr_indirect_policy.h"' in SOURCE
assert "#define MDIO_BUSY_BIT" in TIMEOUT_POLICY
assert "(1U << 31)" in TIMEOUT_POLICY
assert SOURCE.count("MDIO_BUSY_BIT") == 21
assert "1 << 31" not in SOURCE and "0x1 << 31" not in SOURCE
assert "test_mdio_busy_bit_is_unsigned_32_bit_mask" in TIMEOUT_TEST
assert "test_mdio_busy_bit_is_unsigned_32_bit_mask();" in TIMEOUT_TEST

read_locked = function_body(SOURCE, "static u32 __mii_mgr_read_locked(")
write_locked = function_body(SOURCE, "static u32 __mii_mgr_write_locked(")
read_wrapper = function_body(SOURCE, "static u32 __mii_mgr_read(")
write_wrapper = function_body(SOURCE, "static u32 __mii_mgr_write(")
read_cb = function_body(SOURCE, "mii_mgr_indirect_locked_read(")
write_cb = function_body(SOURCE, "mii_mgr_indirect_locked_write(")
read_public = function_body(SOURCE, "u32 mii_mgr_read(")
write_public = function_body(SOURCE, "u32 mii_mgr_write(")

for label, body in (("locked read primitive", read_locked),
                    ("locked write primitive", write_locked)):
    assert "spin_lock_irqsave" not in body, label
    assert "spin_unlock_irqrestore" not in body, label
    assert "mii_mgr_busy_timeout_expired" in body, label

for label, body, primitive in (
    ("single read wrapper", read_wrapper, "__mii_mgr_read_locked("),
    ("single write wrapper", write_wrapper, "__mii_mgr_write_locked("),
):
    lock_at = body.index("spin_lock_irqsave(&ei_local->mdio_lock")
    call_at = body.index(primitive)
    unlock_at = body.index("spin_unlock_irqrestore(&ei_local->mdio_lock")
    assert lock_at < call_at < unlock_at, label

assert "__mii_mgr_read_locked(" in read_cb and "spin_lock_irqsave" not in read_cb
assert "__mii_mgr_write_locked(" in write_cb and "spin_lock_irqsave" not in write_cb

for label, body, policy_call in (
    ("indirect MMD read", read_public, "mii_mgr_indirect_read("),
    ("indirect MMD write", write_public, "mii_mgr_indirect_write("),
):
    lock_at = body.index("spin_lock_irqsave(&ei_local->mdio_lock")
    disable_at = body.index("set_an_polling(0)")
    transaction_at = body.index(policy_call)
    restore_at = body.index("set_an_polling(1)")
    unlock_at = body.index("spin_unlock_irqrestore(&ei_local->mdio_lock")
    assert lock_at < disable_at < transaction_at < restore_at < unlock_at, label
    assert body.index("return status;", transaction_at) > unlock_at, label

assert "mii_mgr_indirect_locked_write" in read_public
assert "mii_mgr_indirect_locked_read" in read_public
assert "mii_mgr_indirect_locked_write" in write_public

# Paged register-31 access uses the same MDIO bus lock and the legacy
# indirect-MMD path on forced GE1/TRGMII architectures.
for label, signature, page_call in (
    ("paged MMD read", "u32 mii_mgr_read_page(", "mii_mgr_page_read_locked("),
    ("paged MMD write", "u32 mii_mgr_write_page(", "mii_mgr_page_write_locked("),
):
    body = function_body(SOURCE, signature)
    lock_at = body.index("spin_lock_irqsave(&ei_local->mdio_lock")
    disable_at = body.index("set_an_polling(0)")
    transaction_at = body.index(page_call)
    restore_at = body.index("set_an_polling(1)")
    unlock_at = body.index("spin_unlock_irqrestore(&ei_local->mdio_lock")
    assert lock_at < disable_at < transaction_at < restore_at < unlock_at, label
    assert "phy_addr == 31U" in body, label
    assert "GE1_RGMII_FORCE_1000" in body, label
    assert "GE1_TRGMII_FORCE_2000" in body, label
    assert "GE1_TRGMII_FORCE_2600" in body, label
assert "0x1fU" in POLICY and "0x10U" in POLICY
assert POLICY.index("0x1fU") < POLICY.index("(phy_register >> 2)") < POLICY.index("0x10U")
# Indirect register addresses are 32-bit byte offsets. The page/data selector
# drops the low two bits, so rejecting unaligned input prevents silent aliases.
assert "(phy_register & 0x3U) == 0U" in PHY_ADDRESS_POLICY
assert "mii_mgr_indirect_register_status(0x1235U) == -EINVAL" in PHY_ADDRESS_TEST
assert "mii_mgr_indirect_register_status(0xfffcU) == 0" in PHY_ADDRESS_TEST
assert "mii_mgr_indirect_register_status(0xffffU) == -EINVAL" in PHY_ADDRESS_TEST
for signature in ("u32 mii_mgr_read_cl45(", "u32 mii_mgr_write_cl45("):
    body = function_body(SOURCE, signature)
    lock_at = body.index("spin_lock_irqsave(&ei_local->mdio_lock")
    address_at = body.index("mii_mgr_cl45_set_address(")
    unlock_at = body.index("spin_unlock_irqrestore(&ei_local->mdio_lock")
    assert lock_at < address_at < unlock_at, signature

for case in (
    "test_read_sequence_is_one_locked_transaction",
    "test_read_failures_clear_output_and_stop_sequence",
    "test_write_sequence_uses_low_and_high_words",
    "test_write_failures_stop_before_later_registers",
):
    assert case in TEST, case

filters = WORKFLOW.split("jobs:", 1)[0]
push, pull_request = filters.split("  pull_request:", 1)
for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/mii_mgr_indirect_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/mii_mgr_indirect_policy.c",
    "scripts/check_mii_mgr_indirect_locking.py",
):
    assert push.count('"' + path + '"') == 1, ("push", path)
    assert pull_request.count('"' + path + '"') == 1, ("pull_request", path)

print("RAETH indirect MMD page/data operations are serialized as one MDIO transaction: PASS")

# Device Tree PHY addresses are mandatory for external PHY auto-negotiation.
# Missing DT cells must never feed an uninitialized stack value into MDIO.
PHY_RESOLVER = function_body(
    PHY_ADDRESS_POLICY, "mii_mgr_phy_address_resolve_status(")
PHY_READER = function_body(
    RAETHER_SOURCE, "static int\nraeth_of_phy_address_read(")
PHY_CONFIG = function_body(
    RAETHER_SOURCE, "static int\nraeth_resolve_phy_address(")
ARCH_CONFIG = function_body(
    RAETHER_SOURCE, "int raeth_arch_setting(")
PROBE = function_body(RAETHER_SOURCE, "static int rather_probe(")
assert "status = reader(context, property, &candidate)" in PHY_RESOLVER
assert "if (status != 0)" in PHY_RESOLVER
assert "mii_mgr_phy_address_status(candidate)" in PHY_RESOLVER
assert "*resolved = candidate" in PHY_RESOLVER
assert "of_property_read_u32(node, property, value)" in PHY_READER
assert "mii_mgr_phy_address_resolve_status(" in PHY_CONFIG
assert "if (ret)" in PHY_CONFIG and "return ret;" in PHY_CONFIG
for property in ("gmac1-phy-address", "gmac2-phy-address"):
    assert ARCH_CONFIG.count('raeth_resolve_phy_address(pdev, "' + property + '"') == 2
assert ARCH_CONFIG.count("of_property_read_u32") == 0
assert ARCH_CONFIG.count("raeth_resolve_phy_address(") == 4
assert "return 0;" in ARCH_CONFIG
assert "ret = raeth_arch_setting(ei_local, pdev);" in PROBE
arch_call = PROBE.index("ret = raeth_arch_setting(ei_local, pdev);")
arch_guard = PROBE.index("if (ret)", arch_call)
arch_abort = PROBE.index("goto err_free_dev;", arch_guard)
descriptor_setup = PROBE.index("ret = fe_tx_rx_dec(ei_local, pdev);")
assert arch_call < arch_guard < arch_abort < descriptor_setup
for case in (
    "test_phy_address_resolver_propagates_read_errors_and_rejects_aliases",
    "CHECK(resolved == 0U)",
    "CHECK(resolved == 31U)",
    "CHECK(resolved == 17U)",
    "fixture.status = -ENOENT",
    "fixture.status = -EIO",
    "fixture.value = 32U",
):
    assert case in PHY_ADDRESS_TEST, case

print("RAETH Device Tree PHY address resolution is fail-closed and five-bit bounded: PASS")

RA_SWITCH_SOURCE = (RAETH / "ra_switch.c").read_text()
IDENTITY_POLICY = function_body(
    (RAETH / "ra_switch_mdio_policy.h").read_text(),
    "ra_switch_mdio_match_phy_id(")
MARVELL_DETECTOR = function_body(
    RA_SWITCH_SOURCE, "int is_marvell_gigaphy(int ge)")
VTSS_DETECTOR = function_body(
    RA_SWITCH_SOURCE, "int is_vtss_gigaphy(int ge)")
assert "if (ge == 1U)" in IDENTITY_POLICY
assert "else if (ge == 2U)" in IDENTITY_POLICY
assert "ra_switch_mdio_read_checked(" in IDENTITY_POLICY
assert "phy_address, 2U" in IDENTITY_POLICY and "phy_address, 3U" in IDENTITY_POLICY
assert "*matches = 0" in IDENTITY_POLICY
assert "if (!matches)" in IDENTITY_POLICY
assert "if (!read)" in IDENTITY_POLICY
assert IDENTITY_POLICY.index("if (!matches)") < IDENTITY_POLICY.index("*matches = 0") < IDENTITY_POLICY.index("if (!read)")
assert "expected_id0 && phy_id1 == expected_id1" in IDENTITY_POLICY
assert "mac_to_gigaphy_mode_addr" in MARVELL_DETECTOR
assert "mac_to_gigaphy_mode_addr2" in MARVELL_DETECTOR
assert "ra_switch_mdio_match_phy_id(" in MARVELL_DETECTOR
assert "ra_switch_mdio_match_phy_id(" in VTSS_DETECTOR
assert "EV_MARVELL_PHY_ID0" in MARVELL_DETECTOR and "EV_MARVELL_PHY_ID1" in MARVELL_DETECTOR
assert "EV_VTSS_PHY_ID0" in VTSS_DETECTOR and "EV_VTSS_PHY_ID1" in VTSS_DETECTOR
assert "status != 0 ? status : matches" in MARVELL_DETECTOR
assert "status != 0 ? status : matches" in VTSS_DETECTOR
assert "if (!ra_switch_mdio_read(" not in MARVELL_DETECTOR + VTSS_DETECTOR
assert "test_phy_identity_selects_requested_ge_and_requires_both_ids" in SWITCH_MDIO_TEST
assert "test_phy_identity_propagates_read_failures_without_partial_match" in SWITCH_MDIO_TEST
assert "test_phy_identity_rejects_invalid_ge_and_callbacks" in SWITCH_MDIO_TEST
for ge, count in ((1, 2), (2, 2)):
    assert RA_SWITCH_SOURCE.count("is_marvell_gigaphy(" + str(ge) + ")") == 1
    assert RA_SWITCH_SOURCE.count("is_vtss_gigaphy(" + str(ge) + ")") == 1


print("RAETH external PHY identity detection selects the requested GE and propagates MDIO status: PASS")
