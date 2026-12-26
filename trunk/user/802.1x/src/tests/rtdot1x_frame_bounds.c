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

static void
test_eapol_header_requires_complete_minimum_length(void)
{
	size_t offset = 99, payload = 99;

	assert(rtdot1x_eapol_frame_layout(0, 0, 8U, 4U,
					 &offset, &payload) == EMSGSIZE);
	assert(offset == 0 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(3, 0, 8U, 4U,
					 &offset, &payload) == EMSGSIZE);
	assert(rtdot1x_eapol_frame_layout(4, 0, 8U, 4U,
					 &offset, &payload) == 0);
	assert(offset == 0 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(7, 0, 8U, 4U,
					 &offset, &payload) == 0);
	assert(offset == 0 && payload == 3);
}

static void
test_snap_envelope_is_fully_subtracted_before_length_check(void)
{
	size_t offset = 99, payload = 99;

	assert(rtdot1x_eapol_frame_layout(7, 1, 8U, 4U,
					 &offset, &payload) == EMSGSIZE);
	assert(offset == 0 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(8, 1, 8U, 4U,
					 &offset, &payload) == EMSGSIZE);
	assert(offset == 0 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(11, 1, 8U, 4U,
					 &offset, &payload) == EMSGSIZE);
	assert(offset == 0 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(12, 1, 8U, 4U,
					 &offset, &payload) == 0);
	assert(offset == 8 && payload == 0);
	assert(rtdot1x_eapol_frame_layout(19, 1, 8U, 4U,
					 &offset, &payload) == 0);
	assert(offset == 8 && payload == 7);
}

static void
test_eapol_layout_rejects_invalid_arguments(void)
{
	size_t offset = 1, payload = 1;

	assert(rtdot1x_eapol_frame_layout(12, 2, 8U, 4U,
					 &offset, &payload) == EINVAL);
	assert(rtdot1x_eapol_frame_layout(12, 1, 0, 4U,
					 &offset, &payload) == EINVAL);
	assert(rtdot1x_eapol_frame_layout(12, 0, 8U, 0,
					 &offset, &payload) == EINVAL);
	assert(rtdot1x_eapol_frame_layout(12, 0, 8U, 4U,
					 NULL, &payload) == EINVAL);
	assert(rtdot1x_eapol_frame_layout(12, 0, 8U, 4U,
					 &offset, NULL) == EINVAL);
}


static void
test_only_implemented_eapol_types_are_accepted(void)
{
	assert(rtdot1x_eapol_type_is_handled(0, 0, 1, 2, 4));
	assert(rtdot1x_eapol_type_is_handled(1, 0, 1, 2, 4));
	assert(rtdot1x_eapol_type_is_handled(2, 0, 1, 2, 4));
	assert(rtdot1x_eapol_type_is_handled(4, 0, 1, 2, 4));
	assert(!rtdot1x_eapol_type_is_handled(3, 0, 1, 2, 4));
	assert(!rtdot1x_eapol_type_is_handled(5, 0, 1, 2, 4));
	assert(!rtdot1x_eapol_type_is_handled(255, 0, 1, 2, 4));
}



static void
test_eap_packets_logoff_and_asf_require_existing_station(void)
{
	assert(rtdot1x_eapol_type_requires_existing_station(0, 0, 2, 4));
	assert(rtdot1x_eapol_type_requires_existing_station(2, 0, 2, 4));
	assert(rtdot1x_eapol_type_requires_existing_station(4, 0, 2, 4));
	assert(!rtdot1x_eapol_type_requires_existing_station(1, 0, 2, 4));
	assert(!rtdot1x_eapol_type_requires_existing_station(3, 0, 2, 4));
}



static void
test_only_supplicant_eap_responses_with_complete_type_are_accepted(void)
{
	assert(rtdot1x_eap_response_payload_valid(2U, 2U, 5U, 5U, 4U));
	assert(rtdot1x_eap_response_payload_valid(2U, 2U, 8U, 5U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(1U, 2U, 5U, 5U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(3U, 2U, 5U, 5U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(4U, 2U, 5U, 5U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(2U, 2U, 4U, 4U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(2U, 2U, 5U, 4U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(2U, 2U, 7U, 8U, 4U));
	assert(!rtdot1x_eap_response_payload_valid(2U, 2U, 8U, 5U, 0U));
}

static void
test_eapol_start_and_logoff_require_empty_payloads(void)
{
	assert(rtdot1x_eapol_control_payload_valid(1U, 1U, 2U, 0U));
	assert(!rtdot1x_eapol_control_payload_valid(1U, 1U, 2U, 1U));
	assert(rtdot1x_eapol_control_payload_valid(2U, 1U, 2U, 0U));
	assert(!rtdot1x_eapol_control_payload_valid(2U, 1U, 2U, 1U));
	assert(rtdot1x_eapol_control_payload_valid(0U, 1U, 2U, 8U));
}

int
main(void)
{
	test_negative_length_is_rejected_before_conversion();
	test_empty_and_short_ethernet_headers_are_rejected();
	test_payload_length_is_exact_after_complete_header();
	test_missing_output_pointer_is_rejected();
	test_eapol_header_requires_complete_minimum_length();
	test_snap_envelope_is_fully_subtracted_before_length_check();
	test_eapol_layout_rejects_invalid_arguments();
	test_only_implemented_eapol_types_are_accepted();
	test_only_supplicant_eap_responses_with_complete_type_are_accepted();
	test_eapol_start_and_logoff_require_empty_payloads();
	test_eap_packets_logoff_and_asf_require_existing_station();
	puts("802.1x receive-frame length bounds policy: PASS");
	return 0;
}
