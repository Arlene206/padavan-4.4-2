#ifndef START_STOP_DAEMON_PID_POLICY_H
#define START_STOP_DAEMON_PID_POLICY_H
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <fcntl.h>

static inline int start_stop_daemon_pid_metadata_result(int error)
{
	if (error == 0)
		return 1;
	if (error == ENOENT || error == ESRCH)
		return 0;
	return -1;
}

static inline int start_stop_daemon_match_result(int status, int error)
{
	if (status > 0) {
		errno = 0;
		return 1;
	}
	if (status == 0) {
		errno = 0;
		return 0;
	}
	errno = error ? error : EIO;
	return -1;
}


static inline int start_stop_daemon_pid_generation_result(int status, int error)
{
	if (status > 0) {
		errno = 0;
		return 1;
	}
	if (status == 0 ||
	    (status == -1 &&
	     (error == EAGAIN || error == ENOENT || error == ESRCH))) {
		errno = 0;
		return 0;
	}
	errno = error ? error : EIO;
	return -1;
}

static inline int start_stop_daemon_pidfile_parse(const char *contents,
                                                  size_t length,
                                                  unsigned int *pid)
{
	size_t pos = 0;
	unsigned int value = 0;
	int digits = 0;

	if (!contents || !pid) {
		errno = EINVAL;
		return -1;
	}
	while (pos < length &&
	       (contents[pos] == ' ' || contents[pos] == '\t' ||
	        contents[pos] == '\n' || contents[pos] == '\r' ||
	        contents[pos] == '\v' || contents[pos] == '\f'))
		++pos;
	while (pos < length && contents[pos] >= '0' && contents[pos] <= '9') {
		unsigned int digit = (unsigned int)(contents[pos] - '0');

		if (value > ((unsigned int)INT_MAX - digit) / 10U) {
			errno = ERANGE;
			return -1;
		}
		value = value * 10U + digit;
		++digits;
		++pos;
	}
	if (digits == 0 || value == 0) {
		errno = EINVAL;
		return -1;
	}
	while (pos < length &&
	       (contents[pos] == ' ' || contents[pos] == '\t' ||
	        contents[pos] == '\n' || contents[pos] == '\r' ||
	        contents[pos] == '\v' || contents[pos] == '\f'))
		++pos;
	if (pos != length) {
		errno = EINVAL;
		return -1;
	}
	*pid = value;
	errno = 0;
	return 0;
}


static inline int start_stop_daemon_pidfile_write_result(long written,
                                                         long expected,
                                                         int error)
{
	if (written >= 0 && written == expected) {
		errno = 0;
		return 0;
	}
	errno = error ? error : EIO;
	return -1;
}


/* getpriority() may return -1 as a valid nice value; errno disambiguates it. */
static inline int start_stop_daemon_getpriority_error(int priority, int error)
{
	return priority == -1 ? error : 0;
}


static inline int start_stop_daemon_pidfile_file_result(int is_regular, int error)
{
	if (error) {
		errno = error;
		return -1;
	}
	errno = 0;
	return is_regular ? 0 : 1;
}

/*
 * PID paths are configuration input: reject symlinks and avoid blocking while
 * opening a special file. The caller still fstats the descriptor and only
 * truncates regular files, preserving the legacy non-regular no-op behavior.
 */
static inline int start_stop_daemon_pidfile_open_flags(void)
{
	return O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY;
}


static inline int start_stop_daemon_pidfile_read_flags(void)
{
	return O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY;
}


/*
 * A pidfile is destructive state: reject foreign-owned, multiply-linked or
 * group/world-writable regular files before the caller truncates the inode.
 */
static inline int
start_stop_daemon_pidfile_write_target_result(int is_regular,
					      int owner_matches,
					      int single_link,
					      int writable_by_others)
{
	if (!is_regular) {
		errno = 0;
		return 1;
	}
	if (!owner_matches || !single_link || writable_by_others) {
		errno = EPERM;
		return -1;
	}
	errno = 0;
	return 0;
}

#endif /* START_STOP_DAEMON_PID_POLICY_H */
