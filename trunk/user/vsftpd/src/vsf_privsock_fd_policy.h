#ifndef VSF_PRIVSOCK_FD_POLICY_H
#define VSF_PRIVSOCK_FD_POLICY_H

#include <sys/socket.h>

/*
 * The privilege-separation socket must carry exactly one SCM_RIGHTS
 * descriptor. Reject truncated control data, unexpected control types,
 * malformed lengths and additional ancillary messages.
 */
static inline int
vsf_privsock_fd_message_is_valid(struct msghdr *message,
                                 struct cmsghdr *control)
{
	if (message == NULL || control == NULL ||
	    (message->msg_flags & MSG_CTRUNC) != 0)
		return 0;
	if (control->cmsg_level != SOL_SOCKET ||
	    control->cmsg_type != SCM_RIGHTS ||
	    control->cmsg_len != CMSG_LEN(sizeof(int)))
		return 0;
	if (CMSG_NXTHDR(message, control) != NULL)
		return 0;
	return 1;
}

#endif /* VSF_PRIVSOCK_FD_POLICY_H */
