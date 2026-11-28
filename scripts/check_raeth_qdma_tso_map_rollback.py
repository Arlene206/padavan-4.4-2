#!/usr/bin/env python3
"""Verify QDMA TSO DMA-map errors unwind mappings and reserved descriptors."""
from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
QDMA = (ROOT / "raether_qdma.c").read_text()


def compact(source: str) -> str:
    return " ".join(source.split())


def mask_comments_and_literals(source: str) -> str:
    """Blank C comments and literals while preserving offsets and line breaks."""
    masked = list(source)
    state = "code"
    quote = ""
    position = 0
    slash = chr(47)
    star = chr(42)
    backslash = chr(92)
    newline = chr(10)

    def blank(index: int) -> None:
        if masked[index] != newline and masked[index] != chr(13):
            masked[index] = " "

    while position < len(source):
        char = source[position]
        following = source[position + 1] if position + 1 < len(source) else ""

        if state == "code":
            if char == slash and following == star:
                blank(position)
                blank(position + 1)
                state = "block_comment"
                position += 2
                continue
            if char == slash and following == slash:
                blank(position)
                blank(position + 1)
                state = "line_comment"
                position += 2
                continue
            if char == chr(34) or char == chr(39):
                quote = char
                blank(position)
                state = "literal"
        elif state == "block_comment":
            blank(position)
            if char == star and following == slash:
                blank(position + 1)
                state = "code"
                position += 2
                continue
        elif state == "line_comment":
            if char == newline:
                state = "code"
            else:
                blank(position)
        else:
            if char == backslash:
                blank(position)
                if following:
                    blank(position + 1)
                    position += 2
                    continue
            else:
                blank(position)
                if char == quote:
                    state = "code"
                    quote = ""

        position += 1

    return "".join(masked)


def function_body(source: str, signature: str) -> str:
    # Commented-out control flow and braces in literals are not C syntax.
    masked = mask_comments_and_literals(source)
    start = masked.index(signature)
    opening = masked.index("{", start)
    depth = 0
    for position in range(opening, len(masked)):
        if masked[position] == "{":
            depth += 1
        elif masked[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")


# Regression: braces inside comments, string literals and character literals
# must not terminate a function body.
probe = ('int sample(void) { /* } { */ if (1) { } // }' + chr(10) +
         ' const char *s = "}"; char c = \'}\'; return 0; }')
assert compact(function_body(probe, "int sample(void)")) == (
    '/* } { */ if (1) { } // } const char *s = "}"; char c = \'}\'; return 0;'
)

assert '#include "raeth_qdma_tx_map_rollback_policy.h"' in QDMA
tso = compact(function_body(QDMA, "int rt2880_qdma_eth_send_tso("))
assert tso.count("get_free_txd(ei_local, ring_no)") == 3
assert "linear_txd_num = cal_frag_txd_num(len)" in tso
assert "first_ctx_idx = ctx_idx" in tso
assert "if (unlikely(dma_mapping_error (&ei_local->qdma_pdev->dev, cpu_ptr->txd_info1.SDP))) { pr_err" in tso
assert "goto err_dma_map" in tso
assert "mapped_page_txd_num++" in tso
publish_at = tso.index("sys_reg_write(QTX_CTX_PTR")
assert tso.index("goto err_dma_map") < publish_at < tso.index("err_dma_map:")
rollback = tso.split("err_dma_map:", 1)[1]
assert "raeth_qdma_tx_rollback_allocated_count( linear_txd_num, mapped_page_txd_num)" in rollback
assert "raeth_qdma_tx_rollback_entry_has_page_mapping( j, linear_txd_num, mapped_page_txd_num)" in rollback
assert "dma_unmap_page(&ei_local->qdma_pdev->dev, rollback_desc->txd_info1.SDP, rollback_len, DMA_TO_DEVICE)" in rollback
assert "rollback_len |= rollback_desc->txd_info4.SDL << 14" in rollback
assert "ei_local->skb_free[rollback_idx] = NULL" in rollback
assert "ei_local->free_txd_head[ring_no] = first_ctx_idx" in rollback
assert "atomic_add(rollback_count, &ei_local->free_txd_num[ring_no])" in rollback
assert "return -EIO" in rollback

xmit = compact(function_body(QDMA, "int ei_qdma_start_xmit("))
assert "tx_result = rt2880_qdma_eth_send_tso" in xmit
assert "if (unlikely(tx_result < 0))" in xmit
assert "ei_local->stat.tx_dropped++" in xmit
assert "dev_kfree_skb_any(skb)" in xmit

print("RAETH QDMA TSO DMA-map failure rollback: PASS")
