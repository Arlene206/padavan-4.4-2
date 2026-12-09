#include <assert.h>
#include <stdio.h>
#include "../radius_attr_bounds_policy.h"

int
main(void)
{
	const size_t header = 2;

	assert(!radius_attr_wire_length_valid(8, 0, header));
	assert(!radius_attr_wire_length_valid(8, 1, header));
	assert(!radius_attr_wire_length_valid(8, header - 1, header));
	assert(radius_attr_wire_length_valid(8, header, header));
	assert(radius_attr_wire_length_valid(8, header + 1, header));
	assert(radius_attr_wire_length_valid(8, 8, header));
	assert(!radius_attr_wire_length_valid(8, 9, header));
	assert(!radius_attr_wire_length_valid(0, header, header));
	assert(!radius_attr_wire_length_valid(8, 0, 0));

	assert(radius_attr_payload_length_is_exact(18, header, 16));
	assert(!radius_attr_payload_length_is_exact(17, header, 16));
	assert(!radius_attr_payload_length_is_exact(19, header, 16));
	assert(!radius_attr_payload_length_is_exact(1, header, 16));
	assert(!radius_attr_payload_length_is_exact(18, 0, 16));
	assert(radius_attr_payload_length_is_exact(header, header, 0));

	assert(radius_user_password_length_valid(1, 128));
	assert(radius_user_password_length_valid(128, 128));
	assert(!radius_user_password_length_valid(0, 128));
	assert(!radius_user_password_length_valid(129, 128));
	assert(!radius_user_password_length_valid(1, 0));

	assert(radius_user_password_inputs_valid(1, 1, 1, 1, 1, 128));
	assert(radius_user_password_inputs_valid(1, 1, 128, 1, 1, 128));
	assert(radius_user_password_inputs_valid(1, 1, 16, 0, 0, 128));
	assert(!radius_user_password_inputs_valid(0, 1, 16, 1, 1, 128));
	assert(!radius_user_password_inputs_valid(1, 0, 16, 1, 1, 128));
	assert(!radius_user_password_inputs_valid(1, 1, 16, 0, 1, 128));
	assert(!radius_user_password_inputs_valid(1, 1, 0, 1, 1, 128));
	assert(!radius_user_password_inputs_valid(1, 1, 129, 1, 1, 128));

	puts("802.1x RADIUS attribute wire-length bounds: PASS");
	return 0;
}
