#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "rc_child_signal_reset_policy.h"

static void
inherited_term_handler(int signal_number)
{
	(void)signal_number;
	_exit(77);
}

static void
test_child_resets_inherited_blocked_signals_and_handlers(void)
{
	pid_t child;
	pid_t waited;
	int status = 0;

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		struct sigaction action;
		struct sigaction current_action;
		sigset_t blocked_mask;
		sigset_t current_mask;
		int reset_status;

		action.sa_handler = inherited_term_handler;
		if (sigemptyset(&action.sa_mask) < 0)
			_exit(101);
		action.sa_flags = 0;
		if (sigaction(SIGTERM, &action, NULL) < 0)
			_exit(102);
		if (sigfillset(&blocked_mask) < 0 ||
		    sigprocmask(SIG_SETMASK, &blocked_mask, NULL) < 0)
			_exit(103);

		/* Simulate PID 1's blocked event-loop wait mask at fork time. */
		errno = EBUSY;
		reset_status = rc_child_signal_reset_status();
		if (reset_status != 0)
			_exit(104);
		if (errno != EBUSY)
			_exit(105);
		if (sigprocmask(SIG_SETMASK, NULL, &current_mask) < 0 ||
		    sigismember(&current_mask, SIGTERM) != 0)
			_exit(106);
		if (sigaction(SIGTERM, NULL, &current_action) < 0 ||
		    current_action.sa_handler != SIG_DFL)
			_exit(107);

		/* The signal must now terminate this child using the default action. */
		if (kill(getpid(), SIGTERM) < 0)
			_exit(108);
		_exit(109);
	}

	do {
		waited = waitpid(child, &status, 0);
	} while (waited < 0 && errno == EINTR);

	assert(waited == child);
	assert(WIFSIGNALED(status));
	assert(WTERMSIG(status) == SIGTERM);
}

int
main(void)
{
	test_child_resets_inherited_blocked_signals_and_handlers();
	return 0;
}
