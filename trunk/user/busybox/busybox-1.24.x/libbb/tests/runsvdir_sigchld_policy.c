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
	int status;
};

struct reaped_observer {
	unsigned int count;
	pid_t children[4];
	int statuses[4];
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
	else if (step->result > 0 && status != NULL)
		*status = step->status;
	return step->result;
}

static void
record_reaped_child(pid_t child, int status, void *opaque)
{
	struct reaped_observer *observer = (struct reaped_observer *)opaque;

	assert(observer != NULL);
	assert(observer->count < sizeof(observer->children) / sizeof(observer->children[0]));
	observer->children[observer->count] = child;
	observer->statuses[observer->count] = status;
	observer->count++;
}

static void
test_wait_reports_other_reaped_children_to_service_tracker(void)
{
	static const struct wait_step steps[] = {
		{ 17, 0, 0x1100 }, { -1, EINTR, 0 }, { 42, 0, 0x2200 }
	};
	struct wait_script script;
	struct reaped_observer observer;

	memset(&script, 0, sizeof(script));
	memset(&observer, 0, sizeof(observer));
	script.steps = steps;
	script.count = sizeof(steps) / sizeof(steps[0]);
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script,
					    record_reaped_child, &observer) == 0);
	assert(script.calls == 3U);
	assert(script.next == script.count);
	assert(observer.count == 1U);
	assert(observer.children[0] == 17);
	assert(observer.statuses[0] == 0x1100);
}


static void
test_wait_bounds_repeated_interruptions(void)
{
	static const struct wait_step steps[] = {
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 },
		{ -1, EINTR, 0 }, { -1, EINTR, 0 }, { -1, EINTR, 0 }
	};
	struct wait_script script;
	struct reaped_observer observer;

	memset(&script, 0, sizeof(script));
	memset(&observer, 0, sizeof(observer));
	script.steps = steps;
	script.count = sizeof(steps) / sizeof(steps[0]);
	errno = 0;
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script,
					    record_reaped_child, &observer) == -1);
	assert(errno == EINTR);
	assert(script.calls == 9U);
	assert(script.next == script.count);
	assert(observer.count == 0U);
}

static void
test_wait_returns_non_eintr_errors(void)
{
	static const struct wait_step no_children[] = { { -1, ECHILD, 0 } };
	static const struct wait_step no_errno[] = { { -1, 0, 0 } };
	struct wait_script script;
	struct reaped_observer observer;

	memset(&script, 0, sizeof(script));
	memset(&observer, 0, sizeof(observer));
	script.steps = no_children;
	script.count = 1;
	errno = 0;
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script,
					    record_reaped_child, &observer) == -1);
	assert(errno == ECHILD);
	assert(script.calls == 1U);

	memset(&script, 0, sizeof(script));
	script.steps = no_errno;
	script.count = 1;
	errno = 0;
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script,
					    record_reaped_child, &observer) == -1);
	assert(errno == ECHILD);
	assert(script.calls == 1U);

	errno = 0;
	assert(runsvdir_wait_for_child_with(0, scripted_wait, &script,
					    record_reaped_child, &observer) == -1);
	assert(errno == EINVAL);
	assert(runsvdir_wait_for_child_with(42, NULL, &script,
					    record_reaped_child, &observer) == -1);
	assert(errno == EINVAL);
	assert(runsvdir_wait_for_child_with(42, scripted_wait, &script,
					    NULL, &observer) == -1);
	assert(errno == EINVAL);
}

static void
test_ignored_sigchld_is_temporarily_waitable(void)
{
	struct sigaction original_action;
	struct sigaction ignored_action;
	struct sigaction current_action;
	struct runsvdir_sigchld_guard guard;
	struct reaped_observer observer;
	pid_t child;
	int status;

	assert(sigaction(SIGCHLD, NULL, &original_action) == 0);
	memset(&ignored_action, 0, sizeof(ignored_action));
	ignored_action.sa_handler = SIG_IGN;
	assert(sigemptyset(&ignored_action.sa_mask) == 0);
	assert(sigaction(SIGCHLD, &ignored_action, NULL) == 0);

	memset(&guard, 0, sizeof(guard));
	memset(&observer, 0, sizeof(observer));
	assert(runsvdir_sigchld_guard_begin(&guard) == 0);
	assert(guard.active == 1);
	assert(sigaction(SIGCHLD, NULL, &current_action) == 0);
	assert(current_action.sa_handler == SIG_DFL);

	child = fork();
	assert(child >= 0);
	if (child == 0)
		_exit(23);
	assert(runsvdir_wait_for_child(child, record_reaped_child, &observer) == 0);
	assert(observer.count == 0U);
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
	test_wait_reports_other_reaped_children_to_service_tracker();
	test_wait_bounds_repeated_interruptions();
	test_wait_returns_non_eintr_errors();
	test_ignored_sigchld_is_temporarily_waitable();
	test_guard_rejects_invalid_state();
	return EXIT_SUCCESS;
}
