#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "process_inventory.h"
#include "process_pidfile.h"
#include "process_pidfile_set_policy.h"
#include "process_io_retry_policy.h"

#define PROCESS_PIDFILE_RECORD_SIZE 64
#define PROCESS_PIDFILE_PATH_SIZE 4096

int
process_pidfile_parse_record(const char *text, size_t length,
			     pid_t *pid, unsigned long long *start_time)
{
	unsigned long pid_value = 0;
	unsigned long long start_value = 0;
	size_t i, separator = (size_t)-1;

	if (!text || !pid || !start_time || length == 0 ||
	    length >= PROCESS_PIDFILE_RECORD_SIZE) {
		errno = EINVAL;
		return -1;
	}
	if (text[length - 1] == '\n')
		length--;
	if (length == 0) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < length; i++) {
		if (text[i] == ' ') {
			if (separator != (size_t)-1 || i == 0) {
				errno = EINVAL;
				return -1;
			}
			separator = i;
		} else if (text[i] < '0' || text[i] > '9') {
			errno = EINVAL;
			return -1;
		}
	}
	if (separator == (size_t)-1 || separator + 1 >= length) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < separator; i++) {
		unsigned int digit = (unsigned int)(text[i] - '0');
		if (pid_value > ((unsigned long)INT_MAX - digit) / 10) {
			errno = ERANGE;
			return -1;
		}
		pid_value = pid_value * 10 + digit;
	}
	for (i = separator + 1; i < length; i++) {
		unsigned int digit = (unsigned int)(text[i] - '0');
		/* Avoid 64-bit division helpers in the MIPS shared object. */
		if (start_value > 1844674407370955161ULL ||
		    (start_value == 1844674407370955161ULL && digit > 5)) {
			errno = ERANGE;
			return -1;
		}
		start_value = start_value * 10 + digit;
	}
	if (pid_value <= 1 || start_value == 0) {
		errno = EINVAL;
		return -1;
	}
	*pid = (pid_t)pid_value;
	*start_time = start_value;
	return 0;
}


int
process_pidfile_parse_link_record(const char *text, size_t length,
				  pid_t *pid, unsigned long long *start_time)
{
	const char *line1_end, *line2_end, *line3_end;
	char record[PROCESS_PIDFILE_RECORD_SIZE];
	size_t line1_length, line2_length, line3_length, record_length;
	const char *p;

	if (!text || !pid || !start_time || length == 0 ||
	    text[length - 1] != '\n') {
		errno = EINVAL;
		return -1;
	}
	line1_end = (const char *)memchr(text, '\n', length);
	if (!line1_end || line1_end == text) {
		errno = EINVAL;
		return -1;
	}
	line2_end = (const char *)memchr(line1_end + 1, '\n',
					length - (size_t)(line1_end + 1 - text));
	if (!line2_end) {
		errno = EINVAL;
		return -1;
	}
	line3_end = (const char *)memchr(line2_end + 1, '\n',
					length - (size_t)(line2_end + 1 - text));
	if (!line3_end || line3_end != text + length - 1) {
		errno = EINVAL;
		return -1;
	}
	line1_length = (size_t)(line1_end - text);
	line2_length = (size_t)(line2_end - line1_end - 1);
	line3_length = (size_t)(line3_end - line2_end - 1);
	if (line1_length == 0 || line3_length == 0 ||
	    line1_length + line3_length + 2 >= sizeof(record)) {
		errno = EINVAL;
		return -1;
	}
	/* linkname PID files preserve their historic PID / ifname prefix.
	 * Accept an absent ifname, or a canonical Linux PPP interface name. */
	if (line2_length != 0) {
		if (line2_length < 4 || line2_length > 15 ||
		    memcmp(line1_end + 1, "ppp", 3) != 0) {
			errno = EINVAL;
			return -1;
		}
		for (p = line1_end + 4; p < line2_end; ++p) {
			if (*p < '0' || *p > '9') {
				errno = EINVAL;
				return -1;
			}
		}
	}
	memcpy(record, text, line1_length);
	record[line1_length] = ' ';
	memcpy(record + line1_length + 1, line2_end + 1, line3_length);
	record_length = line1_length + 1 + line3_length;
	record[record_length] = '\n';
	return process_pidfile_parse_record(record, record_length + 1,
					     pid, start_time);
}

static int
process_pidfile_read(const char *path, pid_t *pid,
		     unsigned long long *start_time)
{
	char buffer[PROCESS_PIDFILE_RECORD_SIZE];
	struct stat st, path_status;
	int fd, saved_errno;
	size_t used = 0;
	ssize_t count;

	fd = process_io_open_with_retry(path,
				 O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK,
				 process_io_system_open, NULL);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != 0 || st.st_nlink != 1 ||
	    (st.st_mode & 022) != 0) {
		errno = EPERM;
		goto failed;
	}
	while (used < sizeof(buffer)) {
		count = process_io_read(fd, buffer + used, sizeof(buffer) - used);
		if (count < 0) {
			saved_errno = errno;
			(void)close(fd);
			errno = saved_errno;
			return -1;
		}
		if (count == 0)
			break;
		used += (size_t)count;
	}
	/*
	 * Reaching capacity does not prove EOF. Probe once more so an oversized
	 * linkname PID file cannot be accepted from a valid-looking prefix.
	 */
	if (used == sizeof(buffer)) {
		char extra;

		count = process_io_read(fd, &extra, 1);
		if (process_pidfile_reject_trailing_data(count) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			(void)close(fd);
			errno = saved_errno;
			return -1;
		}
	}
	/*
	 * Keep the descriptor pinned until the pathname has been checked. A
	 * concurrent rename/unlink must not let a detached PID-file inode be
	 * accepted as the current signal authority.
	 */
	if (lstat(path, &path_status) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (process_pidfile_fd_path_matches(&st, &path_status) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) < 0)
		return -1;
	if (process_pidfile_parse_record(buffer, used, pid, start_time) == 0)
		return 0;
	return process_pidfile_parse_link_record(buffer, used, pid, start_time);

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

static enum process_presence
process_pidfile_confirm_absent(const char *path, pid_t pid,
                               unsigned long long start_time)
{
	pid_t current_pid = 0;
	unsigned long long current_start_time = 0;
	int read_result, read_error = 0;

	errno = 0;
	read_result = process_pidfile_read(path, &current_pid,
					   &current_start_time);
	if (read_result != 0)
		read_error = errno;
	return process_pidfile_stale_snapshot_result(
		read_result, read_error, pid, start_time,
		current_pid, current_start_time);
}

static enum process_presence
process_pidfile_confirm_missing_identity_absent(
	const char *path, const struct process_snapshot *snapshot)
{
	pid_t current_pid = 0;
	unsigned long long current_start_time = 0;
	int read_result, read_error = 0;

	if (!path || !*path || !snapshot) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	read_result = process_pidfile_read(
		path, &current_pid, &current_start_time);
	if (read_result != 0)
		read_error = errno > 0 ? errno : EIO;
	return process_pidfile_missing_snapshot_result(
		snapshot->state, snapshot->error, read_result, read_error);
}


struct process_pidfile_read_entry {
	pid_t pid;
	unsigned long long start_time;
	enum process_presence state;
	int valid;
	int read_result;
	int read_error;
	int state_error;
	int needs_absence_recheck;
};

static int
process_pidfile_batch_pid_is_authorized(
	const struct process_pidfile_read_entry *entries, size_t entry_count,
	pid_t pid, unsigned long long start_time)
{
	size_t i;

	if (!entries)
		return 0;
	for (i = 0; i < entry_count; i++) {
		if (entries[i].valid &&
		    entries[i].state == PROCESS_PRESENCE_RUNNING &&
		    entries[i].pid == pid &&
		    entries[i].start_time == start_time)
			return 1;
	}
	return 0;
}

static enum process_presence
process_pidfile_confirm_identity_absent(
	const char *path, pid_t pid, unsigned long long start_time,
	const struct process_snapshot *snapshot,
	const struct process_pidfile_read_entry *entries, size_t entry_count)
{
	size_t i;

	if (!path || !*path || !snapshot ||
	    (!entries && entry_count != 0)) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (snapshot->state == PROCESS_PRESENCE_UNKNOWN) {
		errno = snapshot->error > 0 ? snapshot->error : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (snapshot->state != PROCESS_PRESENCE_RUNNING &&
	    snapshot->state != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (snapshot->state == PROCESS_PRESENCE_RUNNING &&
	    (snapshot->count == 0 || !snapshot->items)) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	for (i = 0; snapshot->state == PROCESS_PRESENCE_RUNNING &&
	     i < snapshot->count; i++) {
		if (snapshot->items[i].pid == pid ||
		    (entries &&
		     !process_pidfile_batch_pid_is_authorized(
			entries, entry_count, snapshot->items[i].pid,
			snapshot->items[i].start_time))) {
			/*
			 * A reused target PID remains inconclusive. For a batch,
			 * every other live same-name process must be independently
			 * authorized by another validated PID-file entry. Single
			 * reads remain PID-specific for multi-instance daemons.
			 */
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}
	return process_pidfile_confirm_absent(path, pid, start_time);
}


static enum process_presence
process_pidfile_read_identity_from_snapshot(
	const char *path, const char *process_name,
	const struct process_snapshot *snapshot, int read_result,
	int read_error, pid_t pid, unsigned long long start_time,
	struct process_identity *identity, int *needs_absence_recheck,
	const struct process_inventory_ops *ops, void *context)
{
	enum process_presence state;
	size_t i;

	if (!path || !*path || !process_name || !*process_name ||
	    !snapshot || !identity || !needs_absence_recheck) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (snapshot->state == PROCESS_PRESENCE_UNKNOWN) {
		errno = snapshot->error > 0 ? snapshot->error : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (snapshot->state != PROCESS_PRESENCE_RUNNING &&
	    snapshot->state != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	if (read_result != 0) {
		if (read_error <= 0)
			read_error = EIO;
		if (read_error != ENOENT) {
			errno = read_error;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (snapshot->state == PROCESS_PRESENCE_ABSENT) {
			int recheck_result, recheck_error = 0;

			recheck_result = process_pidfile_read(
				path, &pid, &start_time);
			if (recheck_result != 0)
				recheck_error = errno > 0 ? errno : EIO;
			state = process_pidfile_missing_snapshot_result(
				snapshot->state, snapshot->error,
				recheck_result, recheck_error);
			if (state == PROCESS_PRESENCE_ABSENT)
				*needs_absence_recheck = 1;
			return state;
		}
		return process_pidfile_missing_snapshot_result(
			snapshot->state, snapshot->error, -2, 0);
	}

	for (i = 0; i < snapshot->count; i++) {
		if (snapshot->items[i].pid != pid)
			continue;
		if (snapshot->items[i].start_time != start_time) {
			/*
			 * Procfs found the recorded PID running under the requested
			 * process name, but it is a different process generation.
			 * The stale PID-file record cannot prove that this service is
			 * absent; wait for the new generation to publish its authority.
			 */
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		state = ops ?
			process_identity_validate_with_ops(process_name,
				&snapshot->items[i], ops, context) :
			process_identity_validate(process_name, &snapshot->items[i]);
		if (state != PROCESS_PRESENCE_RUNNING) {
			int saved_errno = errno;

			if (state == PROCESS_PRESENCE_ABSENT) {
				*needs_absence_recheck = 1;
				errno = 0;
				return PROCESS_PRESENCE_ABSENT;
			}
			errno = saved_errno > 0 ? saved_errno : EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		/* Re-read the authority to close the atomic PID-file replacement race. */
		{
			pid_t current_pid;
			unsigned long long current_start_time;

			if (process_pidfile_read(path, &current_pid,
						 &current_start_time) != 0) {
				int saved_errno = errno > 0 ? errno : EIO;

				errno = saved_errno == ENOENT ? EAGAIN : saved_errno;
				return PROCESS_PRESENCE_UNKNOWN;
			}
			if (process_pidfile_target_matches(
				    pid, start_time, current_pid,
				    current_start_time) != 0)
				return PROCESS_PRESENCE_UNKNOWN;
		}
		*identity = snapshot->items[i];
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	}
	*needs_absence_recheck = 1;
	errno = 0;
	return PROCESS_PRESENCE_ABSENT;
}

enum process_presence
process_pidfile_read_identity(const char *path, const char *process_name,
			      struct process_identity *identity)
{
	struct process_snapshot snapshot, recheck_snapshot;
	enum process_presence state;
	pid_t pid = 0;
	unsigned long long start_time = 0;
	int read_result, read_error = 0, saved_errno;
	int needs_absence_recheck = 0;

	if (!path || !*path || !process_name || !*process_name || !identity) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	read_result = process_pidfile_read(path, &pid, &start_time);
	if (read_result != 0) {
		read_error = errno > 0 ? errno : EIO;
		if (read_error != ENOENT) {
			errno = read_error;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}
	state = process_inventory_scan(process_name, &snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		errno = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state != PROCESS_PRESENCE_RUNNING &&
	    state != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		process_snapshot_release(&snapshot);
		return PROCESS_PRESENCE_UNKNOWN;
	}
	state = process_pidfile_read_identity_from_snapshot(
		path, process_name, &snapshot, read_result, read_error,
		pid, start_time, identity, &needs_absence_recheck, NULL, NULL);
	if (state == PROCESS_PRESENCE_ABSENT && needs_absence_recheck) {
		(void)process_inventory_scan(process_name, &recheck_snapshot);
		if (read_result != 0 && read_error == ENOENT)
			state = process_pidfile_confirm_missing_identity_absent(
				path, &recheck_snapshot);
		else
			state = process_pidfile_confirm_identity_absent(
				path, pid, start_time, &recheck_snapshot, NULL, 0);
		saved_errno = errno;
		process_snapshot_release(&recheck_snapshot);
		errno = saved_errno;
	}
	saved_errno = errno;
	process_snapshot_release(&snapshot);
	errno = saved_errno;
	return state;
}


static int
process_pidfile_snapshot_has_argv2(const struct process_snapshot *snapshot,
				   const char *expected_argv2)
{
	size_t i;

	if (!snapshot || !expected_argv2 || !*expected_argv2)
		return 0;
	for (i = 0; i < snapshot->count; i++) {
		if (process_identity_argv2_matches(&snapshot->items[i],
						  expected_argv2))
			return 1;
	}
	return 0;
}

static enum process_presence
process_pidfile_read_identity_argv2_internal(
	const char *path, const char *process_name, const char *expected_argv2,
	struct process_identity *identity,
	const struct process_inventory_ops *ops, void *context)
{
	struct process_snapshot snapshot, recheck_snapshot;
	enum process_presence state, validation_state;
	pid_t pid = 0, current_pid = 0;
	unsigned long long start_time = 0, current_start_time = 0;
	int read_result, read_error = 0, saved_errno;
	int target_index = -1;
	size_t i;

	if (!path || !*path || !process_name || !*process_name ||
	    !expected_argv2 || !*expected_argv2 || !identity) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	errno = 0;
	read_result = process_pidfile_read(path, &pid, &start_time);
	if (read_result != 0) {
		read_error = errno > 0 ? errno : EIO;
		if (read_error != ENOENT) {
			errno = read_error;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}

	memset(&snapshot, 0, sizeof(snapshot));
	state = ops ?
		process_inventory_scan_with_ops(process_name, &snapshot, ops, context) :
		process_inventory_scan(process_name, &snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = snapshot.error > 0 ? snapshot.error :
			(errno > 0 ? errno : EIO);
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if ((state != PROCESS_PRESENCE_RUNNING &&
	     state != PROCESS_PRESENCE_ABSENT) ||
	    (state == PROCESS_PRESENCE_RUNNING &&
	     (snapshot.count == 0 || !snapshot.items)) ||
	    (state == PROCESS_PRESENCE_ABSENT &&
	     (snapshot.count != 0 || snapshot.items != NULL))) {
		process_snapshot_release(&snapshot);
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/* Ignore other interfaces, but never ignore an unowned target instance. */
	for (i = 0; i < snapshot.count; i++) {
		if (!process_identity_argv2_matches(&snapshot.items[i],
						   expected_argv2))
			continue;
		if (read_result != 0) {
			saved_errno = EAGAIN;
			goto unknown_snapshot;
		}
		if (snapshot.items[i].pid == pid) {
			if (snapshot.items[i].start_time != start_time) {
				saved_errno = EAGAIN;
				goto unknown_snapshot;
			}
			target_index = (int)i;
			break;
		}
	}
	if (target_index < 0) {
		if (process_pidfile_snapshot_has_argv2(&snapshot, expected_argv2)) {
			saved_errno = EAGAIN;
			goto unknown_snapshot;
		}
	} else {
		validation_state = ops ?
			process_identity_validate_with_ops(
				process_name, &snapshot.items[target_index], ops, context) :
			process_identity_validate(
				process_name, &snapshot.items[target_index]);
		if (validation_state == PROCESS_PRESENCE_UNKNOWN) {
			saved_errno = errno > 0 ? errno : EIO;
			goto unknown_snapshot;
		}
		if (validation_state == PROCESS_PRESENCE_RUNNING) {
			if (process_pidfile_read(path, &current_pid,
						 &current_start_time) != 0) {
				saved_errno = errno > 0 ? errno : EIO;
				if (saved_errno == ENOENT)
					saved_errno = EAGAIN;
				goto unknown_snapshot;
			}
			if (process_pidfile_target_matches(
				    pid, start_time, current_pid,
				    current_start_time) != 0) {
				saved_errno = errno > 0 ? errno : EAGAIN;
				goto unknown_snapshot;
			}
			validation_state = ops ?
				process_identity_validate_with_ops(
					process_name, &snapshot.items[target_index],
					ops, context) :
				process_identity_validate(
					process_name, &snapshot.items[target_index]);
			if (validation_state == PROCESS_PRESENCE_UNKNOWN) {
				saved_errno = errno > 0 ? errno : EIO;
				goto unknown_snapshot;
			}
			if (validation_state == PROCESS_PRESENCE_RUNNING) {
				*identity = snapshot.items[target_index];
				process_snapshot_release(&snapshot);
				errno = 0;
				return PROCESS_PRESENCE_RUNNING;
			}
			if (validation_state != PROCESS_PRESENCE_ABSENT) {
				saved_errno = EIO;
				goto unknown_snapshot;
			}
		} else if (validation_state != PROCESS_PRESENCE_ABSENT) {
			saved_errno = EIO;
			goto unknown_snapshot;
		}
	}

	/* Confirm both the selected interface and the PID-file authority. */
	process_snapshot_release(&snapshot);
	memset(&recheck_snapshot, 0, sizeof(recheck_snapshot));
	state = ops ?
		process_inventory_scan_with_ops(
			process_name, &recheck_snapshot, ops, context) :
		process_inventory_scan(process_name, &recheck_snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		saved_errno = recheck_snapshot.error > 0 ? recheck_snapshot.error :
			(errno > 0 ? errno : EIO);
		process_snapshot_release(&recheck_snapshot);
		errno = saved_errno;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if ((state != PROCESS_PRESENCE_RUNNING &&
	     state != PROCESS_PRESENCE_ABSENT) ||
	    (state == PROCESS_PRESENCE_RUNNING &&
	     (recheck_snapshot.count == 0 || !recheck_snapshot.items)) ||
	    (state == PROCESS_PRESENCE_ABSENT &&
	     (recheck_snapshot.count != 0 || recheck_snapshot.items != NULL))) {
		process_snapshot_release(&recheck_snapshot);
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (process_pidfile_snapshot_has_argv2(
		    &recheck_snapshot, expected_argv2)) {
		process_snapshot_release(&recheck_snapshot);
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	process_snapshot_release(&recheck_snapshot);

	if (read_result != 0) {
		if (process_pidfile_read(path, &current_pid,
					 &current_start_time) == 0) {
			errno = EAGAIN;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		saved_errno = errno > 0 ? errno : EIO;
		if (saved_errno != ENOENT) {
			errno = saved_errno;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	} else {
		if (process_pidfile_read(path, &current_pid,
					 &current_start_time) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			if (saved_errno == ENOENT)
				saved_errno = EAGAIN;
			errno = saved_errno;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (process_pidfile_target_matches(
			    pid, start_time, current_pid, current_start_time) != 0)
			return PROCESS_PRESENCE_UNKNOWN;
	}
	errno = 0;
	return PROCESS_PRESENCE_ABSENT;

unknown_snapshot:
	process_snapshot_release(&snapshot);
	errno = saved_errno > 0 ? saved_errno : EIO;
	return PROCESS_PRESENCE_UNKNOWN;
}

enum process_presence
process_pidfile_read_identity_argv2(const char *path,
				    const char *process_name,
				    const char *expected_argv2,
				    struct process_identity *identity)
{
	return process_pidfile_read_identity_argv2_internal(
		path, process_name, expected_argv2, identity, NULL, NULL);
}

#ifdef PROCESS_PIDFILE_TESTING
enum process_presence
process_pidfile_read_identity_argv2_with_ops(
	const char *path, const char *process_name, const char *expected_argv2,
	struct process_identity *identity,
	const struct process_inventory_ops *ops, void *context)
{
	if (!ops) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return process_pidfile_read_identity_argv2_internal(
		path, process_name, expected_argv2, identity, ops, context);
}
#endif

static enum process_presence
process_pidfile_read_identity_set_internal(
	const char *const pidfile_paths[], size_t path_count,
	const char *process_name, const char *const expected_argv2[],
	int *scan_error, const struct process_inventory_ops *ops, void *context)
{
	struct process_snapshot snapshot, recheck_snapshot;
	struct process_pidfile_set_state aggregate;
	struct process_pidfile_read_entry *entries;
	enum process_presence state, validation_state;
	struct process_identity identity;
	size_t i, j;
	int state_error, saved_errno, retry_missing_snapshot = 0;
	int recheck_needed = 0;

	if (scan_error)
		*scan_error = EINVAL;
	if (!pidfile_paths || path_count == 0 || !process_name ||
	    !*process_name || !scan_error) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	*scan_error = 0;
	if (path_count > ((size_t)-1) / sizeof(*entries)) {
		*scan_error = EOVERFLOW;
		errno = EOVERFLOW;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (expected_argv2) {
		for (i = 0; i < path_count; i++) {
			if (!pidfile_paths[i] || !*pidfile_paths[i] ||
			    !expected_argv2[i] || !*expected_argv2[i]) {
				*scan_error = EINVAL;
				errno = EINVAL;
				return PROCESS_PRESENCE_UNKNOWN;
			}
			for (j = 0; j < i; j++) {
				if (strcmp(pidfile_paths[i], pidfile_paths[j]) == 0 ||
				    strcmp(expected_argv2[i], expected_argv2[j]) == 0) {
					*scan_error = EINVAL;
					errno = EINVAL;
					return PROCESS_PRESENCE_UNKNOWN;
				}
			}
		}
	}
	errno = 0;
	entries = (struct process_pidfile_read_entry *)calloc(
		path_count, sizeof(*entries));
	if (!entries) {
		state_error = errno > 0 ? errno : ENOMEM;
		*scan_error = state_error;
		errno = state_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * Capture every PID-file authority before the shared procfs snapshot.
	 * If the scan ran first, a daemon could publish its PID file after an
	 * ABSENT snapshot but before the read below; that new live generation
	 * would then be mistaken for a stale PID file by confirm_absent().
	 */
	for (i = 0; i < path_count; i++) {
		if (!pidfile_paths[i] || !*pidfile_paths[i])
			continue;
		entries[i].valid = 1;
		errno = 0;
		entries[i].read_result = process_pidfile_read(
			pidfile_paths[i], &entries[i].pid,
			&entries[i].start_time);
		entries[i].read_error = entries[i].read_result != 0 ?
			(errno > 0 ? errno : EIO) : 0;
	}

	/* Distinct link authorities may never select the same PID generation. */
	if (expected_argv2) {
		for (i = 0; i < path_count; i++) {
			if (entries[i].read_result != 0)
				continue;
			for (j = 0; j < i; j++) {
				if (entries[j].read_result == 0 &&
				    entries[i].pid == entries[j].pid &&
				    entries[i].start_time == entries[j].start_time) {
					free(entries);
					*scan_error = EAGAIN;
					errno = EAGAIN;
					return PROCESS_PRESENCE_UNKNOWN;
				}
			}
		}
	}

	state = ops ?
		process_inventory_scan_with_ops(process_name, &snapshot, ops, context) :
		process_inventory_scan(process_name, &snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		state_error = snapshot.error > 0 ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		free(entries);
		*scan_error = state_error;
		errno = state_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (state != PROCESS_PRESENCE_RUNNING &&
	    state != PROCESS_PRESENCE_ABSENT) {
		process_snapshot_release(&snapshot);
		free(entries);
		*scan_error = EIO;
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (expected_argv2 && state == PROCESS_PRESENCE_RUNNING &&
	    snapshot.count > path_count) {
		/* A same-name PPPD outside the collected link set is unowned. */
		process_snapshot_release(&snapshot);
		free(entries);
		*scan_error = EAGAIN;
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	/*
	 * Keep the batch operation to one shared inventory refresh, not one
	 * procfs scan per PID file. When every process was absent from the first
	 * snapshot but at least one authority is missing, rescan once before the
	 * per-path recheck so a just-started, not-yet-published daemon is visible.
	 */
	if (state == PROCESS_PRESENCE_ABSENT) {
		for (i = 0; i < path_count; i++) {
			if (entries[i].valid && entries[i].read_result != 0 &&
			    entries[i].read_error == ENOENT) {
				retry_missing_snapshot = 1;
				break;
			}
		}
	}
	if (retry_missing_snapshot) {
		process_snapshot_release(&snapshot);
		state = ops ?
			process_inventory_scan_with_ops(process_name, &snapshot,
							ops, context) :
			process_inventory_scan(process_name, &snapshot);
		if (state == PROCESS_PRESENCE_UNKNOWN) {
			state_error = snapshot.error > 0 ? snapshot.error : EIO;
			process_snapshot_release(&snapshot);
			free(entries);
			*scan_error = state_error;
			errno = state_error;
			return PROCESS_PRESENCE_UNKNOWN;
		}
		if (state != PROCESS_PRESENCE_RUNNING &&
		    state != PROCESS_PRESENCE_ABSENT) {
			process_snapshot_release(&snapshot);
			free(entries);
			*scan_error = EIO;
			errno = EIO;
			return PROCESS_PRESENCE_UNKNOWN;
		}
	}

/*
	 * Validate every captured PID-file target against the first shared
	 * inventory. Defer ABSENT decisions until one shared post-validation
	 * inventory confirms that no same-name PID generation has appeared.
	 */
	for (i = 0; i < path_count; i++) {
		if (!entries[i].valid) {
			entries[i].state = PROCESS_PRESENCE_UNKNOWN;
			entries[i].state_error = EINVAL;
			continue;
		}
		entries[i].state = process_pidfile_read_identity_from_snapshot(
			pidfile_paths[i], process_name, &snapshot,
			entries[i].read_result, entries[i].read_error,
			entries[i].pid, entries[i].start_time, &identity,
			&entries[i].needs_absence_recheck, ops, context);
		if (expected_argv2 &&
		    entries[i].state == PROCESS_PRESENCE_RUNNING) {
			if (!process_identity_argv2_matches(
				    &identity, expected_argv2[i])) {
				entries[i].state = PROCESS_PRESENCE_UNKNOWN;
				errno = EAGAIN;
			} else {
				/*
				 * Revalidate after the PID-file pathname recheck performed
				 * above, matching the single-link argv[2] race fence.
				 */
				validation_state = ops ?
					process_identity_validate_with_ops(
						process_name, &identity, ops, context) :
					process_identity_validate(
						process_name, &identity);
				if (validation_state != PROCESS_PRESENCE_RUNNING) {
					entries[i].state = PROCESS_PRESENCE_UNKNOWN;
					if (validation_state != PROCESS_PRESENCE_UNKNOWN ||
					    errno <= 0)
						errno = EAGAIN;
				} else {
					errno = 0;
				}
			}
		}
		entries[i].state_error =
			entries[i].state == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : EIO) : 0;
		if (entries[i].needs_absence_recheck)
			recheck_needed = 1;
	}

	if (recheck_needed) {
		(void)(ops ?
			process_inventory_scan_with_ops(process_name,
				&recheck_snapshot, ops, context) :
			process_inventory_scan(process_name, &recheck_snapshot));
		for (i = 0; i < path_count; i++) {
			if (!entries[i].needs_absence_recheck)
				continue;
			if (entries[i].read_result != 0 &&
			    entries[i].read_error == ENOENT)
				entries[i].state =
					process_pidfile_confirm_missing_identity_absent(
						pidfile_paths[i], &recheck_snapshot);
			else
				entries[i].state =
					process_pidfile_confirm_identity_absent(
						pidfile_paths[i], entries[i].pid,
						entries[i].start_time, &recheck_snapshot,
						entries, path_count);
			entries[i].state_error =
				entries[i].state == PROCESS_PRESENCE_UNKNOWN ?
				(errno > 0 ? errno : EIO) : 0;
		}
		process_snapshot_release(&recheck_snapshot);
	}

	process_snapshot_release(&snapshot);
	process_pidfile_set_state_init(&aggregate);
	for (i = 0; i < path_count; i++) {
		if (!entries[i].valid) {
			(void)process_pidfile_set_state_record(
				&aggregate, PROCESS_PRESENCE_UNKNOWN, EINVAL);
			continue;
		}
		(void)process_pidfile_set_state_record(
			&aggregate, entries[i].state, entries[i].state_error);
	}
	state = process_pidfile_set_state_result(&aggregate, &state_error);
	saved_errno = errno;
	free(entries);
	*scan_error = state_error;
	errno = saved_errno;
	return state;
}

enum process_presence
process_pidfile_read_identity_set(const char *const pidfile_paths[],
				  size_t path_count,
				  const char *process_name,
				  int *scan_error)
{
	return process_pidfile_read_identity_set_internal(
		pidfile_paths, path_count, process_name, NULL, scan_error, NULL, NULL);
}

enum process_presence
process_pidfile_read_identity_argv2_set(
	const char *const pidfile_paths[],
	const char *const expected_argv2[],
	size_t path_count, const char *process_name, int *scan_error)
{
	return process_pidfile_read_identity_set_internal(
		pidfile_paths, path_count, process_name, expected_argv2,
		scan_error, NULL, NULL);
}

#ifdef PROCESS_PIDFILE_TESTING
enum process_presence
process_pidfile_read_identity_set_with_ops(
	const char *const pidfile_paths[], size_t path_count,
	const char *process_name, int *scan_error,
	const struct process_inventory_ops *ops, void *context)
{
	return process_pidfile_read_identity_set_internal(
		pidfile_paths, path_count, process_name, NULL, scan_error, ops, context);
}

enum process_presence
process_pidfile_read_identity_argv2_set_with_ops(
	const char *const pidfile_paths[],
	const char *const expected_argv2[], size_t path_count,
	const char *process_name, int *scan_error,
	const struct process_inventory_ops *ops, void *context)
{
	if (!ops) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return process_pidfile_read_identity_set_internal(
		pidfile_paths, path_count, process_name, expected_argv2,
		scan_error, ops, context);
}
#endif


static int
process_pidfile_write_all(int fd, const char *buffer, size_t length)
{
	size_t offset = 0;

	while (offset < length) {
		ssize_t count = process_io_write(fd, buffer + offset, length - offset);
		if (count < 0)
			return -1;
		if (count == 0) {
			errno = EIO;
			return -1;
		}
		offset += (size_t)count;
	}
	return 0;
}

int
process_pidfile_write(const char *path, const char *process_name)
{
	struct process_identity identity;
	enum process_presence state;
	char record[PROCESS_PIDFILE_RECORD_SIZE];
	char temp_path[PROCESS_PIDFILE_PATH_SIZE];
	struct stat published_status, path_status;
	int fd, record_length, temp_path_length, saved_errno;
	int identity_error = 0;

	if (!path || !*path || !process_name || !*process_name) {
		errno = EINVAL;
		return -1;
	}
	/*
	 * A writer only needs to prove its own process generation. Scanning all
	 * of /proc makes publication fail closed on unrelated processes that
	 * exec or exit while the inventory is being collected.
	 */
	state = process_inventory_read_pid(process_name, getpid(), &identity,
					   &identity_error);
	if (state != PROCESS_PRESENCE_RUNNING ||
	    identity.start_time == 0) {
		errno = state == PROCESS_PRESENCE_UNKNOWN ?
			(identity_error > 0 ? identity_error : EIO) :
			(state == PROCESS_PRESENCE_ABSENT ? ESRCH : EIO);
		return -1;
	}
	record_length = snprintf(record, sizeof(record), "%ld %llu\n",
				 (long)getpid(), identity.start_time);
	if (record_length <= 0 || record_length >= (int)sizeof(record)) {
		errno = EOVERFLOW;
		return -1;
	}
	temp_path_length = snprintf(temp_path, sizeof(temp_path),
				    "%s.tmp.XXXXXX", path);
	if (temp_path_length <= 0 ||
	    temp_path_length >= (int)sizeof(temp_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = mkstemp(temp_path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0644) < 0 ||
	    process_pidfile_write_all(fd, record, (size_t)record_length) < 0) {
		saved_errno = errno;
		close(fd);
		unlink(temp_path);
		errno = saved_errno;
		return -1;
	}
	if (fstat(fd, &published_status) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		(void)close(fd);
		(void)unlink(temp_path);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) < 0) {
		saved_errno = errno;
		unlink(temp_path);
		errno = saved_errno;
		return -1;
	}
	if (rename(temp_path, path) < 0) {
		saved_errno = errno;
		unlink(temp_path);
		errno = saved_errno;
		return -1;
	}
	/*
	 * Successful rename is not enough: another actor may replace the
	 * configured name immediately after publication. Confirm it still names
	 * the inode whose complete record this writer just closed.
	 */
	if (lstat(path, &path_status) != 0)
		return -1;
	if (process_pidfile_fd_path_matches(&published_status, &path_status) != 0)
		return -1;
	return 0;
}

static int
process_pidfile_signal_process(pid_t pid, int sig, void *context)
{
	(void)context;
	return kill(pid, sig);
}

static int
process_pidfile_signal_process_group(pid_t pid, int sig, void *context)
{
	(void)context;
	return killpg(pid, sig);
}


static int
process_pidfile_signal_identity_recheck(const char *process_name,
                                        pid_t target_pid)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	size_t i;
	int pid_present = 0;
	int failure_errno;

	if (!process_name || !*process_name || target_pid <= 1) {
		errno = EINVAL;
		return -1;
	}
	state = process_inventory_scan(process_name, &snapshot);
	for (i = 0; state == PROCESS_PRESENCE_RUNNING &&
	     i < snapshot.count; i++) {
		if (snapshot.items[i].pid == target_pid) {
			pid_present = 1;
			break;
		}
	}
	failure_errno = process_pidfile_signal_recheck_errno(
		state, snapshot.error, pid_present);
	process_snapshot_release(&snapshot);
	errno = failure_errno;
	return -1;
}


/*
 * A target can vanish during procfs identity validation while a replacement
 * daemon publishes a different PID-file generation. The identity recheck
 * only proves the original PID absent; path-backed callers must re-read the
 * current authority before returning ESRCH to a stop caller.
 */
static int
process_pidfile_signal_path_absence_errno(const char *pidfile_path,
                                           const char *process_name)
{
	struct process_identity current_identity;
	enum process_presence state;
	int state_errno;

	if (!pidfile_path || !*pidfile_path || !process_name || !*process_name)
		return EINVAL;
	state = process_pidfile_read_identity(
		pidfile_path, process_name, &current_identity);
	state_errno = errno;
	return process_pidfile_signal_missing_target_errno(state, state_errno);
}

static int
process_pidfile_signal_identity_target(pid_t pid,
                                       unsigned long long start_time,
                                       const char *process_name, int sig,
                                       int process_group,
                                       const char *pidfile_path)
{
	struct process_snapshot snapshot;
	enum process_presence state;
	size_t i;
	int result, saved_errno;

	if (pid <= 1 || start_time == 0 || !process_name || !*process_name ||
	    sig < 0) {
		errno = EINVAL;
		return -1;
	}
	state = process_inventory_scan(process_name, &snapshot);
	if (state == PROCESS_PRESENCE_UNKNOWN) {
		errno = snapshot.error ? snapshot.error : EIO;
		process_snapshot_release(&snapshot);
		return -1;
	}
	for (i = 0; i < snapshot.count; i++) {
		if (snapshot.items[i].pid != pid)
			continue;
		if (snapshot.items[i].start_time != start_time) {
			/*
			 * The PID is live under the requested process name, but it is a
			 * different generation. Do not report ESRCH: callers may treat
			 * ESRCH as a completed stop and tear down resources still in use.
			 */
			if (process_pidfile_target_matches(
				    pid, start_time, snapshot.items[i].pid,
				    snapshot.items[i].start_time) != 0)
				saved_errno = errno > 0 ? errno : EIO;
			else
				saved_errno = EIO;
			process_snapshot_release(&snapshot);
			errno = saved_errno;
			return -1;
		}
		state = process_identity_validate(process_name, &snapshot.items[i]);
		if (state != PROCESS_PRESENCE_RUNNING) {
			if (state == PROCESS_PRESENCE_ABSENT) {
				(void)process_pidfile_signal_identity_recheck(
					process_name, snapshot.items[i].pid);
				saved_errno = errno > 0 ? errno : EIO;
				if (pidfile_path && saved_errno == ESRCH)
					saved_errno =
						process_pidfile_signal_path_absence_errno(
							pidfile_path, process_name);
			} else {
				saved_errno = errno > 0 ? errno : EIO;
			}
			process_snapshot_release(&snapshot);
			errno = saved_errno;
			return -1;
		}
		if (pidfile_path) {
			pid_t current_pid;
			unsigned long long current_start_time;

			/*
			 * Procfs validation can take long enough for the configured
			 * PID file to be replaced. Re-read the authority path directly
			 * before dispatch so a detached PID-file generation is not
			 * signalled.
			 */
			if (process_pidfile_read(pidfile_path, &current_pid,
						 &current_start_time) < 0) {
				saved_errno = errno > 0 ? errno : EIO;
				process_snapshot_release(&snapshot);
				errno = saved_errno;
				return -1;
			}
			if (process_pidfile_target_matches(
				    pid, start_time, current_pid,
				    current_start_time) != 0) {
				saved_errno = errno;
				process_snapshot_release(&snapshot);
				errno = saved_errno;
				return -1;
			}

			/*
			 * Re-reading the PID file performs I/O after the first procfs
			 * identity check. Revalidate last so PID reuse during that read
			 * cannot redirect the signal to a replacement process.
			 */
			state = process_identity_validate(process_name, &snapshot.items[i]);
			if (state != PROCESS_PRESENCE_RUNNING) {
				if (state == PROCESS_PRESENCE_ABSENT) {
					(void)process_pidfile_signal_identity_recheck(
						process_name, snapshot.items[i].pid);
					saved_errno = errno > 0 ? errno : EIO;
					if (pidfile_path && saved_errno == ESRCH)
						saved_errno =
							process_pidfile_signal_path_absence_errno(
								pidfile_path, process_name);
				} else {
					saved_errno = errno > 0 ? errno : EIO;
				}
				process_snapshot_release(&snapshot);
				errno = saved_errno;
				return -1;
			}
		}
		result = process_pidfile_signal_dispatch(
			pid, sig, process_group, process_pidfile_signal_process,
			process_pidfile_signal_process_group, NULL);
		saved_errno = errno;
		if (pidfile_path && result != 0 && saved_errno == ESRCH) {
			/*
			 * The target may exit after final identity validation while a
			 * replacement publishes a new PID file. ESRCH is not a stop
			 * completion until the current authority is re-read.
			 */
			saved_errno = process_pidfile_signal_path_absence_errno(
				pidfile_path, process_name);
		} else {
			saved_errno = process_pidfile_signal_dispatch_result_errno(
				result, saved_errno, PROCESS_PRESENCE_ABSENT, 0);
		}
		process_snapshot_release(&snapshot);
		errno = saved_errno;
		return result;
	}
	process_snapshot_release(&snapshot);
	if (pidfile_path) {
		struct process_identity current_identity;

		/*
		 * The original PID can disappear from the first inventory while a
		 * replacement daemon publishes a new PID-file generation. Re-read
		 * the complete authority and process identity before reporting
		 * ESRCH; stop callers treat ESRCH as permission to skip RELEASE.
		 */
		state = process_pidfile_read_identity(
			pidfile_path, process_name, &current_identity);
		saved_errno = process_pidfile_signal_missing_target_errno(
			state, errno);
	} else {
		saved_errno = ESRCH;
	}
	errno = saved_errno;
	return -1;
}

static int
process_pidfile_signal_target(const char *path, const char *process_name,
                              int sig, int process_group)
{
	pid_t pid;
	unsigned long long start_time;

	if (!path || !*path || !process_name || !*process_name || sig < 0) {
		errno = EINVAL;
		return -1;
	}
	if (process_pidfile_read(path, &pid, &start_time) < 0)
		return -1;
	return process_pidfile_signal_identity_target(pid, start_time,
			process_name, sig, process_group, path);
}

int
process_pidfile_signal_identity(pid_t pid, unsigned long long start_time,
                                const char *process_name, int sig,
                                int process_group)
{
	return process_pidfile_signal_identity_target(pid, start_time,
			process_name, sig, process_group, NULL);
}

int
process_pidfile_signal(const char *path, const char *process_name, int sig)
{
	return process_pidfile_signal_target(path, process_name, sig, 0);
}

int
process_pidfile_signal_group(const char *path, const char *process_name, int sig)
{
	return process_pidfile_signal_target(path, process_name, sig, 1);
}
