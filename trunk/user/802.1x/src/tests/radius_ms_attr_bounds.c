#include <assert.h>
#include <stdio.h>
#include "../radius_ms_attr_policy.h"

int
main(void)
{
	const size_t header = 2;

	assert(!radius_ms_vendor_subattr_length_valid(8, 0, header));
	assert(!radius_ms_vendor_subattr_length_valid(8, 1, header));
	assert(!radius_ms_vendor_subattr_length_valid(8, header - 1, header));
	assert(radius_ms_vendor_subattr_length_valid(8, header, header));
	assert(radius_ms_vendor_subattr_length_valid(8, header + 1, header));
	assert(radius_ms_vendor_subattr_length_valid(8, 8, header));
	assert(!radius_ms_vendor_subattr_length_valid(8, 9, header));
	assert(!radius_ms_vendor_subattr_length_valid(0, header, header));
	assert(!radius_ms_vendor_subattr_length_valid(8, 0, 0));

	puts("802.1x Microsoft RADIUS vendor subattribute length bounds: PASS");
	return 0;
}
