#ifndef PROCESS_PIDFILE_H
#define PROCESS_PIDFILE_H

#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "process_inventory.h"

/* Strict record format: decimal PID, one space, decimal /proc start_time. */
int process_pidfile_parse_record(const char *text, size_t length,
				 pid_t *pid, unsigned long long *start_time);
int process_pidfile_parse_link_record(const char *text, size_t length,
				      pid_t *pid, unsigned long long *start_time);
/*
 * A missing PID file is ABSENT only after procfs confirms no matching process.
 * A live same-name process without its authority record is UNKNOWN (EAGAIN).
 */
enum process_presence process_pidfile_read_identity(const char *path,
						    const char *process_name,
						    struct process_identity *identity);

/* Select one argv[2] instance while retaining fail-closed PID-file authority. */
enum process_presence
process_pidfile_read_identity_argv2(const char *path,
				    const char *process_name,
					    const char *expected_argv2,
					    struct process_identity *identity);
/*
 * Verify every path against one process inventory snapshot. Returns RUNNING
 * only if all identities are live, ABSENT if any are confirmed absent, and
 * UNKNOWN if any state is uncertain (scan_error receives the underlying errno).
 */
enum process_presence
process_pidfile_read_identity_set(const char *const pidfile_paths[],
				  size_t path_count,
				  const char *process_name,
				  int *scan_error);
/*
 * Verify the complete PID-file set against the exact argv[2] associated with
 * each path. Duplicate PID files/options paths or an untracked same-name
 * process make the set UNKNOWN; scan_error receives the underlying errno.
 */
enum process_presence
process_pidfile_read_identity_argv2_set(
	const char *const pidfile_paths[],
	const char *const expected_argv2[],
	size_t path_count, const char *process_name, int *scan_error);
#ifdef PROCESS_PIDFILE_TESTING
/* Deterministic host regression seam; production callers use the wrapper above. */
enum process_presence
process_pidfile_read_identity_argv2_with_ops(
	const char *path, const char *process_name, const char *expected_argv2,
	struct process_identity *identity,
	const struct process_inventory_ops *ops, void *context);

enum process_presence
process_pidfile_read_identity_set_with_ops(
	const char *const pidfile_paths[], size_t path_count,
	const char *process_name, int *scan_error,
	const struct process_inventory_ops *ops, void *context);
enum process_presence
process_pidfile_read_identity_argv2_set_with_ops(
	const char *const pidfile_paths[],
	const char *const expected_argv2[], size_t path_count,
	const char *process_name, int *scan_error,
	const struct process_inventory_ops *ops, void *context);
#endif
int process_pidfile_write(const char *path, const char *process_name);
int process_pidfile_signal(const char *path, const char *process_name, int sig);
int process_pidfile_signal_group(const char *path, const char *process_name, int sig);
int process_pidfile_signal_identity(pid_t pid, unsigned long long start_time,
				     const char *process_name, int sig,
				     int process_group);

typedef int (*process_pidfile_signal_callback)(pid_t pid, int sig,
                                               void *context);
static inline int
process_pidfile_signal_dispatch(pid_t pid, int sig, int process_group,
                                process_pidfile_signal_callback process_fn,
                                process_pidfile_signal_callback group_fn,
                                void *context)
{
	if (pid <= 1 || sig < 0 ||
	    (process_group ? group_fn == NULL : process_fn == NULL)) {
		errno = EINVAL;
		return -1;
	}
	return process_group ? group_fn(pid, sig, context) :
		process_fn(pid, sig, context);
}

/*
 * The bounded reader probes one byte after a full buffer. Positive means
 * the file is oversized; negative preserves the underlying read error.
 */
static inline int
process_pidfile_reject_trailing_data(ssize_t extra_count)
{
	if (extra_count < 0)
		return -1;
	if (extra_count > 0) {
		errno = EOVERFLOW;
		return -1;
	}
	errno = 0;
	return 0;
}

/*
 * Validate that the pathname still names the same protected regular file
 * whose descriptor was read. This closes the open/read versus rename window
 * before a PID record can become an authority for signal delivery.
 */
static inline int
process_pidfile_fd_path_matches(const struct stat *opened,
                                const struct stat *path_status)
{
	if (!opened || !path_status) {
		errno = EINVAL;
		return -1;
	}
	if (!S_ISREG(path_status->st_mode) ||
	    opened->st_dev != path_status->st_dev ||
	    opened->st_ino != path_status->st_ino) {
		errno = ESTALE;
		return -1;
	}
	if (path_status->st_uid != 0 || path_status->st_nlink != 1 ||
	    (path_status->st_mode & 022) != 0) {
		errno = EPERM;
		return -1;
	}
	errno = 0;
	return 0;
}

/*
 * An identity can change after the initial inventory but before
 * process_identity_validate() finishes. Re-scan before translating ABSENT
 * into ESRCH: a same-name replacement at the same PID is still live.
 */
static inline int
process_pidfile_signal_recheck_errno(enum process_presence presence,
                                     int snapshot_error, int pid_present)
{
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		if (snapshot_error <= 0 || snapshot_error == ENOENT ||
		    snapshot_error == ESRCH)
			return EIO;
		return snapshot_error;
	}
	if (presence == PROCESS_PRESENCE_RUNNING && pid_present)
		return EAGAIN;
	if ((presence == PROCESS_PRESENCE_RUNNING ||
	     presence == PROCESS_PRESENCE_ABSENT) && !pid_present)
		return ESRCH;
	return EIO;
}

static inline int
process_pidfile_target_matches(pid_t expected_pid,
			       unsigned long long expected_start_time,
			       pid_t current_pid,
			       unsigned long long current_start_time)
{
	if (expected_pid <= 1 || current_pid <= 1 ||
	    expected_start_time == 0 || current_start_time == 0) {
		errno = EINVAL;
		return -1;
	}
	if (expected_pid != current_pid ||
	    expected_start_time != current_start_time) {
		errno = EAGAIN;
		return -1;
	}
	errno = 0;
	return 0;
}

/*
 * A no-match signal snapshot is not authoritative for a path-backed target:
 * the PID file may now select another live process generation. Rechecking
 * the path returns RUNNING as retryable EAGAIN; only a confirmed ABSENT result
 * may retain the legacy ESRCH meaning. UNKNOWN must preserve its first error.
 */
static inline int
process_pidfile_signal_missing_target_errno(enum process_presence presence,
                                            int state_error)
{
	if (presence == PROCESS_PRESENCE_ABSENT)
		return ESRCH;
	if (presence == PROCESS_PRESENCE_RUNNING)
		return EAGAIN;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		return state_error > 0 ? state_error : EIO;
	return EIO;
}

/*
 * ESRCH from kill(2)/killpg(2) is only a point-in-time result. For a
 * path-backed target, callers must re-read the PID-file authority first:
 * RUNNING means a replacement or still-live target (retry), UNKNOWN retains
 * its error, and only a fully confirmed ABSENT state permits stop completion.
 */
static inline int
process_pidfile_signal_dispatch_result_errno(
	int signal_status, int signal_error,
	enum process_presence refreshed_presence, int refreshed_error)
{
	if (signal_status == 0)
		return 0;
	if (signal_error != ESRCH)
		return signal_error > 0 ? signal_error : EIO;
	return process_pidfile_signal_missing_target_errno(
		refreshed_presence, refreshed_error);
}

/*
 * A complete no-match procfs scan is only a point-in-time observation. A new
 * daemon can publish its PID file after the directory cursor passed its PID.
 * Treat the process as ABSENT only if a second PID-file read still returns
 * ENOENT; a newly published or unreadable file keeps the result UNKNOWN.
 */
static inline enum process_presence
process_pidfile_missing_snapshot_result(enum process_presence inventory_state,
                                        int inventory_error,
                                        int recheck_result,
                                        int recheck_error)
{
	if (inventory_state == PROCESS_PRESENCE_RUNNING) {
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (inventory_state == PROCESS_PRESENCE_UNKNOWN) {
		errno = inventory_error > 0 ? inventory_error : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (inventory_state != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (recheck_result == 0) {
		errno = EAGAIN;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (recheck_result == -1 && recheck_error == ENOENT) {
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	errno = recheck_error > 0 ? recheck_error : EIO;
	return PROCESS_PRESENCE_UNKNOWN;
}

/*
 * An ABSENT result from a procfs snapshot is conclusive only when a second
 * read still selects the exact PID-file generation that was scanned.
 */
static inline enum process_presence
process_pidfile_stale_snapshot_result(int read_result, int read_error,
                                      pid_t expected_pid,
                                      unsigned long long expected_start_time,
                                      pid_t current_pid,
                                      unsigned long long current_start_time)
{
	if (read_result != 0) {
		if (read_error <= 0)
			read_error = EIO;
		if (read_error == ENOENT)
			read_error = EAGAIN;
		errno = read_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (process_pidfile_target_matches(expected_pid, expected_start_time,
					   current_pid, current_start_time) != 0)
		return PROCESS_PRESENCE_UNKNOWN;
	errno = ESRCH;
	return PROCESS_PRESENCE_ABSENT;
}

#endif
