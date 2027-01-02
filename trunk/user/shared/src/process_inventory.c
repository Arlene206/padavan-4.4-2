/*
 * Fail-closed process inventory for Padavan shared user space.
 * BusyBox libbb/procps.c remains a separate implementation.
 */
#include <sys/types.h>
#include <fcntl.h>
#include <dirent.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <limits.h>

#include "process_inventory.h"
#include "process_io_retry_policy.h"

#define PROCESS_STAT_BUFFER 4096
#define PROCESS_CMDLINE_BUFFER 4096
#define PROCESS_NAME_BUFFER 128

struct process_scan_context {
	size_t reserved;
};

static void *
proc_default_dir_open(void *context, const char *path)
{
	(void)context;
	return (void *)opendir(path);
}

static int
proc_default_dir_read(void *context, void *directory, char *name,
		      size_t capacity)
{
	DIR *dir = (DIR *)directory;
	struct dirent *entry;

	(void)context;
	errno = 0;
	entry = readdir(dir);
	if (!entry)
		return errno ? -1 : 0;
	if (strlen(entry->d_name) >= capacity) {
		errno = ENAMETOOLONG;
		return -1;
	}
	strcpy(name, entry->d_name);
	return 1;
}

static int
proc_default_dir_close(void *context, void *directory)
{
	(void)context;
	return closedir((DIR *)directory);
}

static int
proc_default_read_file(void *context, const char *path, char *buffer,
		       size_t capacity, size_t *length)
{
	int fd, result = 0;
	int operation_error = 0, close_status, close_error;
	size_t used = 0;
	unsigned int interruptions = 0;
	char extra;

	(void)context;
	if (!buffer || capacity < 2 || !length) {
		errno = EINVAL;
		return -1;
	}
	fd = process_io_open_with_retry(path, O_RDONLY,
				 process_io_system_open, NULL);
	if (fd < 0)
		return -1;
	while (used < capacity - 1) {
		ssize_t count = read(fd, buffer + used, capacity - 1 - used);
		if (count < 0) {
			if (errno == EINTR &&
			    process_io_retry_interrupted(&interruptions) == 0)
				continue;
			result = -1;
			break;
		}
		interruptions = 0;
		if (count == 0)
			break;
		used += (size_t)count;
	}
	if (result == 0 && used == capacity - 1) {
		ssize_t count;
		unsigned int extra_interruptions = 0;
		for (;;) {
			count = read(fd, &extra, 1);
			if (count >= 0 || errno != EINTR)
				break;
			if (process_io_retry_interrupted(&extra_interruptions) != 0)
				break;
		}
		if (count != 0) {
			if (count > 0)
				errno = EOVERFLOW;
			result = -1;
		}
	}
	if (result != 0)
		operation_error = errno > 0 ? errno : EIO;
	close_status = close(fd);
	close_error = errno;
	if (process_io_finish_close(result, operation_error,
				    close_status, close_error) != 0)
		return -1;
	buffer[used] = '\0';
	*length = used;
	return 0;
}

static void *
proc_default_allocate(void *context, size_t size)
{
	(void)context;
	return malloc(size);
}

static void *
proc_default_reallocate(void *context, void *pointer, size_t size)
{
	(void)context;
	return realloc(pointer, size);
}

static void
proc_default_release(void *context, void *pointer)
{
	(void)context;
	free(pointer);
}

static const struct process_inventory_ops proc_default_ops = {
	proc_default_dir_open, proc_default_dir_read, proc_default_dir_close,
	proc_default_read_file, proc_default_allocate,
	proc_default_reallocate, proc_default_release
};

static int
proc_ops_valid(const struct process_inventory_ops *ops)
{
	return ops && ops->dir_open && ops->dir_read && ops->dir_close &&
		ops->read_file && ops->allocate && ops->reallocate &&
		ops->release;
}

static unsigned long long
proc_hash(const char *value, size_t length)
{
	return process_inventory_argument_hash(value, length);
}

static const char *
proc_basename(const char *value)
{
	const char *slash = strrchr(value, '/');
	return slash ? slash + 1 : value;
}

static int
proc_numeric_pid(const char *name, pid_t *pid)
{
	const char *p;
	char *end;
	unsigned long value;

	if (!name || !*name)
		return 0;
	for (p = name; *p; p++) {
		if (!isdigit((unsigned char)*p))
			return 0;
	}
	errno = 0;
	value = strtoul(name, &end, 10);
	if (errno == ERANGE || end == name || *end || value == 0 ||
	    value > (unsigned long)INT_MAX) {
		errno = EOVERFLOW;
		return -1;
	}
	*pid = (pid_t)value;
	return 1;
}

/*
 * In /proc/PID/stat, after comm, state is field 3 and start_time is field 22.
 * It is token 20 in the sequence beginning with state (field 3).
 */
static int
proc_parse_stat(const char *buffer, size_t length, pid_t expected_pid,
		struct process_identity *identity, char *state)
{
	char local[PROCESS_STAT_BUFFER];
	char *left, *right, *pid_end, *cursor;
	long parsed_pid;
	size_t comm_length, copy_length;
	int field;

	if (!buffer || length == 0 || length >= sizeof(local)) {
		errno = EPROTO;
		return -1;
	}
	memcpy(local, buffer, length);
	local[length] = '\0';
	left = strchr(local, '(');
	right = strrchr(local, ')');
	if (!left || !right || right <= left || right[1] != ' ') {
		errno = EPROTO;
		return -1;
	}
	/*
	 * /proc/PID/stat starts with an unsigned decimal PID token. strtol()
	 * alone would also accept a leading sign or whitespace, which is not
	 * valid procfs syntax and must not pass the fail-closed parser.
	 */
	pid_end = local;
	while (pid_end < left && *pid_end >= '0' && *pid_end <= '9')
		pid_end++;
	if (pid_end == local || pid_end == left) {
		/* The PID token must be separated from comm by procfs whitespace. */
		errno = EPROTO;
		return -1;
	}
	while (pid_end < left && *pid_end == ' ')
		pid_end++;
	if (pid_end != left) {
		errno = EPROTO;
		return -1;
	}
	errno = 0;
	parsed_pid = strtol(local, NULL, 10);
	if (errno == ERANGE || parsed_pid != (long)expected_pid) {
		errno = EPROTO;
		return -1;
	}

	memset(identity, 0, sizeof(*identity));
	comm_length = (size_t)(right - left - 1);
	/*
	 * Most Linux kernels cap task comm at TASK_COMM_LEN, but procfs may
	 * expose longer names (notably kernel workers on some hosts). Keep only
	 * the bounded prefix and require argv evidence for every truncated name;
	 * an unrelated long comm must not abort the whole process inventory.
	 */
	copy_length = comm_length;
	if (copy_length > sizeof(identity->comm) - 1)
		copy_length = sizeof(identity->comm) - 1;
	memcpy(identity->comm, left + 1, copy_length);
	identity->comm[copy_length] = '\0';
	/*
	 * Linux task comm is capped at TASK_COMM_LEN - 1 visible bytes. A
	 * 15-byte field may therefore be either exact or truncated; only argv0
	 * or the matching argv1 fallback can disambiguate longer process names.
	 */
	identity->comm_truncated =
		(comm_length >= sizeof(identity->comm) - 1) ? 1 : 0;
	identity->pid = expected_pid;

	cursor = right + 2;
	for (field = 1; field <= 20; field++) {
		char *token_end;
		size_t token_length;

		while (*cursor == ' ' || *cursor == '\t')
			cursor++;
		if (!*cursor) {
			errno = EPROTO;
			return -1;
		}
		token_end = cursor;
		while (*token_end && *token_end != ' ' && *token_end != '\t')
			token_end++;
		token_length = (size_t)(token_end - cursor);
		if (field == 1) {
			if (token_length != 1 ||
			    !strchr("RSDZTtXxKWPI", cursor[0])) {
				errno = EPROTO;
				return -1;
			}
			*state = cursor[0];
		}
		if (field == 20) {
			char number[32];
			char *number_end, *digit;
			if (token_length == 0 || token_length >= sizeof(number)) {
				errno = EPROTO;
				return -1;
			}
			for (digit = cursor; digit < token_end; digit++) {
				if (*digit < '0' || *digit > '9') {
					errno = EPROTO;
					return -1;
				}
			}
			memcpy(number, cursor, token_length);
			number[token_length] = '\0';
			errno = 0;
			identity->start_time = strtoull(number, &number_end, 10);
			if (errno == ERANGE || number_end == number || *number_end ||
			    identity->start_time == 0) {
				errno = EPROTO;
				return -1;
			}
		}
		cursor = token_end;
	}
	return 0;
}

/*
 * A missing cmdline does not prove that the process disappeared. Re-read
 * stat to distinguish a vanished PID from an inaccessible/inconsistent
 * cmdline, preserving the stat read error when the fallback itself fails.
 */
static enum process_presence
proc_missing_cmdline_result(pid_t pid, int cmdline_error,
			    const struct process_inventory_ops *ops,
			    void *context, char *stat_buffer,
			    size_t stat_capacity, size_t *stat_length,
			    int *error)
{
	char path[64];
	int path_length, stat_error;

	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, stat_capacity,
			   stat_length) != 0) {
		stat_error = errno ? errno : EIO;
		if (stat_error == ENOENT || stat_error == ESRCH)
			return PROCESS_PRESENCE_ABSENT;
		*error = stat_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	*error = cmdline_error;
	return PROCESS_PRESENCE_UNKNOWN;
}

static enum process_presence
proc_confirm_negative_identity(pid_t pid,
				const struct process_identity *identity,
				const char *cmdline_snapshot,
				size_t cmdline_snapshot_length,
				const struct process_inventory_ops *ops,
				void *context, char *stat_buffer,
				size_t stat_capacity, size_t *stat_length,
				int *error)
{
	char path[64];
	char verified_cmdline[PROCESS_CMDLINE_BUFFER];
	char state = '?';
	struct process_identity verified_identity;
	size_t verified_cmdline_length;
	int path_length;

	path_length = snprintf(path, sizeof(path), "/proc/%ld/cmdline",
			       (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, verified_cmdline,
			   sizeof(verified_cmdline),
			   &verified_cmdline_length) != 0) {
		int cmdline_error = errno ? errno : EIO;
		if (cmdline_error == ENOENT || cmdline_error == ESRCH)
			return proc_missing_cmdline_result(
				pid, cmdline_error, ops, context, stat_buffer,
				stat_capacity, stat_length, error);
		*error = cmdline_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_cmdline_length >= sizeof(verified_cmdline)) {
		*error = EOVERFLOW;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_cmdline_length != cmdline_snapshot_length ||
	    (cmdline_snapshot_length > 0 &&
	     memcmp(cmdline_snapshot, verified_cmdline,
		    cmdline_snapshot_length) != 0)) {
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * The negative argv observation is conclusive only while both the
	 * command line and the original procfs process generation remain stable.
	 */
	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, stat_capacity,
			   stat_length) != 0) {
		*error = errno ? errno : EIO;
		return (*error == ENOENT || *error == ESRCH) ?
			PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, *stat_length, pid, &verified_identity,
			    &state) != 0) {
		*error = errno ? errno : EPROTO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state == 'Z' || state == 'X' || state == 'x')
		return PROCESS_PRESENCE_ABSENT;
	if (verified_identity.start_time != identity->start_time ||
	    verified_identity.comm_truncated != identity->comm_truncated ||
	    strcmp(verified_identity.comm, identity->comm) != 0) {
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	*error = 0;
	return PROCESS_PRESENCE_ABSENT;
}

static enum process_presence
proc_confirm_nonmatching_comm(pid_t pid,
			      const struct process_identity *identity,
			      const struct process_inventory_ops *ops,
			      void *context, char *stat_buffer,
			      size_t stat_capacity, size_t *stat_length,
			      int *error)
{
	char path[64];
	char state = '?';
	struct process_identity verified_identity;
	int path_length;

	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, stat_capacity,
			   stat_length) != 0) {
		*error = errno ? errno : EIO;
		if (*error == ENOENT || *error == ESRCH) {
			*error = 0;
			return PROCESS_PRESENCE_ABSENT;
		}
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, *stat_length, pid,
			    &verified_identity, &state) != 0) {
		*error = errno ? errno : EPROTO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state == 'Z' || state == 'X' || state == 'x') {
		*error = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	if (verified_identity.start_time != identity->start_time ||
	    verified_identity.comm_truncated != identity->comm_truncated ||
	    strcmp(verified_identity.comm, identity->comm) != 0) {
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	*error = 0;
	return PROCESS_PRESENCE_ABSENT;
}

static enum process_presence
proc_confirm_dead_state(pid_t pid,
			const struct process_inventory_ops *ops,
			void *context, char *stat_buffer,
			size_t stat_capacity, size_t *stat_length,
			int *error)
{
	char path[64];
	char state = '?';
	struct process_identity verified_identity;
	int path_length;

	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, stat_capacity,
			   stat_length) != 0) {
		*error = errno ? errno : EIO;
		if (*error == ENOENT || *error == ESRCH) {
			*error = 0;
			return PROCESS_PRESENCE_ABSENT;
		}
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, *stat_length, pid,
			    &verified_identity, &state) != 0) {
		*error = errno ? errno : EPROTO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state == 'Z' || state == 'X' || state == 'x') {
		*error = 0;
		return PROCESS_PRESENCE_ABSENT;
	}

	/* A task observed dead cannot resume; a live second read means PID reuse. */
	*error = EAGAIN;
	return PROCESS_PRESENCE_UNKNOWN;
}

static enum process_presence
proc_read_identity(const char *process_name, pid_t pid,
		   struct process_identity *identity,
		   const struct process_inventory_ops *ops, void *context,
		   int *error)
{
	char path[64];
	char stat_buffer[PROCESS_STAT_BUFFER];
	char cmdline[PROCESS_CMDLINE_BUFFER];
	char state = '?';
	char verified_state = '?';
	struct process_identity verified_identity;
	size_t stat_length, cmdline_length, verified_cmdline_length;
	char *cmdline_snapshot = NULL;
	char *argv0, *first_end, *second, *second_end, *third, *third_end;
	size_t argv0_length, argv1_length, argv2_length;
	int path_length;
	int matched = 0;
	int comm_matches;

	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, sizeof(stat_buffer),
			   &stat_length) != 0) {
		*error = errno ? errno : EIO;
		return (*error == ENOENT || *error == ESRCH) ?
			PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, stat_length, pid, identity, &state) != 0) {
#ifdef PROCESS_PIDFILE_TESTING
		fprintf(stderr,
			"proc inventory stat parse failed: pid=%ld name=%s errno=%d data=%.*s\n",
			(long)pid, process_name, errno, (int)stat_length, stat_buffer);
#endif
		*error = errno ? errno : EPROTO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state == 'Z' || state == 'X' || state == 'x')
		return proc_confirm_dead_state(
			pid, ops, context, stat_buffer, sizeof(stat_buffer),
			&stat_length, error);

	identity->argv0_hash = 0;
	identity->argv1_hash = 0;
	identity->argv2_hash = 0;
	comm_matches = identity->comm_truncated ?
		!strncmp(identity->comm, process_name, sizeof(identity->comm) - 1) :
		!strcmp(identity->comm, process_name);
	if (!comm_matches) {
		/*
		 * argv is only supplemental identity evidence; it cannot make a
		 * mismatched comm match this daemon. Recheck stat to detect a PID
		 * recycle or exec that changed comm, but do not read unrelated argv.
		 */
		return proc_confirm_nonmatching_comm(
			pid, identity, ops, context, stat_buffer,
			sizeof(stat_buffer), &stat_length, error);
	}

	path_length = snprintf(path, sizeof(path), "/proc/%ld/cmdline", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, cmdline, sizeof(cmdline),
			   &cmdline_length) != 0) {
		int cmdline_error = errno ? errno : EIO;
		if (cmdline_error == ENOENT || cmdline_error == ESRCH)
			return proc_missing_cmdline_result(
				pid, cmdline_error, ops, context, stat_buffer,
				sizeof(stat_buffer), &stat_length, error);
		*error = cmdline_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	if (cmdline_length == 0) {
		/* Matching comm with no argv evidence is not a daemon identity. */
#ifdef PROCESS_PIDFILE_TESTING
		fprintf(stderr,
			"proc inventory empty matching cmdline: pid=%ld name=%s comm=%s state=%c\n",
			(long)pid, process_name, identity->comm, state);
#endif
		*error = EPROTO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (cmdline_length > 0) {
		first_end = (char *)memchr(cmdline, '\0', cmdline_length);
		if (!first_end) {
#ifdef PROCESS_PIDFILE_TESTING
			fprintf(stderr,
				"proc inventory cmdline lacks NUL: pid=%ld name=%s length=%lu comm=%s\n",
				(long)pid, process_name, (unsigned long)cmdline_length,
				identity->comm);
#endif
			*error = EPROTO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		argv0_length = (size_t)(first_end - cmdline);
		if (argv0_length == 0) {
			/* A matching comm cannot replace the missing argv[0] evidence. */
#ifdef PROCESS_PIDFILE_TESTING
			fprintf(stderr,
				"proc inventory empty matching argv0: pid=%ld name=%s comm=%s state=%c\n",
				(long)pid, process_name, identity->comm, state);
#endif
			*error = EPROTO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		argv0 = (char *)ops->allocate(context, argv0_length + 1);
		if (!argv0) {
			*error = ENOMEM;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		memcpy(argv0, cmdline, argv0_length);
		argv0[argv0_length] = '\0';
		identity->argv0_hash = proc_hash(argv0, argv0_length);

		second = first_end + 1;
		second_end = cmdline + cmdline_length;
		argv1_length = 0;
		if (second < cmdline + cmdline_length) {
			second_end = (char *)memchr(second, '\0',
				(size_t)(cmdline + cmdline_length - second));
			if (!second_end)
				second_end = cmdline + cmdline_length;
			argv1_length = (size_t)(second_end - second);
			identity->argv1_hash = proc_hash(second, argv1_length);
		}
		/* OpenVPN's --daemon progname is the third NUL-delimited argument. */
		if (second_end < cmdline + cmdline_length &&
		    second_end + 1 < cmdline + cmdline_length) {
			third = second_end + 1;
			third_end = (char *)memchr(third, '\0',
				(size_t)(cmdline + cmdline_length - third));
			if (!third_end)
				third_end = cmdline + cmdline_length;
			argv2_length = (size_t)(third_end - third);
			identity->argv2_hash = proc_hash(third, argv2_length);
		}
		/*
		 * argv identity is supplemental evidence, not a replacement for
		 * comm identity. Otherwise execve(..., argv0="sshd") lets an
		 * unrelated executable suppress a daemon start.
		 */
		matched = (!identity->comm_truncated && comm_matches) ||
			  (identity->comm_truncated && comm_matches &&
			   !strcmp(proc_basename(argv0), process_name)) ||
			  (identity->comm_truncated && argv1_length > 0 &&
			   comm_matches &&
			   !strcmp(proc_basename(second), process_name));
		ops->release(context, argv0);
	} else if (!identity->comm_truncated &&
		   !strcmp(identity->comm, process_name)) {
		matched = 1;
	}
	if (!matched)
		return proc_confirm_negative_identity(
			pid, identity, cmdline, cmdline_length, ops, context,
			stat_buffer, sizeof(stat_buffer), &stat_length, error);

	/*
	 * The process may exec a different script under the same interpreter
	 * without changing PID, start time or comm. Preserve the exact first
	 * cmdline bytes and require a second procfs read to match before accepting
	 * the candidate, so argv0/argv1 hashes cannot describe a torn process image.
	 */
	if (cmdline_length > 0) {
		cmdline_snapshot = (char *)ops->allocate(context, cmdline_length);
		if (!cmdline_snapshot) {
			*error = ENOMEM;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		memcpy(cmdline_snapshot, cmdline, cmdline_length);
	}
	path_length = snprintf(path, sizeof(path), "/proc/%ld/cmdline", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, cmdline, sizeof(cmdline),
			   &verified_cmdline_length) != 0) {
		int cmdline_error = errno ? errno : EIO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		if (cmdline_error == ENOENT || cmdline_error == ESRCH)
			return proc_missing_cmdline_result(
				pid, cmdline_error, ops, context, stat_buffer,
				sizeof(stat_buffer), &stat_length, error);
		*error = cmdline_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_cmdline_length >= sizeof(cmdline)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = EOVERFLOW;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_cmdline_length != cmdline_length ||
	    (cmdline_length > 0 &&
	     memcmp(cmdline_snapshot, cmdline, cmdline_length) != 0)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	/*
	 * The initial and verified cmdline reads are now bracketed by stat
	 * reads. If the PID is recycled while collecting metadata, its start
	 * time or comm will differ here.
	 */
	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, sizeof(stat_buffer),
			   &stat_length) != 0) {
		*error = errno ? errno : EIO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return (*error == ENOENT || *error == ESRCH) ?
			PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, stat_length, pid, &verified_identity,
			    &verified_state) != 0) {
		*error = errno ? errno : EPROTO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_state == 'Z' || verified_state == 'X' ||
	    verified_state == 'x') {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return PROCESS_PRESENCE_ABSENT;
	}
	if (verified_identity.start_time != identity->start_time ||
	    verified_identity.comm_truncated != identity->comm_truncated ||
	    strcmp(verified_identity.comm, identity->comm) != 0) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * Re-read argv after the stat identity check. An execve to a different
	 * script under the same interpreter preserves PID, comm and start time;
	 * compare the final argv bytes before doing one last stat generation
	 * check, so PID reuse during this read cannot inherit the old snapshot.
	 */
	path_length = snprintf(path, sizeof(path), "/proc/%ld/cmdline", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, cmdline, sizeof(cmdline),
			   &verified_cmdline_length) != 0) {
		int cmdline_error = errno ? errno : EIO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		if (cmdline_error == ENOENT || cmdline_error == ESRCH)
			return proc_missing_cmdline_result(
				pid, cmdline_error, ops, context, stat_buffer,
				sizeof(stat_buffer), &stat_length, error);
		*error = cmdline_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_cmdline_length >= sizeof(cmdline) ||
	    verified_cmdline_length != cmdline_length ||
	    (cmdline_length > 0 &&
	     memcmp(cmdline_snapshot, cmdline, cmdline_length) != 0)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * Finally re-read stat after the last cmdline observation. A PID can be
	 * recycled while that read is in progress and the replacement may expose
	 * identical comm/argv; start_time must still match the original process.
	 */
	path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = ENAMETOOLONG;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (ops->read_file(context, path, stat_buffer, sizeof(stat_buffer),
			   &stat_length) != 0) {
		*error = errno ? errno : EIO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return (*error == ENOENT || *error == ESRCH) ?
			PROCESS_PRESENCE_ABSENT : PROCESS_PRESENCE_UNKNOWN;
	}
	if (proc_parse_stat(stat_buffer, stat_length, pid, &verified_identity,
			    &verified_state) != 0) {
		*error = errno ? errno : EPROTO;
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (verified_state == 'Z' || verified_state == 'X' ||
	    verified_state == 'x') {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		return PROCESS_PRESENCE_ABSENT;
	}
	if (verified_identity.start_time != identity->start_time ||
	    verified_identity.comm_truncated != identity->comm_truncated ||
	    strcmp(verified_identity.comm, identity->comm) != 0) {
		if (cmdline_snapshot)
			ops->release(context, cmdline_snapshot);
		*error = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	if (cmdline_snapshot)
		ops->release(context, cmdline_snapshot);

	return PROCESS_PRESENCE_RUNNING;
}

enum process_presence
process_inventory_scan_with_ops(const char *process_name,
				struct process_snapshot *snapshot,
				const struct process_inventory_ops *ops,
				void *context)
{
	struct process_scan_context *scan_context;
	struct process_identity *items = NULL;
	void *directory = NULL;
	char entry[PROCESS_NAME_BUFFER];
	pid_t pid;
	int entry_result, numeric_result, error = 0;
	int non_init_pid_seen = 0;
	unsigned int open_interruptions = 0, readdir_interruptions = 0;
	size_t count = 0, capacity = 0;
	enum process_presence state;

	if (!snapshot) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->state = PROCESS_PRESENCE_UNKNOWN;
	if (!process_name || !*process_name || !proc_ops_valid(ops)) {
		snapshot->error = EINVAL;
		return snapshot->state;
	}
	scan_context = (struct process_scan_context *)
		ops->allocate(context, sizeof(*scan_context));
	if (!scan_context) {
		snapshot->error = ENOMEM;
		return snapshot->state;
	}
	scan_context->reserved = 0;
	for (;;) {
		errno = 0;
		directory = ops->dir_open(context, "/proc");
		if (directory)
			break;
		if (errno != EINTR ||
		    process_io_retry_interrupted(&open_interruptions) != 0) {
			error = errno ? errno : EIO;
			goto failed;
		}
	}

	for (;;) {
		struct process_identity identity;

		errno = 0;
		entry_result = ops->dir_read(context, directory, entry, sizeof(entry));
		if (entry_result < 0 && errno == EINTR &&
		    process_io_retry_interrupted(&readdir_interruptions) == 0)
			continue;
		if (entry_result == 0)
			break;
		if (entry_result < 0) {
			error = errno ? errno : EIO;
			goto failed;
		}
		readdir_interruptions = 0;
		numeric_result = proc_numeric_pid(entry, &pid);
		if (numeric_result == 0)
			continue;
		if (numeric_result < 0) {
			error = errno ? errno : EOVERFLOW;
			goto failed;
		}
		/*
		 * PID 1 may be visible on an incomplete mount, and this scanner's own
		 * process is always visible too. Require a distinct non-init task before
		 * an empty daemon match can prove ABSENT.
		 */
		if (pid > 1 && pid != getpid())
			non_init_pid_seen = 1;
		state = proc_read_identity(process_name, pid, &identity, ops, context,
					   &error);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
#ifdef PROCESS_PIDFILE_TESTING
			fprintf(stderr,
				"proc inventory scan unknown: pid=%ld name=%s errno=%d\n",
				(long)pid, process_name, error);
#endif
			goto failed;
		}
		if (state == PROCESS_PRESENCE_ABSENT)
			continue;

		if (count == capacity) {
			size_t next = capacity ? capacity * 2 : 1;
			struct process_identity *grown;
			if (next < capacity ||
			    next > (size_t)-1 / sizeof(*items)) {
				error = EOVERFLOW;
				goto failed;
			}
			if (!items)
				grown = (struct process_identity *)ops->allocate(
					context, next * sizeof(*items));
			else
				grown = (struct process_identity *)ops->reallocate(
					context, items, next * sizeof(*items));
			if (!grown) {
				error = ENOMEM;
				goto failed;
			}
			items = grown;
			capacity = next;
		}
		items[count++] = identity;
	}
	if (!non_init_pid_seen) {
		error = EIO;
		goto failed;
	}
	if (ops->dir_close(context, directory) != 0) {
		error = errno ? errno : EIO;
		directory = NULL;
		goto failed;
	}
	directory = NULL;
	ops->release(context, scan_context);
	snapshot->items = items;
	snapshot->count = count;
	snapshot->state = count ? PROCESS_PRESENCE_RUNNING :
		PROCESS_PRESENCE_ABSENT;
	snapshot->error = 0;
	snapshot->release_items = ops->release;
	snapshot->release_context = context;
	return snapshot->state;

failed:
	if (directory)
		ops->dir_close(context, directory);
	if (items)
		ops->release(context, items);
	ops->release(context, scan_context);
	snapshot->items = NULL;
	snapshot->count = 0;
	snapshot->state = PROCESS_PRESENCE_UNKNOWN;
	snapshot->error = error ? error : EIO;
	return snapshot->state;
}

enum process_presence
process_identity_validate_with_ops(const char *process_name,
				   const struct process_identity *identity,
				   const struct process_inventory_ops *ops,
				   void *context)
{
	struct process_identity current;
	int error = 0;
	enum process_presence state;

	if (!identity || !process_name || !*process_name || !proc_ops_valid(ops)) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	state = proc_read_identity(process_name, identity->pid, &current, ops,
				   context, &error);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		errno = error > 0 ? error : EIO;
		return state;
	}
	if (state != PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		return state;
	}
	if (current.start_time != identity->start_time ||
	    current.argv0_hash != identity->argv0_hash ||
	    current.argv1_hash != identity->argv1_hash ||
	    current.argv2_hash != identity->argv2_hash ||
	    current.comm_truncated != identity->comm_truncated ||
	    strcmp(current.comm, identity->comm) != 0) {
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	errno = 0;
	return PROCESS_PRESENCE_RUNNING;
}

enum process_presence
process_inventory_scan(const char *process_name, struct process_snapshot *snapshot)
{
	return process_inventory_scan_with_ops(process_name, snapshot,
					       &proc_default_ops, NULL);
}

enum process_presence
process_inventory_read_pid(const char *process_name, pid_t pid,
                           struct process_identity *identity,
                           int *identity_error)
{
	int error = 0;
	enum process_presence state;

	if (!identity_error || !identity || !process_name || !*process_name ||
	    pid <= (pid_t)1) {
		errno = EINVAL;
		if (identity_error)
			*identity_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	memset(identity, 0, sizeof(*identity));
	state = proc_read_identity(process_name, pid, identity,
				   &proc_default_ops, NULL, &error);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		if (error <= 0)
			error = EIO;
		*identity_error = error;
		errno = error;
		return state;
	}

	*identity_error = 0;
	errno = 0;
	return state;
}

enum process_presence
process_identity_validate(const char *process_name,
			  const struct process_identity *identity)
{
	return process_identity_validate_with_ops(process_name, identity,
						  &proc_default_ops, NULL);
}


