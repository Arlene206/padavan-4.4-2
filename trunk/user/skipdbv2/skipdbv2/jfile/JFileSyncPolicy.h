/* Bounded retry policy for synchronous filesystem durability barriers. */
#ifndef JFILE_SYNC_POLICY_DEFINED
#define JFILE_SYNC_POLICY_DEFINED 1

#include <errno.h>
#include <stddef.h>

#define JFILE_SYNC_MAX_INTERRUPTS 8U
typedef int (*JFileSyncOperation_)(int);

/* Failed sync barriers propagate to the caller, which fails the transaction. */
static int JFile_retrySyncOperation_(JFileSyncOperation_ operation, int fd)
{
	unsigned int interruptions = 0;

	if (operation == NULL || fd < 0) {
		errno = fd < 0 ? EBADF : EINVAL;
		return -1;
	}
	for (;;) {
		int result = operation(fd);

		if (result != -1 || errno != EINTR)
			return result;
		if (interruptions >= JFILE_SYNC_MAX_INTERRUPTS)
			return -1;
		++interruptions;
	}
}

#endif
