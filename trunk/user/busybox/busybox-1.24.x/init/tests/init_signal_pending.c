#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "init_signal_pending.h"

static void test_collects_distinct_delayed_events(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;
	sig_atomic_t events;

	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGINT) == 1);
	assert(init_signal_pending_record(&pending, SIGQUIT) == 1);
	assert(init_signal_pending_record(&pending, SIGTERM) == 1);
	assert(init_signal_pending_record(&pending, SIGUSR2) == 1);

	events = init_signal_pending_take(&pending, &shutdown_signal);
	assert(events == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_INT |
			  INIT_SIGNAL_PENDING_QUIT | INIT_SIGNAL_PENDING_SHUTDOWN));
	assert(shutdown_signal == SIGUSR2);
	assert(pending.events == 0);
	assert(pending.shutdown_signal == 0);
}

static void test_coalesces_repeated_events_without_losing_other_events(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;
	sig_atomic_t events;

	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGINT) == 1);
	assert(init_signal_pending_record(&pending, SIGINT) == 1);
	events = init_signal_pending_take(&pending, &shutdown_signal);
	assert(events == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_INT));
	assert(shutdown_signal == 0);
	assert(init_signal_pending_take(&pending, &shutdown_signal) == 0);
}

static void test_retains_shutdown_mode_and_clears_each_batch(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;

	assert(init_signal_pending_record(&pending, SIGUSR1) == 1);
	assert(init_signal_pending_take(&pending, &shutdown_signal)
	       == INIT_SIGNAL_PENDING_SHUTDOWN);
	assert(shutdown_signal == SIGUSR1);

	assert(init_signal_pending_record(&pending, SIGTERM) == 1);
	assert(init_signal_pending_take(&pending, &shutdown_signal)
	       == INIT_SIGNAL_PENDING_SHUTDOWN);
	assert(shutdown_signal == SIGTERM);
}

static void test_restores_a_batch_without_overwriting_newer_shutdown(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;
	sig_atomic_t old_events;

	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGTERM) == 1);
	old_events = init_signal_pending_take(&pending, &shutdown_signal);
	assert(old_events == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_SHUTDOWN));
	assert(shutdown_signal == SIGTERM);

	/* Model a newly pending shutdown event before restoring the snapshot. */
	assert(init_signal_pending_record(&pending, SIGUSR2) == 1);
	assert(init_signal_pending_restore(&pending, old_events, shutdown_signal) == 0);
	assert(init_signal_pending_take(&pending, &shutdown_signal)
	       == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_SHUTDOWN));
	assert(shutdown_signal == SIGUSR2);
}

static void test_take_urgent_keeps_reload_and_ctrl_alt_del_pending(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;
	sig_atomic_t events;

	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGINT) == 1);
	assert(init_signal_pending_record(&pending, SIGQUIT) == 1);
	assert(init_signal_pending_record(&pending, SIGTERM) == 1);

	events = init_signal_pending_take_urgent(&pending, &shutdown_signal);
	assert(events == (INIT_SIGNAL_PENDING_QUIT | INIT_SIGNAL_PENDING_SHUTDOWN));
	assert(shutdown_signal == SIGTERM);
	assert(pending.events == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_INT));
	assert(pending.shutdown_signal == 0);

	events = init_signal_pending_take(&pending, &shutdown_signal);
	assert(events == (INIT_SIGNAL_PENDING_HUP | INIT_SIGNAL_PENDING_INT));
	assert(shutdown_signal == 0);
}

static void test_take_urgent_handles_restart_without_clearing_deferred_events(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 0;

	assert(init_signal_pending_record(&pending, SIGHUP) == 1);
	assert(init_signal_pending_record(&pending, SIGQUIT) == 1);
	assert(init_signal_pending_take_urgent(&pending, &shutdown_signal)
	       == INIT_SIGNAL_PENDING_QUIT);
	assert(shutdown_signal == 0);
	assert(pending.events == INIT_SIGNAL_PENDING_HUP);
}

static void test_ignores_unhandled_signals_and_rejects_invalid_state(void)
{
	struct init_signal_pending pending = {0};

	assert(init_signal_pending_record(&pending, SIGCHLD) == 0);
	assert(pending.events == 0);
	assert(init_signal_pending_record(NULL, SIGTERM) == -1);
	assert(init_signal_pending_take(NULL, NULL) == (sig_atomic_t)-1);
	assert(init_signal_pending_restore(NULL, 0, 0) == -1);
	assert(init_signal_pending_restore(&pending, (sig_atomic_t)-1, 0) == -1);
}

static void test_rejects_corrupt_pending_state(void)
{
	struct init_signal_pending pending = {0};
	int shutdown_signal = 123;

	/* Unknown positive bits are not a valid delayed-signal event batch. */
	pending.events = (sig_atomic_t)0x10;
	assert(!init_signal_pending_state_is_valid(&pending));
	assert(init_signal_pending_take(&pending, &shutdown_signal) == (sig_atomic_t)-1);
	assert(init_signal_pending_take_urgent(&pending, &shutdown_signal) == (sig_atomic_t)-1);
	assert(init_signal_pending_record(&pending, SIGTERM) == -1);
	assert(init_signal_pending_restore(&pending, 0, 0) == -1);
	assert(pending.events == (sig_atomic_t)0x10);
	assert(shutdown_signal == 123);

	/* A negative/corrupt event word must also remain untouched. */
	pending.events = (sig_atomic_t)-1;
	assert(init_signal_pending_take(&pending, &shutdown_signal) == (sig_atomic_t)-1);
	assert(pending.events == (sig_atomic_t)-1);

	/* Shutdown metadata is valid only alongside a recognized shutdown flag. */
	pending.events = INIT_SIGNAL_PENDING_SHUTDOWN;
	pending.shutdown_signal = 0;
	assert(init_signal_pending_take(&pending, &shutdown_signal) == (sig_atomic_t)-1);
	pending.shutdown_signal = SIGCHLD;
	assert(init_signal_pending_take_urgent(&pending, &shutdown_signal) == (sig_atomic_t)-1);

	pending.events = INIT_SIGNAL_PENDING_HUP;
	pending.shutdown_signal = SIGTERM;
	assert(init_signal_pending_state_is_valid(&pending) == 0);
	assert(init_signal_pending_take(&pending, &shutdown_signal) == (sig_atomic_t)-1);

	/* A valid shutdown batch still preserves the exact reboot mode. */
	pending.events = INIT_SIGNAL_PENDING_SHUTDOWN;
	pending.shutdown_signal = SIGUSR2;
	assert(init_signal_pending_state_is_valid(&pending));
	assert(init_signal_pending_take(&pending, &shutdown_signal)
	       == INIT_SIGNAL_PENDING_SHUTDOWN);
	assert(shutdown_signal == SIGUSR2);
	assert(pending.events == 0 && pending.shutdown_signal == 0);
}

static volatile sig_atomic_t pending_sigcont_seen;
static sigset_t pending_sigcont_unblock_set;
static int pending_sigcont_ready_fd = -1;
static int pending_sigcont_release_fd = -1;

static void pending_sigcont_test_handler(int signo)
{
	(void)signo;
	pending_sigcont_seen = 1;
}

/*
 * Model PID 1's SIGTSTP handler entry: SIGCONT is initially blocked by
 * sa_mask, the parent sends it while this handler is paused, and the handler
 * arms the temporary action before unblocking the pending signal.
 */
static void pending_sigcont_stop_test_handler(int signo)
{
	char marker = 'R';
	char release = 0;

	(void)signo;
	if (write(pending_sigcont_ready_fd, &marker, 1) != 1)
		_exit(101);
	if (read(pending_sigcont_release_fd, &release, 1) != 1 || release != 'G')
		_exit(102);
	if (signal(SIGCONT, pending_sigcont_test_handler) == SIG_ERR)
		_exit(103);
	if (sigprocmask(SIG_UNBLOCK, &pending_sigcont_unblock_set, NULL) != 0)
		_exit(105);
	while (!pending_sigcont_seen)
		pause();
	if (signal(SIGCONT, SIG_DFL) == SIG_ERR)
		_exit(106);
}

static void test_pending_sigcont_during_handler_setup_is_delivered(void)
{
	int ready_pipe[2], release_pipe[2];
	int attempts, status, wait_result;
	char marker;
	char release = 'G';
	pid_t child;

	assert(pipe(ready_pipe) == 0);
	assert(pipe(release_pipe) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		struct sigaction sa;

		close(ready_pipe[0]);
		close(release_pipe[1]);
		pending_sigcont_ready_fd = ready_pipe[1];
		pending_sigcont_release_fd = release_pipe[0];
		pending_sigcont_seen = 0;
		if (sigemptyset(&pending_sigcont_unblock_set) != 0
		 || sigaddset(&pending_sigcont_unblock_set, SIGCONT) != 0)
			_exit(107);
		memset(&sa, 0, sizeof(sa));
		if (sigfillset(&sa.sa_mask) != 0)
			_exit(107);
		sa.sa_handler = pending_sigcont_stop_test_handler;
		sa.sa_flags = 0;
		if (sigaction(SIGTSTP, &sa, NULL) != 0)
			_exit(108);
		if (kill(getpid(), SIGTSTP) != 0)
			_exit(109);
		_exit(pending_sigcont_seen ? 0 : 110);
	}

	close(ready_pipe[1]);
	close(release_pipe[0]);
	assert(read(ready_pipe[0], &marker, 1) == 1);
	assert(marker == 'R');
	/* Deliver SIGCONT before the child installs its temporary handler. */
	assert(kill(child, SIGCONT) == 0);
	assert(write(release_pipe[1], &release, 1) == 1);
	close(ready_pipe[0]);
	close(release_pipe[1]);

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
		assert(!"child lost early SIGCONT and remained in stop handler");
	}
	assert(WIFEXITED(status));
	assert(WEXITSTATUS(status) == 0);
}

int main(void)
{
	test_collects_distinct_delayed_events();
	test_coalesces_repeated_events_without_losing_other_events();
	test_retains_shutdown_mode_and_clears_each_batch();
	test_restores_a_batch_without_overwriting_newer_shutdown();
	test_take_urgent_keeps_reload_and_ctrl_alt_del_pending();
test_take_urgent_handles_restart_without_clearing_deferred_events();
test_ignores_unhandled_signals_and_rejects_invalid_state();
test_rejects_corrupt_pending_state();
	test_pending_sigcont_during_handler_setup_is_delivered();
	return 0;
}
