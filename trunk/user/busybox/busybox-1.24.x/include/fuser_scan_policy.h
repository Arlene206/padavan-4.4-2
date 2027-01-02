#ifndef FUSER_SCAN_POLICY_H
#define FUSER_SCAN_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

enum fuser_scan_result {
	FUSER_SCAN_ERROR = -1,
	FUSER_SCAN_EMPTY = 0,
	FUSER_SCAN_MATCH = 1
};

/* Grow staged PID storage geometrically without overflowing size_t. */
static inline int
fuser_scan_next_capacity(size_t current_capacity, size_t used,
			 size_t item_size, size_t *next_capacity)
{
	size_t max_capacity;
	size_t candidate;

	if (!next_capacity || item_size == 0 || current_capacity > used)
		return 0;
	max_capacity = (size_t)-1 / item_size;
	if (max_capacity > (size_t)UINT_MAX)
		max_capacity = (size_t)UINT_MAX;
	if (used >= max_capacity || current_capacity > max_capacity)
		return 0;

	candidate = current_capacity ? current_capacity : 1U;
	if (candidate <= used) {
		if (candidate > max_capacity / 2U)
			candidate = max_capacity;
		else
			candidate *= 2U;
	}
	if (candidate <= used || candidate > max_capacity)
		return 0;
	*next_capacity = candidate;
	return 1;
}

/* Preserve the first scan error across later reads and cleanup operations. */
static inline int
fuser_scan_preserve_error(int first_error, int next_error)
{
	if (first_error != 0)
		return first_error;
	return next_error != 0 ? next_error : EIO;
}

/* A proc-net socket's device is required to match its inode to /proc/PID/fd. */
static inline int
fuser_scan_socket_setup_error(int socket_fd, int socket_error,
			      int stat_status, int stat_error,
			      int close_status, int close_error)
{
	if (socket_fd < 0)
		return socket_error != 0 ? socket_error : EIO;
	if (stat_status != 0)
		return stat_error != 0 ? stat_error : EIO;
	if (close_status != 0)
		return close_error != 0 ? close_error : EIO;
	return 0;
}

static inline enum fuser_scan_result
fuser_scan_result_merge(enum fuser_scan_result current,
			enum fuser_scan_result next)
{
	if (current == FUSER_SCAN_ERROR || next == FUSER_SCAN_ERROR)
		return FUSER_SCAN_ERROR;
	if (current == FUSER_SCAN_MATCH || next == FUSER_SCAN_MATCH)
		return FUSER_SCAN_MATCH;
	return FUSER_SCAN_EMPTY;
}

static inline int
fuser_scan_may_signal(enum fuser_scan_result result)
{
	return result == FUSER_SCAN_MATCH;
}

/* A clean-looking /proc view with no non-init task is not an inventory. */
static inline enum fuser_scan_result
fuser_scan_require_non_init_inventory(enum fuser_scan_result result,
				      int non_init_pid_seen)
{
	if (result == FUSER_SCAN_ERROR || non_init_pid_seen)
		return result;
	errno = EIO;
	return FUSER_SCAN_ERROR;
}

static inline int
fuser_scan_error_is_gone(int error)
{
	return error == ENOENT || error == ESRCH;
}

/* Extract stat field 22 and verify that the record belongs to expected_pid. */
static inline int
fuser_scan_parse_start_time(const char *record, size_t length,
			    pid_t expected_pid,
			    unsigned long long *start_time)
{
	size_t open_paren = 0, close_paren = length, cursor, digits;
	unsigned int field;
	unsigned long long parsed_pid = 0, value = 0;
	const char *p;

	if (!record || !start_time || length == 0 || expected_pid <= 0 ||
	    memchr(record, '\0', length) != NULL)
		return 0;
	while (open_paren < length && record[open_paren] != '(')
		open_paren++;
	if (open_paren < 2 || open_paren >= length ||
	    record[open_paren - 1] != ' ')
		return 0;

	for (p = record; p < record + open_paren - 1; p++) {
		unsigned int digit;
		if (*p < '0' || *p > '9')
			return 0;
		digit = (unsigned int)(*p - '0');
		if (parsed_pid > (ULLONG_MAX - digit) / 10ULL)
			return 0;
		parsed_pid = parsed_pid * 10ULL + digit;
	}
	if (p == record || parsed_pid != (unsigned long long)expected_pid)
		return 0;

	/* comm may contain ')'; only the final ')' introduces the state field. */
	cursor = length;
	while (cursor > open_paren + 1) {
		cursor--;
		if (record[cursor] == ')') {
			close_paren = cursor;
			break;
		}
	}
	if (close_paren == length || length - close_paren < 4 ||
	    record[close_paren + 1] != ' ' ||
	    !strchr("RSDZTtXxKWPI", record[close_paren + 2]) ||
	    record[close_paren + 3] != ' ')
		return 0;

	/* State is field 3; validate the numeric fields 4 through 21. */
	cursor = close_paren + 4;
	for (field = 4; field <= 21; field++) {
		if (cursor < length &&
		    (record[cursor] == '+' || record[cursor] == '-'))
			cursor++;
		digits = cursor;
		while (cursor < length && record[cursor] >= '0' &&
		       record[cursor] <= '9')
			cursor++;
		if (cursor == digits || cursor >= length || record[cursor] != ' ')
			return 0;
		while (cursor < length && record[cursor] == ' ')
			cursor++;
	}

	/* start_time is unsigned decimal and is rejected on overflow. */
	digits = cursor;
	while (cursor < length && record[cursor] >= '0' && record[cursor] <= '9') {
		unsigned int digit = (unsigned int)(record[cursor] - '0');
		if (value > ULLONG_MAX / 10ULL ||
		    (value == ULLONG_MAX / 10ULL && digit > ULLONG_MAX % 10ULL))
			return 0;
		value = value * 10ULL + digit;
		cursor++;
	}
	if (cursor == digits ||
	    (cursor < length && record[cursor] != ' ' &&
	     record[cursor] != '\t' && record[cursor] != '\n' &&
	     record[cursor] != '\r'))
		return 0;
	*start_time = value;
	return 1;
}

enum fuser_network_protocol {
	FUSER_NETWORK_TCP = 1,
	FUSER_NETWORK_UDP,
	FUSER_NETWORK_TCP6,
	FUSER_NETWORK_UDP6
};

static inline const char *
fuser_scan_network_protocol_name(enum fuser_network_protocol protocol)
{
	switch (protocol) {
	case FUSER_NETWORK_TCP:
		return "tcp";
	case FUSER_NETWORK_UDP:
		return "udp";
	case FUSER_NETWORK_TCP6:
		return "tcp6";
	case FUSER_NETWORK_UDP6:
		return "udp6";
	default:
		return NULL;
	}
}

/* Accept only a complete decimal port and one exact /proc/net protocol token. */
static inline int
fuser_scan_parse_network_target(const char *arg, unsigned *port,
				enum fuser_network_protocol *protocol)
{
	const char *p;
	unsigned value = 0;
	enum fuser_network_protocol parsed_protocol;

	if (!arg || !port || !protocol || *arg < '0' || *arg > '9')
		return 0;

	p = arg;
	while (*p >= '0' && *p <= '9') {
		unsigned digit = (unsigned)(*p - '0');
		if (value > (65535U - digit) / 10U)
			return 0;
		value = value * 10U + digit;
		p++;
	}
	if (*p++ != '/')
		return 0;

	if (strcmp(p, "TCP") == 0)
		parsed_protocol = FUSER_NETWORK_TCP;
	else if (strcmp(p, "UDP") == 0)
		parsed_protocol = FUSER_NETWORK_UDP;
	else if (strcmp(p, "TCP6") == 0)
		parsed_protocol = FUSER_NETWORK_TCP6;
	else if (strcmp(p, "UDP6") == 0)
		parsed_protocol = FUSER_NETWORK_UDP6;
	else
		return 0;

	*port = value;
	*protocol = parsed_protocol;
	return 1;
}

#endif /* FUSER_SCAN_POLICY_H */
