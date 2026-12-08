#ifndef WSD_DATAGRAM_RECEIVE_POLICY_H
#define WSD_DATAGRAM_RECEIVE_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <sys/socket.h>
#include <sys/types.h>
/* A datagram truncated by recvmsg() must never reach the XML parser. */
static inline int
wsd_datagram_receive_is_truncated(ssize_t received, size_t capacity,
                                  int message_flags)
{
	if (received < 0)
		return 0;
	if ((message_flags & MSG_TRUNC) != 0 || (size_t)received > capacity) {
		errno = EMSGSIZE;
		return 1;
	}
	return 0;
}
#endif /* WSD_DATAGRAM_RECEIVE_POLICY_H */
