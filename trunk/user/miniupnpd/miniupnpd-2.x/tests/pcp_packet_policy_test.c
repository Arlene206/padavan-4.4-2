#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

#include "../pcp_packet_policy.h"

static void
test_response_flag_requires_received_header_byte(void)
{
	unsigned char packet[2] = { 2, 0x80 };

	assert(miniupnpd_pcp_response_flag(packet, 2) == 1);
	packet[1] = 0;
	assert(miniupnpd_pcp_response_flag(packet, 2) == 0);
	errno = 0;
	assert(miniupnpd_pcp_response_flag(packet, 1) == -1);
	assert(errno == EMSGSIZE);
	errno = 0;
	assert(miniupnpd_pcp_response_flag(NULL, 2) == -1);
	assert(errno == EMSGSIZE);
}

static void
test_option_length_does_not_narrow_to_16_bits(void)
{
	unsigned int total_length = 0;

	assert(miniupnpd_pcp_option_total_length(0, 4U, &total_length) == 0);
	assert(total_length == 4U);
	assert(miniupnpd_pcp_option_total_length(1, 4U, &total_length) == 0);
	assert(total_length == 8U);
	assert(miniupnpd_pcp_option_total_length(2, 4U, &total_length) == 0);
	assert(total_length == 8U);
	assert(miniupnpd_pcp_option_total_length(3, 4U, &total_length) == 0);
	assert(total_length == 8U);
	assert(miniupnpd_pcp_option_total_length(4, 4U, &total_length) == 0);
	assert(total_length == 8U);
	assert(miniupnpd_pcp_option_total_length(16, 4U, &total_length) == 0);
	assert(total_length == 20U);
	assert(miniupnpd_pcp_option_total_length(65531U, 4U,
	                                        &total_length) == 0);
	assert(total_length == 65536U);
	assert(miniupnpd_pcp_option_total_length(65532U, 4U,
	                                        &total_length) == 0);
	assert(total_length == 65536U);
	assert(miniupnpd_pcp_option_total_length(65535U, 4U,
	                                        &total_length) == 0);
	assert(total_length == 65540U);

	total_length = 123U;
	errno = 0;
	assert(miniupnpd_pcp_option_total_length(1U, UINT_MAX,
	                                        &total_length) == -1);
	assert(errno == EOVERFLOW && total_length == 123U);
	errno = 0;
	assert(miniupnpd_pcp_option_total_length(1U, 4U, NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_response_flag_requires_received_header_byte();
	test_option_length_does_not_narrow_to_16_bits();
	puts("PASS: MiniUPnP PCP header and option-length boundaries");
	return 0;
}
