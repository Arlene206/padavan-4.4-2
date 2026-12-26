#ifndef BB_PGREP_PID_POLICY_H
#define BB_PGREP_PID_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

typedef ssize_t (*pgrep_pid_read_callback_t)(int fd, void *buffer,
                                             size_t length, void *context);

/*
 * Read a complete procfs record even when read(2) returns short fragments.
 * If the destination fills, probe one extra byte so a truncated cmdline can
 * never satisfy a false whole-command (-fx) match.
 */
static inline int
pgrep_pid_read_bounded_record_with(int fd, char *buffer, size_t capacity,
                                   size_t *length,
                                   pgrep_pid_read_callback_t read_callback,
                                   void *context)
{
	size_t used = 0;

	if (!buffer || capacity < 2U || !length || !read_callback) {
		errno = EINVAL;
		return -1;
	}

	while (used < capacity - 1U) {
		ssize_t bytes = read_callback(fd, buffer + used,
					      capacity - 1U - used, context);

		if (bytes < 0) {
			errno = errno ? errno : EIO;
			return -1;
		}
		if (bytes == 0)
			break;
		if ((size_t)bytes > capacity - 1U - used) {
			errno = EIO;
			return -1;
		}
		used += (size_t)bytes;
	}

	if (used == capacity - 1U) {
		char overflow;
		ssize_t bytes = read_callback(fd, &overflow, 1U, context);

		if (bytes < 0) {
			errno = errno ? errno : EIO;
			return -1;
		}
		if (bytes > 1) {
			errno = EIO;
			return -1;
		}
		if (bytes > 0) {
			errno = EOVERFLOW;
			return -1;
		}
	}

	buffer[used] = '\0';
	*length = used;
	errno = 0;
	return 0;
}

static inline int
pgrep_stat_unsigned_field(const char **cursor, const char *end,
                          unsigned int *value)
{
	const char *digits;
	unsigned long parsed = 0;

	if (!cursor || !*cursor || !value || *cursor >= end)
		return 0;
	digits = *cursor;
	while (*cursor < end && **cursor >= '0' && **cursor <= '9') {
		unsigned int digit = (unsigned int)(**cursor - '0');
		if (parsed > (UINT_MAX - digit) / 10UL)
			return 0;
		parsed = parsed * 10UL + digit;
		++*cursor;
	}
	if (*cursor == digits || *cursor >= end || **cursor != ' ')
		return 0;
	++*cursor;
	*value = (unsigned int)parsed;
	return 1;
}

/* Extract only fields that pgrep's selection semantics actually consume. */
static inline int
pgrep_stat_identity_parse(char *record, size_t length,
                          unsigned int expected_pid,
                          char *comm, size_t comm_size,
                          unsigned int *ppid, unsigned int *sid,
                          unsigned long long *start_time)
{
	char *comm_start, *comm_end;
	const char *cursor, *end;
	unsigned int ignored_pgid;
	size_t comm_length, copy_length;

	if (!record || !comm || comm_size == 0 || !ppid || !sid || !start_time ||
	    !expected_pid) {
		errno = EINVAL;
		return -1;
	}
	if (!procps_stat_comm_bounds(record, length, &comm_start, &comm_end) ||
	    !procps_stat_pid_start_time(record, length, expected_pid, start_time) ||
	    *start_time == 0ULL) {
		errno = EPROTO;
		return -1;
	}

	cursor = comm_end + 4; /* skip ") <state> " */
	end = record + length;
	if (!pgrep_stat_unsigned_field(&cursor, end, ppid) ||
	    !pgrep_stat_unsigned_field(&cursor, end, &ignored_pgid) ||
	    !pgrep_stat_unsigned_field(&cursor, end, sid)) {
		errno = EPROTO;
		return -1;
	}

	comm_length = (size_t)(comm_end - comm_start);
	copy_length = comm_length < comm_size - 1U ? comm_length : comm_size - 1U;
	memcpy(comm, comm_start, copy_length);
	comm[copy_length] = '\0';
	errno = 0;
	return 0;
}

/*
 * A candidate is signalable only when both command-line reads and all three
 * stat reads succeeded, the original PID generation and stat identity stayed
 * stable, and the current pgrep predicates still match.
 */
static inline int
pgrep_pid_candidate_result(int stat_before_status, int cmdline_before_status,
                           int stat_middle_status, int cmdline_after_status,
                           int stat_after_status, int identity_matches,
                           int filters_match, int error)
{
	int statuses[5];
	unsigned int i;

	statuses[0] = stat_before_status;
	statuses[1] = cmdline_before_status;
	statuses[2] = stat_middle_status;
	statuses[3] = cmdline_after_status;
	statuses[4] = stat_after_status;

	for (i = 0; i < sizeof(statuses) / sizeof(statuses[0]); ++i) {
		if (statuses[i] == -1) {
			errno = error ? error : EIO;
			return -1;
		}
		if (statuses[i] != 0 && statuses[i] != 1) {
			errno = EINVAL;
			return -1;
		}
	}
	for (i = 0; i < sizeof(statuses) / sizeof(statuses[0]); ++i) {
		if (statuses[i] == 0) {
			errno = 0;
			return 0;
		}
	}
	if ((identity_matches != 0 && identity_matches != 1) ||
	    (filters_match != 0 && filters_match != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (!identity_matches || !filters_match) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return 1;
}

/*
 * Oldest/newest selection needs the complete inventory: /proc enumeration
 * order and PID values are not a reliable proxy for process start time.
 */
static inline int
pgrep_pid_start_time_preferred(unsigned long long candidate_start_time,
                               unsigned long long selected_start_time,
                               int selected_valid, int prefer_oldest)
{
	if ((selected_valid != 0 && selected_valid != 1) ||
	    (prefer_oldest != 0 && prefer_oldest != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (!selected_valid) {
		errno = 0;
		return 1;
	}
	errno = 0;
	return prefer_oldest ? candidate_start_time < selected_start_time :
		candidate_start_time > selected_start_time;
}

/* A partial inventory cannot establish either the oldest or newest process. */
static inline int
pgrep_pid_scan_error_blocks_signal(int scan_error)
{
	return scan_error != 0;
}

/* A match is not a successful pkill unless kill(2) actually delivered it. */
static inline int
pgrep_pid_signal_result(int kill_status, int error)
{
	if (kill_status == 0) {
		errno = 0;
		return 1;
	}
	if (kill_status == -1) {
		errno = error ? error : EIO;
		return 0;
	}
	errno = EINVAL;
	return -1;
}

static inline int
pgrep_pid_signal_exit_status(unsigned int successful_signals)
{
	return successful_signals != 0U ? 0 : 1;
}
#endif /* BB_PGREP_PID_POLICY_H */
