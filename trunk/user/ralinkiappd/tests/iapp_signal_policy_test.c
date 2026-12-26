#include <assert.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>

#include "iapp_signal_policy.h"

static iapp_signal_flag_t termination_requested;

static void
request_termination(int signal_number)
{
	(void)signal_number;
	termination_requested = 1;
}

int
main(void)
{
	struct sigaction action;

	memset(&action, 0, sizeof(action));
	action.sa_handler = request_termination;
	assert(sigemptyset(&action.sa_mask) == 0);
	assert(sigaction(SIGUSR1, &action, NULL) == 0);

	termination_requested = 0;
	assert(raise(SIGUSR1) == 0);
	assert(termination_requested == 1);
	return 0;
}
