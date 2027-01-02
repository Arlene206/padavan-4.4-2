#include <assert.h>
#include <errno.h>
#include "init_router_result_policy.h"


static void
test_mdev_failure_precedes_later_sysctl_and_console_failures(void)
{
	int boot_status = 0;

	/* PID 1 runs mdev publication before the early sysctl batch. */
	boot_status = init_router_result_first_error(boot_status, 0); /* clock */
	boot_status = init_router_result_first_error(boot_status, 0); /* optional nodes */
	boot_status = init_router_result_first_error(boot_status, EACCES); /* mdev */
	boot_status = init_router_result_first_error(boot_status, EIO); /* early sysctls */
	boot_status = init_router_result_first_error(boot_status, ENODEV); /* console */

	assert(boot_status == EACCES);
	assert(init_router_result_merge_sysctl_status(
		       INIT_ROUTER_RESULT_READY, boot_status) ==
	       INIT_ROUTER_RESULT_DEGRADED);

	/* Earlier clock/node failures still win over a later mdev failure. */
	assert(init_router_result_first_error(ETIMEDOUT, EACCES) == ETIMEDOUT);
	assert(init_router_result_first_error(0, EIO) == EIO);
}

static void
test_console_failure_degrades_without_blocking_router(void)
{
	int early_status = 0;

	/* A missing console disables the recovery shell, not router startup. */
	early_status = init_router_result_first_error(early_status, 0); /* clock */
	early_status = init_router_result_first_error(early_status, 0); /* optional nodes */
	early_status = init_router_result_first_error(early_status, 0); /* early sysctls */
	early_status = init_router_result_first_error(early_status, ENODEV); /* console */
	assert(early_status == ENODEV);
	assert(init_router_result_merge_sysctl_status(
		       INIT_ROUTER_RESULT_READY, early_status) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED));
	assert(init_router_result_merge_sysctl_status(
		       INIT_ROUTER_RESULT_FATAL, early_status) ==
	       INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_first_error(EIO, ENODEV) == EIO);
}

static void
test_reserved_sigusr2_block_failure_degrades_without_gating_router(void)
{
	int router_status = INIT_ROUTER_RESULT_READY;
	int optional_signal_status = EIO;

	/* The no-op SIGUSR2 handler is already installed, so a block failure
	 * must be visible as degraded boot without suppressing router startup. */
	router_status = init_router_result_merge_boot_status(
		router_status, optional_signal_status);
	assert(router_status == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_status_is_ready(router_status));

	/* A genuinely fatal router prerequisite remains fatal. */
	assert(init_router_result_merge_boot_status(
		       INIT_ROUTER_RESULT_FATAL, optional_signal_status) ==
	       INIT_ROUTER_RESULT_FATAL);
}

static void
test_optional_nvram_restore_failure_degrades_without_gating_router(void)
{
	int boot_services_status = 0;
	int router_status;

	/* Console loglevel read/apply is optional, but its failure is observable. */
	boot_services_status = init_router_result_first_error(
		boot_services_status, EACCES);
	boot_services_status = init_router_result_first_error(
		boot_services_status, EIO);
	assert(boot_services_status == EACCES);

	router_status = init_router_result_from_boot_status(boot_services_status);
	assert(router_status == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_status_is_ready(router_status));
	assert(init_router_result_merge_boot_status(
		       INIT_ROUTER_RESULT_FATAL, boot_services_status) ==
	       INIT_ROUTER_RESULT_FATAL);
}

static void
test_setsid_failure_requires_verified_session_state(void)
{
	/* setsid() returns the new session ID, not necessarily zero. */
	assert(init_router_result_from_setsid(1, EPERM, 0) == 0);
	assert(init_router_result_from_setsid(0, 0, 0) == 0);

	/* Both the process group and the session must identify PID 1. */
	assert(init_router_session_identity_matches(1, 1, 1));
	/* A non-init session leader must not impersonate PID 1. */
	assert(!init_router_session_identity_matches(42, 42, 42));
	assert(!init_router_session_identity_matches(0, 0, 0));
	assert(!init_router_session_identity_matches(-1, -1, -1));
	assert(!init_router_session_identity_matches(1, 1, 2));
	assert(!init_router_session_identity_matches(1, 2, 1));
	assert(init_router_result_from_setsid(
		       -1, EPERM,
		       init_router_session_identity_matches(1, 1, 1)) == 0);
	assert(init_router_result_from_setsid(
		       -1, EPERM,
		       init_router_session_identity_matches(42, 42, 42)) == EPERM);
	assert(init_router_result_from_setsid(
		       -1, EPERM,
		       init_router_session_identity_matches(1, 1, 2)) == EPERM);
	assert(init_router_result_from_setsid(
		       -1, EPERM,
		       init_router_session_identity_matches(1, 2, 1)) == EPERM);

	/* Noncanonical truthy values are not proof of PID 1 session identity. */
	assert(init_router_result_from_setsid(-1, EPERM, 2) == EPERM);
	assert(init_router_result_from_setsid(-1, EPERM, -1) == EPERM);

	/* A verified session must not hide unrelated failures or missing errno. */
	assert(init_router_result_from_setsid(-1, EIO, 1) == EIO);
	assert(init_router_result_from_setsid(-1, 0, 0) == EIO);
}

static void
test_firewall_forwarding_containment_failure_is_fatal(void)
{
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_READY, 0) == INIT_ROUTER_RESULT_READY);
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_DEGRADED, 0) == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_READY, EIO) == INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_DEGRADED, EACCES) == INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_FATAL, 0) == INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_require_firewall_containment(
		INIT_ROUTER_RESULT_FATAL, EIO) == INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_require_firewall_containment(2, EIO) == 2);
}

int
main(void)
{
	int first_status;

	/* chdir("/") must gate router startup when the process cannot enter root. */
	assert(init_router_result_from_chdir(0, EIO) == 0);
	assert(init_router_result_from_chdir(-1, ENOENT) == ENOENT);
	assert(init_router_result_from_chdir(-1, EACCES) == EACCES);
	assert(init_router_result_from_chdir(-1, 0) == EIO);
	/* A failed required PATH publication gates startup and preserves errno. */
	first_status = init_router_result_from_putenv(0, 0, ENOMEM);
	assert(first_status == 0);
	assert(init_router_result_from_putenv(0, -1, ENOMEM) == ENOMEM);
	assert(init_router_result_from_putenv(0, -1, 0) == ENOMEM);
	first_status = init_router_result_from_putenv(0, -1, EACCES);
	first_status = init_router_result_from_putenv(first_status, -1, ENOMEM);
	assert(first_status == EACCES);
	first_status = init_router_result_from_putenv(0, -1, ENOMEM);
	first_status = init_router_result_from_putenv(first_status, 0, 0);
	assert(first_status == ENOMEM);

	/* Optional SHELL/USER/HOME failures degrade but do not gate router setup. */
	first_status = init_router_result_from_putenv(0, 0, 0);
	assert(first_status == 0); /* required PATH was published */
	first_status = init_router_result_merge_boot_status(
		INIT_ROUTER_RESULT_READY,
		init_router_result_from_putenv(0, -1, EACCES));
	assert(first_status == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_status_is_ready(first_status));
	assert(init_router_result_merge_boot_status(
		INIT_ROUTER_RESULT_FATAL, EACCES) == INIT_ROUTER_RESULT_FATAL);

	test_setsid_failure_requires_verified_session_state();
	test_mdev_failure_precedes_later_sysctl_and_console_failures();
	test_console_failure_degrades_without_blocking_router();
	test_reserved_sigusr2_block_failure_degrades_without_gating_router();
	test_optional_nvram_restore_failure_degrades_without_gating_router();
	test_firewall_forwarding_containment_failure_is_fatal();

	assert(init_router_result_from_boot_status(0) == INIT_ROUTER_RESULT_READY);
	assert(init_router_result_from_boot_status(EIO) == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_from_boot_status(-EINTR) == INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_from_boot_status(-1) == INIT_ROUTER_RESULT_DEGRADED);

	/* Degraded startup is ready for PID 1 event and deferred-hotplug handling. */
	assert(init_router_status_is_ready(INIT_ROUTER_RESULT_READY));
	assert(init_router_status_is_ready(INIT_ROUTER_RESULT_DEGRADED));
	assert(!init_router_status_is_ready(INIT_ROUTER_RESULT_FATAL));
	assert(!init_router_status_is_ready(2));

	assert(!init_router_status_is_degraded(INIT_ROUTER_RESULT_READY));
	assert(init_router_status_is_degraded(INIT_ROUTER_RESULT_DEGRADED));
	assert(!init_router_status_is_degraded(INIT_ROUTER_RESULT_FATAL));
	assert(!init_router_status_is_degraded(2));

	/* Early sysctl failures degrade READY but never mask a fatal prerequisite. */
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, 0) ==
	       INIT_ROUTER_RESULT_READY);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_READY, -EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_DEGRADED, 0) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_DEGRADED, EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, 0) ==
	       INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_merge_sysctl_status(INIT_ROUTER_RESULT_FATAL, EIO) ==
	       INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_merge_sysctl_status(2, EIO) == 2);

	/* Any optional boot component failure degrades READY without masking FATAL. */
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, 0) ==
	       INIT_ROUTER_RESULT_READY);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_READY, -EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, 0) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_DEGRADED, EIO) ==
	       INIT_ROUTER_RESULT_DEGRADED);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, 0) ==
	       INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_merge_boot_status(INIT_ROUTER_RESULT_FATAL, EIO) ==
	       INIT_ROUTER_RESULT_FATAL);
	assert(init_router_result_merge_boot_status(2, EIO) == 2);

	/*
	 * Clock initialization runs first, optional node setup next, and early
	 * sysctl setup last. A later failure must not replace an earlier cause.
	 */
	assert(init_router_result_first_error(0, 0) == 0);
	assert(init_router_result_first_error(0, ENOENT) == ENOENT);
	assert(init_router_result_first_error(EACCES, EIO) == EACCES);
	assert(init_router_result_first_error(-EINTR, EIO) == -EINTR);

	first_status = init_router_result_first_error(0, 0);
	first_status = init_router_result_first_error(first_status, ENOENT);
	first_status = init_router_result_first_error(first_status, EIO);
	assert(first_status == ENOENT);

	first_status = init_router_result_first_error(ETIMEDOUT, EACCES);
	first_status = init_router_result_first_error(first_status, EIO);
	assert(first_status == ETIMEDOUT);

	/* Stale NTP state cannot survive if either per-boot reset failed. */
	assert(init_router_ntp_state_reset_succeeded(0, 0));
	assert(!init_router_ntp_state_reset_succeeded(EIO, 0));
	assert(!init_router_ntp_state_reset_succeeded(0, EIO));
	assert(!init_router_ntp_state_reset_succeeded(-1, -1));
	return 0;
}
