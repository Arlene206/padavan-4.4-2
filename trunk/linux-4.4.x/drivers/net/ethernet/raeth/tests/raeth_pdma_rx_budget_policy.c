#include <stdio.h>

#include "raeth_rx_budget_policy.h"

int
main(void)
{
	if (!raeth_rx_budget_exhausted(0, 0))
		return 1;
	if (!raeth_rx_budget_exhausted(0, -1))
		return 2;
	if (raeth_rx_budget_exhausted(0, 1))
		return 3;
	if (!raeth_rx_budget_exhausted(1, 1))
		return 4;
	if (raeth_rx_budget_exhausted(63, 64))
		return 5;
	if (!raeth_rx_budget_exhausted(64, 64))
		return 6;
	if (!raeth_rx_budget_exhausted(65, 64))
		return 7;

	puts("RAETH NAPI RX budget policy: PASS");
	return 0;
}
