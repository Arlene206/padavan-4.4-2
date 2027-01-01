#!/usr/bin/env python3
"""Verify bounded QDMA idle polling and error propagation by init callers."""
from pathlib import Path

ROOT = Path("trunk/linux-4.4.x/drivers/net/ethernet/raeth")
QDMA = (ROOT / "raether_qdma.c").read_text()
RAETHER = (ROOT / "raether.c").read_text()

def compact(source: str) -> str:
    return " ".join(source.split())

def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for position in range(opening, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:position]
    raise AssertionError(f"unterminated function: {signature}")

assert '#include "raeth_qdma_idle_policy.h"' in QDMA
wait = compact(function_body(QDMA, "int fe_qdma_wait_dma_idle(void)"))
assert "for (loop_cnt = 0; !raeth_qdma_idle_poll_limit_reached(loop_cnt); ++loop_cnt)" in wait
assert "reg_val = sys_reg_read(QDMA_GLO_CFG)" in wait
assert "raeth_qdma_dma_idle_status_idle( reg_val, RX_DMA_BUSY, TX_DMA_BUSY)" in wait
assert "return -ETIMEDOUT" in wait
assert "while (1)" not in wait

for signature, following in (
    ("int ei_init_qtx_prx(struct net_device *dev)", "err = fe_qdma_rx_dma_init(dev)"),
    ("int ei_init_qtx_qrx(struct net_device *dev)", "err = fe_qdma_rx_dma_init(dev)"),
):
    body = compact(function_body(RAETHER, signature))
    wait_at = body.index("err = fe_qdma_wait_dma_idle()")
    check_at = body.index("if (err)", wait_at)
    return_at = body.index("return err", check_at)
    init_at = body.index(following, return_at)
    assert wait_at < check_at < return_at < init_at

print("RAETH QDMA idle timeout and initialization error propagation: PASS")
