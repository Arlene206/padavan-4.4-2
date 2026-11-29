#!/usr/bin/env python3
"""Verify QDMA completion pointers are validated before descriptor reclaim."""

from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
SOURCE = (ROOT / "raether_qdma.c").read_text()
POLICY = (ROOT / "raeth_qdma_reclaim_policy.h").read_text()
TEST = (ROOT / "tests/raeth_qdma_reclaim_policy.c").read_text()
QUEUE_POLICY = (ROOT / "raeth_qdma_tx_queue_policy.h").read_text()
QUEUE_TEST = (ROOT / "tests/raeth_qdma_tx_queue_policy.c").read_text()


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    in_string = False
    escaped = False
    for pos in range(opening, len(source)):
        char = source[pos]
        if in_string:
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif char == '"':
                in_string = False
            continue
        if char == '"':
            in_string = True
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


def compact(source: str) -> str:
    return "".join(source.split())


assert '#include "raeth_qdma_reclaim_policy.h"' in SOURCE
assert "address < pool_address" in POLICY
assert "offset % descriptor_size != 0ULL" in POLICY
assert "offset >= descriptor_count" in POLICY
assert "*visited_count >= descriptor_count" in POLICY
assert "++*visited_count" in POLICY
assert "queue_mapping >= gmac1_queue_count" in QUEUE_POLICY
assert "queue_mapping >= gmac2_queue_count" in QUEUE_POLICY
assert "gmac1_queue_count > total_queue_count" in QUEUE_POLICY
assert "gmac2_queue_count > total_queue_count - gmac1_queue_count" in QUEUE_POLICY
for token in (
    "test_gmac1_queue_mapping",
    "test_gmac2_queue_mapping",
    "test_invalid_interface_and_total_bounds",
    "RAETH QDMA TX queue mapping bounds: PASS",
):
    assert token in QUEUE_TEST

for token in (
    "test_descriptor_address_decode",
    "test_reclaim_walk_bounds",
    "RAETH QDMA descriptor reclaim bounds: PASS",
):
    assert token in TEST

ring_map = body(SOURCE, "static inline int ring_no_mapping(")
assert "return -1;" in ring_map

housekeeping = body(SOURCE, "int ei_qdma_xmit_housekeeping(")
housekeeping_compact = compact(housekeeping)
for token in (
    "raeth_qdma_txd_address_to_index((unsignedlonglong)dma_ptr",
    "while(walk_idx!=dtx_offset)",
    "raeth_qdma_reclaim_walk_step(walk_idx,num_tx_desc,&walk_count)",
    "ring_no_mapping(walk_idx)",
    "raeth_qdma_txd_address_to_index((unsignedlonglong)cpu_ptr->txd_info2.NDP",
):
    assert token in housekeeping_compact, token

first_mutation = housekeeping_compact.index(
    "ei_local->txd_pool_info[ei_local->free_txd_tail[ring_no]]="
)
validation_end = housekeeping_compact.index(
    "/*Thevalidationpassguaranteeseveryarrayaccessbelowisin-range.*/"
)
assert validation_end < first_mutation
assert "dtx_offset=(dma_ptr-ei_local->phy_txd_pool)/QTXD_LEN" not in housekeeping_compact
assert "ring_no<0||ring_no>=TOTAL_TXQ_NUM" in housekeeping_compact
assert "if((ei_local->features&FE_GE2_SUPPORT)&&ei_local->pseudo_dev)" in housekeeping_compact

# The function follows conditional-compilation blocks whose alternate branches
# can make a raw-brace scanner see an unmatched brace. Bound this source
# contract at the next top-level function instead of parsing preprocessor text.
start_xmit_start = SOURCE.index("int ei_qdma_start_xmit(")
start_xmit_end = SOURCE.index("\\nint ei_qdma_xmit_housekeeping(", start_xmit_start)
start_xmit = SOURCE[start_xmit_start:start_xmit_end]
start_xmit_compact = compact(start_xmit)
assert "raeth_qdma_tx_ring_index((unsignedint)gmac_no,skb->queue_mapping" in start_xmit_compact
assert start_xmit_compact.index("raeth_qdma_tx_ring_index(") < start_xmit_compact.index(
    "atomic_read(&ei_local->free_txd_num[ring_no])"
)

print("RAETH QDMA descriptor reclaim source contract: PASS")
