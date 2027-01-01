#ifndef PADAVAN_DETACHED_EXEC_START_H
#define PADAVAN_DETACHED_EXEC_START_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#define RC_DETACHED_EXEC_MAX_EINTR_RETRIES 16U

typedef ssize_t (*rc_detached_exec_read_fn)(int, void *, size_t);
typedef int (*rc_detached_exec_kill_fn)(pid_t, int);
typedef pid_t (*rc_detached_exec_setsid_fn)(void);

/* Report a child-side exec error without waiting for the worker itself. */
static int
rc_detached_exec_write_error(int fd, int child_error)
{
	const char *buffer = (const char *)&child_error;
	size_t completed = 0;
	unsigned int interruptions = 0;
	ssize_t count;
	int status;

	while (completed < sizeof(child_error)) {
		errno = 0;
		count = write(fd, buffer + completed, sizeof(child_error) - completed);
		if (count < 0) {
			status = errno > 0 ? errno : EIO;
			if (status == EINTR &&
			    interruptions < RC_DETACHED_EXEC_MAX_EINTR_RETRIES) {
				++interruptions;
				continue;
			}
			return status;
		}
		if (count == 0 || (size_t)count > sizeof(child_error) - completed)
			return EIO;
		completed += (size_t)count;
		interruptions = 0;
	}

	return 0;
}

/* EOF on the close-on-exec pipe means exec succeeded; a frame means failure. */
static int
rc_detached_exec_read_error(int fd, int *child_error, size_t *received,
			   rc_detached_exec_read_fn read_child)
{
	char *buffer;
	size_t completed = 0;
	unsigned int interruptions = 0;
	ssize_t count;
	int status;

	if (!child_error || !received || !read_child) {
		errno = EINVAL;
		return EINVAL;
	}
	buffer = (char *)child_error;
	*received = 0;

	while (completed < sizeof(*child_error)) {
		errno = 0;
		count = read_child(fd, buffer + completed,
				   sizeof(*child_error) - completed);
		if (count < 0) {
			status = errno > 0 ? errno : EIO;
			if (status == EINTR &&
			    interruptions < RC_DETACHED_EXEC_MAX_EINTR_RETRIES) {
				++interruptions;
				continue;
			}
			*received = completed;
			return status;
		}
		if (count == 0) {
			if (completed != 0) {
				*received = completed;
				errno = EIO;
				return EIO;
			}
			break;
		}
		if ((size_t)count > sizeof(*child_error) - completed) {
			*received = completed;
			return EIO;
		}
		completed += (size_t)count;
		interruptions = 0;
	}

	*received = completed;
	return 0;
}

/*
 * Resolve the pipe/exec result before attempting later parent-side mask
 * restoration. A complete child error frame and a malformed frame are both
 * earlier launch failures even though the pipe read itself returned zero.
 */
static int
rc_detached_exec_handshake_status(int read_status, size_t received,
				  int child_error)
{
	if (read_status != 0)
		return read_status;
	if (received == 0)
		return 0;
	if (received != sizeof(child_error))
		return EIO;
	return child_error > 0 ? child_error : EIO;
}

static int
rc_detached_exec_primary_status(int handshake_status, int mask_status)
{
	return handshake_status != 0 ? handshake_status : mask_status;
}

/* Keep the earliest nonzero rollback/recovery failure for the caller. */
static int
rc_detached_exec_first_cleanup_status(int first_status, int later_status)
{
	return first_status != 0 ? first_status : later_status;
}

static int
rc_detached_exec_block_sigchld(sigset_t *blocked_mask, sigset_t *original_mask)
{
	if (!blocked_mask || !original_mask)
		return EINVAL;

	errno = 0;
	if (sigemptyset(blocked_mask) < 0)
		return errno > 0 ? errno : EIO;
	errno = 0;
	if (sigaddset(blocked_mask, SIGCHLD) < 0)
		return errno > 0 ? errno : EIO;
	errno = 0;
	if (sigprocmask(SIG_BLOCK, blocked_mask, original_mask) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static int
rc_detached_exec_restore_mask(const sigset_t *original_mask)
{
	if (!original_mask)
		return EINVAL;

	errno = 0;
	if (sigprocmask(SIG_SETMASK, original_mask, NULL) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static int
rc_detached_exec_original_mask_has_sigchld(const sigset_t *original_mask)
{
	int member;

	if (!original_mask)
		return EINVAL;

	errno = 0;
	member = sigismember(original_mask, SIGCHLD);
	if (member < 0)
		return errno > 0 ? errno : EIO;
	return member;
}

/*
 * SIGCHLD is blocked during the fork/handshake critical section. If exact
 * mask restoration fails, only unblock it when the saved caller mask had it
 * unblocked; never override an intentional pre-existing block.
 */
static int
rc_detached_exec_fallback_restore_sigchld(const sigset_t *original_mask,
					  const sigset_t *blocked_mask)
{
	int originally_blocked;

	if (!blocked_mask)
		return EINVAL;
	originally_blocked =
		rc_detached_exec_original_mask_has_sigchld(original_mask);
	if (originally_blocked != 0 && originally_blocked != 1)
		return originally_blocked;
	if (originally_blocked)
		return 0;

	errno = 0;
	if (sigprocmask(SIG_UNBLOCK, blocked_mask, NULL) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

/*
 * Stop a child whose exec handshake cannot be trusted. SIGCHLD remains
 * blocked until this completes, so the reaper cannot collect the child and
 * permit its PID to be reused before the targeted signal is sent.
 */
static int
rc_detached_exec_stop_unverified_child(pid_t child,
				       rc_detached_exec_kill_fn signal_child)
{
	int status;

	if (child <= 0 || !signal_child)
		return EINVAL;

	errno = 0;
	if (signal_child(child, SIGKILL) == 0)
		return 0;
	status = errno > 0 ? errno : EIO;
	return status == ESRCH ? 0 : status;
}

/*
 * Parse one numeric /proc/self/fd directory entry without accepting partial
 * strings or overflowing the descriptor type.
 */
static int
rc_detached_exec_parse_fd_name(const char *name, int *descriptor)
{
	const unsigned char *cursor = (const unsigned char *)name;
	unsigned long value = 0;

	if (!cursor || !descriptor || !cursor[0])
		return 0;
	while (*cursor) {
		unsigned int digit;

		if (*cursor < '0' || *cursor > '9')
			return 0;
		digit = (unsigned int)(*cursor - '0');
		if (value > ((unsigned long)INT_MAX - digit) / 10UL)
			return 0;
		value = value * 10UL + digit;
		++cursor;
	}
	*descriptor = (int)value;
	return 1;
}

/*
 * Close every inherited descriptor, not just the first 253 above stderr.
 * PID 1 can hold descriptors allocated above 255; leaking one into a detached
 * script can retain router sockets, device handles or lock files indefinitely.
 * The directory descriptor and exec-status pipe are the only intentional
 * exceptions. Fail closed when procfs enumeration is unavailable or fails.
 */
static int
rc_detached_exec_close_inherited_descriptors(int keep_fd)
{
	DIR *directory;
	struct dirent *entry;
	int directory_fd;
	int status = 0;

	directory = opendir("/proc/self/fd");
	if (!directory)
		return errno > 0 ? errno : EIO;
	directory_fd = dirfd(directory);
	if (directory_fd < 0) {
		status = errno > 0 ? errno : EIO;
		(void)closedir(directory);
		return status;
	}

	for (;;) {
		int descriptor;
		int close_status;

		errno = 0;
		entry = readdir(directory);
		if (!entry) {
			if (errno != 0 && status == 0)
				status = errno;
			break;
		}
		if (!rc_detached_exec_parse_fd_name(entry->d_name, &descriptor))
			continue;
		if (descriptor <= STDERR_FILENO || descriptor == keep_fd ||
		    descriptor == directory_fd)
			continue;
		errno = 0;
		if (close(descriptor) != 0) {
			close_status = errno > 0 ? errno : EIO;
			if (close_status != EBADF && status == 0)
				status = close_status;
		}
	}

	errno = 0;
	if (closedir(directory) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	return status;
}

/*
 * Start an absolute-path executable asynchronously, but synchronously verify
 * that execvp() succeeded. The worker's later exit status is intentionally not
 * observed here; PID 1's normal SIGCHLD reaper remains responsible for it.
 *
 * The read and signal operations are injectable so parent-side handshake
 * failures can prove that an already-executed worker is rolled back.
 */
static int
rc_detached_exec_start_with_session_ops_report_cleanup(
	char *const argv[], pid_t *child_pid,
	rc_detached_exec_read_fn read_child,
	rc_detached_exec_kill_fn signal_child,
	rc_detached_exec_setsid_fn create_session,
	int *cleanup_status_out)
{
	int exec_pipe[2];
	int descriptor_flags;
	int child_error = 0;
	int read_status;
	int handshake_status;
	int primary_status;
	int cleanup_status = 0;
	int fallback_status = 0;
	int mask_status;
	int signal_number;
	sigset_t blocked_mask, original_mask;
	pid_t child;
	sigset_t empty_mask;
	size_t received = 0;

	if (child_pid)
		*child_pid = (pid_t)-1;
	if (cleanup_status_out)
		*cleanup_status_out = 0;
	if (!argv || !argv[0] || !argv[0][0] || !read_child || !signal_child || !create_session) {
		errno = EINVAL;
		return EINVAL;
	}

	if (pipe(exec_pipe) != 0) {
		int saved_errno = errno > 0 ? errno : EIO;
		errno = saved_errno;
		return saved_errno;
	}

	descriptor_flags = fcntl(exec_pipe[1], F_GETFD);
	if (descriptor_flags < 0 ||
	    fcntl(exec_pipe[1], F_SETFD, descriptor_flags | FD_CLOEXEC) < 0) {
		int saved_errno = errno > 0 ? errno : EIO;
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = saved_errno;
		return saved_errno;
	}

	mask_status = rc_detached_exec_block_sigchld(
		&blocked_mask, &original_mask);
	if (mask_status != 0) {
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = mask_status;
		return mask_status;
	}

	child = fork();
	if (child < 0) {
		int saved_errno = errno > 0 ? errno : EIO;

		close(exec_pipe[0]);
		close(exec_pipe[1]);
		mask_status = rc_detached_exec_restore_mask(&original_mask);
		if (mask_status != 0) {
			/* Best effort: do not strand PID 1's child-reaper signal. */
			fallback_status = rc_detached_exec_fallback_restore_sigchld(
				&original_mask, &blocked_mask);
			if (cleanup_status_out)
				*cleanup_status_out =
					rc_detached_exec_first_cleanup_status(
						mask_status, fallback_status);
			primary_status = rc_detached_exec_primary_status(
				saved_errno, mask_status);
			errno = primary_status;
			return primary_status;
		}
		errno = saved_errno;
		return saved_errno;
	}
	if (child_pid)
		*child_pid = child;

	if (child == 0) {
		close(exec_pipe[0]);

		/* Match the detached child environment established by _eval(). */
		for (signal_number = 0; signal_number < (_NSIG - 1); ++signal_number)
			signal(signal_number, SIG_DFL);
		sigemptyset(&empty_mask);
		sigprocmask(SIG_SETMASK, &empty_mask, NULL);
		errno = 0;
		if (create_session() < 0) {
			child_error = errno > 0 ? errno : EIO;
			(void)rc_detached_exec_write_error(exec_pipe[1], child_error);
			_exit(127);
		}

		/*
		 * Keep the error-pipe writer while closing every other inherited
		 * descriptor. A cleanup failure is reported through the same pipe;
		 * the child must not exec with an unverified descriptor set.
		 */
		child_error = rc_detached_exec_close_inherited_descriptors(
			exec_pipe[1]);
		if (child_error != 0) {
			(void)rc_detached_exec_write_error(exec_pipe[1], child_error);
			_exit(127);
		}

		/*
		 * execvp() keeps the absolute path unchanged but falls back to
		 * /bin/sh for executable text files without a shebang. This matches
		 * the legacy "/bin/sh -c 'script &'" boot-launch behavior.
		 */
		execvp(argv[0], argv);
		child_error = errno > 0 ? errno : EIO;
		(void)rc_detached_exec_write_error(exec_pipe[1], child_error);
		_exit(127);
	}

	close(exec_pipe[1]);
	read_status = rc_detached_exec_read_error(exec_pipe[0], &child_error,
						  &received, read_child);
	close(exec_pipe[0]);
	handshake_status = rc_detached_exec_handshake_status(
		read_status, received, child_error);
	if (handshake_status != 0)
		cleanup_status = rc_detached_exec_stop_unverified_child(
			child, signal_child);

	mask_status = rc_detached_exec_restore_mask(&original_mask);
	if (mask_status != 0) {
		/*
		 * If the mask cannot be restored, do not leave a launched worker
		 * behind while PID 1's child reaper remains blocked. The pipe result
		 * was observed first and remains primary over mask recovery.
		 */
		if (handshake_status == 0)
			cleanup_status = rc_detached_exec_stop_unverified_child(
				child, signal_child);
		fallback_status = rc_detached_exec_fallback_restore_sigchld(
			&original_mask, &blocked_mask);
		/* Preserve the first secondary cleanup/recovery error. */
		if (handshake_status != 0 && cleanup_status == 0)
			cleanup_status = mask_status;
		if (cleanup_status == 0)
			cleanup_status = fallback_status;
		if (cleanup_status_out)
			*cleanup_status_out = cleanup_status;
		primary_status = rc_detached_exec_primary_status(
			handshake_status, mask_status);
		errno = primary_status;
		return primary_status;
	}
	if (handshake_status != 0) {
		if (cleanup_status_out)
			*cleanup_status_out = cleanup_status;
		errno = handshake_status;
		return handshake_status;
	}
	return 0;
}

static int
rc_detached_exec_start_with_session_ops(
	char *const argv[], pid_t *child_pid,
	rc_detached_exec_read_fn read_child,
	rc_detached_exec_kill_fn signal_child,
	rc_detached_exec_setsid_fn create_session)
{
	return rc_detached_exec_start_with_session_ops_report_cleanup(
		argv, child_pid, read_child, signal_child, create_session, NULL);
}

static int
rc_detached_exec_start_with_ops_report_cleanup(
	char *const argv[], pid_t *child_pid,
	rc_detached_exec_read_fn read_child,
	rc_detached_exec_kill_fn signal_child,
	int *cleanup_status_out)
{
	return rc_detached_exec_start_with_session_ops_report_cleanup(
		argv, child_pid, read_child, signal_child, setsid,
		cleanup_status_out);
}

static int
rc_detached_exec_start_with_ops(char *const argv[], pid_t *child_pid,
				rc_detached_exec_read_fn read_child,
				rc_detached_exec_kill_fn signal_child)
{
	return rc_detached_exec_start_with_ops_report_cleanup(
		argv, child_pid, read_child, signal_child, NULL);
}

static int
rc_detached_exec_start_report_cleanup(char *const argv[], pid_t *child_pid,
				      int *cleanup_status_out)
{
	return rc_detached_exec_start_with_ops_report_cleanup(
		argv, child_pid, read, kill, cleanup_status_out);
}

static int
rc_detached_exec_start(char *const argv[], pid_t *child_pid)
{
	return rc_detached_exec_start_report_cleanup(argv, child_pid, NULL);
}

#endif /* PADAVAN_DETACHED_EXEC_START_H */
