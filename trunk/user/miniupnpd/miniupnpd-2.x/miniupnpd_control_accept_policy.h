#ifndef MINIUPNPD_CONTROL_ACCEPT_POLICY_H
#define MINIUPNPD_CONTROL_ACCEPT_POLICY_H

#include <errno.h>

/* EINTR and a drained non-blocking listener are normal accept outcomes. */
static inline int
miniupnpd_control_accept_error_should_log(int error)
{
	return error != EINTR && error != EAGAIN && error != EWOULDBLOCK;
}

#endif /* MINIUPNPD_CONTROL_ACCEPT_POLICY_H */
