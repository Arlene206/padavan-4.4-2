#include <assert.h>
#include <stdio.h>
#include "../radius_message_authenticator_policy.h"

int
main(void)
{
	assert(radius_message_authenticator_presence_valid(0, 0));
	assert(radius_message_authenticator_presence_valid(0, 1));
	assert(!radius_message_authenticator_presence_valid(1, 0));
	assert(radius_message_authenticator_presence_valid(1, 1));

	puts("802.1x RADIUS Message-Authenticator presence policy: PASS");
	return 0;
}
