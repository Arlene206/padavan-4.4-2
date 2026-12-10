/* vi: set sw=4 ts=4: */
/*
 * Utility routines.
 *
 * Copyright (C) 1999-2004 by Erik Andersen <andersen@codepoet.org>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

#include "libbb.h"
#include <stdlib.h>

#include "procps_io_policy.h"
#include "procps_stat_policy.h"
#include "procps_name_policy.h"
#include "procps_pidlist_policy.h"

#define PROCPS_NAME_PROCFS_CAPACITY 4096U

/* Read a complete procfs pseudo-file with bounded EINTR retries. */
static int procps_name_read_file(unsigned int pid, const char *entry,
                                 char *buffer, size_t capacity,
                                 size_t *length_out)
{
	char path[64];
	int path_length, fd, saved_error = 0;
	int close_status, close_error;
	size_t used = 0;
	char overflow_probe;

	if (!entry || !buffer || capacity == 0 || !length_out) {
		errno = EINVAL;
		return -1;
	}
	path_length = snprintf(path, sizeof(path), "/proc/%u/%s", pid, entry);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = procps_open_with_retry(path, O_RDONLY);
	if (fd < 0) {
		saved_error = errno ? errno : EIO;
		if (procps_scan_error_is_gone(saved_error)) {
			errno = 0;
			return 0;
		}
		errno = saved_error;
		return -1;
	}

	while (used < capacity) {
		ssize_t count = procps_read_with_retry(fd, buffer + used,
		                                       capacity - used);
		if (count < 0) {
			saved_error = errno ? errno : EIO;
			break;
		}
		if (count == 0)
			break;
		used += (size_t)count;
	}
	if (saved_error == 0 && used == capacity) {
		ssize_t count = procps_read_with_retry(fd, &overflow_probe, 1);
		if (count < 0)
			saved_error = errno ? errno : EIO;
		else if (count > 0)
			saved_error = EOVERFLOW;
	}

	close_status = close(fd);
	close_error = errno ? errno : EIO;
	if (saved_error == 0 && close_status != 0)
		saved_error = close_error;
	if (saved_error != 0) {
		if (procps_scan_error_is_gone(saved_error)) {
			errno = 0;
			return 0;
		}
		errno = saved_error;
		return -1;
	}

	buffer[used] = '\0';
	*length_out = used;
	errno = 0;
	return 1;
}

/* Return a PID-bound comm/start_time snapshot, distinguishing disappearance. */
static int procps_name_read_stat(unsigned int pid, char *comm,
                                 size_t comm_capacity,
                                 unsigned long long *start_time)
{
	char record[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	char *comm_start, *comm_end;
	size_t length, comm_length;
	int status;

	status = procps_name_read_file(pid, "stat", record,
	                               PROCPS_NAME_PROCFS_CAPACITY, &length);
	if (status != 1)
		return status;
	if (!procps_stat_comm_bounds(record, length, &comm_start, &comm_end) ||
	    !procps_stat_pid_start_time(record, length, pid, start_time)) {
		errno = EPROTO;
		return -1;
	}
	comm_length = (size_t)(comm_end - comm_start);
	if (comm_length >= comm_capacity) {
		errno = EOVERFLOW;
		return -1;
	}
	memset(comm, 0, comm_capacity);
	memcpy(comm, comm_start, comm_length);
	comm[comm_length] = '\0';
	errno = 0;
	return 1;
}

/* A PID start_time survives execve(); recheck both stat and argv around it. */
int FAST_FUNC procps_pid_name_matches(unsigned int pid,
                                      unsigned long long expected_start_time,
                                      const char *proc_name)
{
	char comm_before[COMM_LEN], comm_middle[COMM_LEN], comm_after[COMM_LEN];
	char cmdline_before[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	char cmdline_after[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	unsigned long long start_before, start_middle, start_after;
	size_t cmdline_before_length, cmdline_after_length;
	procps_status_t current;
	int status;

	if (pid == 0 || !proc_name || !proc_name[0]) {
		errno = EINVAL;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_before, sizeof(comm_before),
	                               &start_before);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_before,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_before_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	if (cmdline_before_length > 0 &&
	    cmdline_before[cmdline_before_length - 1U] != '\0') {
		errno = EPROTO;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_middle, sizeof(comm_middle),
	                               &start_middle);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_after,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_after_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	if (cmdline_after_length > 0 &&
	    cmdline_after[cmdline_after_length - 1U] != '\0') {
		errno = EPROTO;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_after, sizeof(comm_after),
	                               &start_after);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);

	memset(&current, 0, sizeof(current));
	memcpy(current.comm, comm_before, sizeof(current.comm));
	current.argv0 = cmdline_before_length ? cmdline_before : NULL;
	current.argv_len = (uint16_t)cmdline_before_length;

	return procps_name_match_decide(
		1,
		start_before == expected_start_time &&
			start_middle == expected_start_time &&
			start_after == expected_start_time,
		strcmp(comm_before, comm_middle) == 0 &&
			strcmp(comm_middle, comm_after) == 0,
		cmdline_before_length == cmdline_after_length &&
			memcmp(cmdline_before, cmdline_after,
			       cmdline_before_length) == 0,
		procps_status_matches_name(&current, proc_name),
		0);
}

/* Revalidate only argv[0] for callers whose discovery predicate ignores comm. */
int FAST_FUNC procps_pid_argv0_matches(unsigned int pid,
                                       unsigned long long expected_start_time,
                                       const char *proc_name)
{
	char comm_before[COMM_LEN], comm_middle[COMM_LEN], comm_after[COMM_LEN];
	char cmdline_before[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	char cmdline_after[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	unsigned long long start_before, start_middle, start_after;
	size_t cmdline_before_length, cmdline_after_length;
	procps_status_t current;
	int status;

	if (pid == 0 || !proc_name || !proc_name[0]) {
		errno = EINVAL;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_before, sizeof(comm_before),
	                               &start_before);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_before,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_before_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	if (cmdline_before_length > 0 &&
	    cmdline_before[cmdline_before_length - 1U] != '\0') {
		errno = EPROTO;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_middle, sizeof(comm_middle),
	                               &start_middle);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_after,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_after_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	if (cmdline_after_length > 0 &&
	    cmdline_after[cmdline_after_length - 1U] != '\0') {
		errno = EPROTO;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_after, sizeof(comm_after),
	                               &start_after);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);

	memset(&current, 0, sizeof(current));
	memcpy(current.comm, comm_before, sizeof(current.comm));
	current.argv0 = cmdline_before_length ? cmdline_before : NULL;
	current.argv_len = (uint16_t)cmdline_before_length;

	return procps_name_match_decide(
		1,
		start_before == expected_start_time &&
			start_middle == expected_start_time &&
			start_after == expected_start_time,
		1, /* comm is not part of the caller's argv[0]-only predicate */
		cmdline_before_length == cmdline_after_length &&
			memcmp(cmdline_before, cmdline_after,
			       cmdline_before_length) == 0,
		current.argv0 &&
			strcmp(bb_basename(current.argv0), proc_name) == 0,
		0);
}

/* Match a process name and one parsed short-option value in a stable argv. */
int FAST_FUNC procps_pid_argv_option_matches(unsigned int pid,
                                             unsigned long long expected_start_time,
                                             const char *proc_name,
                                             const char *option,
                                             const char *expected_value,
                                             const char *default_value)
{
	char comm_before[COMM_LEN], comm_middle[COMM_LEN], comm_after[COMM_LEN];
	char cmdline_before[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	char cmdline_after[PROCPS_NAME_PROCFS_CAPACITY + 1U];
	unsigned long long start_before, start_middle, start_after;
	size_t cmdline_before_length, cmdline_after_length;
	int status, matches_name;

	if (pid == 0 || !proc_name || !proc_name[0] || !option ||
	    !expected_value || !default_value) {
		errno = EINVAL;
		return -1;
	}

	status = procps_name_read_stat(pid, comm_before, sizeof(comm_before),
	                               &start_before);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_before,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_before_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);

	status = procps_name_read_stat(pid, comm_middle, sizeof(comm_middle),
	                               &start_middle);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);
	status = procps_name_read_file(pid, "cmdline", cmdline_after,
	                               PROCPS_NAME_PROCFS_CAPACITY,
	                               &cmdline_after_length);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);

	status = procps_name_read_stat(pid, comm_after, sizeof(comm_after),
	                               &start_after);
	if (status != 1)
		return procps_name_match_decide(status, 0, 0, 0, 0, errno);

	matches_name = procps_argv_option_value_matches(
		cmdline_before, cmdline_before_length, proc_name, option,
		expected_value, default_value);
	if (matches_name < 0)
		return -1;

	return procps_name_match_decide(
		1,
		start_before == expected_start_time &&
			start_middle == expected_start_time &&
			start_after == expected_start_time,
		strcmp(comm_before, comm_middle) == 0 &&
			strcmp(comm_middle, comm_after) == 0,
		cmdline_before_length == cmdline_after_length &&
			memcmp(cmdline_before, cmdline_after,
			       cmdline_before_length) == 0,
		matches_name,
		0);
}

/*
In Linux we have three ways to determine "process name":
1. /proc/PID/stat has "...(name)...", among other things. It's so-called "comm" field.
2. /proc/PID/cmdline's first NUL-terminated string. It's argv[0] from exec syscall.
3. /proc/PID/exe symlink. Points to the running executable file.

kernel threads:
 comm: thread name
 cmdline: empty
 exe: <readlink fails>

executable
 comm: first 15 chars of base name
 (if executable is a symlink, then first 15 chars of symlink name are used)
 cmdline: argv[0] from exec syscall
 exe: points to executable (resolves symlink, unlike comm)

script (an executable with #!/path/to/interpreter):
 comm: first 15 chars of script's base name (symlinks are not resolved)
 cmdline: /path/to/interpreter (symlinks are not resolved)
 (script name is in argv[1], args are pushed into argv[2] etc)
 exe: points to interpreter's executable (symlinks are resolved)

If FEATURE_PREFER_APPLETS=y (and more so if FEATURE_SH_STANDALONE=y),
some commands started from busybox shell, xargs or find are started by
execXXX("/proc/self/exe", applet_name, params....)
and therefore comm field contains "exe".
*/

static int comm_match(const procps_status_t *p, const char *procName)
{
	int argv1idx;
	const char *argv1;

	if (strncmp(p->comm, procName, 15) != 0)
		return 0; /* comm does not match */

	/* In Linux, if comm is 15 chars, it is truncated.
	 * (or maybe the name was exactly 15 chars, but there is
	 * no way to know that) */
	if (p->comm[14] == '\0')
		return 1; /* comm is not truncated - matches */

	/* comm is truncated, but first 15 chars match.
	 * This can be crazily_long_script_name.sh!
	 * The telltale sign is basename(argv[1]) == procName */

	if (!p->argv0)
		return 0;

	argv1idx = strlen(p->argv0) + 1;
	if (argv1idx >= p->argv_len)
		return 0;
	argv1 = p->argv0 + argv1idx;

	if (strcmp(bb_basename(argv1), procName) != 0)
		return 0;

	return 1;
}

int FAST_FUNC procps_status_matches_name(const procps_status_t *p,
                                         const char *procName)
{
	if (!p || !procName)
		return 0;
	return comm_match(p, procName)
		|| (p->argv0 && strcmp(bb_basename(p->argv0), procName) == 0);
}


/* This finds the pid of the specified process.
 * Currently, it's implemented by rummaging through
 * the proc filesystem.
 *
 * Returns a list of all matching PIDs
 * It is the caller's duty to free the returned pidlist.
 *
 * Modified by Vladimir Oleynik for use with libbb/procps.c
 */
struct procps_pid_candidate {
	pid_t pid;
	unsigned long long start_time;
};

/*
 * xrealloc() is fatal on allocation failure. This callback intentionally
 * uses realloc() directly so PID enumeration can return NULL and errno
 * without terminating the router's management process.
 */
static void *
procps_pidlist_realloc(void *items, size_t bytes)
{
	return realloc(items, bytes);
}

pid_t* FAST_FUNC find_pid_by_name(const char *procName)
{
	struct procps_pid_candidate *pending = NULL;
	struct procps_pid_candidate *grown_pending;
	pid_t* pidList;
	pid_t *grown_pid_list;
	procps_status_t* p = NULL;
	int pending_count = 0;
	int matched_count = 0;
	int i, status;
	int alloc_error;

	/*
	 * Enumeration results are only candidates: execve() preserves PID and
	 * start_time while changing comm/argv. Stage the generation so we can
	 * re-read the name predicate before returning a PID to callers.
	 */
	errno = 0;
	while ((p = procps_scan(p,
			PSSCAN_PID|PSSCAN_COMM|PSSCAN_ARGVN|PSSCAN_START_TIME))) {
		if (procps_status_matches_name(p, procName)) {
			grown_pending = procps_pidlist_vector_grow_with(
				pending, (size_t)pending_count, sizeof(*pending), 4U,
				procps_pidlist_realloc);
			if (!grown_pending) {
				alloc_error = errno ? errno : ENOMEM;
				free(pending);
				free_procps_scan(p);
				errno = alloc_error;
				return NULL;
			}
			pending = grown_pending;
			pending[pending_count].pid = p->pid;
			pending[pending_count].start_time = p->start_time;
			pending_count++;
		}
	}

	if (errno != 0) {
		free(pending);
		return NULL;
	}

	pidList = calloc(1, sizeof(*pidList));
	if (!pidList) {
		alloc_error = errno ? errno : ENOMEM;
		free(pending);
		errno = alloc_error;
		return NULL;
	}
	for (i = 0; i < pending_count; i++) {
		status = procps_pid_name_matches(
			pending[i].pid, pending[i].start_time, procName);
		if (status < 0) {
			free(pending);
			free(pidList);
			return NULL;
		}
		if (status > 0) {
			grown_pid_list = procps_pidlist_vector_grow_with(
				pidList, (size_t)matched_count, sizeof(*pidList), 4U,
				procps_pidlist_realloc);
			if (!grown_pid_list) {
				alloc_error = errno ? errno : ENOMEM;
				free(pidList);
				free(pending);
				errno = alloc_error;
				return NULL;
			}
			pidList = grown_pid_list;
			pidList[matched_count++] = pending[i].pid;
		}
	}
	free(pending);
	pidList[matched_count] = 0;
	return pidList;
}

pid_t* FAST_FUNC pidlist_reverse(pid_t *pidList)
{
	int i = 0;
	while (pidList[i])
		i++;
	if (--i >= 0) {
		pid_t k;
		int j;
		for (j = 0; i > j; i--, j++) {
			k = pidList[i];
			pidList[i] = pidList[j];
			pidList[j] = k;
		}
	}
	return pidList;
}
