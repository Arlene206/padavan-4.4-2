#!/usr/bin/env python3
"""Guard the RAETH HW-LRO relinquish wait and ring-programming order."""

from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
source = (ROOT / "raether_hwlro.c").read_text(encoding="utf-8")
policy = (ROOT / "raeth_lro_relinquish_policy.h").read_text(encoding="utf-8")
test = (ROOT / "tests/raeth_lro_relinquish_policy.c").read_text(encoding="utf-8")
workflow = Path(".github/workflows/raeth-hwlro-relinquish.yml").read_text(encoding="utf-8")


def function_body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError("unterminated function: " + signature)


wait = function_body(source, "static int raeth_wait_for_lro_relinquish(void)")
assert "ktime_get_ns()" in wait
assert "raeth_lro_relinquish_timed_out(" in wait
assert "usleep_range(" in wait
assert "PDMA_LRO_RELINGUISH" in wait
assert "return -ETIMEDOUT;" in wait

init = function_body(source, "int fe_hw_lro_init(struct net_device *dev)")
wait_at = init.index("raeth_wait_for_lro_relinquish()")
for declaration in ("int err;", "int skb_size;", "int allocated[MAX_RX_RING_NUM]",
                    "int mapped[MAX_RX_RING_NUM]", "int i, j;"):
    assert init.index(declaration) < wait_at, declaration
allocation_at = init.index("dma_alloc_coherent(")
publish_at = init.index("sys_reg_write(RX_BASE_PTR3")
assert wait_at < allocation_at < publish_at

for signature in (
    "int set_fe_lro_glo_cfg(struct net_device *dev)",
    "int set_fe_lro_auto_cfg(struct net_device *dev)",
):
    body = function_body(source, signature)
    assert "while (1)" not in body, signature
    assert "PDMA_LRO_RELINGUISH" not in body, signature

for token in (
    "RAETH_LRO_RELINQUISH_TIMEOUT_NS 100000000ULL",
    "RAETH_LRO_RELINQUISH_POLL_MIN_US 100U",
    "RAETH_LRO_RELINQUISH_POLL_MAX_US 200U",
    "return (status & mask) == 0U;",
    "now_ns - start_ns >= RAETH_LRO_RELINQUISH_TIMEOUT_NS",
):
    assert token in policy, token

for token in (
    "RAETH_LRO_RELINQUISH_TIMEOUT_NS - 1ULL",
    "RAETH_LRO_RELINQUISH_TIMEOUT_NS))",
    "ULLONG_MAX - 10ULL",
    "RAETH HW-LRO bounded relinquish policy: PASS",
):
    assert token in test, token

for path in (
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raether_hwlro.c",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/raeth_lro_relinquish_policy.h",
    "trunk/linux-4.4.x/drivers/net/ethernet/raeth/tests/raeth_lro_relinquish_policy.c",
    "scripts/check_raeth_hwlro_relinquish.py",
    ".github/workflows/raeth-hwlro-relinquish.yml",
):
    assert workflow.count('"' + path + '"') >= 2, ("missing push/PR path", path)

print("RAETH HW-LRO relinquish timeout source contract: PASS")
