#include <assert.h>
#include <stdio.h>

#include "../raeth_qdma_idle_policy.h"

static void test_dma_idle_status_bits(void)
{
	assert(raeth_qdma_dma_idle_status_idle(0, 0x1, 0x2));
	assert(raeth_qdma_dma_idle_status_idle(0x10, 0x1, 0x2));
	assert(!raeth_qdma_dma_idle_status_idle(0x1, 0x1, 0x2));
	assert(!raeth_qdma_dma_idle_status_idle(0x2, 0x1, 0x2));
	assert(!raeth_qdma_dma_idle_status_idle(0x3, 0x1, 0x2));
}

static void test_poll_limit_boundaries(void)
{
	assert(RAETH_QDMA_IDLE_POLL_LIMIT == 1000U);
	assert(!raeth_qdma_idle_poll_limit_reached(0));
	assert(!raeth_qdma_idle_poll_limit_reached(RAETH_QDMA_IDLE_POLL_LIMIT - 1));
	assert(raeth_qdma_idle_poll_limit_reached(RAETH_QDMA_IDLE_POLL_LIMIT));
	assert(raeth_qdma_idle_poll_limit_reached(RAETH_QDMA_IDLE_POLL_LIMIT + 1));
}

int main(void)
{
	test_dma_idle_status_bits();
	test_poll_limit_boundaries();
	puts("RAETH QDMA DMA-idle bounded polling policy: PASS");
	return 0;
}
