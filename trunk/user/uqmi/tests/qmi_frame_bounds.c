#include <assert.h>
#include <stdio.h>

#include "../uqmi-qmi-frame-policy.h"

static void
test_valid_control_and_service_frames(void)
{
	/* Empty and populated QMI_CTL and service frames. */
	assert(uqmi_qmi_frame_payload_is_bounded(1U, 12U, 12U, 0U));
	assert(uqmi_qmi_frame_payload_is_bounded(1U, 17U, 12U, 5U));
	assert(uqmi_qmi_frame_payload_is_bounded(1U, 13U, 13U, 0U));
	assert(uqmi_qmi_frame_payload_is_bounded(1U, 20U, 13U, 7U));
}

static void
test_malformed_outer_and_inner_lengths_are_rejected(void)
{
	assert(!uqmi_qmi_frame_payload_is_bounded(0U, 12U, 12U, 0U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 11U, 12U, 0U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 12U, 12U, 1U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 17U, 12U, 4U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 17U, 12U, 6U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 13U, 13U, 1U));
	assert(!uqmi_qmi_frame_payload_is_bounded(1U, 13U, 13U, 0xffffffffU));
}

int
main(void)
{
	test_valid_control_and_service_frames();
	test_malformed_outer_and_inner_lengths_are_rejected();
	puts("uqmi inbound QMUX/TLV frame-length bounds: PASS");
	return 0;
}
