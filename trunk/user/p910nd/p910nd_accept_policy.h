#ifndef P910ND_ACCEPT_POLICY_H
#define P910ND_ACCEPT_POLICY_H

#include <errno.h>

/*
 * Linux accept(2) can return errors from an already-pending TCP connection
 * instead of returning its descriptor. They do not invalidate the listening
 * socket; retry so one failed peer handshake cannot terminate the daemon.
 */
static inline int
p910nd_accept_error_should_retry(int error)
{
	return error == EINTR ||
	       error == ECONNABORTED ||
	       error == EAGAIN ||
	       error == EWOULDBLOCK ||
	       error == ENETDOWN ||
	       error == EPROTO ||
	       error == ENOPROTOOPT ||
	       error == EHOSTDOWN ||
	       error == ENONET ||
	       error == EHOSTUNREACH ||
	       error == EOPNOTSUPP ||
	       error == ENETUNREACH;
}

#endif
