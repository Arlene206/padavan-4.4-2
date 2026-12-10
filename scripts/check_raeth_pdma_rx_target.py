#!/usr/bin/env python3
"""Check every PDMA RX backend before delivering GE2 packets without a pseudo netdev."""
from pathlib import Path

root = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
policy = (root / "raeth_pdma_rx_target_policy.h").read_text()
length_policy = (root / "raeth_pdma_rx_length_policy.h").read_text()
budget_policy = (root / "raeth_rx_budget_policy.h").read_text()
budget_test = (root / "tests/raeth_pdma_rx_budget_policy.c").read_text()
length_test = (root / "tests/raeth_pdma_rx_length_policy.c").read_text()
test = (root / "tests/raeth_pdma_rx_target_policy.c").read_text()
pdma_source = (root / "raether_pdma.c").read_text()
offset_policy = (root / "raeth_rx_2b_offset_policy.h").read_text()
offset_test = (root / "tests/raeth_rx_2b_offset_policy.c").read_text()
workflow = Path(".github/workflows/raeth-pdma-rx-target.yml").read_text()


def function_body(source, signature):
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


pdma_cfg = function_body(pdma_source, "void set_fe_pdma_glo_cfg(void)")
assert '#include "raeth_rx_2b_offset_policy.h"' in pdma_source
assert "raeth_rx_2b_offset_enabled(NET_IP_ALIGN)" in pdma_cfg
offset_guard = pdma_cfg.index("if (raeth_rx_2b_offset_enabled(NET_IP_ALIGN))")
offset_set = pdma_cfg.index("dma_glo_cfg |= (RX_2B_OFFSET);")
assert offset_guard < offset_set
assert "return net_ip_align == 2U;" in offset_policy
for token in (
    "raeth_rx_2b_offset_enabled(0U)",
    "raeth_rx_2b_offset_enabled(1U)",
    "raeth_rx_2b_offset_enabled(2U)",
    "raeth_rx_2b_offset_enabled(3U)",
    "RAETH RX 2-byte offset / NET_IP_ALIGN compatibility policy: PASS",
):
    assert token in offset_test, token

functions = (
    ("raether.c", "static int rt2880_eth_recv("),
    ("raether_hwlro.c", "int fe_hw_lro_recv("),
    ("raether_rss.c", "int fe_rss0_recv("),
    ("raether_rss.c", "int fe_rss1_recv("),
    ("raether_rss.c", "int fe_rss2_recv("),
    ("raether_rss.c", "int fe_rss3_recv("),
)

for filename, signature in functions:
    source = (root / filename).read_text()
    assert '#include "raeth_pdma_rx_target_policy.h"' in source, filename
    body = function_body(source, signature)
    assert "struct PSEUDO_ADAPTER *p_ad = netdev_priv(ei_local->pseudo_dev);" not in body, signature
    assert '#include "raeth_rx_budget_policy.h"' in source, filename

    budget_guard = body.index("raeth_rx_budget_exhausted(rx_processed, budget)")
    ddone_check = body.index("rx_ring->rxd_info2.DDONE_bit == 0", budget_guard)
    count_work = body.index("rx_processed++;", ddone_check)
    next_allocation = body.index("raeth_alloc_skb_data(", count_work)
    assert budget_guard < ddone_check < count_work < next_allocation
    assert "rx_processed++ > budget" not in body

    guard = body.index("raeth_pdma_rx_target_valid(")
    length_guard = body.index("raeth_pdma_rx_length_valid(")
    skb_put = body.index("skb_put(rx_skb, length)")
    drop = body.index("dev_kfree_skb_any(rx_skb);", guard)
    recycle_jump = body.index("goto rx_recycle;", drop)
    assign = body.index("rx_skb->dev = pseudo_dev;", guard)
    deliver_receive = body.index("netif_receive_skb(rx_skb)", assign)
    deliver_legacy = body.index("netif_rx(rx_skb)", assign)
    recycle_label = body.index("rx_recycle:", recycle_jump)
    assert guard < length_guard < skb_put < assign < deliver_receive < recycle_label
    assert drop < recycle_jump < length_guard
    invalid_length = body[length_guard:skb_put]
    assert "dev_kfree_skb_any(rx_skb);" in invalid_length
    assert "goto rx_recycle;" in invalid_length
    assert "rx_ring->rxd_info4.SP == 2" in invalid_length
    assert "netdev_priv(pseudo_dev)" in invalid_length
    assert "ei_local->stat.rx_dropped++;" in invalid_length
    assert "p_ad->stat.rx_length_errors++;" in invalid_length
    assert "ei_local->stat.rx_length_errors++;" in invalid_length
    assert assign < deliver_legacy < recycle_label
    assert "ei_local->stat.rx_dropped++;" in body[guard:recycle_label]

    pseudo_stats = body.index("struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);")
    assert pseudo_stats > guard
    error = body.index("skb_err:")
    error_body = body[error:]
    assert "pseudo_dev = ei_local->pseudo_dev;" in error_body
    error_guard = error_body.index("rx_ring->rxd_info4.SP == 2 && pseudo_dev")
    error_stats = error_body.index("struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);")
    assert error_guard < error_stats
    assert "ei_local->stat.rx_dropped++;" in error_body

assert "return source_port != 2U || pseudo_dev_present;" in policy
assert "packet_length >= minimum_length" in length_policy
assert "packet_length <= mapped_length" in length_policy
assert "return budget <= 0 || processed >= budget;" in budget_policy
for token in (
    "raeth_rx_budget_exhausted(0, 0)",
    "raeth_rx_budget_exhausted(0, -1)",
    "raeth_rx_budget_exhausted(0, 1)",
    "raeth_rx_budget_exhausted(1, 1)",
    "raeth_rx_budget_exhausted(63, 64)",
    "raeth_rx_budget_exhausted(64, 64)",
    "raeth_rx_budget_exhausted(65, 64)",
):
    assert token in budget_test, token
for token in ("14U, 1500U, 14U", "13U, 1500U, 14U",
              "1500U, 1500U, 14U", "1501U, 1500U, 14U",
              "UINT_MAX, UINT_MAX, 14U", "UINT_MAX, 1500U, 14U"):
    assert token in length_test, token
for token in (
    "raeth_pdma_rx_target_valid(0U, 0)",
    "raeth_pdma_rx_target_valid(1U, 0)",
    "raeth_pdma_rx_target_valid(2U, 1)",
    "raeth_pdma_rx_target_valid(2U, 0)",
    "raeth_pdma_rx_target_valid(3U, 0)",
):
    assert token in test

for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_pdma.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_rx_2b_offset_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_rx_2b_offset_policy.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_hwlro.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_rss.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_target_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_length_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_rx_budget_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_pdma_rx_budget_policy.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_pdma_rx_length_policy.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_pdma_rx_target_policy.c",
    "scripts/check_raeth_pdma_rx_target.py",
    ".github/workflows/raeth-pdma-rx-target.yml",
):
    assert workflow.count('"' + path + '"') >= 2, path

print("RAETH PDMA GE1/GE2 target safety source contract: PASS")
