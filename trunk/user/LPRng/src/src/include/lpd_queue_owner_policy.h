#ifndef LPD_QUEUE_OWNER_POLICY_H
#define LPD_QUEUE_OWNER_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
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

/*
 * Generation-aware status wins over numeric PID liveness. UNKNOWN is kept
 * active (fail-closed); records written before generation tracking retain
 * their historic kill(pid, 0) fallback.
 */
static inline int
lpd_queue_owner_is_active(int has_generation, int generation_state,
                          int legacy_pid_alive)
{
	if (has_generation)
		return generation_state != 0;
	return legacy_pid_alive != 0;
}

/*
 * A generation record without a valid SERVER PID is inconsistent, not proof
 * that its worker is gone. Keep it active so queue scheduling cannot launch a
 * duplicate print attempt. PID-only legacy records retain their old fallback.
 */
static inline int
lpd_queue_owner_record_is_active(int has_generation, pid_t server_pid,
                                 int generation_state,
                                 int legacy_pid_alive)
{
	if (has_generation) {
		if (server_pid <= 1)
			return 1;
		return lpd_queue_owner_is_active(1, generation_state, 0);
	}
	if (server_pid <= 1)
		return 0;
	return lpd_queue_owner_is_active(0, 0, legacy_pid_alive);
}


/*
 * Parse a legacy SERVER field without turning malformed text into PID zero.
 * Preserve errno because this parser is part of a status/liveness decision.
 */
static inline int
lpd_queue_owner_parse_legacy_pid(const char *value, pid_t *server_pid)
{
	const char *digit;
	char *end;
	long parsed;
	int saved_errno, valid = 0;

	if (!value || !*value || !server_pid)
		return -1;
	/* SERVER is emitted as decimal text; reject octal/hex/sign/space aliases. */
	for (digit = value; *digit; ++digit) {
		if (*digit < '0' || *digit > '9')
			return -1;
	}
	saved_errno = errno;
	errno = 0;
	parsed = strtol(value, &end, 10);
	if (errno != ERANGE && end != value && *end == '\0' &&
	    (long)(pid_t)parsed == parsed) {
		*server_pid = (pid_t)parsed;
		valid = 1;
	}
	errno = saved_errno;
	return valid ? 0 : -1;
}

/*
 * A missing field means no owner. A present malformed field is UNKNOWN,
 * while numeric zero is the explicit no-owner sentinel. PID 1 and negative
 * values cannot identify a valid print worker and therefore fail closed.
 */
static inline int
lpd_queue_owner_legacy_record_is_active(int server_field_present,
                                       int server_pid_valid,
                                       pid_t server_pid,
                                       int legacy_pid_alive)
{
	if (!server_field_present)
		return 0;
	if (!server_pid_valid)
		return 1;
	if (server_pid == 0)
		return 0;
	if (server_pid <= 1)
		return 1;
	return legacy_pid_alive != 0;
}

#endif /* LPD_QUEUE_OWNER_POLICY_H */
