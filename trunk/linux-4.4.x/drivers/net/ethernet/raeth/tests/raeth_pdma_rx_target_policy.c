#include <stdio.h>

#include "raeth_pdma_rx_target_policy.h"

int
main(void)
{
	if (!raeth_pdma_rx_target_valid(0U, 0))
		return 1;
	if (!raeth_pdma_rx_target_valid(1U, 0))
		return 2;
	if (!raeth_pdma_rx_target_valid(2U, 1))
		return 3;
	if (raeth_pdma_rx_target_valid(2U, 0))
		return 4;
	if (!raeth_pdma_rx_target_valid(3U, 0))
		return 5;

	puts("RAETH PDMA RX target availability policy: PASS");
	return 0;
}
