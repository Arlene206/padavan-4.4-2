#include <stdio.h>

#include "raeth_rx_2b_offset_policy.h"

int
main(void)
{
	if (raeth_rx_2b_offset_enabled(0U))
		return 1;
	if (raeth_rx_2b_offset_enabled(1U))
		return 2;
	if (!raeth_rx_2b_offset_enabled(2U))
		return 3;
	if (raeth_rx_2b_offset_enabled(3U))
		return 4;

	puts("RAETH RX 2-byte offset / NET_IP_ALIGN compatibility policy: PASS");
	return 0;
}
