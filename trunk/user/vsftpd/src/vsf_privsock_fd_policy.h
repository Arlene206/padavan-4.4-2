#ifndef VSF_PRIVSOCK_FD_POLICY_H
#define VSF_PRIVSOCK_FD_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/socket.h>
#include "vsf_sysutil_io_retry_policy.h"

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

/*
 * Bound interrupted descriptor-passing operations; successful byte transfers
 * reset the consecutive-interruption budget.
 */
static inline int
vsf_privsock_io_should_retry(int syscall_result, int error_number,
                             unsigned int *retry_count)
{
	return vsf_sysutil_io_retry_decision(syscall_result, error_number,
					     retry_count);
}

#endif /* VSF_PRIVSOCK_FD_POLICY_H */
