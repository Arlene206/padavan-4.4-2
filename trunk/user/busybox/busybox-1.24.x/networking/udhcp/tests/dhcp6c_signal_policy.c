#include <assert.h>
#include <signal.h>
#include <string.h>
#include "../dhcp6c_signal_policy.h"
struct signal_mask_script {
	dhcp6c_pending_signals *pending;
	sigset_t oldmask;
	int fail_block;
	int fail_restore;
	int inject_on_restore;
	int blocked;
	int failure_errno;
	unsigned int calls;
};

static int scripted_sigprocmask(int how, const sigset_t *set,
				sigset_t *old_set, void *context)
{
	struct signal_mask_script *script = context;

	assert(script != NULL);
	assert(set != NULL);
	script->calls++;
	if (how == SIG_BLOCK) {
		if (script->fail_block) {
			errno = script->failure_errno;
			return -1;
		}
		assert(script->blocked == 0);
		if (old_set != NULL)
			*old_set = script->oldmask;
		script->blocked = 1;
		return 0;
	}
	assert(how == SIG_SETMASK);
	assert(script->blocked == 1);
	if (script->inject_on_restore)
		dhcp6c_signal_record(script->pending, SIGTERM);
	if (script->fail_restore) {
		errno = script->failure_errno;
		return -1;
	}
	script->blocked = 0;
	return 0;
}

static void init_signal_mask_script(struct signal_mask_script *script,
				    dhcp6c_pending_signals *pending)
{
	memset(script, 0, sizeof(*script));
	script->pending = pending;
	assert(sigemptyset(&script->oldmask) == 0);
	assert(sigaddset(&script->oldmask, SIGUSR1) == 0);
}

static void init_managed_mask(sigset_t *managed)
{
	assert(sigemptyset(managed) == 0);
	assert(sigaddset(managed, SIGHUP) == 0);
	assert(sigaddset(managed, SIGTERM) == 0);
	assert(sigaddset(managed, SIGQUIT) == 0);
}

static void
test_snapshot_preserves_signal_arriving_during_restore(void)
{
	dhcp6c_pending_signals pending;
	struct signal_mask_script script;
	sigset_t managed;
	unsigned int events = 0;

	memset(&pending, 0, sizeof(pending));
	dhcp6c_signal_record(&pending, SIGHUP);
	init_signal_mask_script(&script, &pending);
	init_managed_mask(&managed);
	script.inject_on_restore = 1;

	assert(dhcp6c_signal_snapshot_with(&pending, &managed,
					   scripted_sigprocmask, &script,
					   &events) == 0);
	assert(events == DHCP6C_SIGNAL_RESTART);
	assert(dhcp6c_signal_take(&pending) == DHCP6C_SIGNAL_SHUTDOWN);
	assert(script.calls == 2U && script.blocked == 0);
}

static void
test_snapshot_block_failure_preserves_flags_and_output(void)
{
	dhcp6c_pending_signals pending;
	struct signal_mask_script script;
	sigset_t managed;
	unsigned int events = 0x55U;

	memset(&pending, 0, sizeof(pending));
	dhcp6c_signal_record(&pending, SIGTERM);
	init_signal_mask_script(&script, &pending);
	init_managed_mask(&managed);
	script.fail_block = 1;
	script.failure_errno = EACCES;
	errno = 0;

	assert(dhcp6c_signal_snapshot_with(&pending, &managed,
					   scripted_sigprocmask, &script,
					   &events) == -1);
	assert(errno == EACCES);
	assert(events == 0x55U);
	assert(dhcp6c_signal_take(&pending) == DHCP6C_SIGNAL_SHUTDOWN);
	assert(script.calls == 1U && script.blocked == 0);
}

static void
test_snapshot_restore_failure_requeues_and_requires_fatal_handling(void)
{
	dhcp6c_pending_signals pending;
	struct signal_mask_script script;
	sigset_t managed;
	unsigned int events = 0x55U;

	memset(&pending, 0, sizeof(pending));
	dhcp6c_signal_record(&pending, SIGHUP);
	init_signal_mask_script(&script, &pending);
	init_managed_mask(&managed);
	script.fail_restore = 1;
	script.inject_on_restore = 1;
	script.failure_errno = EPERM;
	errno = 0;

	assert(dhcp6c_signal_snapshot_with(&pending, &managed,
					   scripted_sigprocmask, &script,
					   &events) == -2);
	assert(errno == EPERM);
	assert(events == 0x55U);
	assert(dhcp6c_signal_take(&pending) ==
	       (DHCP6C_SIGNAL_RESTART | DHCP6C_SIGNAL_SHUTDOWN));
	assert(script.calls == 2U && script.blocked == 1);
}

static void
test_snapshot_restore_failure_without_errno_returns_eio(void)
{
	dhcp6c_pending_signals pending;
	struct signal_mask_script script;
	sigset_t managed;
	unsigned int events = 0;

	memset(&pending, 0, sizeof(pending));
	init_signal_mask_script(&script, &pending);
	init_managed_mask(&managed);
	script.fail_restore = 1;
	script.failure_errno = 0;
	errno = 0;

	assert(dhcp6c_signal_snapshot_with(&pending, &managed,
					   scripted_sigprocmask, &script,
					   &events) == -2);
	assert(errno == EIO);
}

static void
test_snapshot_rejects_invalid_arguments(void)
{
	dhcp6c_pending_signals pending;
	struct signal_mask_script script;
	sigset_t managed;
	unsigned int events = 0;

	memset(&pending, 0, sizeof(pending));
	init_signal_mask_script(&script, &pending);
	init_managed_mask(&managed);
	errno = 0;
	assert(dhcp6c_signal_snapshot_with(NULL, &managed,
					   scripted_sigprocmask, &script,
					   &events) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(dhcp6c_signal_snapshot_with(&pending, &managed, NULL,
					   &script, &events) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(dhcp6c_signal_snapshot_with(&pending, &managed,
					   scripted_sigprocmask, &script,
					   NULL) == -1);
	assert(errno == EINVAL);
}

static void test_distinct_signals_are_preserved_and_coalesced(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	dhcp6c_signal_record(&p, SIGTERM);
	dhcp6c_signal_record(&p, SIGTERM);
	dhcp6c_signal_record(&p, SIGQUIT);
	events = dhcp6c_signal_take(&p);
	assert(events == (DHCP6C_SIGNAL_RESTART | DHCP6C_SIGNAL_SHUTDOWN));
	assert(dhcp6c_signal_take(&p) == 0U);
}
static void test_signal_after_snapshot_survives_for_next_turn(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	events = dhcp6c_signal_take(&p);
	assert(events == DHCP6C_SIGNAL_RESTART);
	dhcp6c_signal_record(&p, SIGTERM);
	assert(dhcp6c_signal_shutdown_pending(&p));
	assert(dhcp6c_signal_take(&p) == DHCP6C_SIGNAL_SHUTDOWN);
}
static void test_failed_mask_restore_can_requeue_snapshot(void)
{
	dhcp6c_pending_signals p;
	unsigned int events;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(&p, SIGHUP);
	events = dhcp6c_signal_take(&p);
	dhcp6c_signal_requeue(&p, events);
	assert(dhcp6c_signal_take(&p) == DHCP6C_SIGNAL_RESTART);
}
static void test_unknown_and_null_signal_inputs_are_ignored(void)
{
	dhcp6c_pending_signals p;
	memset(&p, 0, sizeof(p));
	dhcp6c_signal_record(NULL, SIGHUP);
	dhcp6c_signal_record(&p, SIGUSR1);
	dhcp6c_signal_requeue(NULL, DHCP6C_SIGNAL_SHUTDOWN);
	assert(dhcp6c_signal_take(NULL) == 0U);
	assert(dhcp6c_signal_take(&p) == 0U);
	assert(!dhcp6c_signal_shutdown_pending(NULL));
	assert(!dhcp6c_signal_shutdown_pending(&p));
}
int main(void)
{
	test_snapshot_preserves_signal_arriving_during_restore();
	test_snapshot_block_failure_preserves_flags_and_output();
	test_snapshot_restore_failure_requeues_and_requires_fatal_handling();
	test_snapshot_restore_failure_without_errno_returns_eio();
	test_snapshot_rejects_invalid_arguments();
	test_distinct_signals_are_preserved_and_coalesced();
	test_signal_after_snapshot_survives_for_next_turn();
	test_failed_mask_restore_can_requeue_snapshot();
	test_unknown_and_null_signal_inputs_are_ignored();
	return 0;
}
