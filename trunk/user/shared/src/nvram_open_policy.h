#ifndef PADAVAN_NVRAM_OPEN_POLICY_H
#define PADAVAN_NVRAM_OPEN_POLICY_H

#include <fcntl.h>
#include "process_io_retry_policy.h"

/* NVRAM descriptors must not escape the locked adapter across exec(). */
static inline int
nvram_device_open_flags(void)
{
	return O_RDWR | O_CLOEXEC;
}

/*
 * NVRAM device open is side-effect free until a descriptor is returned.
 * Retry only EINTR, with the shared finite budget, so a signal does not turn
 * a harmless interrupted open into a transient NVRAM transaction failure.
 */
static inline int
nvram_device_open_with_ops(const char *path,
			   process_io_open_callback open_fn,
			   void *context)
{
	return process_io_open_with_retry(path, nvram_device_open_flags(),
					  open_fn, context);
}

static inline int
nvram_device_open(const char *path)
{
	return nvram_device_open_with_ops(
		path, process_io_system_open, NULL);
}

#endif /* PADAVAN_NVRAM_OPEN_POLICY_H */
