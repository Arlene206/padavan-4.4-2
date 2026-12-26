#ifndef INFOSVR_IO_POLICY_H
#define INFOSVR_IO_POLICY_H

#include <errno.h>

#define INFOSVR_IO_MAX_INTERRUPTS 8U

/*
 * Socket timeouts and interrupted syscalls are transient. Bound consecutive
 * retries so unrelated signal storms cannot pin the discovery daemon forever.
 */
static inline int
infosvr_io_retry_interrupted(unsigned int *interruptions)
{
	if (!interruptions) {
		errno = EINVAL;
		return 0;
	}
	if (*interruptions >= INFOSVR_IO_MAX_INTERRUPTS)
		return 0;
	++*interruptions;
	return 1;
}

/* Socket timeouts and interrupted syscalls are transient; other I/O errors are fatal. */
static inline int
infosvr_io_error_retryable(int error_number)
{
	return error_number == EINTR ||
	       error_number == EAGAIN ||
	       error_number == EWOULDBLOCK;
}

#endif /* INFOSVR_IO_POLICY_H */
