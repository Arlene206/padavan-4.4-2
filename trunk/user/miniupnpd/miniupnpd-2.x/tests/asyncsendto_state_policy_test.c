#include <assert.h>
#include <stdio.h>

#include "asyncsendto_state_policy.h"

struct queued_send {
	enum miniupnpd_asyncsendto_state state;
};

int main(void)
{
	enum miniupnpd_asyncsendto_state state;
	struct queued_send queued;

	state = MINIUPNPD_ASYNCSENDTO_SCHEDULED;
	queued.state = state;
	assert(queued.state == MINIUPNPD_ASYNCSENDTO_SCHEDULED);
	assert((int)queued.state == 1);

	state = MINIUPNPD_ASYNCSENDTO_WAIT_READY;
	queued.state = state;
	assert(queued.state == MINIUPNPD_ASYNCSENDTO_WAIT_READY);
	assert((int)queued.state == 2);

	state = MINIUPNPD_ASYNCSENDTO_SEND_NOW;
	queued.state = state;
	assert(queued.state == MINIUPNPD_ASYNCSENDTO_SEND_NOW);
	assert((int)queued.state == 3);

	puts("MiniUPnP async-send shared queued state values: PASS");
	return 0;
}
