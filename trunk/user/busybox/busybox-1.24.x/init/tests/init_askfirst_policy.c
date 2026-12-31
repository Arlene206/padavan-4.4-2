#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "init_askfirst_policy.h"

static void
test_wait_for_input_does_not_change_shared_nonblocking_flags(void)
{
	int pipe_fds[2];
	int duplicate_fd;
	int flags;
	int status;
	int attempts;
	int wait_result;
	pid_t child;

	assert(pipe(pipe_fds) == 0);
	flags = fcntl(pipe_fds[0], F_GETFL);
	assert(flags >= 0);
	assert(fcntl(pipe_fds[0], F_SETFL, flags | O_NONBLOCK) == 0);
	duplicate_fd = dup(pipe_fds[0]);
	assert(duplicate_fd >= 0);

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		close(pipe_fds[1]);
		if (init_askfirst_wait_for_input(duplicate_fd) != 0)
			_exit(1);
		_exit(0);
	}
	close(duplicate_fd);

	/* The child must stay blocked and leave PID1's shared flag unchanged. */
	usleep(50000);
	wait_result = waitpid(child, &status, WNOHANG);
	assert(wait_result == 0);
	flags = fcntl(pipe_fds[0], F_GETFL);
	assert(flags >= 0 && (flags & O_NONBLOCK));

	assert(write(pipe_fds[1], "\n", 1) == 1);
	for (attempts = 0; attempts < 500; attempts++) {
		wait_result = waitpid(child, &status, WNOHANG);
		if (wait_result == child)
			break;
		assert(wait_result == 0 || (wait_result < 0 && errno == EINTR));
		usleep(10000);
	}
	if (attempts == 500) {
		(void)kill(child, SIGKILL);
		(void)waitpid(child, &status, 0);
		assert(!"askfirst poll did not wake when input became ready");
	}
	assert(WIFEXITED(status));
	assert(WEXITSTATUS(status) == 0);
	flags = fcntl(pipe_fds[0], F_GETFL);
	assert(flags >= 0 && (flags & O_NONBLOCK));

	close(pipe_fds[0]);
	close(pipe_fds[1]);
}

static void
test_wait_for_input_returns_when_data_is_already_ready(void)
{
	int pipe_fds[2];

	assert(pipe(pipe_fds) == 0);
	assert(write(pipe_fds[1], "x", 1) == 1);
	assert(init_askfirst_wait_for_input(pipe_fds[0]) == 0);
	close(pipe_fds[0]);
	close(pipe_fds[1]);
}

static void
test_wait_for_input_rejects_poll_error(void)
{
	int pipe_fds[2];

	assert(pipe(pipe_fds) == 0);
	close(pipe_fds[0]);
	errno = 0;
	assert(init_askfirst_wait_for_input(pipe_fds[1]) == -1);
	assert(errno == EIO);
	close(pipe_fds[1]);
}

static void
test_wait_for_input_rejects_invalid_descriptor(void)
{
	int pipe_fds[2];
	int invalid_fd;

	assert(pipe(pipe_fds) == 0);
	invalid_fd = pipe_fds[0];
	close(pipe_fds[0]);
	close(pipe_fds[1]);
	errno = 0;
	assert(init_askfirst_wait_for_input(invalid_fd) == -1);
	assert(errno == EBADF);
}

int
main(void)
{
	test_wait_for_input_does_not_change_shared_nonblocking_flags();
	test_wait_for_input_returns_when_data_is_already_ready();
	test_wait_for_input_rejects_poll_error();
	test_wait_for_input_rejects_invalid_descriptor();
	return 0;
}
