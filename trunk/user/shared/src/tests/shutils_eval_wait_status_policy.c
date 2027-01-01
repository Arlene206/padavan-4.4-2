#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "shutils_eval_wait_status_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "check failed at %s:%d: %s (errno=%d)\n", \
			__FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

static int
collect_exit_status(int exit_code, int *wait_status)
{
	pid_t child, waited;

	child = fork();
	if (child < 0)
		return -1;
	if (child == 0)
		_exit(exit_code);

	do {
		waited = waitpid(child, wait_status, 0);
	} while (waited < 0 && errno == EINTR);
	return waited == child ? 0 : -1;
}

static int
collect_signal_status(int signal_number, int *wait_status)
{
	pid_t child, waited;

	child = fork();
	if (child < 0)
		return -1;
	if (child == 0) {
		(void)raise(signal_number);
		_exit(99);
	}

	do {
		waited = waitpid(child, wait_status, 0);
	} while (waited < 0 && errno == EINTR);
	return waited == child ? 0 : -1;
}

static int
test_normal_exit_codes_are_preserved(void)
{
	int wait_status;

	errno = 0;
	CHECK(collect_exit_status(0, &wait_status) == 0);
	CHECK(WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 0);
	/* Simulate errno left by an interrupted/retried wait before success. */
	errno = EBUSY;
	CHECK(shutils_eval_wait_status_result(wait_status) == 0);
	CHECK(errno == 0);

	errno = 0;
	CHECK(collect_exit_status(7, &wait_status) == 0);
	CHECK(WIFEXITED(wait_status) && WEXITSTATUS(wait_status) == 7);
	errno = EINTR;
	CHECK(shutils_eval_wait_status_result(wait_status) == 7);
	CHECK(errno == 0);
	return 0;
}

static int
test_signal_termination_maps_to_errno(void)
{
	int wait_status;

	errno = 0;
	CHECK(collect_signal_status(SIGTERM, &wait_status) == 0);
	CHECK(WIFSIGNALED(wait_status));
	CHECK(WTERMSIG(wait_status) == SIGTERM);
	CHECK(shutils_eval_wait_status_result(wait_status) == EIO);
	CHECK(errno == EIO);
	return 0;
}

int
main(void)
{
	CHECK(test_normal_exit_codes_are_preserved() == 0);
	CHECK(test_signal_termination_maps_to_errno() == 0);
	puts("_eval child wait-status normalization regression: PASS");
	return 0;
}
