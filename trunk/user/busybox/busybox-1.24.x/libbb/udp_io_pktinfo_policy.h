#ifndef UDP_IO_PKTINFO_POLICY_H
#define UDP_IO_PKTINFO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/socket.h>

/*
 * recvmsg() may shorten the returned ancillary buffer. A matching packet-info
 * header is not sufficient: validate the whole payload against msg_controllen
 * before reading destination address or interface-index fields.
 */
/*
 * A truncated control buffer can omit the destination packet-info record
 * entirely, leaving callers with no trustworthy local address or scope ID.
 * MSG_TRUNC only describes payload bytes and is handled by the caller.
 */
static inline int
udp_io_pktinfo_control_complete(int message_flags)
{
	if (message_flags & MSG_CTRUNC) {
		errno = EMSGSIZE;
		return 0;
	}
	return 1;
}

static inline int
udp_io_pktinfo_cmsg_payload_fits(size_t control_length,
				 size_t control_offset,
				 size_t cmsg_length,
				 size_t payload_length)
{
	size_t remaining;

	if (control_offset > control_length) {
		errno = EMSGSIZE;
		return 0;
	}
	remaining = control_length - control_offset;
	if (cmsg_length < CMSG_LEN(payload_length) ||
	    cmsg_length > remaining) {
		errno = EMSGSIZE;
		return 0;
	}
	return 1;
}

#endif /* UDP_IO_PKTINFO_POLICY_H */
