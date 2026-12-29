#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/*
 * glibc declares getitimer/setitimer with an enum parameter, while the
 * policy callback seam intentionally uses int for older uClibc headers.
 * Adapt only this host test translation unit so the shared child-reaper
 * policy can be exercised under -Werror without changing production ABI.
 */
static int pid1_test_getitimer(int which, struct itimerval *value);
static int pid1_test_setitimer(int which, const struct itimerval *value,
			       struct itimerval *old_value);
#define getitimer pid1_test_getitimer
#define setitimer pid1_test_setitimer
#include "storage_optware_start_policy.h"
#include "storage_optware_revoke_policy.h"
#include "pid1_signal_policy.h"
#undef getitimer
#undef setitimer

static int
pid1_test_getitimer(int which, struct itimerval *value)
{
	return getitimer(which, value);
}

static int
pid1_test_setitimer(int which, const struct itimerval *value,
			struct itimerval *old_value)
{
	return setitimer(which, value, old_value);
}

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


static pid1_signal_state_t optware_reap_state;

static void
optware_test_sigchld_handler(int signal_number)
{
	(void)signal_number;
	pid1_signal_reap_available_children(&optware_reap_state, waitpid);
}

static void
optware_test_sleep_milliseconds(long milliseconds)
{
	struct timespec delay;

	delay.tv_sec = milliseconds / 1000L;
	delay.tv_nsec = (milliseconds % 1000L) * 1000000L;
	while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
		;
}

/*
 * PID 1 adopts orphaned Optware hooks. After SIGKILL, such a hook may remain
 * a zombie; kill(-pgid, 0) still sees it until PID 1's generic SIGCHLD reaper
 * runs. Reaping only the direct worker is therefore not a sufficient proof
 * that the private process group is gone.
 */
static void
test_sigchld_reaper_cannot_consume_worker_before_publication(void)
{
	int ready_pipe[2], attempt;
	pid_t worker;
	struct sigaction reap_action, old_action;
	sigset_t child_mask, old_mask;
	siginfo_t child_info;
	char ready;
	ssize_t bytes_read;

	memset(&optware_reap_state, 0, sizeof(optware_reap_state));
	memset(&reap_action, 0, sizeof(reap_action));
	reap_action.sa_handler = optware_test_sigchld_handler;
	assert(sigemptyset(&reap_action.sa_mask) == 0);
	assert(sigaction(SIGCHLD, &reap_action, &old_action) == 0);
	assert(sigemptyset(&child_mask) == 0);
	assert(sigaddset(&child_mask, SIGCHLD) == 0);
	assert(sigprocmask(SIG_BLOCK, &child_mask, &old_mask) == 0);
	assert(sigismember(&old_mask, SIGCHLD) == 0);
	assert(pipe(ready_pipe) == 0);

	worker = fork();
	assert(worker >= 0);
	if (worker == 0) {
		close(ready_pipe[0]);
		ready = 'P';
		if (write(ready_pipe[1], &ready, sizeof(ready)) !=
		    (ssize_t)sizeof(ready))
			_exit(101);
		close(ready_pipe[1]);
		_exit(0);
	}

	close(ready_pipe[1]);
	bytes_read = read(ready_pipe[0], &ready, sizeof(ready));
	close(ready_pipe[0]);
	assert(bytes_read == (ssize_t)sizeof(ready) && ready == 'P');

	/* WNOWAIT proves the child is a zombie while SIGCHLD is still blocked. */
	memset(&child_info, 0, sizeof(child_info));
	for (attempt = 0; attempt < 100; ++attempt) {
		assert(waitid(P_PID, (id_t)worker, &child_info,
			      WEXITED | WNOHANG | WNOWAIT) == 0);
		if (child_info.si_pid == worker)
			break;
		optware_test_sleep_milliseconds(10L);
	}
	assert(child_info.si_pid == worker);

	/* Publish its identity before allowing PID 1's generic reaper to run. */
	pid1_signal_record_console_shell(&optware_reap_state,
					 (sig_atomic_t)worker);
	assert(optware_reap_state.console_shell_pid == worker);
	assert(sigprocmask(SIG_SETMASK, &old_mask, NULL) == 0);

	for (attempt = 0; attempt < 100; ++attempt) {
		if (optware_reap_state.console_shell_reaped)
			break;
		optware_test_sleep_milliseconds(10L);
	}
	assert(optware_reap_state.console_shell_pid == 0);
	assert(optware_reap_state.console_shell_reaped == 1);

	assert(sigaction(SIGCHLD, &old_action, NULL) == 0);
}

static void
test_sigchld_reaper_clears_killed_group_zombies(void)
{
	int ready_pipe[2], child_status, old_subreaper;
	int group_status, attempt, hook_found;
	unsigned int hook_index;
	pid_t worker, descendant, waited;
	pid_t hook_pids[PID1_SIGNAL_REAP_MAX_CHILDREN + 1U];
	struct sigaction reap_action, old_action, default_action;
	sigset_t child_mask, old_mask;
	siginfo_t hook_info;
	char ready;
	ssize_t bytes_read;
	size_t hook_bytes = 0;

	assert(prctl(PR_GET_CHILD_SUBREAPER, &old_subreaper) == 0);
	assert(prctl(PR_SET_CHILD_SUBREAPER, 1) == 0);
	memset(&optware_reap_state, 0, sizeof(optware_reap_state));
	memset(&reap_action, 0, sizeof(reap_action));
	reap_action.sa_handler = optware_test_sigchld_handler;
	assert(sigemptyset(&reap_action.sa_mask) == 0);
	assert(sigaction(SIGCHLD, &reap_action, &old_action) == 0);
	assert(pipe(ready_pipe) == 0);

	worker = fork();
	assert(worker >= 0);
	if (worker == 0) {
		close(ready_pipe[0]);
		if (setpgid(0, 0) != 0)
			_exit(101);

		/*
		 * The parent installed the production-style reaper callback. Do not
		 * inherit that handler here: every hook must become a zombie adopted
		 * by the test subreaper after this worker exits, just as at PID 1.
		 */
		memset(&default_action, 0, sizeof(default_action));
		default_action.sa_handler = SIG_DFL;
		if (sigemptyset(&default_action.sa_mask) != 0 ||
		    sigaction(SIGCHLD, &default_action, NULL) != 0)
			_exit(102);

		/*
		 * One more adopted hook than the shared reaper's per-signal budget
		 * forces at least two bounded SIGCHLD drains to clear the PGID.
		 */
		for (hook_index = 0;
		     hook_index < PID1_SIGNAL_REAP_MAX_CHILDREN + 1U;
		     ++hook_index) {
			descendant = fork();
			if (descendant < 0)
				_exit(103);
			if (descendant == 0) {
				close(ready_pipe[1]);
				for (;;)
					pause();
			}
			if (write(ready_pipe[1], &descendant, sizeof(descendant)) !=
			    (ssize_t)sizeof(descendant))
				_exit(104);
		}
		ready = 'R';
		if (write(ready_pipe[1], &ready, sizeof(ready)) !=
		    (ssize_t)sizeof(ready))
			_exit(105);
		close(ready_pipe[1]);
		for (;;)
			pause();
	}

	close(ready_pipe[1]);
	while (hook_bytes < sizeof(hook_pids)) {
		bytes_read = read(ready_pipe[0],
				  (char *)hook_pids + hook_bytes,
				  sizeof(hook_pids) - hook_bytes);
		if (bytes_read < 0 && errno == EINTR)
			continue;
		assert(bytes_read > 0);
		hook_bytes += (size_t)bytes_read;
	}
	bytes_read = read(ready_pipe[0], &ready, sizeof(ready));
	close(ready_pipe[0]);
	assert(bytes_read == (ssize_t)sizeof(ready) && ready == 'R');
	assert(sigemptyset(&child_mask) == 0);
	assert(sigaddset(&child_mask, SIGCHLD) == 0);
	assert(sigprocmask(SIG_BLOCK, &child_mask, &old_mask) == 0);

	/* Keep the direct worker unreaped until all process-group signals finish. */
	assert(kill(-worker, SIGTERM) == 0);
	optware_test_sleep_milliseconds(50L);
	assert(kill(-worker, SIGKILL) == 0);
	waited = 0;
	for (attempt = 0; attempt < 100; ++attempt) {
		waited = waitpid(worker, &child_status, WNOHANG);
		if (waited == worker)
			break;
		assert(waited == 0);
		optware_test_sleep_milliseconds(10L);
	}
	assert(waited == worker);

	/*
	 * Do not unblock SIGCHLD until every adopted hook is independently proven
	 * waitable. This makes the first shared reaper invocation hit its exact
	 * 32-child budget and leave one zombie in the process group.
	 */
	for (hook_index = 0;
	     hook_index < PID1_SIGNAL_REAP_MAX_CHILDREN + 1U;
	     ++hook_index) {
		hook_found = 0;
		for (attempt = 0; attempt < 100; ++attempt) {
			memset(&hook_info, 0, sizeof(hook_info));
			errno = 0;
			if (waitid(P_PID, (id_t)hook_pids[hook_index], &hook_info,
				   WEXITED | WNOHANG | WNOWAIT) == 0) {
				if (hook_info.si_pid == hook_pids[hook_index]) {
					hook_found = 1;
					break;
				}
			} else {
				assert(errno == EINTR || errno == ECHILD);
			}
			optware_test_sleep_milliseconds(10L);
		}
		assert(hook_found);
	}

	/* All 33 adopted killed hooks remain group zombies before the drain. */
	errno = 0;
	group_status = kill(-worker, 0);
	assert(group_status == 0);

	/* One bounded pass must leave reap_pending set and one group zombie. */
	assert(kill(getpid(), SIGCHLD) == 0);
	assert(sigprocmask(SIG_UNBLOCK, &child_mask, NULL) == 0);
	assert(optware_reap_state.reap_pending == 1);
	errno = 0;
	group_status = kill(-worker, 0);
	assert(group_status == 0);
	/* SIGKILL + one 32-child drain is not proof that the PGID is gone. */
	assert(!storage_optware_revoke_cleanup_quiesced(1, 0));
	assert(!storage_optware_revoke_cleanup_complete(1, 0, 0));

	/* The second production drain reaps the remainder without group signals. */
	assert(kill(getpid(), SIGCHLD) == 0);
	errno = 0;
	group_status = kill(-worker, 0);
	assert(group_status == -1 && errno == ESRCH);
	assert(optware_reap_state.reap_pending == 0);
	assert(storage_optware_revoke_cleanup_quiesced(1, 1));
	assert(storage_optware_revoke_cleanup_complete(1, 1, 0));
	assert(!storage_optware_revoke_cleanup_complete(1, 1, EIO));

	assert(sigprocmask(SIG_SETMASK, &old_mask, NULL) == 0);
	assert(sigaction(SIGCHLD, &old_action, NULL) == 0);
	assert(prctl(PR_SET_CHILD_SUBREAPER, old_subreaper) == 0);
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

struct storage_optware_close_fixture {
	int *owned_fd;
	int expected_fd;
	int calls;
	int result;
	int error;
};

static int
storage_optware_fake_close(int fd, void *context)
{
	struct storage_optware_close_fixture *fixture = context;

	assert(fixture != NULL);
	assert(fixture->owned_fd != NULL);
	assert(*fixture->owned_fd == -1);
	assert(fd == fixture->expected_fd);
	++fixture->calls;
	errno = fixture->error;
	return fixture->result;
}

static void
test_close_fd_is_invalidated_before_single_close_attempt(void)
{
	int owned_fd = 17;
	struct storage_optware_close_fixture fixture = {
		&owned_fd, 17, 0, -1, EINTR
	};

	assert(storage_optware_close_fd_once(&owned_fd,
					     storage_optware_fake_close,
					     &fixture) == EINTR);
	assert(owned_fd == -1);
	assert(fixture.calls == 1);

	/* A second cleanup pass must not retry the stale integer descriptor. */
	assert(storage_optware_close_fd_once(&owned_fd,
					     storage_optware_fake_close,
					     &fixture) == 0);
	assert(fixture.calls == 1);
}


int
main(void)
{
	test_close_fd_is_invalidated_before_single_close_attempt();
	test_result_pipe_descriptors_are_nonblocking_and_cloexec();
	test_result_pipe_configuration_rejects_invalid_descriptors();
	test_control_pipe_is_cloexec_and_blocking();
	test_control_pipe_configuration_rejects_invalid_descriptors();
	test_reaped_worker_does_not_authorize_retiring_live_group();
	test_group_signal_requires_live_direct_worker();
	test_kernel_keeps_group_addressable_after_leader_reap();
	test_control_pipe_keeps_worker_group_alive_until_release();
	test_sigchld_reaper_cannot_consume_worker_before_publication();
	test_sigchld_reaper_clears_killed_group_zombies();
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

	assert(storage_optware_stop_result_errno(0) == 0);
	assert(storage_optware_stop_result_errno(EBUSY) == EBUSY);
	assert(storage_optware_stop_result_errno(ETIMEDOUT) == ETIMEDOUT);
	assert(storage_optware_stop_result_errno(-1) == EIO);
	assert(storage_optware_start_command_errno(0, 128, 0) == 0);
	assert(storage_optware_start_command_errno(127, 128, 0) == 0);
	assert(storage_optware_start_command_errno(128, 128, 0) == E2BIG);
	assert(storage_optware_start_command_errno(-1, 128, EILSEQ) == EILSEQ);
	assert(storage_optware_start_command_errno(-1, 128, 0) == EIO);
	assert(storage_optware_start_command_errno(0, 0, 0) == EINVAL);

	assert(storage_optware_mtd_revoke_resume_allowed(1, 0) == 1);
	assert(storage_optware_mtd_revoke_resume_allowed(0, 0) == 0);
	assert(storage_optware_mtd_revoke_resume_allowed(1, EBUSY) == 0);
	assert(storage_optware_mtd_revoke_resume_allowed(1, -1) == 0);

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
