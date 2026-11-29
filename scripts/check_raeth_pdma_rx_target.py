#!/usr/bin/env python3
"""Check every PDMA RX backend before delivering GE2 packets without a pseudo netdev."""
from pathlib import Path

root = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
policy = (root / "raeth_pdma_rx_target_policy.h").read_text()
test = (root / "tests/raeth_pdma_rx_target_policy.c").read_text()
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

    guard = body.index("raeth_pdma_rx_target_valid(")
    drop = body.index("dev_kfree_skb_any(rx_skb);", guard)
    recycle_jump = body.index("goto rx_recycle;", drop)
    assign = body.index("rx_skb->dev = pseudo_dev;", guard)
    deliver_receive = body.index("netif_receive_skb(rx_skb)", assign)
    deliver_legacy = body.index("netif_rx(rx_skb)", assign)
    recycle_label = body.index("rx_recycle:", recycle_jump)
    assert guard < drop < recycle_jump < assign < deliver_receive < recycle_label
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
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_hwlro.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_rss.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_target_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_pdma_rx_target_policy.c",
    "scripts/check_raeth_pdma_rx_target.py",
    ".github/workflows/raeth-pdma-rx-target.yml",
):
    assert workflow.count('"' + path + '"') >= 2, path

print("RAETH PDMA GE1/GE2 target safety source contract: PASS")
