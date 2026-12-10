#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <sys/select.h>
#include <sys/types.h>
#include <time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <limits.h>

#include "../eloop.h"
#include "../eloop_timeout_policy.h"

static int test_eloop_pselect(int nfds, fd_set *readfds, fd_set *writefds,
			      fd_set *exceptfds, const struct timespec *timeout,
			      const sigset_t *signal_mask);
#define ELOOP_PSELECT test_eloop_pselect
#include "../eloop.c"

static int pselect_injection_state;
static int pselect_reused_fd = -1;
static int pselect_replacement_pipe[2] = { -1, -1 };
static volatile sig_atomic_t replacement_reader_calls;
static int reader_pselect_injection_state;
static int timeout_pselect_injection_state;
static int reader_reused_fd = -1;
static int reader_other_fd = -1;
static volatile sig_atomic_t other_reader_calls;

static int
test_eloop_pselect(int nfds, fd_set *readfds, fd_set *writefds,
		  fd_set *exceptfds, const struct timespec *timeout,
		  const sigset_t *signal_mask)
{
	sigset_t previous_mask;

	if (pselect_injection_state == 1) {
		pselect_injection_state = 2;
		assert(readfds != NULL);
		assert(signal_mask != NULL);
		assert(sigismember(signal_mask, SIGUSR1) == 0);
		FD_ZERO(readfds);
		FD_SET(pselect_reused_fd, readfds);
		assert(sigprocmask(SIG_SETMASK, signal_mask, &previous_mask) == 0);
		assert(raise(SIGUSR1) == 0);
		assert(sigprocmask(SIG_SETMASK, &previous_mask, NULL) == 0);
		return 1;
	}
	if (pselect_injection_state == 2) {
		pselect_injection_state = 3;
		eloop_terminate();
		return 0;
	}
	if (reader_pselect_injection_state == 1) {
		reader_pselect_injection_state = 2;
		assert(readfds != NULL);
		FD_ZERO(readfds);
		FD_SET(reader_reused_fd, readfds);
		FD_SET(reader_other_fd, readfds);
		return 2;
	}
	if (reader_pselect_injection_state == 2) {
		reader_pselect_injection_state = 3;
		assert(readfds != NULL);
		FD_ZERO(readfds);
		FD_SET(reader_other_fd, readfds);
		return 1;
	}
	if (timeout_pselect_injection_state == 1) {
		timeout_pselect_injection_state = 2;
		assert(readfds != NULL);
		FD_ZERO(readfds);
		FD_SET(reader_reused_fd, readfds);
		return 1;
	}
	if (timeout_pselect_injection_state == 2) {
		timeout_pselect_injection_state = 3;
		assert(readfds != NULL);
		FD_ZERO(readfds);
		eloop_terminate();
		return 0;
	}
	return pselect(nfds, readfds, writefds, exceptfds, timeout, signal_mask);
}

static volatile sig_atomic_t loop_active;
static volatile sig_atomic_t callback_count;
static volatile sig_atomic_t callback_ran_in_loop;

static void
test_signal_callback(int sig, void *eloop_ctx, void *signal_ctx)
{
	(void)eloop_ctx;
	(void)signal_ctx;
	assert(sig == SIGUSR1 || sig == SIGUSR2);
	callback_count++;
	if (loop_active)
		callback_ran_in_loop = 1;
	eloop_terminate();
}

static void
unused_read_callback(int sock, void *eloop_ctx, void *sock_ctx)
{
	(void)sock;
	(void)eloop_ctx;
	(void)sock_ctx;
}


static void
counting_read_callback(int sock, void *eloop_ctx, void *sock_ctx)
{
	(void)sock;
	(void)eloop_ctx;
	(void)sock_ctx;
	callback_count++;
	eloop_terminate();
}


static void
consuming_read_callback(int sock, void *eloop_ctx, void *sock_ctx)
{
	char byte;

	(void)eloop_ctx;
	(void)sock_ctx;
	assert(read(sock, &byte, 1) == 1);
	callback_count++;
	eloop_terminate();
}


static void
test_duplicate_read_sock_registration_is_rejected(void)
{
	int pipefd[2];

	eloop_init(NULL);
	assert(pipe(pipefd) == 0);
	assert(eloop_register_read_sock(pipefd[0], consuming_read_callback,
	                                NULL, NULL) == 0);
	errno = 0;
	assert(eloop_register_read_sock(pipefd[0], unused_read_callback,
	                                NULL, NULL) == -1);
	assert(errno == EEXIST);
	assert(write(pipefd[1], "x", 1) == 1);
	callback_count = 0;
	eloop_run();
	assert(callback_count == 1);
	assert(eloop_unregister_read_sock(pipefd[0]) == 1);
	assert(eloop_unregister_read_sock(pipefd[0]) == 0);
	eloop_destroy();
	close(pipefd[0]);
	close(pipefd[1]);
}


static void
test_unregister_read_sock_keeps_other_readers_active(void)
{
	int low_pipe[2];
	int high_pipe[2];

	eloop_init(NULL);
	assert(pipe(low_pipe) == 0);
	assert(pipe(high_pipe) == 0);
	assert(high_pipe[0] > low_pipe[0]);
	assert(eloop_register_read_sock(low_pipe[0], counting_read_callback,
	                                NULL, NULL) == 0);
	assert(eloop_register_read_sock(high_pipe[0], unused_read_callback,
	                                NULL, NULL) == 0);
	assert(eloop_unregister_read_sock(high_pipe[0]) == 1);
	assert(write(low_pipe[1], "x", 1) == 1);
	callback_count = 0;
	eloop_run();
	assert(callback_count == 1);
	eloop_destroy();
	close(low_pipe[0]);
	close(low_pipe[1]);
	close(high_pipe[0]);
	close(high_pipe[1]);
}

static void
test_descriptor_registration_is_bounded(void)
{
	eloop_init(NULL);
	errno = 0;
	assert(eloop_register_read_sock(-1, unused_read_callback, NULL, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(eloop_register_read_sock(FD_SETSIZE, unused_read_callback, NULL, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(eloop_register_read_sock(0, NULL, NULL, NULL) == -1);
	assert(errno == EINVAL);
	eloop_destroy();
}

static void
test_registered_signal_must_be_catchable(void)
{
	eloop_init(NULL);
	errno = 0;
	assert(eloop_register_signal(SIGKILL, test_signal_callback, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(eloop_register_signal(-1, test_signal_callback, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(eloop_register_signal(SIGUSR1, NULL, NULL) == -1);
	assert(errno == EINVAL);
	eloop_destroy();
}

static void
test_pending_signal_dispatches_only_inside_event_loop(void)
{
	int pipefd[2];

	eloop_init(NULL);
	assert(pipe(pipefd) == 0);
	assert(eloop_register_read_sock(pipefd[0], unused_read_callback,
	                                NULL, NULL) == 0);
	assert(eloop_register_signal(SIGUSR1, test_signal_callback, NULL) == 0);
	callback_count = 0;
	callback_ran_in_loop = 0;
	loop_active = 0;

	assert(raise(SIGUSR1) == 0);
	assert(callback_count == 0);
	loop_active = 1;
	eloop_run();
	loop_active = 0;

	assert(callback_count == 1);
	assert(callback_ran_in_loop == 1);
	eloop_destroy();
	close(pipefd[0]);
	close(pipefd[1]);
}

static void
test_signal_interrupts_pselect_without_losing_wakeup(void)
{
	int pipefd[2];
	pid_t parent_pid;
	pid_t child_pid;
	pid_t waited;
	int status = 0;

	eloop_init(NULL);
	assert(pipe(pipefd) == 0);
	assert(eloop_register_read_sock(pipefd[0], unused_read_callback,
	                                NULL, NULL) == 0);
	assert(eloop_register_signal(SIGUSR2, test_signal_callback, NULL) == 0);
	callback_count = 0;
	callback_ran_in_loop = 0;
	loop_active = 1;
	parent_pid = getpid();

	child_pid = fork();
	assert(child_pid >= 0);
	if (child_pid == 0) {
		usleep(100000);
		if (kill(parent_pid, SIGUSR2) != 0)
			_exit(1);
		_exit(0);
	}

	eloop_run();
	loop_active = 0;
	do {
		waited = waitpid(child_pid, &status, 0);
	} while (waited < 0 && errno == EINTR);

	assert(waited == child_pid);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(callback_count == 1);
	assert(callback_ran_in_loop == 1);
	eloop_destroy();
	close(pipefd[0]);
	close(pipefd[1]);
}

static void
test_signal_only_registration_keeps_loop_active(void)
{
	pid_t parent_pid;
	pid_t child_pid;
	pid_t waited;
	int status = 0;

	eloop_init(NULL);
	assert(eloop_register_signal(SIGUSR2, test_signal_callback, NULL) == 0);
	callback_count = 0;
	callback_ran_in_loop = 0;
	loop_active = 1;
	parent_pid = getpid();

	child_pid = fork();
	assert(child_pid >= 0);
	if (child_pid == 0) {
		usleep(100000);
		if (kill(parent_pid, SIGUSR2) != 0)
			_exit(1);
		_exit(0);
	}

	/* No read sockets or timeouts: the registered signal is the only event. */
	eloop_run();
	loop_active = 0;
	do {
		waited = waitpid(child_pid, &status, 0);
	} while (waited < 0 && errno == EINTR);

	assert(waited == child_pid);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(callback_count == 1);
	assert(callback_ran_in_loop == 1);
	eloop_destroy();
}


static void
replacement_reader_callback(int sock, void *eloop_ctx, void *sock_ctx)
{
	(void)sock;
	(void)eloop_ctx;
	(void)sock_ctx;
	++replacement_reader_calls;
		eloop_terminate();
}

static void
replace_reader_on_signal(int sig, void *eloop_ctx, void *signal_ctx)
{
	int pipefd[2];

	(void)eloop_ctx;
	(void)signal_ctx;
	assert(sig == SIGUSR1);
	assert(eloop_unregister_read_sock(pselect_reused_fd) == 1);
	assert(close(pselect_reused_fd) == 0);
	assert(pipe(pipefd) == 0);
	assert(pipefd[0] == pselect_reused_fd);
	pselect_replacement_pipe[0] = pipefd[0];
	pselect_replacement_pipe[1] = pipefd[1];
	assert(eloop_register_read_sock(pipefd[0], replacement_reader_callback,
	                                NULL, NULL) == 0);
}

static void
test_signal_dispatch_discards_readiness_after_fd_reuse(void)
{
	int old_pipe[2];

	eloop_init(NULL);
	assert(pipe(old_pipe) == 0);
	pselect_reused_fd = old_pipe[0];
	pselect_replacement_pipe[0] = -1;
	pselect_replacement_pipe[1] = -1;
	replacement_reader_calls = 0;
	pselect_injection_state = 1;
	assert(eloop_register_read_sock(old_pipe[0], unused_read_callback,
	                                NULL, NULL) == 0);
	assert(eloop_register_signal(SIGUSR1, replace_reader_on_signal,
	                             NULL) == 0);

	/*
	 * The injected wait returns the old fd as readable while delivering
	 * SIGUSR1. Its callback closes that reader and registers a fresh pipe
	 * whose read end reuses the same descriptor number.
	 */
	eloop_run();
	assert(pselect_injection_state == 3);
	assert(replacement_reader_calls == 0);
	eloop_destroy();
	assert(close(old_pipe[1]) == 0);
	assert(close(pselect_replacement_pipe[0]) == 0);
	assert(close(pselect_replacement_pipe[1]) == 0);
}


static void
replace_reader_from_reader_callback(int sock, void *eloop_ctx,
                                    void *sock_ctx)
{
    int pipefd[2];

    (void)eloop_ctx;
    (void)sock_ctx;
    assert(sock == reader_reused_fd);
        assert(eloop_unregister_read_sock(sock) == 1);
        assert(close(sock) == 0);
    assert(pipe(pipefd) == 0);
    assert(pipefd[0] == reader_reused_fd);
    pselect_replacement_pipe[0] = pipefd[0];
    pselect_replacement_pipe[1] = pipefd[1];
    assert(eloop_register_read_sock(pipefd[0], replacement_reader_callback,
                                    NULL, NULL) == 0);
    }

static void
other_reader_callback(int sock, void *eloop_ctx, void *sock_ctx)
{
    (void)sock;
    (void)eloop_ctx;
    (void)sock_ctx;
    ++other_reader_calls;
        eloop_terminate();
}

static void
test_reader_callback_discards_readiness_after_fd_reuse(void)
{
    int old_pipe[2];
    int other_pipe[2];

    eloop_init(NULL);
    assert(pipe(old_pipe) == 0);
    assert(pipe(other_pipe) == 0);
    reader_reused_fd = old_pipe[0];
    reader_other_fd = other_pipe[0];
    pselect_replacement_pipe[0] = -1;
    pselect_replacement_pipe[1] = -1;
    replacement_reader_calls = 0;
    other_reader_calls = 0;
    reader_pselect_injection_state = 1;
    assert(eloop_register_read_sock(old_pipe[0],
                                    replace_reader_from_reader_callback,
                                    NULL, NULL) == 0);
    assert(eloop_register_read_sock(other_pipe[0], other_reader_callback,
                                    NULL, NULL) == 0);

    /*
     * Both original readers are reported ready. The first callback replaces
     * its fd with a new pipe using the same number. The stale second bit must
     * not dispatch the replacement; the untouched reader is handled next.
     */
    eloop_run();
    assert(reader_pselect_injection_state == 3);
    assert(replacement_reader_calls == 0);
    assert(other_reader_calls == 1);
    eloop_destroy();
    assert(close(old_pipe[1]) == 0);
    assert(close(other_pipe[0]) == 0);
    assert(close(other_pipe[1]) == 0);
    assert(close(pselect_replacement_pipe[0]) == 0);
    assert(close(pselect_replacement_pipe[1]) == 0);
}


static void
replace_reader_from_timeout(void *eloop_ctx, void *timeout_ctx)
{
    (void)eloop_ctx;
    (void)timeout_ctx;
    replace_reader_from_reader_callback(reader_reused_fd, NULL, NULL);
}


static void
test_timeout_callback_discards_readiness_after_fd_reuse(void)
{
    int old_pipe[2];

    eloop_init(NULL);
    assert(pipe(old_pipe) == 0);
    reader_reused_fd = old_pipe[0];
    pselect_replacement_pipe[0] = -1;
    pselect_replacement_pipe[1] = -1;
    replacement_reader_calls = 0;
    pselect_injection_state = 0;
    reader_pselect_injection_state = 0;
    timeout_pselect_injection_state = 1;
    assert(eloop_register_read_sock(old_pipe[0], replacement_reader_callback,
                                    NULL, NULL) == 0);
    assert(eloop_register_timeout(0, 0, replace_reader_from_timeout,
                                  NULL, NULL) == 0);

    /*
     * pselect reports the old fd ready, then the expired timeout callback
     * replaces it with a new pipe at the same descriptor number. The old
     * readiness bit must not be delivered to the replacement reader.
     */
    eloop_run();
    assert(timeout_pselect_injection_state == 3);
    assert(replacement_reader_calls == 0);
    eloop_destroy();
    assert(close(old_pipe[1]) == 0);
    assert(close(pselect_replacement_pipe[0]) == 0);
    assert(close(pselect_replacement_pipe[1]) == 0);
}


static void
unused_timeout_callback(void *eloop_ctx, void *timeout_ctx)
{
	(void)eloop_ctx;
	(void)timeout_ctx;
}


static void
test_timeout_registration_requires_handler(void)
{
	eloop_init(NULL);
	errno = 0;
	assert(eloop_register_timeout(0, 0, NULL, NULL, NULL) == -1);
	assert(errno == EINVAL);
	assert(eloop_register_timeout(0, 0, unused_timeout_callback,
	                              NULL, NULL) == 0);
	assert(eloop_cancel_timeout(unused_timeout_callback, NULL, NULL) == 1);
	eloop_destroy();
}



static void
test_timeout_deadline_arithmetic_is_checked(void)
{
	long seconds = 10;
	long microseconds = 900000;

	assert(eloop_timeout_add(&seconds, &microseconds, 1, 200000U,
	                         LONG_MAX) == 0);
	assert(seconds == 12 && microseconds == 100000);

	seconds = 10;
	microseconds = 900000;
	assert(eloop_timeout_add(&seconds, &microseconds, 0, UINT_MAX,
	                         LONG_MAX) == 0);
	assert(seconds == 4305 && microseconds == 867295);

	/* Simulate a 32-bit signed timeval even on a 64-bit host runner. */
	seconds = 2147483645L;
	microseconds = 900000;
	assert(eloop_timeout_add(&seconds, &microseconds, 1, 200000U,
	                         2147483647L) == 0);
	assert(seconds == 2147483647L && microseconds == 100000);

	seconds = 2147483646L;
	microseconds = 900000;
	assert(eloop_timeout_add(&seconds, &microseconds, 1, 200000U,
	                         2147483647L) == EOVERFLOW);
	assert(seconds == 2147483646L && microseconds == 900000);

	seconds = 0;
	microseconds = 0;
	assert(eloop_timeout_add(&seconds, &microseconds, UINT_MAX, 1000000U,
	                         2147483647L) == EOVERFLOW);
	assert(seconds == 0 && microseconds == 0);

	seconds = 7;
	microseconds = 1000000;
	assert(eloop_timeout_add(&seconds, &microseconds, 1, 0,
	                         2147483647L) == EINVAL);
	assert(seconds == 7 && microseconds == 1000000);
	assert(eloop_timeout_add(NULL, &microseconds, 0, 0,
	                         2147483647L) == EINVAL);

	puts("802.1x timeout deadline arithmetic and ILP32 overflow policy: PASS");
}


int
main(void)
{
	test_descriptor_registration_is_bounded();
	test_duplicate_read_sock_registration_is_rejected();
	test_unregister_read_sock_keeps_other_readers_active();
	test_timeout_registration_requires_handler();
	test_timeout_deadline_arithmetic_is_checked();
	test_registered_signal_must_be_catchable();
	test_pending_signal_dispatches_only_inside_event_loop();
	test_signal_only_registration_keeps_loop_active();
	test_signal_dispatch_discards_readiness_after_fd_reuse();
	test_reader_callback_discards_readiness_after_fd_reuse();
	test_timeout_callback_discards_readiness_after_fd_reuse();
	test_signal_interrupts_pselect_without_losing_wakeup();
	puts("802.1x event-loop signal and descriptor safety regression: PASS");
	return 0;
}
