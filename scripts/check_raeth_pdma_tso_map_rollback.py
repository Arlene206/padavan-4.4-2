#!/usr/bin/env python3
"""Verify PDMA TSO page mappings roll back by their exact descriptor slot."""

from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
SOURCE = (ROOT / "raether_pdma.c").read_text()
POLICY = (ROOT / "raeth_pdma_tso_map_policy.h").read_text()
TEST = (ROOT / "tests/raeth_pdma_tso_map_policy.c").read_text()


def mask_comments_and_literals(source: str) -> str:
    """Blank C comments and quoted literals while preserving line breaks."""
    output = list(source)
    state = "code"
    quote = ""
    position = 0

    def blank(index: int) -> None:
        if output[index] not in ("\n", "\r"):
            output[index] = " "

    while position < len(source):
        char = source[position]
        following = source[position + 1] if position + 1 < len(source) else ""
        if state == "code":
            if char == "/" and following == "*":
                blank(position)
                blank(position + 1)
                state = "block"
                position += 2
                continue
            if char == "/" and following == "/":
                blank(position)
                blank(position + 1)
                state = "line"
                position += 2
                continue
            if char in ('"', "'"):
                quote = char
                blank(position)
                state = "literal"
        elif state == "block":
            blank(position)
            if char == "*" and following == "/":
                blank(position + 1)
                state = "code"
                position += 2
                continue
        elif state == "line":
            if char == "\n":
                state = "code"
            else:
                blank(position)
        else:
            blank(position)
            if char == "\\" and following:
                blank(position + 1)
                position += 2
                continue
            if char == quote:
                state = "code"
                quote = ""
        position += 1
    return "".join(output)


def function_body(source: str, signature: str) -> str:
    masked = mask_comments_and_literals(source)
    start = masked.index(signature)
    opening = masked.index("{", start)
    depth = 0
    for pos in range(opening, len(masked)):
        if masked[pos] == "{":
            depth += 1
        elif masked[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")


fragment = function_body(SOURCE, "static int fe_fill_tx_tso_frag(")
error_path = fragment.split("err_dma:", 1)[1]
error_path_compact = " ".join(error_path.split())
assert "first_page_segment = ei_local->skb_txd_num" in fragment
assert "first_tx_desc_idx" in fragment
assert "raeth_pdma_tso_segment_location(" in error_path
assert "for (segment = first_page_segment; segment < failed_segment; segment++)" in error_path_compact
assert "dma_unmap_page(" in error_path
assert "rollback_desc->txd_info1.SDP0" in error_path
assert "rollback_desc->txd_info3.SDP1" in error_path
assert "rollback_desc->txd_info2.SDL0" in error_path
assert "rollback_desc->txd_info2.SDL1" in error_path
assert "rollback_desc_count = failed_segment / 2U + 1U" in error_path
assert "rollback_desc->txd_info2.DDONE_bit = 1" in error_path
assert "*tx_cpu_owner_idx = first_tx_desc_idx" in error_path
assert "ei_local->skb_txd_num = 1U" in error_path
assert "unmap_idx" not in fragment
assert "ei_local->skb_txd_num % 2" not in error_path

builder = function_body(SOURCE, "int fe_fill_tx_desc_tso(")
assert "first_tx_desc_idx = *tx_cpu_owner_idx" in builder
assert "first_tx_desc_idx, gmac_no" in builder

for token in (
    "raeth_pdma_tso_segment_location(",
    "descriptor_offset = (segment_ordinal / 2U) % descriptor_count",
    "*address_slot = segment_ordinal % 2U",
):
    assert token in POLICY
for token in (
    "test_pdma_tso_two_segments_per_descriptor",
    "test_pdma_tso_ring_wraparound",
    "test_pdma_tso_invalid_arguments",
):
    assert token in TEST

print("RAETH PDMA TSO exact page-map rollback ordering: PASS")
