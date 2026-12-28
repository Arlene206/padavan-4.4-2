#include <assert.h>
#include <fcntl.h>
#include <unistd.h>

#include "init_askfirst_policy.h"

static void
test_clears_nonblocking_without_changing_other_flags(void)
{
	assert(init_askfirst_input_flags(O_NONBLOCK | O_APPEND) == O_APPEND);
}

static void
test_preserves_already_blocking_flags(void)
{
	assert(init_askfirst_input_flags(O_APPEND) == O_APPEND);
}

static void
test_preserves_invalid_flag_result(void)
{
	assert(init_askfirst_input_flags(-1) == -1);
}

static void
test_clears_flags_across_duplicated_console_descriptors(void)
{
	int pipe_fds[2];
	int duplicate_fd;
	int flags;

	assert(pipe(pipe_fds) == 0);
	flags = fcntl(pipe_fds[0], F_GETFL);
	assert(flags >= 0);
	assert(fcntl(pipe_fds[0], F_SETFL, flags | O_NONBLOCK) == 0);
	duplicate_fd = dup(pipe_fds[0]);
	assert(duplicate_fd >= 0);

	flags = fcntl(pipe_fds[0], F_GETFL);
	assert(flags >= 0 && (flags & O_NONBLOCK));
	assert(fcntl(pipe_fds[0], F_SETFL,
		     init_askfirst_input_flags(flags)) == 0);

	flags = fcntl(duplicate_fd, F_GETFL);
	assert(flags >= 0 && !(flags & O_NONBLOCK));

	close(duplicate_fd);
	close(pipe_fds[0]);
	close(pipe_fds[1]);
}

int
main(void)
{
	test_clears_nonblocking_without_changing_other_flags();
	test_preserves_already_blocking_flags();
	test_preserves_invalid_flag_result();
	test_clears_flags_across_duplicated_console_descriptors();
	return 0;
}
