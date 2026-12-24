#include <assert.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#include "storage_optware_start_policy.h"

static void
test_result_pipe_descriptors_are_nonblocking_and_cloexec(void)
{
	int descriptors[2], flags;

	assert(pipe(descriptors) == 0);
	assert(storage_optware_configure_result_pipe(descriptors[0],
						     descriptors[1]) == 0);

	flags = fcntl(descriptors[0], F_GETFL, 0);
	assert(flags >= 0 && (flags & O_NONBLOCK) != 0);
	flags = fcntl(descriptors[0], F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC) != 0);
	flags = fcntl(descriptors[1], F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC) != 0);

	assert(close(descriptors[0]) == 0);
	assert(close(descriptors[1]) == 0);
}

static void
test_result_pipe_configuration_rejects_invalid_descriptors(void)
{
	int descriptors[2];

	assert(pipe(descriptors) == 0);
	assert(storage_optware_configure_result_pipe(-1, descriptors[1]) == -1);
	assert(close(descriptors[0]) == 0);
	assert(close(descriptors[1]) == 0);
}

static void
test_control_pipe_is_cloexec_and_blocking(void)
{
	int descriptors[2], flags;

	assert(pipe(descriptors) == 0);
	assert(storage_optware_configure_control_pipe(descriptors[0],
						      descriptors[1]) == 0);
	flags = fcntl(descriptors[0], F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC) != 0);
	flags = fcntl(descriptors[1], F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC) != 0);
	flags = fcntl(descriptors[0], F_GETFL, 0);
	assert(flags >= 0 && (flags & O_NONBLOCK) == 0);
	assert(close(descriptors[0]) == 0);
	assert(close(descriptors[1]) == 0);
}

static void
test_control_pipe_configuration_rejects_invalid_descriptors(void)
{
	int descriptors[2];

	assert(pipe(descriptors) == 0);
	assert(storage_optware_configure_control_pipe(-1, descriptors[1]) == -1);
	assert(close(descriptors[0]) == 0);
	assert(close(descriptors[1]) == 0);
}

/*
 * The direct worker can be reaped by PID 1 while daemonized hook descendants
 * remain in its process group. Worker absence alone must not retire that PGID.
 */
static void
test_reaped_worker_does_not_authorize_retiring_live_group(void)
{
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_RUNNING, 0) == -1);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_UNKNOWN, 0) == -1);
}

static void
test_group_signal_requires_live_direct_worker(void)
{
	assert(storage_optware_group_signal_allowed(
		STORAGE_OPTWARE_STOP_RUNNING, STORAGE_OPTWARE_STOP_RUNNING));
	assert(!storage_optware_group_signal_allowed(
		STORAGE_OPTWARE_STOP_ABSENT, STORAGE_OPTWARE_STOP_RUNNING));
	assert(!storage_optware_group_signal_allowed(
		STORAGE_OPTWARE_STOP_UNKNOWN, STORAGE_OPTWARE_STOP_RUNNING));
	assert(!storage_optware_group_signal_allowed(
		STORAGE_OPTWARE_STOP_RUNNING, STORAGE_OPTWARE_STOP_ABSENT));
	assert(!storage_optware_group_signal_allowed(
		STORAGE_OPTWARE_STOP_RUNNING, STORAGE_OPTWARE_STOP_UNKNOWN));
}

/*
 * PID 1 may reap the direct Optware worker while a daemonized hook remains.
 * Linux keeps the original PGID addressable after the leader is reaped. That
 * proves group existence alone is insufficient authority to signal the PGID.
 */
static void
test_kernel_keeps_group_addressable_after_leader_reap(void)
{
	int ready_pipe[2];
	pid_t worker, waited;
	int child_status;
	char ready = 0;
	ssize_t bytes_read;
	int group_present, group_kill_status;

	assert(pipe(ready_pipe) == 0);
	worker = fork();
	assert(worker >= 0);
	if (worker == 0) {
		pid_t descendant;

		close(ready_pipe[0]);
		if (setpgid(0, 0) != 0)
			_exit(101);
		descendant = fork();
		if (descendant < 0)
			_exit(102);
		if (descendant == 0) {
			close(ready_pipe[1]);
			for (;;)
				pause();
		}
		ready = 'R';
		if (write(ready_pipe[1], &ready, sizeof(ready)) !=
		    (ssize_t)sizeof(ready))
			_exit(103);
		close(ready_pipe[1]);
		_exit(0);
	}

	close(ready_pipe[1]);
	bytes_read = read(ready_pipe[0], &ready, sizeof(ready));
	close(ready_pipe[0]);
	waited = waitpid(worker, &child_status, 0);
	errno = 0;
	group_present = (kill(-worker, 0) == 0);
	group_kill_status = group_present ? kill(-worker, SIGKILL) : -1;

	assert(bytes_read == (ssize_t)sizeof(ready) && ready == 'R');
	assert(waited == worker && WIFEXITED(child_status) &&
	       WEXITSTATUS(child_status) == 0);
	assert(group_present);
	assert(group_kill_status == 0);
}

/*
 * Production keeps the worker blocked on its private control pipe after the
 * startup result is published. That pins the PGID until explicit teardown.
 */
static void
test_control_pipe_keeps_worker_group_alive_until_release(void)
{
	int ready_pipe[2], control_pipe[2];
	pid_t worker, waited;
	int child_status;
	char ready = 0;
	ssize_t bytes_read;

	assert(pipe(ready_pipe) == 0);
	assert(pipe(control_pipe) == 0);
	worker = fork();
	assert(worker >= 0);
	if (worker == 0) {
		ssize_t control_bytes;

		close(ready_pipe[0]);
		close(control_pipe[1]);
		if (setpgid(0, 0) != 0)
			_exit(101);
		ready = 'R';
		if (write(ready_pipe[1], &ready, sizeof(ready)) !=
		    (ssize_t)sizeof(ready))
			_exit(102);
		close(ready_pipe[1]);
		do {
			control_bytes = read(control_pipe[0], &ready, sizeof(ready));
		} while (control_bytes < 0 && errno == EINTR);
		close(control_pipe[0]);
		_exit(control_bytes == 0 ? 0 : 103);
	}

	close(ready_pipe[1]);
	close(control_pipe[0]);
	bytes_read = read(ready_pipe[0], &ready, sizeof(ready));
	close(ready_pipe[0]);
	assert(bytes_read == (ssize_t)sizeof(ready) && ready == 'R');
	assert(kill(-worker, 0) == 0);
	waited = waitpid(worker, &child_status, WNOHANG);
	assert(waited == 0);

	assert(close(control_pipe[1]) == 0);
	waited = waitpid(worker, &child_status, 0);
	assert(waited == worker && WIFEXITED(child_status) &&
	       WEXITSTATUS(child_status) == 0);
	errno = 0;
	assert(kill(-worker, 0) == -1 && errno == ESRCH);
}

static void
test_shared_alarm_never_postpones_an_earlier_deadline(void)
{
	assert(storage_optware_preserve_earlier_alarm(0U, 5U) == 5U);
	assert(storage_optware_preserve_earlier_alarm(1U, 5U) == 1U);
	assert(storage_optware_preserve_earlier_alarm(3U, 5U) == 3U);
	assert(storage_optware_preserve_earlier_alarm(5U, 5U) == 5U);
	assert(storage_optware_preserve_earlier_alarm(9U, 5U) == 5U);
	assert(storage_optware_preserve_earlier_alarm(0U, 0U) == 0U);
}

static void
test_result_pipe_read_errors_preserve_worker_ownership(void)
{
	assert(storage_optware_start_read_error_result(EAGAIN) ==
	       STORAGE_OPTWARE_START_CHILD_RUNNING);
	assert(storage_optware_start_read_error_result(EWOULDBLOCK) ==
	       STORAGE_OPTWARE_START_CHILD_RUNNING);
	assert(storage_optware_start_read_error_result(EINTR) ==
	       STORAGE_OPTWARE_START_CHILD_UNKNOWN);
	assert(storage_optware_start_read_error_result(EIO) ==
	       STORAGE_OPTWARE_START_CHILD_UNKNOWN);
	assert(storage_optware_start_read_error_result(EBADF) ==
	       STORAGE_OPTWARE_START_CHILD_UNKNOWN);
	assert(storage_optware_start_decode_result(-1, 0) ==
	       STORAGE_OPTWARE_START_CHILD_UNKNOWN);
}

int
main(void)
{
	test_result_pipe_descriptors_are_nonblocking_and_cloexec();
	test_result_pipe_configuration_rejects_invalid_descriptors();
	test_control_pipe_is_cloexec_and_blocking();
	test_control_pipe_configuration_rejects_invalid_descriptors();
	test_reaped_worker_does_not_authorize_retiring_live_group();
	test_group_signal_requires_live_direct_worker();
	test_kernel_keeps_group_addressable_after_leader_reap();
	test_control_pipe_keeps_worker_group_alive_until_release();
	test_shared_alarm_never_postpones_an_earlier_deadline();
	test_result_pipe_read_errors_preserve_worker_ownership();
	assert(storage_optware_start_decode_result(-1, 0) ==
	       STORAGE_OPTWARE_START_CHILD_UNKNOWN);
	assert(storage_optware_start_decode_result(1, 0) ==
	       STORAGE_OPTWARE_START_CHILD_SUCCESS);
	assert(storage_optware_start_decode_result(1, 1) ==
	       STORAGE_OPTWARE_START_CHILD_FAILURE);
	assert(storage_optware_start_decode_result(0, 0) ==
	       STORAGE_OPTWARE_START_CHILD_FAILURE);
	assert(storage_optware_start_decode_result(2, 0) ==
	       STORAGE_OPTWARE_START_CHILD_FAILURE);

	assert(storage_optware_retry_next_delay(0) == 5U);
	assert(storage_optware_retry_next_delay(5U) == 10U);
	assert(storage_optware_retry_next_delay(10U) == 20U);
	assert(storage_optware_retry_next_delay(20U) == 40U);
	assert(storage_optware_retry_next_delay(40U) == 80U);
	assert(storage_optware_retry_next_delay(80U) == 160U);
	assert(storage_optware_retry_next_delay(160U) == 300U);
	assert(storage_optware_retry_next_delay(300U) == 300U);
	assert(storage_optware_retry_next_delay(1000U) == 300U);

	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_ABSENT, 0) == 0);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_RUNNING,
						 STORAGE_OPTWARE_STOP_ABSENT, 0) == -1);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_RUNNING, 0) == -1);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_UNKNOWN,
						 STORAGE_OPTWARE_STOP_ABSENT, 0) == -1);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_UNKNOWN, 0) == -1);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_ABSENT, 5) == 5);
	assert(storage_optware_stop_policy_result(STORAGE_OPTWARE_STOP_RUNNING,
						 STORAGE_OPTWARE_STOP_RUNNING, 13) == 13);

	assert(storage_optware_ubi_detach_complete(STORAGE_OPTWARE_STOP_ABSENT,
						 STORAGE_OPTWARE_STOP_ABSENT));
	assert(storage_optware_ubi_detach_complete(STORAGE_OPTWARE_STOP_RUNNING,
						 STORAGE_OPTWARE_STOP_ABSENT));
	assert(!storage_optware_ubi_detach_complete(STORAGE_OPTWARE_STOP_RUNNING,
						  STORAGE_OPTWARE_STOP_RUNNING));
	assert(!storage_optware_ubi_detach_complete(STORAGE_OPTWARE_STOP_RUNNING,
						  STORAGE_OPTWARE_STOP_UNKNOWN));
	assert(!storage_optware_ubi_detach_complete(STORAGE_OPTWARE_STOP_UNKNOWN,
						  STORAGE_OPTWARE_STOP_ABSENT));

{
		int ack_pending = 0;

		assert(storage_optware_ack_state(1, 0, &ack_pending) == 0);
		assert(ack_pending == 0);
		assert(storage_optware_ack_state(1, EACCES, &ack_pending) == EACCES);
		assert(ack_pending == 1);
		assert(storage_optware_ack_state(1, 0, &ack_pending) == 0);
		assert(ack_pending == 0);
		assert(storage_optware_ack_state(1, -1, &ack_pending) == EIO);
		assert(ack_pending == 1);
		assert(storage_optware_ack_state(0, EIO, &ack_pending) == 0);
		assert(ack_pending == 0);
		assert(storage_optware_ack_state(1, EIO, NULL) == EINVAL);
	}

	puts("deferred Optware child-result, acknowledgement retry, fail-closed stop, and UBI detach policy: PASS");
	return 0;
}
