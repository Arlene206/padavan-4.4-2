#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../radius_buffer_rebase_policy.h"

int
main(void)
{
	unsigned char *old_buffer, *new_buffer, *other_buffer, *rebased;
	size_t offset;

	old_buffer = malloc(64);
	new_buffer = malloc(128);
	other_buffer = malloc(8);
	assert(old_buffer != NULL && new_buffer != NULL && other_buffer != NULL);
	memset(old_buffer, 0x5a, 64);
	memset(new_buffer, 0, 128);

	assert(radius_buffer_pointer_offset(old_buffer, 64, old_buffer + 17,
					    2, &offset));
	assert(offset == 17);
	memcpy(new_buffer, old_buffer, 64);
	rebased = radius_buffer_pointer_rebase(new_buffer, offset);
	assert(rebased == new_buffer + 17);
	assert(rebased[0] == 0x5a && rebased[1] == 0x5a);

	assert(radius_buffer_pointer_offset(old_buffer, 64, old_buffer + 62,
					    2, &offset));
	assert(offset == 62);
	assert(!radius_buffer_pointer_offset(old_buffer, 64, old_buffer + 63,
					     2, &offset));
	assert(!radius_buffer_pointer_offset(old_buffer, 24, old_buffer + 40,
					     2, &offset));
	assert(!radius_buffer_pointer_offset(old_buffer, 64, old_buffer,
					     0, &offset));
	assert(!radius_buffer_pointer_offset(NULL, 64, old_buffer,
					     1, &offset));
	assert(!radius_buffer_pointer_offset(old_buffer, 64, old_buffer,
					     1, NULL));
	assert(!radius_buffer_pointer_offset(old_buffer, 64, other_buffer,
					     1, &offset));

	free(other_buffer);
	free(new_buffer);
	free(old_buffer);
	puts("802.1x RADIUS attribute pointer rebase policy: PASS");
	return 0;
}
