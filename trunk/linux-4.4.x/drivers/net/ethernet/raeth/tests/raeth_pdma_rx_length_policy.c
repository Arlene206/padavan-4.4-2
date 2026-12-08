#include <limits.h>
#include <stdio.h>

#include "raeth_pdma_rx_length_policy.h"

int
main(void)
{
	if (!raeth_pdma_rx_length_valid(14U, 1500U, 14U))
		return 1;
	if (raeth_pdma_rx_length_valid(13U, 1500U, 14U))
		return 2;
	if (raeth_pdma_rx_length_valid(0U, 1500U, 14U))
		return 3;
	if (!raeth_pdma_rx_length_valid(1500U, 1500U, 14U))
		return 4;
	if (raeth_pdma_rx_length_valid(1501U, 1500U, 14U))
		return 5;
	if (raeth_pdma_rx_length_valid(14U, 13U, 14U))
		return 6;
	if (!raeth_pdma_rx_length_valid(UINT_MAX, UINT_MAX, 14U))
		return 7;
	if (raeth_pdma_rx_length_valid(UINT_MAX, 1500U, 14U))
		return 8;

	puts("RAETH PDMA RX mapped-length policy: PASS");
	return 0;
}
