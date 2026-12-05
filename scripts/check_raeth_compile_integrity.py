#!/usr/bin/env python3
"""Guard the RAETH source against duplicate or signature-drifted helper definitions."""

from pathlib import Path
import re

SOURCE = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether.c")
EXPECTED_RETURN_TYPES = {
    "fe_chip_name_config": "int",
    "raeth_set_wol": "void",
    "raeth_arch_setting": "int",
    "fe_tx_rx_dec": "int",
    "fe_tx_rx_dec_release": "void",
}


def find_definitions(source: str, name: str):
    pattern = re.compile(
        r"(?m)^\s*(?:(?:static|inline)\s+)*"
        r"(void|int|u32|unsigned\s+int|long|bool)\s+"
        + re.escape(name)
        + r"\s*\([^;{}]*\)\s*\{"
    )
    return [match.group(1).replace("  ", " ") for match in pattern.finditer(source)]


def self_test() -> None:
    sample = "void helper(void);\nstatic void helper(void) { }\n"
    assert find_definitions(sample, "helper") == ["void"]
    duplicate = sample + "int helper(int value) { return value; }\n"
    assert len(find_definitions(duplicate, "helper")) == 2
    assert find_definitions("void helper(void);\n", "helper") == []
    assert find_definitions("static int status_helper(void) { return 0; }", "status_helper") == ["int"]


def main() -> None:
    self_test()
    source = SOURCE.read_text(encoding="utf-8")
    for name, expected_type in EXPECTED_RETURN_TYPES.items():
        definitions = find_definitions(source, name)
        assert len(definitions) == 1, (
            f"{name}: expected exactly one function definition, found {len(definitions)}"
        )
        assert definitions[0] == expected_type, (
            f"{name}: expected return type {expected_type}, got {definitions[0]}"
        )
    desc_start = source.index("static int fe_tx_rx_dec(")
    desc_end = source.index("\n\n\nstatic int raeth_get_irq(", desc_start)
    desc = source[desc_start:desc_end]
    for property_name in (
        "gmac1_txq_num", "gmac1_txq_txd_num", "num_rx_desc",
        "gmac2_txq_num", "gmac2_txq_txd_num",
    ):
        read = 'ret = of_property_read_u32(node, "' + property_name + '",'
        read_at = desc.index(read)
        next_read = desc.find("ret = of_property_read_u32(", read_at + len(read))
        block = desc[read_at: next_read if next_read >= 0 else len(desc)]
        assert re.search(r"if \(ret\)\s*\{", block), (
            f"{property_name}: DT read error must be handled before the next read"
        )
    assert 'of_find_property(node, "gmac2_txq_num", NULL)' in desc
    assert 'of_find_property(node, "gmac2_txq_txd_num", NULL)' in desc
    assert "raeth_desc_policy_calculate(" in desc
    allocation_fields = (
        "free_skb", "free_txd_num", "free_txd_head", "free_txd_tail",
        "txd_pool_info", "skb_free", "rls_cnt", "netrx0_skb_data",
    )
    for field in allocation_fields:
        assert f"if (!ei_local->{field})" in desc, (
            f"{field}: allocation failure must be checked"
        )
    assert "if (!ei_local->netrx_skb_data[i])" in desc
    release_start = source.index("static void fe_tx_rx_dec_release(")
    release_end = source.index("\n}\n", release_start)
    release = source[release_start:release_end]
    for field in allocation_fields:
        assert f"kfree(ei_local->{field})" in release
        assert f"ei_local->{field} = NULL;" in release
    assert "for (i = 0; i < MAX_RX_RING_NUM; i++)" in release
    probe_start = source.index("static int rather_probe(")
    probe_end = source.index("\nstatic int raether_remove(", probe_start)
    probe = source[probe_start:probe_end]
    assert "ret = fe_tx_rx_dec(ei_local, pdev);" in probe
    assert "if (ret)\n\t\tgoto err_free_dev;" in probe
    assert "desc_initialized = 1;" in probe
    assert "if (desc_initialized)\n\t\tfe_tx_rx_dec_release(ei_local);" in probe

    # /proc/raeth registers expose the DMA RX descriptor base. A valid count
    # and hardware index do not make a zero/uninitialized base safe to dereference.
    proc_source = Path(
        "trunk/linux-4.4.x/drivers/net/ethernet/raeth/ra_dbg_proc.c"
    ).read_text(encoding="utf-8")
    ring_start = proc_source.index("int get_ring_usage(int mode, int i)")
    ring_end = proc_source.index("void dump_reg(struct seq_file *s)", ring_start)
    ring_usage = proc_source[ring_start:ring_end]
    rx_branch = ring_usage.split("\\n\\tswitch (i)", 1)[0]
    rx_pointer_guard = "if (!rxring || !num_rx_desc"
    rx_descriptor_read = "rxring[rx_drx_idx].rxd_info2.DDONE_bit"
    assert rx_pointer_guard in rx_branch, (
        "RX ring diagnostics must reject a NULL/uninitialized descriptor base"
    )
    assert rx_branch.index(rx_pointer_guard) < rx_branch.index(rx_descriptor_read), (
        "RX descriptor base must be validated before reading DDONE"
    )

    assert '#include "raeth_irq_policy.h"' in source
    irq_helper_start = source.index("static int raeth_get_irq(")
    irq_helper_end = source.index("\n}\n", irq_helper_start) + 2
    irq_helper = source[irq_helper_start:irq_helper_end]
    assert "platform_get_irq(pdev, index)" in irq_helper
    assert "raeth_irq_resolve_status(irq_number, irq)" in irq_helper
    assert source.count("platform_get_irq(") == 1
    assert "raeth_get_irq(pdev, 0, &ei_local->irq0)" in probe
    assert "raeth_get_irq(pdev, 1, &ei_local->irq1)" in probe
    assert "raeth_get_irq(pdev, 2, &ei_local->irq2)" in probe
    assert "raeth_get_irq(pdev, 3, &ei_local->irq3)" in probe
    assert "raeth_get_irq(pdev, 1, &ei_local->esw_irq)" in probe
    assert "raeth_get_irq(pdev, 3, &ei_local->esw_irq)" in probe
    assert "raeth_get_irq(pdev, 4, &ei_local->esw_irq)" in probe
    assert probe.index("if (ei_local->chip_name == MT7621_FE)") < probe.index(
        "else if (ei_local->architecture & RAETH_ESW)"
    )

    irq_enable_start = source.index("static int fe_int_enable(")
    irq_enable_end = source.index("\nstatic int fe_int_disable(", irq_enable_start)
    irq_enable = source[irq_enable_start:irq_enable_end]
    tracking_start = irq_enable.index("if (!err0)")
    tracking_end = irq_enable.index("err = err0", tracking_start)
    irq_tracking = irq_enable[tracking_start:tracking_end]
    assert "raeth_irq3_was_requested(" in irq_tracking
    assert "raeth_irq3_is_required(" in probe
    assert "FE_INT_NAPI_TX_RX" in irq_tracking
    assert "FE_INT_NAPI_RX_ONLY" in irq_tracking
    assert "FE_IRQ_SEPARATE" in irq_tracking
    assert "FE_RSS_4RING | FE_RSS_2RING" in irq_tracking

    print("RAETH helper definitions are unique and return types match the source contract: PASS")


if __name__ == "__main__":
    main()
