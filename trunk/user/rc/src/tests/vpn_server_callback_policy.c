#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <sys/types.h>
#include "vpn_server_callback_policy.h"
#include "service_start_status.h"
#include <process_inventory.h>

static void
expect_invalid(const char *text)
{
	pid_t parsed = 0;

	errno = 0;
	assert(vpn_server_callback_pid_parse(text, &parsed) == -1);
	assert(errno != 0);
}

static void
test_callback_errno_survives_diagnostic_and_unlock(void)
{
	errno = EBUSY; /* Simulate a logger or lifecycle-lock close changing errno. */
	rc_service_lifecycle_restore_errno(EINVAL);
	assert(errno == EINVAL);

	errno = EINTR;
	rc_service_lifecycle_restore_errno(ENOSPC);
	assert(errno == ENOSPC);
}

static void
test_first_callback_errno_survives_followup_cleanup(void)
{
	int saved_errno;

	saved_errno = vpn_server_callback_first_errno(0, EACCES);
	errno = EBUSY; /* Later cleanup may overwrite the process-global errno. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
	assert(saved_errno == EACCES);

	errno = EIO; /* A final diagnostic/unlock must not replace the first cause. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EACCES);
	assert(vpn_server_callback_first_errno(0, 0) == EIO);
}

static void
test_lease_append_cleanup_preserves_primary_errno(void)
{
	int saved_errno = 0;

	/* Parse/write failure remains primary over reader, dup, rollback and close errors. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EOVERFLOW);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	saved_errno = vpn_server_callback_first_errno(saved_errno, ENOSPC);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	assert(saved_errno == EOVERFLOW);

	errno = EBUSY; /* Secondary cleanup diagnostics must not replace the primary error. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EOVERFLOW);

	/* When rollback descriptor close is the sole failure, expose that errno. */
	assert(vpn_server_callback_first_errno(0, EBADF) == EBADF);
	assert(vpn_server_callback_first_errno(0, 0) == EIO);
}

static void
test_firewall_command_failure_errno_is_not_stale(void)
{
	/* Normal child exit codes are not errno, even when stale errno is supplied. */
	assert(vpn_server_callback_command_failure_errno(1, 0) == EIO);
	assert(vpn_server_callback_command_failure_errno(127, ENOENT) == EIO);
	assert(vpn_server_callback_command_failure_errno(2, EACCES) == EIO);
	/* _eval infrastructure failures return the matching errno value. */
	assert(vpn_server_callback_command_failure_errno(ECHILD, ECHILD) == ECHILD);
	assert(vpn_server_callback_command_failure_errno(-1, EINVAL) == EINVAL);
	assert(vpn_server_callback_command_failure_errno(0, EBUSY) == 0);
}

static void
test_callback_gate_release_errno_precedence(void)
{
	/* Failed identity validation is the first failure, even if unlock fails. */
	assert(rc_service_callback_gate_release_errno(-1, EACCES, EBADF) == EACCES);
	assert(rc_service_callback_gate_release_errno(-1, 0, EBADF) == EIO);

	/* A stale callback is a no-op; a failed unlock is its only failure. */
	assert(rc_service_callback_gate_release_errno(0, EINVAL, EBADF) == EBADF);
	assert(rc_service_callback_gate_release_errno(0, EINVAL, 0) == EIO);
}

static void
test_down_lease_inventory_errno_survives_teardown(void)
{
	int saved_errno = 0;

	/* Lease lock acquisition is the first failure in this simulated callback. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EACCES);
	/* Prune and both unlock failures must not replace the primary error. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBUSY);
	errno = EIO; /* A later hook/relay diagnostic must not replace the first. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EACCES);
}

static void
test_up_callback_operation_errors_survive_cleanup(void)
{
	int saved_errno = 0;
	int command_errno;

	command_errno = vpn_server_callback_command_failure_errno(1, 0);
	saved_errno = vpn_server_callback_first_errno(saved_errno, command_errno);
	assert(saved_errno == EIO);

	saved_errno = vpn_server_callback_first_errno(saved_errno, ENETUNREACH);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBUSY);
	saved_errno = vpn_server_callback_first_errno(
		saved_errno, vpn_server_callback_command_failure_errno(127, 0));
	assert(saved_errno == EIO);

	saved_errno = vpn_server_callback_first_errno(0, ENETUNREACH);
	saved_errno = vpn_server_callback_first_errno(
		saved_errno, vpn_server_callback_command_failure_errno(2, ENOENT));
	assert(saved_errno == ENETUNREACH);

	saved_errno = vpn_server_callback_first_errno(0, EHOSTDOWN);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	assert(saved_errno == EHOSTDOWN);
}

static void
test_down_callback_operation_errors_survive_cleanup(void)
{
	int saved_errno = 0;
	int hook_errno;

	/* A normal nonzero hook child status has no parent errno; report EIO. */
	hook_errno = vpn_server_callback_command_failure_errno(1, 0);
	saved_errno = vpn_server_callback_first_errno(saved_errno, hook_errno);
	assert(saved_errno == EIO);

	/* Later relay-stop and lock errors must not replace the hook failure. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBUSY);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	assert(saved_errno == EIO);

	/* A prior route/scan error remains authoritative over hook/stop cleanup. */
	saved_errno = vpn_server_callback_first_errno(0, ENETUNREACH);
	hook_errno = vpn_server_callback_command_failure_errno(127, 0);
	saved_errno = vpn_server_callback_first_errno(saved_errno, hook_errno);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	assert(saved_errno == ENETUNREACH);

	/* A stop helper that failed without errno must still produce a useful error. */
	saved_errno = vpn_server_callback_first_errno(0, 0);
	assert(saved_errno == EIO);
}

static void
test_down_route_and_inventory_errno_survive_teardown(void)
{
	int saved_errno = 0;
	int scan_error;

	/* Invalid peer route intent is a positive errno-style failure. */
	assert(vpn_server_callback_first_errno(EACCES, EINVAL) == EACCES);
	assert(vpn_server_callback_first_errno(0, EINVAL) == EINVAL);

	/* Route helpers return positive errno-style statuses, not _eval statuses. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, ENETUNREACH);
	/* A later procfs inventory failure must not replace the route failure. */
	scan_error = process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, EACCES, EBADF);
	saved_errno = vpn_server_callback_first_errno(saved_errno, scan_error);
	assert(saved_errno == ENETUNREACH);

	/* The scan helper must snapshot errno before process_snapshot_release(). */
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, 0, ENOENT) == ENOENT);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_UNKNOWN, 0, 0) == EIO);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_RUNNING, EACCES, EBADF) == 0);
	assert(process_inventory_presence_errno(
		PROCESS_PRESENCE_ABSENT, EACCES, EBADF) == 0);

	errno = EIO; /* Subsequent relay cleanup/logging must not clobber the first. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == ENETUNREACH);
}

static void
test_callback_lock_release_errno_survives_cleanup(void)
{
	int saved_errno = 0;

	errno = EBADF; /* Failed PPP lease-lock unlock/close. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
	errno = EBUSY; /* Later callback cleanup or lifecycle unlock failure. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, errno);
	assert(saved_errno == EBADF);

	errno = EIO; /* Diagnostics must not replace the first lock-release error. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EBADF);
}

static void
test_primary_callback_errno_survives_lifecycle_release_failure(void)
{
	int saved_errno = 0;
	int primary_errno = EINVAL;
	int release_errno = EBADF;

	saved_errno = vpn_server_callback_first_errno(saved_errno, primary_errno);
	saved_errno = vpn_server_callback_first_errno(saved_errno, release_errno);
	assert(saved_errno == EINVAL);

	errno = EBUSY; /* A diagnostic after lock release must not replace EINVAL. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EINVAL);
	assert(vpn_server_callback_first_errno(0, 0) == EIO);
}


static void
test_lease_clear_cleanup_failures_preserve_primary_errno(void)
{
	int saved_errno = 0;

	/* A malformed lease is primary; close and lock-release errors are secondary. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EOVERFLOW);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	assert(saved_errno == EOVERFLOW);

	errno = EINTR; /* Cleanup diagnostics must not replace the parse failure. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EOVERFLOW);
	assert(vpn_server_callback_first_errno(0, 0) == EIO);
}


static void
test_lease_prune_cleanup_preserves_primary_errno(void)
{
	int saved_errno = 0;

	/* Invalid input remains primary over stream, descriptor and unlink cleanup. */
	saved_errno = vpn_server_callback_first_errno(saved_errno, EINVAL);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EIO);
	saved_errno = vpn_server_callback_first_errno(saved_errno, EBADF);
	saved_errno = vpn_server_callback_first_errno(saved_errno, ENOSPC);
	assert(saved_errno == EINVAL);

	errno = EBUSY;
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EINVAL);
	assert(vpn_server_callback_first_errno(0, 0) == EIO);
}


int
main(void)
{
	pid_t parsed = 0;
	char overflow[64];

	test_callback_errno_survives_diagnostic_and_unlock();
	test_first_callback_errno_survives_followup_cleanup();
	test_callback_lock_release_errno_survives_cleanup();
	test_primary_callback_errno_survives_lifecycle_release_failure();
	test_lease_clear_cleanup_failures_preserve_primary_errno();
	test_lease_append_cleanup_preserves_primary_errno();
	test_lease_prune_cleanup_preserves_primary_errno();
	test_callback_gate_release_errno_precedence();
	test_firewall_command_failure_errno_is_not_stale();
	test_down_lease_inventory_errno_survives_teardown();
	test_up_callback_operation_errors_survive_cleanup();
	test_down_callback_operation_errors_survive_cleanup();
	test_down_route_and_inventory_errno_survive_teardown();
	assert(vpn_server_callback_pid_parse("12345", &parsed) == 0);
	assert(parsed == (pid_t)12345);
	expect_invalid(NULL);
	expect_invalid("");
	expect_invalid("0");
	expect_invalid("1");
	expect_invalid("-1");
	expect_invalid("+2");
	expect_invalid("2x");
	expect_invalid(" 2");
	expect_invalid("2\n");
	expect_invalid("999999999999999999999999999999999999999999999");

	assert(vpn_server_callback_pids_match((pid_t)12345, (pid_t)12345,
					      (pid_t)12345));
	assert(!vpn_server_callback_pids_match((pid_t)12345, (pid_t)1,
					       (pid_t)12345));
	assert(!vpn_server_callback_pids_match((pid_t)12345, (pid_t)12346,
					       (pid_t)12345));
	assert(!vpn_server_callback_pids_match((pid_t)12345, (pid_t)12345,
					       (pid_t)12346));
	assert(!vpn_server_callback_pids_match((pid_t)1, (pid_t)1,
					       (pid_t)1));
	snprintf(overflow, sizeof(overflow), "%lu", ULONG_MAX);
	expect_invalid(overflow);

	puts("VPN server callback identity policy: PASS");
	return 0;
}
