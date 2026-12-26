#include <assert.h>
#include <stdio.h>
#include "../radius_message_finish_policy.h"

int
main(void)
{
	assert(radius_message_finish_length_valid(20, 0, 65535));
	assert(radius_message_finish_length_valid(20, 18, 65535));
	assert(radius_message_finish_length_valid(65517, 18, 65535));
	assert(!radius_message_finish_length_valid(65518, 18, 65535));
	assert(!radius_message_finish_length_valid(65536, 0, 65535));
	assert(!radius_message_finish_length_valid(50, 65500, 65535));
	assert(radius_message_finish_length_valid(0, 65535, 65535));

	puts("802.1x RADIUS message finalization length policy: PASS");
	return 0;
}
