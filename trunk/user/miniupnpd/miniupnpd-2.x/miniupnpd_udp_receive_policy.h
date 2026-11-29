#ifndef MINIUPNPD_UDP_RECEIVE_POLICY_H
#define MINIUPNPD_UDP_RECEIVE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>

/* A UDP payload must be complete before any protocol parser sees it. */
static inline int
miniupnpd_udp_receive_is_complete(ssize_t received, size_t capacity,
                                  int message_flags)
{
	if (received < 0)
		return 0;
	if ((size_t)received > capacity ||
	    (message_flags & (MSG_TRUNC | MSG_CTRUNC)) != 0) {
		errno = EMSGSIZE;
		return 0;
	}
	return 1;
}

#endif /* MINIUPNPD_UDP_RECEIVE_POLICY_H */
