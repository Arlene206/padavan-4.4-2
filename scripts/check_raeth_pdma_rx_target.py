#!/usr/bin/env python3
"""Check that PDMA GE2 packets are dropped before use without the pseudo netdev."""
from pathlib import Path

root = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
source = (root / "raether.c").read_text()
policy = (root / "raeth_pdma_rx_target_policy.h").read_text()
test = (root / "tests/raeth_pdma_rx_target_policy.c").read_text()
workflow = Path(".github/workflows/raeth-pdma-rx-target.yml").read_text()

start = source.index("static int rt2880_eth_recv(")
end = source.index("static int raeth_poll_full(", start)
body = source[start:end]

assert '#include "raeth_pdma_rx_target_policy.h"' in source
assert "struct PSEUDO_ADAPTER *p_ad = netdev_priv(ei_local->pseudo_dev);" not in body
guard = body.index("raeth_pdma_rx_target_valid(")
drop = body.index("dev_kfree_skb_any(rx_skb);", guard)
recycle = body.index("goto rx_recycle;", drop)
assign = body.index("rx_skb->dev = pseudo_dev;", guard)
deliver = body.index("netif_receive_skb(rx_skb)", assign)
rx_label = body.index("rx_recycle:", recycle)
assert guard < drop < recycle < assign < deliver < rx_label
assert "ei_local->stat.rx_dropped++;" in body[guard:rx_label]
assert body.index("netif_rx(rx_skb)", assign) > assign

stats = body.index("struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);")
assert stats > guard
error = body.index("skb_err:")
error_body = body[error:]
assert "pseudo_dev = ei_local->pseudo_dev;" in error_body
assert "rx_ring->rxd_info4.SP == 2 && pseudo_dev" in error_body
assert "struct PSEUDO_ADAPTER *p_ad = netdev_priv(pseudo_dev);" in error_body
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
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_pdma_rx_target_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_pdma_rx_target_policy.c",
    "scripts/check_raeth_pdma_rx_target.py",
    ".github/workflows/raeth-pdma-rx-target.yml",
):
    assert workflow.count('"' + path + '"') >= 2, path

print("RAETH PDMA optional-GE2 RX fail-closed source contract: PASS")
