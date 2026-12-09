#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../include/runsvdir_sigchld_policy.h"

struct wait_step {
	pid_t result;
	int error;
};

struct wait_script {
	const struct wait_step *steps;
	size_t count;
	size_t next;
	unsigned int calls;
};

static pid_t
scripted_wait(void *context, int *status)
{
	struct wait_script *script = (struct wait_script *)context;
	const struct wait_step *step;

	(void)status;
	assert(script != NULL);
	assert(script->next < script->count);
	step = &script->steps[script->next++];
	script->calls++;
	if (step->result < 0)
		errno = step->error;
	return step->result;
}

static void
test_wait_retries_interruptions_and_reaps_other_children(void)
{
	static const struct wait_step steps[] = {
		{ 17, 0 }, { -1, EINTR }, { 42, 0 }
	};
	struct wait_script script;

	memset(&script, 0, sizeof(script));
	script.steps = steps;
	script.count = sizeof(steps) / sizeof(steps[0]);
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script) == 0);
	assert(script.calls == 3U);
	assert(script.next == script.count);
}

static void
test_wait_returns_non_eintr_errors(void)
{
	static const struct wait_step no_children[] = { { -1, ECHILD } };
	static const struct wait_step no_errno[] = { { -1, 0 } };
	struct wait_script script;

	memset(&script, 0, sizeof(script));
	script.steps = no_children;
	script.count = 1;
	errno = 0;
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script) == -1);
	assert(errno == ECHILD);
	assert(script.calls == 1U);

	memset(&script, 0, sizeof(script));
	script.steps = no_errno;
	script.count = 1;
	errno = 0;
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script) == -1);
	assert(errno == ECHILD);
	assert(script.calls == 1U);

	errno = 0;
	assert(runsvdir_wait_for_child_with(0, scripted_wait, &script) == -1);
	assert(errno == EINVAL);
	assert(runsvdir_wait_for_child_with(42, NULL, &script) == -1);
	assert(errno == EINVAL);
}

static void
test_ignored_sigchld_is_temporarily_waitable(void)
{
	struct sigaction original_action;
	struct sigaction ignored_action;
	struct sigaction current_action;
	struct runsvdir_sigchld_guard guard;
	pid_t child;
	int status;

	assert(sigaction(SIGCHLD, NULL, &original_action) == 0);
	memset(&ignored_action, 0, sizeof(ignored_action));
	ignored_action.sa_handler = SIG_IGN;
	assert(sigemptyset(&ignored_action.sa_mask) == 0);
	assert(sigaction(SIGCHLD, &ignored_action, NULL) == 0);

	memset(&guard, 0, sizeof(guard));
	assert(runsvdir_sigchld_guard_begin(&guard) == 0);
	assert(guard.active == 1);
	assert(sigaction(SIGCHLD, NULL, &current_action) == 0);
	assert(current_action.sa_handler == SIG_DFL);

	child = fork();
	assert(child >= 0);
	if (child == 0)
		_exit(23);
	assert(runsvdir_wait_for_child(child) == 0);
	assert(waitpid(child, &status, WNOHANG) == -1);
	assert(errno == ECHILD);
	assert(guard.active == 1);

	assert(runsvdir_sigchld_guard_end(&guard) == 0);
	assert(guard.active == 0);
	assert(sigaction(SIGCHLD, NULL, &current_action) == 0);
	assert(current_action.sa_handler == SIG_IGN);
	assert(sigaction(SIGCHLD, &original_action, NULL) == 0);
}

static void
test_guard_rejects_invalid_state(void)
{
	struct runsvdir_sigchld_guard guard;

	memset(&guard, 0, sizeof(guard));
	errno = 0;
	assert(runsvdir_sigchld_guard_begin(NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(runsvdir_sigchld_guard_end(&guard) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_wait_retries_interruptions_and_reaps_other_children();
	test_wait_returns_non_eintr_errors();
	test_ignored_sigchld_is_temporarily_waitable();
	test_guard_rejects_invalid_state();
	return EXIT_SUCCESS;
}
