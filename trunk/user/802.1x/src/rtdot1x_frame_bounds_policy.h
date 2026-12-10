#ifndef RTDOT1X_FRAME_BOUNDS_POLICY_H
#define RTDOT1X_FRAME_BOUNDS_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * priv_rec is a packed 14-byte Ethernet header followed by xframe[1].
 * recv() returns a signed length. Reject zero/short datagrams before
 * converting it to size_t, otherwise len - header_offset wraps to a huge
 * positive payload length and lets truncated frames reach packet parsing.
 */
static inline int
rtdot1x_frame_payload_length(int received_length, size_t payload_offset,
                              size_t *payload_length)
{
	if (!payload_length)
		return EINVAL;
	*payload_length = 0;
	if (received_length < 0 ||
	    (size_t)received_length <= payload_offset)
		return EMSGSIZE;
	*payload_length = (size_t)received_length - payload_offset;
	return 0;
}

#endif /* RTDOT1X_FRAME_BOUNDS_POLICY_H */
