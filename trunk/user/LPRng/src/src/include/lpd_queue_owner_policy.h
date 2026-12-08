#ifndef LPD_QUEUE_OWNER_POLICY_H
#define LPD_QUEUE_OWNER_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>

/* Keep the PID first for atoi()-based legacy readers; append Linux start_time. */
static inline int
lpd_queue_owner_record_format(char *buffer, size_t capacity, pid_t pid,
                              unsigned long long start_time)
{
	int length;

	if (!buffer || capacity == 0 || pid <= 1 || start_time == 0) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(buffer, capacity, "%ld %llu", (long)pid, start_time);
	if (length < 0 || (size_t)length >= capacity) {
		buffer[0] = '\0';
		errno = EOVERFLOW;
		return -1;
	}
	return length;
}

#endif /* LPD_QUEUE_OWNER_POLICY_H */
