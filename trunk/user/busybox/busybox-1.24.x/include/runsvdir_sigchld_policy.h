#ifndef RUNSVDIR_SIGCHLD_POLICY_H
#define RUNSVDIR_SIGCHLD_POLICY_H

#include <errno.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

struct runsvdir_sigchld_guard {
	struct sigaction previous;
	int active;
};

typedef pid_t (*runsvdir_wait_fn)(void *context, int *status);

static inline int
runsvdir_sigchld_guard_begin(struct runsvdir_sigchld_guard *guard)
{
	struct sigaction default_action;

	if (!guard) {
		errno = EINVAL;
		return -1;
	}
	guard->active = 0;
	if (sigaction(SIGCHLD, NULL, &guard->previous) != 0)
		return -1;

	memset(&default_action, 0, sizeof(default_action));
	default_action.sa_handler = SIG_DFL;
	if (sigemptyset(&default_action.sa_mask) != 0)
		return -1;
	if (sigaction(SIGCHLD, &default_action, NULL) != 0)
		return -1;

	guard->active = 1;
	return 0;
}

static inline int
runsvdir_sigchld_guard_end(struct runsvdir_sigchld_guard *guard)
{
	if (!guard || !guard->active) {
		errno = EINVAL;
		return -1;
	}
	if (sigaction(SIGCHLD, &guard->previous, NULL) != 0)
		return -1;
	guard->active = 0;
	return 0;
}

static inline pid_t
runsvdir_system_wait(void *context, int *status)
{
	(void)context;
	return wait(status);
}

/*
 * Reap any exited service children while waiting for the signal script.
 * Retry only EINTR: ECHILD and all other failures must not turn the caller's
 * wait loop into an unbounded busy-spin.
 */
static inline int
runsvdir_wait_for_child_with(pid_t child, runsvdir_wait_fn wait_fn,
			     void *context)
{
	int status;
	pid_t waited;

	if (child <= 0 || !wait_fn) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		errno = 0;
		waited = wait_fn(context, &status);
		if (waited == child)
			return 0;
		if (waited > 0)
			continue;
		if (errno == EINTR)
			continue;
		if (errno == 0)
			errno = ECHILD;
		return -1;
	}
}

static inline int
runsvdir_wait_for_child(pid_t child)
{
	return runsvdir_wait_for_child_with(child, runsvdir_system_wait, NULL);
}

#endif /* RUNSVDIR_SIGCHLD_POLICY_H */
