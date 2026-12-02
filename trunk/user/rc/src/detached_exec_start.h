#ifndef PADAVAN_DETACHED_EXEC_START_H
#define PADAVAN_DETACHED_EXEC_START_H

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>
#include <unistd.h>

#define RC_DETACHED_EXEC_MAX_EINTR_RETRIES 16U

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
rc_detached_exec_read_error(int fd, int *child_error, size_t *received)
{
	char *buffer;
	size_t completed = 0;
	unsigned int interruptions = 0;
	ssize_t count;
	int status;

	if (!child_error || !received) {
		errno = EINVAL;
		return EINVAL;
	}
	buffer = (char *)child_error;
	*received = 0;

	while (completed < sizeof(*child_error)) {
		errno = 0;
		count = read(fd, buffer + completed, sizeof(*child_error) - completed);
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
		if (count == 0)
			break;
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
 * Start an absolute-path executable asynchronously, but synchronously verify
 * that execv() succeeded. The worker's later exit status is intentionally not
 * observed here; PID 1's normal SIGCHLD reaper remains responsible for it.
 */
static int
rc_detached_exec_start(char *const argv[], pid_t *child_pid)
{
	int exec_pipe[2];
	int descriptor_flags;
	int child_error = 0;
	int read_status;
	int signal_number;
	int fd;
	pid_t child;
	sigset_t empty_mask;
	size_t received = 0;

	if (child_pid)
		*child_pid = (pid_t)-1;
	if (!argv || !argv[0] || !argv[0][0]) {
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

	child = fork();
	if (child < 0) {
		int saved_errno = errno > 0 ? errno : EIO;
		close(exec_pipe[0]);
		close(exec_pipe[1]);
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
		(void)setsid();

		/* Keep the error-pipe writer; close inherited router descriptors. */
		for (fd = 3; fd < 256; ++fd) {
			if (fd != exec_pipe[1])
				close(fd);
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
						  &received);
	close(exec_pipe[0]);
	if (read_status != 0) {
		errno = read_status;
		return read_status;
	}
	if (received == 0)
		return 0;
	if (received != sizeof(child_error)) {
		errno = EIO;
		return EIO;
	}
	if (child_error <= 0)
		child_error = EIO;
	errno = child_error;
	return child_error;
}

#endif /* PADAVAN_DETACHED_EXEC_START_H */
