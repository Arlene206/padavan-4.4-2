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

	puts("802.1x RADIUS attribute wire-length bounds: PASS");
	return 0;
}
