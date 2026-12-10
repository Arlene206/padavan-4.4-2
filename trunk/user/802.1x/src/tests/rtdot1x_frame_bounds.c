#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../rtdot1x_frame_bounds_policy.h"

static void
test_negative_length_is_rejected_before_conversion(void)
{
	size_t payload_length = 99;

	assert(rtdot1x_frame_payload_length(-1, 14U, &payload_length) ==
	       EMSGSIZE);
	assert(payload_length == 0);
}

static void
test_empty_and_short_ethernet_headers_are_rejected(void)
{
	const int lengths[] = { 0, 1, 13, 14 };
	unsigned int i;

	for (i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
		size_t payload_length = 99;

		assert(rtdot1x_frame_payload_length(lengths[i], 14U,
		                                    &payload_length) == EMSGSIZE);
		assert(payload_length == 0);
	}
}

static void
test_payload_length_is_exact_after_complete_header(void)
{
	size_t payload_length = 0;

	assert(rtdot1x_frame_payload_length(15, 14U, &payload_length) == 0);
	assert(payload_length == 1);
	assert(rtdot1x_frame_payload_length(60, 14U, &payload_length) == 0);
	assert(payload_length == 46);
}

static void
test_missing_output_pointer_is_rejected(void)
{
	assert(rtdot1x_frame_payload_length(60, 14U, NULL) == EINVAL);
}

int
main(void)
{
	test_negative_length_is_rejected_before_conversion();
	test_empty_and_short_ethernet_headers_are_rejected();
	test_payload_length_is_exact_after_complete_header();
	test_missing_output_pointer_is_rejected();
	puts("802.1x receive-frame length bounds policy: PASS");
	return 0;
}
