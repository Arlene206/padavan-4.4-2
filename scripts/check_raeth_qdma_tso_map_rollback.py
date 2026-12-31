#!/usr/bin/env python3
"""Verify QDMA TSO DMA-map ownership, rollback, completion and teardown."""
from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
QDMA = (ROOT / "raether_qdma.c").read_text()
HEADER = (ROOT / "raether.h").read_text()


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

assert "struct raeth_qdma_tx_page_mapping *qdma_tx_page_mapping;" in HEADER
assert '#include "raeth_qdma_tx_map_rollback_policy.h"' in QDMA

allocator = compact(function_body(QDMA, "bool qdma_tx_desc_alloc(void)"))
assert "kcalloc(num_tx_desc, sizeof(*ei_local->qdma_tx_page_mapping), GFP_KERNEL)" in allocator
assert "if (!ei_local->qdma_tx_page_mapping)" in allocator

tso = compact(function_body(QDMA, "int rt2880_qdma_eth_send_tso("))
assert tso.count("get_free_txd(ei_local, ring_no)") == 3
assert "linear_txd_num = cal_frag_txd_num(len)" in tso
assert "first_ctx_idx = ctx_idx" in tso
map_error_at = tso.index("dma_mapping_error")
record_at = tso.index("raeth_qdma_tx_page_mapping_record")
mapped_count_at = tso.index("mapped_page_txd_num++")
assert map_error_at < record_at < mapped_count_at
assert "goto err_dma_map" in tso
publish_at = tso.index("sys_reg_write(QTX_CTX_PTR")
assert tso.index("goto err_dma_map") < publish_at < tso.index("err_dma_map:")

rollback = tso.split("err_dma_map:", 1)[1]
assert "raeth_qdma_tx_rollback_allocated_count( linear_txd_num, mapped_page_txd_num)" in rollback
assert "raeth_qdma_tx_rollback_entry_has_page_mapping( j, linear_txd_num, mapped_page_txd_num)" in rollback
assert "raeth_qdma_tx_page_mapping_take(" in rollback
assert "(dma_addr_t)rollback_dma_addr" in rollback
assert "rollback_desc->txd_info1" not in rollback
assert "ei_local->skb_free[rollback_idx] = NULL" in rollback
assert "ei_local->free_txd_head[ring_no] = first_ctx_idx" in rollback
assert "atomic_add(rollback_count, &ei_local->free_txd_num[ring_no])" in rollback
assert "return -EIO" in rollback

completion = compact(function_body(QDMA, "int ei_qdma_xmit_housekeeping("))
completion_unmap = completion.index("dma_unmap_page(")
completion_free = completion.index("dev_kfree_skb_any(")
completion_clear = completion.index("ei_local->skb_free[ctx_offset] = 0")
assert completion.index("raeth_qdma_tx_page_mapping_take(") < completion_unmap < completion_free < completion_clear
assert "&ei_local->qdma_tx_page_mapping[ctx_offset]" in completion

deinit = compact(function_body(QDMA, "void fe_qdma_tx_dma_deinit("))
deinit_unmap = deinit.index("dma_unmap_page(")
mapping_free = deinit.index("kfree(ei_local->qdma_tx_page_mapping)")
ring_free = deinit.index("dma_free_coherent(")
skb_free = deinit.index("dev_kfree_skb_any(")
assert deinit.index("raeth_qdma_tx_page_mapping_take(") < deinit_unmap < mapping_free < ring_free < skb_free

xmit = compact(function_body(QDMA, "int ei_qdma_start_xmit("))
assert "tx_result = rt2880_qdma_eth_send_tso" in xmit
assert "if (unlikely(tx_result < 0))" in xmit
assert "ei_local->stat.tx_dropped++" in xmit
assert "dev_kfree_skb_any(skb)" in xmit

print("RAETH QDMA TSO DMA-map ownership and lifetime: PASS")
