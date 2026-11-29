#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>

#include "udp_io_pktinfo_policy.h"

static void
test_control_truncation_is_rejected_but_payload_truncation_is_separate(void)
{
	errno = 0;
	assert(!udp_io_pktinfo_control_complete(MSG_CTRUNC));
	assert(errno == EMSGSIZE);
	assert(udp_io_pktinfo_control_complete(0));
	assert(udp_io_pktinfo_control_complete(MSG_TRUNC));
	assert(!udp_io_pktinfo_control_complete(MSG_CTRUNC | MSG_TRUNC));
	assert(errno == EMSGSIZE);
}

static void
test_complete_ipv6_packet_info_payload_is_accepted(void)
{
	size_t payload_length = 20U;
	size_t cmsg_length = CMSG_LEN(payload_length);
	size_t control_length = CMSG_SPACE(payload_length);

	assert(udp_io_pktinfo_cmsg_payload_fits(
		control_length, 0U, cmsg_length, payload_length));
}

static void
test_complete_ipv4_packet_info_payload_is_accepted_after_prior_control_data(void)
{
	size_t payload_length = 12U;
	size_t prefix_length = CMSG_SPACE(8U);
	size_t cmsg_length = CMSG_LEN(payload_length);
	size_t control_length = prefix_length + CMSG_SPACE(payload_length);

	assert(udp_io_pktinfo_cmsg_payload_fits(
		control_length, prefix_length, cmsg_length, payload_length));
}

static void
test_short_packet_info_payload_is_rejected_before_copy(void)
{
	size_t payload_length = 20U;
	size_t control_length = CMSG_SPACE(payload_length);

	errno = 0;
	assert(!udp_io_pktinfo_cmsg_payload_fits(
		control_length, 0U, CMSG_LEN(payload_length) - 1U,
		payload_length));
	assert(errno == EMSGSIZE);
}

static void
test_control_record_past_returned_length_is_rejected(void)
{
	size_t payload_length = 20U;
	size_t cmsg_length = CMSG_LEN(payload_length);
	/* Returned length ends exactly at the end of the cmsg payload. */
	size_t control_length = cmsg_length;

	errno = 0;
	assert(!udp_io_pktinfo_cmsg_payload_fits(
		control_length, 1U, cmsg_length, payload_length));
	assert(errno == EMSGSIZE);
}

static void
test_control_offset_past_returned_length_is_rejected(void)
{
	errno = 0;
	assert(!udp_io_pktinfo_cmsg_payload_fits(8U, 9U, 8U, 4U));
	assert(errno == EMSGSIZE);
}

static void
test_overreported_control_record_is_rejected(void)
{
	size_t payload_length = 12U;
	size_t control_length = CMSG_SPACE(payload_length);

	errno = 0;
	assert(!udp_io_pktinfo_cmsg_payload_fits(
		control_length, 0U, control_length + 1U, payload_length));
	assert(errno == EMSGSIZE);
}

int
main(void)
{
	test_control_truncation_is_rejected_but_payload_truncation_is_separate();
	test_complete_ipv6_packet_info_payload_is_accepted();
	test_complete_ipv4_packet_info_payload_is_accepted_after_prior_control_data();
	test_short_packet_info_payload_is_rejected_before_copy();
	test_control_record_past_returned_length_is_rejected();
	test_control_offset_past_returned_length_is_rejected();
	test_overreported_control_record_is_rejected();
	puts("libbb UDP packet-info ancillary bounds regression: PASS");
	return 0;
}
