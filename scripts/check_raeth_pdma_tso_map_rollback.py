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
assert "fe_pdma_reset_tso_descs(ei_local, first_tx_desc_idx" in error_path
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


wait_policy = (ROOT / "raeth_pdma_tx_wait_policy.h").read_text()
wait_body = function_body(SOURCE, "static int fe_pdma_tx_desc_ready(")
assert "RAETH_PDMA_TX_WAIT_POLL_LIMIT 1000U" in wait_policy
assert "raeth_pdma_tx_wait_should_retry(polls)" in wait_body
assert "cpu_relax()" in wait_body

# Kernel diagnostics must contain a C newline escape, not a literal backslash-n.
for message in (
    "PDMA TSO descriptor wait timed out",
    "PDMA TSO page descriptor wait timed out",
    "invalid PDMA TSO rollback slot",
    "invalid PDMA TX descriptor reservation: %u",
    "PDMA head descriptor wait timed out",
    "PDMA tail descriptor wait timed out",
):
    diagnostic = next(line for line in SOURCE.splitlines() if message in line)
    assert r"\\n" not in diagnostic, message
    assert r"\n" in diagnostic, message

reset_body = function_body(SOURCE, "static void fe_pdma_reset_tso_descs(")
assert "tx_ring->txd_info2.DDONE_bit = 1" in reset_body
linear = function_body(SOURCE, "static int fe_fill_tx_tso_data(")
assert "fe_pdma_tx_desc_ready(tx_ring)" in linear
assert "rollback_desc_count = ei_local->skb_txd_num / 2U" in linear
assert "fe_pdma_reset_tso_descs(ei_local, first_tx_desc_idx" in linear

page_wait = fragment.split("err_wait:", 1)[1].split("err_dma:", 1)[0]
page_wait_compact = " ".join(page_wait.split())
assert "rollback_desc_count = failed_segment / 2U" in page_wait_compact
assert "fe_pdma_tx_desc_ready(tx_ring)" in fragment
assert "rollback_desc_count = failed_segment / 2U + 1U" in error_path

send_body = function_body(SOURCE, "static inline int rt2880_pdma_eth_send(")
send_compact = " ".join(send_body.split())
assert "num_of_txd == 0U || num_of_txd >= num_tx_desc" in send_compact
assert "next_tx_desc_idx = (tx_cpu_owner_idx0 + num_of_txd) % num_tx_desc" in send_compact
assert send_compact.count("fe_pdma_tx_desc_ready(") == 2
assert send_body.index("fe_pdma_tx_desc_ready") < send_body.index("fe_fill_tx_desc_tso")
assert "while (" not in send_body
assert "rt2880_pdma_eth_send(dev, skb, gmac_no, num_of_frag, num_of_txd)" in SOURCE
assert "while (tx_ring->txd_info2.DDONE_bit == 0)" not in SOURCE
for token in (
    "test_pdma_tx_wait_limit_is_bounded",
    "RAETH PDMA TX descriptor wait bound: PASS",
):
    assert token in TEST

print("RAETH PDMA TSO exact page-map rollback and bounded TX wait: PASS")
