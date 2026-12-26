#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "../miniupnpd_control_accept_policy.h"

int
main(void)
{
	assert(!miniupnpd_control_accept_error_should_log(EINTR));
	assert(!miniupnpd_control_accept_error_should_log(EAGAIN));
	assert(!miniupnpd_control_accept_error_should_log(EWOULDBLOCK));
	assert(miniupnpd_control_accept_error_should_log(EBADF));
	assert(miniupnpd_control_accept_error_should_log(EMFILE));
	assert(miniupnpd_control_accept_error_should_log(ECONNABORTED));
	puts("PASS: MiniUPnP control socket accept error policy");
	return 0;
}
