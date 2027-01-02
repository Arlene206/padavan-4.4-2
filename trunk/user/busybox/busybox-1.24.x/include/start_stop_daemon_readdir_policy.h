#ifndef START_STOP_DAEMON_READDIR_POLICY_H
#define START_STOP_DAEMON_READDIR_POLICY_H

#include <dirent.h>
#include <errno.h>

#define START_STOP_DAEMON_READDIR_MAX_INTERRUPTS 8U

typedef struct dirent *(*start_stop_daemon_readdir_callback)(
	DIR *directory, void *context);

/* A PID-1-only view cannot prove a complete process inventory. */
static inline int
start_stop_daemon_inventory_is_complete(int scan_error, int non_init_pid_seen)
{
	return scan_error == 0 && non_init_pid_seen != 0;
}

/*
 * Return 1 for an entry, 0 for clean EOF and -1 for an incomplete scan.
 * A persistent readdir error must never be mistaken for an empty or complete
 * /proc inventory. Bound EINTR retries so a signal storm cannot spin forever.
 */
static inline int
start_stop_daemon_readdir_next_with_callback(
	DIR *directory, struct dirent **entry,
	start_stop_daemon_readdir_callback callback, void *context)
{
	unsigned int interruptions = 0;

	if (entry)
		*entry = NULL;
	if (!directory || !entry || !callback) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		errno = 0;
		*entry = callback(directory, context);
		if (*entry) {
			errno = 0;
			return 1;
		}
		if (errno == 0)
			return 0;
		if (errno != EINTR ||
		    interruptions >= START_STOP_DAEMON_READDIR_MAX_INTERRUPTS)
			return -1;
		interruptions++;
	}
}

static inline struct dirent *
start_stop_daemon_system_readdir(DIR *directory, void *context)
{
	(void)context;
	return readdir(directory);
}

static inline int
start_stop_daemon_readdir_next(DIR *directory, struct dirent **entry)
{
	return start_stop_daemon_readdir_next_with_callback(
		directory, entry, start_stop_daemon_system_readdir, NULL);
}

#endif /* START_STOP_DAEMON_READDIR_POLICY_H */
