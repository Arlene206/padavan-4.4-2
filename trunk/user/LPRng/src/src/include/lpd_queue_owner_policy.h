#ifndef LPD_QUEUE_OWNER_POLICY_H
#define LPD_QUEUE_OWNER_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>
#include <process_inventory.h>

/* Preserve UNKNOWN so callers fail closed instead of starting a duplicate
 * queue worker when a PID-file or procfs read is inconclusive. */
static inline int
lpd_queue_owner_presence_pid(enum process_presence presence, pid_t pid)
{
	if (presence == PROCESS_PRESENCE_RUNNING) {
		if (pid <= 1) {
			errno = EPROTO;
			return -1;
		}
		errno = 0;
		return (int)pid;
	}
	if (presence == PROCESS_PRESENCE_ABSENT) {
		errno = 0;
		return 0;
	}
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
	errno = EINVAL;
	return -1;
}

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


/* Compare a recorded job owner with one live /proc process generation. */
static inline int
lpd_queue_owner_generation_matches(pid_t expected_pid, pid_t record_pid,
                                   unsigned long long record_start_time,
                                   pid_t actual_pid,
                                   unsigned long long actual_start_time)
{
	if (expected_pid <= 1 || record_pid <= 1 || record_start_time == 0ULL ||
	    actual_pid <= 1 || actual_start_time == 0ULL) {
		errno = EINVAL;
		return -1;
	}
	if (expected_pid != record_pid) {
		errno = EPROTO;
		return -1;
	}
	if (actual_pid != expected_pid ||
	    actual_start_time != record_start_time) {
		errno = ESRCH;
		return 0;
	}
	errno = 0;
	return 1;
}

#endif /* LPD_QUEUE_OWNER_POLICY_H */
