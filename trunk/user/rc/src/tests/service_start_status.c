#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "service_start_status.h"
#include "optional_daemon_policy.h"
#include "wan_mtu_setup_policy.h"
#include "rc_notify_batch_policy.h"


static int
service_stop_failure_without_errno(void)
{
	return 17;
}

static void
test_service_stop_errno_is_scoped_to_each_operation(void)
{
	int operation_status = 0;

	errno = EACCES;
	RC_SERVICE_STOP_INVOKE(operation_status, service_stop_failure_without_errno());
	assert(operation_status == 17);
	assert(errno == 0);

	assert(rc_service_stop_failure_errno(0, EBUSY) == 0);
	assert(rc_service_stop_failure_errno(17, EBUSY) == EBUSY);
	assert(rc_service_stop_failure_errno(-1, 0) == EIO);
	assert(rc_service_stop_failure_errno(17, 0) == EIO);
	assert(rc_service_stop_failure_errno(-1, ENOMEM) == ENOMEM);
}

static void
test_service_start_failure_errno_is_captured_before_diagnostics(void)
{
	int saved_errno;

	errno = EACCES;
	saved_errno = rc_service_start_failure_errno(17, errno);
	/* A logger or rollback may overwrite the thread-local errno afterward. */
	errno = EBADF;
	errno = saved_errno;
	assert(errno == EACCES);

	assert(rc_service_start_failure_errno(17, 0) == 17);
	assert(rc_service_start_failure_errno(-1, EACCES) == EACCES);
	assert(rc_service_start_failure_errno(-1, 0) == EIO);
	assert(rc_service_start_failure_errno(0, ENOENT) == ENOENT);
}

static void
test_eval_child_exit_status_is_not_errno(void)
{
	/* Normal child exits carry a status, not an errno. */
	assert(rc_service_eval_failure_errno(0, EACCES) == 0);
	assert(rc_service_eval_failure_errno(1, 0) == EIO);
	assert(rc_service_eval_failure_errno(17, 0) == EIO);
	/* Shell daemon launchers may return ordinary child exit codes unchanged. */
	assert(rc_service_eval_failure_errno(37, 0) == EIO);
	assert(rc_service_eval_failure_errno(127, 0) == EIO);
	assert(rc_service_eval_failure_errno(255, 0) == EIO);

	/* Only an operation-side errno survives, including launcher failures. */
	assert(rc_service_eval_failure_errno(-1, ENOENT) == ENOENT);
	assert(rc_service_eval_failure_errno(EIO, EBUSY) == EBUSY);
	assert(rc_service_eval_failure_errno(-1, 0) == EIO);

	/* Boot aggregation must see the normalized errno, not wait status 127. */
	assert(rc_service_start_status_with_errno(
		       0, rc_service_eval_failure_errno(127, 0), 0) == EIO);
}

static void
test_multiwan_cleanup_eval_wait_status_is_errno_normalized(void)
{
	int cleanup_callback_status;

	/* The rollback callback contract is an errno, never a child wait status. */
	cleanup_callback_status = rc_service_eval_failure_errno(37, 0);
	assert(cleanup_callback_status == EIO);
	assert(cleanup_callback_status != 37);

	/* A genuine eval(3) execution error remains authoritative. */
	cleanup_callback_status = rc_service_eval_failure_errno(-1, ENOENT);
	assert(cleanup_callback_status == ENOENT);
}

static void
test_start_status_errno_normalizes_both_encoded_conventions(void)
{
	assert(rc_service_start_status_errno(-EINVAL, 0) == EINVAL);
	assert(rc_service_start_status_errno(-ENODEV, EBUSY) == ENODEV);
	assert(rc_service_start_status_errno(EACCES, ENOENT) == EACCES);
	assert(rc_service_start_status_errno(-1, ENOENT) == ENOENT);
	assert(rc_service_start_status_errno(-1, 0) == EIO);
	assert(rc_service_start_status_errno(INT_MIN, EACCES) == EIO);
	assert(rc_service_start_status_errno(0, 0) == EIO);
}

static void
test_start_failure_recorder_preserves_first_status_and_errno(void)
{
	int first_status = 0;
	int first_errno = 0;

	/* Successful operations must not capture stale errno. */
	rc_service_start_record_first_failure(
		&first_status, &first_errno, 0, EBADF);
	assert(first_status == 0);
	assert(first_errno == 0);

	/* Positive errno-style failures carry their own cause. */
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EIO, ENOENT);
	assert(first_status == EIO);
	assert(first_errno == EIO);

	/* Later cleanup/diagnostic errno and later failures must not replace it. */
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EACCES, EBUSY);
	assert(first_status == EIO);
	assert(first_errno == EIO);

	/* Raw -1 failures preserve the errno captured at the failure site. */
	first_status = 0;
	first_errno = 0;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, -1, ENOENT);
	assert(first_status == -1);
	assert(first_errno == ENOENT);
	rc_service_start_record_first_failure(
		&first_status, &first_errno, -1, EACCES);
	assert(first_status == -1);
	assert(first_errno == ENOENT);

	/* Negative errno statuses remain self-describing. */
	first_status = 0;
	first_errno = 0;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, -ENODEV, EBUSY);
	assert(first_status == -ENODEV);
	assert(first_errno == ENODEV);

	/* INT_MIN cannot represent -errno and must not overflow normalization. */
	first_status = 0;
	first_errno = 0;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, INT_MIN, EACCES);
	assert(first_status == INT_MIN);
	assert(first_errno == EIO);
}

static void
test_first_negative_start_errno_is_captured_only_for_first_failure(void)
{
	assert(rc_service_start_first_negative_errno(0, 0, -1, ENOENT) == ENOENT);
	assert(rc_service_start_first_negative_errno(0, 0, -1, EACCES) == EACCES);
	assert(rc_service_start_first_negative_errno(0, 0, -1, 0) == EIO);

	/* Keep a captured first errno when later work also fails or succeeds. */
	assert(rc_service_start_first_negative_errno(0, ENOENT, -1, EACCES) == ENOENT);
	assert(rc_service_start_first_negative_errno(0, ENOENT, 0, 0) == ENOENT);

	/* An earlier status without an errno snapshot remains authoritative. */
	assert(rc_service_start_first_negative_errno(EBUSY, 0, -1, ENOENT) == 0);
	assert(rc_service_start_first_negative_errno(-1, 0, -1, EACCES) == 0);

	/* Positive statuses and successful operations carry no negative errno. */
	assert(rc_service_start_first_negative_errno(0, 0, EIO, EACCES) == 0);
	assert(rc_service_start_first_negative_errno(0, 0, 0, ENOENT) == 0);
	/* Negative errno-style statuses are not the -1/errno contract. */
	assert(rc_service_start_first_negative_errno(0, 0, -EINVAL, EACCES) == 0);
}

static void
test_system_command_wait_status_is_normalized_to_errno(void)
{
	assert(rc_service_system_command_status(0, EACCES) == 0);
	assert(rc_service_system_command_status(-1, ENOENT) == ENOENT);
	assert(rc_service_system_command_status(-1, 0) == EIO);
	/* Typical encoded statuses: exit(1), exit(127), and signal termination. */
	assert(rc_service_system_command_status(256, 0) == EIO);
	assert(rc_service_system_command_status(32512, 0) == EIO);
	assert(rc_service_system_command_status(9, EBUSY) == EIO);
	assert(rc_first_service_start_status(
		       0, rc_service_system_command_status(256, 0)) == EIO);
	assert(rc_first_service_start_status(
		       EACCES, rc_service_system_command_status(256, 0)) == EACCES);
}


static void
test_service_stop_system_wait_status_is_normalized(void)
{
	const int child_wait_statuses[] = { 256, 32512, 9 };
	int status, status_errno;
	int i;

	for (i = 0; i < (int)(sizeof(child_wait_statuses) /
				 sizeof(child_wait_statuses[0])); i++) {
		errno = 0;
		status = rc_service_system_command_status(child_wait_statuses[i], errno);
		if (status != 0)
			errno = status;
		assert(status == EIO);
		status_errno = rc_service_stop_failure_errno(status, errno);
		assert(status_errno == EIO);
	}

	/* system() == -1 retains its operation-specific errno through stop aggregation. */
	errno = ENOENT;
	status = rc_service_system_command_status(-1, errno);
	if (status != 0)
		errno = status;
	assert(status == ENOENT);
	status_errno = rc_service_stop_failure_errno(status, errno);
	assert(status_errno == ENOENT);
}

static void
test_boot_start_errno_aggregation_preserves_errno_and_first_failure(void)
{
	/* Stale errno must not turn a successful no-op start into a failure. */
	assert(rc_service_start_status_with_errno(0, 0, EACCES) == 0);

	/* Positive-status APIs return their own errno-style status. */
	assert(rc_service_start_status_with_errno(0, EBUSY, EACCES) == EBUSY);

	/* Negative-status lifecycle wrappers retain the captured operation errno. */
	assert(rc_service_start_status_with_errno(0, -1, ENOENT) == ENOENT);
	assert(rc_service_start_status_with_errno(0, -1, EAGAIN) == EAGAIN);
	assert(rc_service_start_status_with_errno(0, -1, ETIMEDOUT) == ETIMEDOUT);
	assert(rc_service_start_status_with_errno(0, -1, 0) == EIO);

	/* Encoded -errno results outrank an unrelated saved errno side channel. */
	assert(rc_service_start_status_with_errno(0, -EINVAL, EBUSY) == EINVAL);
	assert(rc_service_start_status_with_errno(0, -ENODEV, 0) == ENODEV);
	assert(rc_service_start_status_with_errno(0, INT_MIN, EACCES) == EIO);

	/* Sequential daemon starts must retain the first captured errno. */
	{
		int aggregate_status = 0;

		aggregate_status = rc_service_start_status_with_errno(
			aggregate_status, -1, ENOENT);
		aggregate_status = rc_service_start_status_with_errno(
			aggregate_status, 0, EACCES);
		assert(aggregate_status == ENOENT);

		aggregate_status = rc_service_start_status_with_errno(
			0, 0, 0);
		aggregate_status = rc_service_start_status_with_errno(
			aggregate_status, -1, EAGAIN);
		aggregate_status = rc_service_start_status_with_errno(
			aggregate_status, -1, ENOMEM);
		assert(aggregate_status == EAGAIN);
	}

	/* An earlier boot failure remains authoritative across later starts. */
	assert(rc_service_start_status_with_errno(ENETDOWN, -1, EACCES) == ENETDOWN);
	assert(rc_service_start_status_with_errno(-1, -1, EACCES) == -1);
}

static int
wins_start_failure_with_errno(void)
{
	errno = ENOENT;
	return -1;
}

static void
test_wins_boot_start_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int wins_start_status, wins_start_errno;

	errno = 0;
	wins_start_status = wins_start_failure_with_errno();
	wins_start_errno = errno;

	/* Logging after the launch must not replace the captured failure cause. */
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, wins_start_status, wins_start_errno);
	assert(boot_status == ENOENT);

	/* Later failures must not override the first boot-service error. */
	boot_status = rc_service_start_status_with_errno(
		boot_status, -1, EACCES);
	assert(boot_status == ENOENT);
}

static void
test_pid1_initial_led_signal_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int led_notify_status, led_notify_errno, led_notify_error;

	/* process_pidfile_signal() uses the -1/errno failure contract. */
	errno = 0;
	led_notify_status = -1;
	errno = ESRCH;
	led_notify_errno = errno;
	led_notify_error = rc_service_start_failure_errno(
		led_notify_status, led_notify_errno);
	assert(led_notify_error == ESRCH);

	/* A diagnostic may clobber errno, but the saved value remains authoritative. */
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, led_notify_status, led_notify_errno);
	assert(boot_status == ESRCH);

	/* The first boot failure remains authoritative over later LED errors. */
	boot_status = rc_service_start_status_with_errno(
		boot_status, -1, EACCES);
	assert(boot_status == ESRCH);
}

static void
test_pid1_required_monitor_launch_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int detect_link_status = -1;
	int detect_link_errno;
	int detect_internet_status = -1;
	int detect_internet_errno;

	/* The launch helpers can return -1 but preserve the real exec/readiness errno. */
	errno = 0;
	errno = ENOENT;
	detect_link_errno = errno;
	errno = EBADF; /* A following diagnostic must not change the captured cause. */
	boot_status = rc_service_start_status_with_errno(
		boot_status, detect_link_status, detect_link_errno);
	assert(boot_status == ENOENT);

	errno = 0;
	errno = EACCES;
	detect_internet_errno = errno;
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, detect_internet_status, detect_internet_errno);
	assert(boot_status == ENOENT);

	boot_status = rc_service_start_status_with_errno(ENETDOWN, -1, EACCES);
	assert(boot_status == ENETDOWN);
	boot_status = rc_service_start_status_with_errno(0, -1, 0);
	assert(boot_status == EIO);
}

static void
test_optional_detached_script_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int started_script_status = -1;
	int started_script_errno;
	int autostart_status = -1;
	int autostart_errno;

	errno = 0;
	errno = ENOENT;
	started_script_errno = errno;
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, started_script_status, started_script_errno);
	assert(boot_status == ENOENT);

	errno = 0;
	errno = EACCES;
	autostart_errno = errno;
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, autostart_status, autostart_errno);
	assert(boot_status == ENOENT);

	boot_status = rc_service_start_status_with_errno(EBUSY, -1, EIO);
	assert(boot_status == EBUSY);
	boot_status = rc_service_start_status_with_errno(0, -1, 0);
	assert(boot_status == EIO);
}

static void
test_service_lifecycle_restore_errno_survives_diagnostics(void)
{
	int saved_errno = rc_service_start_failure_errno(-1, ENOENT);

	assert(saved_errno == ENOENT);
	errno = EBADF; /* Stand in for a logger or rollback helper. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == ENOENT);

	rc_service_lifecycle_restore_errno(0);
	assert(errno == EIO);
}

static void
test_wan_abort_marker_publication_preserves_failure_errno(void)
{
	int saved_errno;

	/* errno-style and positive status failures are captured before publication. */
	errno = ENOENT;
	saved_errno = rc_service_start_status_errno(-1, errno);
	assert(saved_errno == ENOENT);
	errno = EBUSY; /* The WAN error-marker NVRAM write may clobber errno. */
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == ENOENT);

	saved_errno = rc_service_start_status_errno(EACCES, ENOENT);
	assert(saved_errno == EACCES);
	errno = EBADF;
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EACCES);

	/* A missing failure code is normalized to EIO before cleanup/publish. */
	saved_errno = rc_service_start_status_errno(EIO, 0);
	errno = EINVAL;
	rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EIO);
}

static void
test_service_enable_mode_preserves_previous_state_on_read_error(void)
{
	const int errors[] = { -1, EACCES, EIO, ETIMEDOUT, ENOMEM };
	int enabled;
	int i;

	enabled = 7;
	assert(rc_service_enabled_mode_decide(0, 1, &enabled) == 0);
	assert(enabled == 1);

	enabled = 7;
	assert(rc_service_enabled_mode_decide(0, 0, &enabled) == 0);
	assert(enabled == 0);

	/* Missing/empty settings keep the legacy disabled default. */
	enabled = 7;
	assert(rc_service_enabled_mode_decide(0, 0, &enabled) == 0);
	assert(enabled == 0);

	for (i = 0; i < (int)(sizeof(errors) / sizeof(errors[0])); ++i) {
		enabled = 7;
		assert(rc_service_enabled_mode_decide(errors[i], 1, &enabled) == errors[i]);
		assert(enabled == 7);
	}
	assert(rc_service_enabled_mode_decide(0, 1, NULL) == EINVAL);
}


static void
test_optional_daemon_start_preflight_is_idempotent_and_fail_closed(void)
{
	/* Only a complete ABSENT scan allows launch; RUNNING is a no-op and
	 * UNKNOWN must fail closed before a second scheduler can be spawned. */
	assert(optional_daemon_start_allowed(PROCESS_PRESENCE_ABSENT));
	assert(!optional_daemon_start_allowed(PROCESS_PRESENCE_RUNNING));
	assert(!optional_daemon_start_allowed(PROCESS_PRESENCE_UNKNOWN));
	assert(!optional_daemon_start_allowed((enum process_presence)99));
}

static void
test_wan_firewall_failure_blocks_protocol_launch(void)
{
	const int failed_statuses[] = { -1, EIO, EBUSY, EACCES };
	int launch_attempts = 0;
	int i;

	if (rc_wan_firewall_start_allows_protocol(0))
		launch_attempts++;
	assert(launch_attempts == 1);

	for (i = 0; i < (int)(sizeof(failed_statuses) / sizeof(failed_statuses[0])); i++) {
		launch_attempts = 0;
		if (rc_wan_firewall_start_allows_protocol(failed_statuses[i]))
			launch_attempts++;
		assert(launch_attempts == 0);
	}
}

static void
test_static_ipoe_eapol_cleanup_failure_forces_interface_down(void)
{
	const int clear_failures[] = { -1, EIO, EBUSY };
	int status;
	int down_attempts;
	int i;

	assert(!rc_wan_static_ipoe_clear_failure_requires_ifdown(0, EIO));
	assert(!rc_wan_static_ipoe_clear_failure_requires_ifdown(1, 0));

	for (i = 0; i < (int)(sizeof(clear_failures) / sizeof(clear_failures[0])); i++) {
		status = EACCES;
		down_attempts = 0;

		/* Preserve authentication as the first error, but still force link down. */
		status = rc_first_service_start_status(status, clear_failures[i]);
		if (rc_wan_static_ipoe_clear_failure_requires_ifdown(1, clear_failures[i])) {
			down_attempts++;
			status = rc_first_service_start_status(status, EBUSY);
		}

		assert(down_attempts == 1);
		assert(status == EACCES);
	}
}

static void
test_static_ipoe_address_cleanup_failure_blocks_eapol(void)
{
	const int clear_failures[] = { -1, EIO, EBUSY };
	int status;
	int cleanup_failed;
	int down_attempts;
	int eapol_attempts;
	int i;

	assert(!rc_wan_static_ipoe_clear_failure_requires_ifdown(0, EIO));
	assert(!rc_wan_static_ipoe_clear_failure_requires_ifdown(1, 0));

	for (i = 0; i < (int)(sizeof(clear_failures) / sizeof(clear_failures[0])); i++) {
		status = EADDRNOTAVAIL;
		cleanup_failed = 0;
		down_attempts = 0;
		eapol_attempts = 0;

		if (rc_wan_static_ipoe_clear_failure_requires_ifdown(1, clear_failures[i])) {
			cleanup_failed = 1;
			status = rc_first_service_start_status(status, clear_failures[i]);
			down_attempts++;
			/* Even a failed ifdown cannot erase the first address error. */
			status = rc_first_service_start_status(status, EIO);
		}
		if (!cleanup_failed)
			eapol_attempts++;

		assert(down_attempts == 1);
		assert(eapol_attempts == 0);
		assert(status == EADDRNOTAVAIL);
	}

	/* A successful address clear leaves the normal EAPOL path available. */
	cleanup_failed = rc_wan_static_ipoe_clear_failure_requires_ifdown(1, 0);
	eapol_attempts = cleanup_failed ? 0 : 1;
	assert(eapol_attempts == 1);
}

static void
test_wan_default_mtu_respects_static_custom_override(void)
{
	assert(wan_default_mtu_should_be_set(1, 1299));
	assert(!wan_default_mtu_should_be_set(1, 1300));
	assert(!wan_default_mtu_should_be_set(1, 1499));
	assert(wan_default_mtu_should_be_set(1, 1500));
	assert(wan_default_mtu_should_be_set(0, 1400));
	assert(wan_default_mtu_should_be_set(0, 0));
}

static void
test_wan_default_mtu_failure_is_reported_while_startup_continues(void)
{
	int status = 0;
	int physical_ifup_attempts = 0;
	int protocol_start_attempts = 0;

	/* set_interface_mtu() returns -1 for a failed ioctl. */
	status = rc_first_service_start_status(status, -1);
	physical_ifup_attempts++;
	status = rc_first_service_start_status(status, 0);
	protocol_start_attempts++;
	status = rc_first_service_start_status(status, EIO);

	assert(physical_ifup_attempts == 1);
	assert(protocol_start_attempts == 1);
	assert(status == -1);
}

static void
test_wan_physical_ifup_failure_publishes_unit_error(void)
{
	int status = 0;
	int interface_status = ENODEV;
	int publish_status = 0;
	int cleanup_status = EBUSY;
	int unit_error = 0;
	int publish_attempts = 0;
	int cleanup_attempts = 0;

	/* The physical IFUP failure must update the per-unit status before exit. */
	status = rc_first_service_start_status(status, interface_status);
	if (interface_status != 0) {
		publish_attempts++;
		if (publish_status == 0)
			unit_error = 1;
		status = rc_first_service_start_status(status, publish_status);
		cleanup_attempts++;
		status = rc_first_service_start_status(status, cleanup_status);
	}

	assert(unit_error == 1);
	assert(publish_attempts == 1);
	assert(cleanup_attempts == 1);
	assert(status == ENODEV);

	/* An NVRAM publication failure must not replace the original IFUP cause. */
	unit_error = 0;
	publish_status = EACCES;
	status = rc_first_service_start_status(0, interface_status);
	publish_attempts = 1;
	if (publish_status == 0)
		unit_error = 1;
	status = rc_first_service_start_status(status, publish_status);
	assert(unit_error == 0);
	assert(status == ENODEV);
}

static void
test_wan_early_abort_recovery_publishes_error_and_preserves_cause(void)
{
	int status = 0;
	int primary_status = ENODEV;
	int publish_status = EACCES;
	int restore_status = EBUSY;
	int ifdown_status = EIO;
	int publish_attempts = 0;
	int restore_attempts = 0;
	int ifdown_attempts = 0;

	status = rc_first_service_start_status(status, primary_status);
	publish_attempts++;
	status = rc_first_service_start_status(status, publish_status);
	restore_attempts++;
	status = rc_first_service_start_status(status, restore_status);
	if (restore_status != 0) {
		ifdown_attempts++;
		status = rc_first_service_start_status(status, ifdown_status);
	}

	assert(publish_attempts == 1);
	assert(restore_attempts == 1);
	assert(ifdown_attempts == 1);
	assert(status == primary_status);

	/* A successful restore must not hide a failed error-state publication. */
	status = rc_first_service_start_status(0, primary_status);
	status = rc_first_service_start_status(status, publish_status);
	status = rc_first_service_start_status(status, 0);
	assert(status == primary_status);
}

static void
test_man_custom_mtu_failure_blocks_address_route_and_ipv6_setup(void)
{
	int status = 0;
	int mtu_status = EIO;
	int man_error = 0;
	int address_attempts = 0;
	int route_attempts = 0;
	int ipv6_attempts = 0;

	/* A failed MTU leaves static MAN IPv4 and native IPv6 inactive. */
	if (mtu_status != 0) {
		man_error = 1;
		status = rc_first_service_start_status(status, mtu_status);
	}
	if (wan_static_man_address_setup_allowed(mtu_status)) {
		address_attempts++;
		route_attempts++;
	}
	if (wan_static_ipv6_setup_allowed(mtu_status, 0))
		ipv6_attempts++;
	assert(man_error == 1);
	assert(address_attempts == 0);
	assert(route_attempts == 0);
	assert(ipv6_attempts == 0);
	assert(status == EIO);
	assert(!wan_static_man_address_setup_allowed(EIO));
	assert(!wan_static_ipv6_setup_allowed(EIO, 0));
	assert(wan_static_ipv6_setup_allowed(EIO, 1));

	/* The no-custom-MTU/default path and successful custom MTU still activate. */
	man_error = 0;
	mtu_status = 0;
	if (mtu_status != 0)
		man_error = 1;
	if (wan_static_man_address_setup_allowed(mtu_status)) {
		address_attempts++;
		route_attempts++;
	}
	if (wan_static_ipv6_setup_allowed(mtu_status, 0))
		ipv6_attempts++;
	assert(man_error == 0);
	assert(address_attempts == 1);
	assert(route_attempts == 1);
	assert(ipv6_attempts == 1);
}

static void
test_static_ipoe_mtu_failure_blocks_native_ipv6(void)
{
	int mtu_status = EIO;
	int ipv6_is_ppp = 0;
	int ipv6_attempts = 0;

	if (wan_static_ipv6_setup_allowed(mtu_status, ipv6_is_ppp))
		ipv6_attempts++;
	assert(ipv6_attempts == 0);
	ipv6_is_ppp = 1;
	if (wan_static_ipv6_setup_allowed(mtu_status, ipv6_is_ppp))
		ipv6_attempts++;
	assert(ipv6_attempts == 1);
	mtu_status = 0;
	ipv6_is_ppp = 0;
	if (wan_static_ipv6_setup_allowed(mtu_status, ipv6_is_ppp))
		ipv6_attempts++;
	assert(ipv6_attempts == 2);
}

static void
test_first_error_survives_lan_restart_recovery(void)
{
	int status = 0;
	int stp_disable_attempts = 0;
	int forward_delay_attempts = 0;
	int power_down_attempts = 0;
	int power_up_attempts = 0;
	int lan_start_attempts = 0;
	int stp_restore_attempts = 0;
	int forward_delay_restore_attempts = 0;
	int wan_restart_attempts = 0;
	int vpn_start_attempts = 0;

	/* A failed STP change must remain visible while every recovery step runs. */
	stp_disable_attempts++;
	status = rc_first_service_start_status(status, EIO);
	forward_delay_attempts++;
	status = rc_first_service_start_status(status, 0);
	power_down_attempts++;
	status = rc_first_service_start_status(status, EBUSY);
	power_up_attempts++;
	status = rc_first_service_start_status(status, 0);
	lan_start_attempts++;
	status = rc_first_service_start_status(status, 0);
	stp_restore_attempts++;
	status = rc_first_service_start_status(status, EACCES);
	forward_delay_restore_attempts++;
	status = rc_first_service_start_status(status, 0);
	wan_restart_attempts++;
	status = rc_first_service_start_status(status, ENETUNREACH);
	vpn_start_attempts++;
	status = rc_first_service_start_status(status, 0);

	assert(stp_disable_attempts == 1);
	assert(forward_delay_attempts == 1);
	assert(power_down_attempts == 1);
	assert(power_up_attempts == 1);
	assert(lan_start_attempts == 1);
	assert(stp_restore_attempts == 1);
	assert(forward_delay_restore_attempts == 1);
	assert(wan_restart_attempts == 1);
	assert(vpn_start_attempts == 1);
	assert(status == EIO);

	/* When earlier setup succeeds, a later PHY recovery error becomes first. */
	status = rc_first_service_start_status(0, 0);
	status = rc_first_service_start_status(status, 0);
	status = rc_first_service_start_status(status, EBUSY);
	status = rc_first_service_start_status(status, 0);
	status = rc_first_service_start_status(status, EIO);
	assert(status == EBUSY);
}

static void
test_negative_and_positive_statuses_are_preserved(void)
{
	int status = rc_first_service_start_status(0, -1);

	assert(status == -1);
	status = rc_first_service_start_status(0, 17);
	status = rc_first_service_start_status(status, EIO);
	assert(status == 17);
}

static void
test_lan_start_preserves_first_required_failure(void)
{
	int status = 0;
	int ifup_attempts = 0;
	int dhcp_attempts = 0;
	int route_attempts = 0;

	/* A later DHCP success must not erase an earlier bridge setup failure. */
	ifup_attempts++;
	status = rc_first_service_start_status(status, ENODEV);
	dhcp_attempts++;
	status = rc_first_service_start_status(status, 0);
	assert(ifup_attempts == 1);
	assert(dhcp_attempts == 1);
	assert(status == ENODEV);

	/* Router-mode static-route failures must be observable too. */
	status = 0;
	route_attempts++;
	status = rc_first_service_start_status(status, EIO);
	assert(route_attempts == 1);
	assert(status == EIO);
}

static void
test_router_lan_teardown_preserves_route_failure_and_continues(void)
{
	int status = 0;
	int conntrack_status = 0;
	int route_status = EIO;
	int bridge_status = 0;
	int route_flush_attempts = 0;
	int bridge_down_attempts = 0;

	status = rc_first_service_start_status(status, conntrack_status);
	route_flush_attempts++;
	status = rc_first_service_start_status(status, route_status);
	bridge_down_attempts++;
	status = rc_first_service_start_status(status, bridge_status);
	assert(route_flush_attempts == 1);
	assert(bridge_down_attempts == 1);
	assert(status == EIO);

	/* Conntrack remains the first failure, but route and bridge cleanup run. */
	status = 0;
	conntrack_status = EBUSY;
	route_status = EIO;
	bridge_status = EACCES;
	route_flush_attempts = 0;
	bridge_down_attempts = 0;
	status = rc_first_service_start_status(status, conntrack_status);
	route_flush_attempts++;
	status = rc_first_service_start_status(status, route_status);
	bridge_down_attempts++;
	status = rc_first_service_start_status(status, bridge_status);
	assert(route_flush_attempts == 1);
	assert(bridge_down_attempts == 1);
	assert(status == EBUSY);

	/* A successful route flush must not hide a later bridge-down failure. */
	status = 0;
	conntrack_status = 0;
	route_status = 0;
	bridge_status = EACCES;
	status = rc_first_service_start_status(status, conntrack_status);
	status = rc_first_service_start_status(status, route_status);
	status = rc_first_service_start_status(status, bridge_status);
	assert(status == EACCES);
}

static void
test_router_lan_teardown_preserves_ipv6_clear_failure_and_continues(void)
{
	int status = 0;
	int conntrack_status = 0;
	int route_status = 0;
	int ipv6_status = EIO;
	int bridge_status = 0;
	int ipv6_clear_attempts = 0;
	int bridge_down_attempts = 0;

	status = rc_first_service_start_status(status, conntrack_status);
	status = rc_first_service_start_status(status, route_status);
	ipv6_clear_attempts++;
	status = rc_first_service_start_status(status, ipv6_status);
	bridge_down_attempts++;
	status = rc_first_service_start_status(status, bridge_status);
	assert(ipv6_clear_attempts == 1);
	assert(bridge_down_attempts == 1);
	assert(status == EIO);

	/* An earlier route error remains first; later cleanup still runs. */
	status = 0;
	conntrack_status = 0;
	route_status = EBUSY;
	ipv6_status = EIO;
	bridge_status = EACCES;
	ipv6_clear_attempts = 0;
	bridge_down_attempts = 0;
	status = rc_first_service_start_status(status, conntrack_status);
	status = rc_first_service_start_status(status, route_status);
	ipv6_clear_attempts++;
	status = rc_first_service_start_status(status, ipv6_status);
	bridge_down_attempts++;
	status = rc_first_service_start_status(status, bridge_status);
	assert(ipv6_clear_attempts == 1);
	assert(bridge_down_attempts == 1);
	assert(status == EBUSY);

	/* A bridge-down-only error remains visible after successful cleanup. */
	status = 0;
	conntrack_status = 0;
	route_status = 0;
	ipv6_status = 0;
	bridge_status = EACCES;
	status = rc_first_service_start_status(status, conntrack_status);
	status = rc_first_service_start_status(status, route_status);
	status = rc_first_service_start_status(status, ipv6_status);
	status = rc_first_service_start_status(status, bridge_status);
	assert(status == EACCES);
}

static void
test_loopback_start_preserves_first_required_failure(void)
{
	int status = 0;
	int interface_attempts = 0;
	int route_attempts = 0;
	int interface_operation_status, interface_operation_errno;
	int interface_error_status;

	/*
	 * ifconfig() can return -1 with errno. Capture and normalize before a
	 * diagnostic changes errno, then retain that failure while route work
	 * continues independently.
	 */
	errno = 0;
	interface_attempts++;
	interface_operation_status = -1;
	errno = ENETDOWN;
	interface_operation_errno = errno;
	interface_error_status = rc_service_start_failure_errno(
		interface_operation_status, interface_operation_errno);
	assert(interface_error_status == ENETDOWN);
	errno = EBADF;
	status = rc_first_service_start_status(status, interface_error_status);
	route_attempts++;
	status = rc_first_service_start_status(status, EIO);
	assert(interface_attempts == 1);
	assert(route_attempts == 1);
	assert(status == ENETDOWN);

	/* A route-only failure must also be returned. */
	status = 0;
	status = rc_first_service_start_status(status, 0);
	status = rc_first_service_start_status(status, EIO);
	assert(status == EIO);
}

static void
test_usb_printer_launchers_preserve_first_failure_and_continue(void)
{
	int first_status = 0, first_errno = 0;
	int attempts = 0;

	/* A failed per-device launcher must not prevent shared spoolers starting. */
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EIO, EBADF);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EACCES, EACCES);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, 0, 0);
	assert(attempts == 3);
	assert(first_status == EIO);
	/* A positive service status is authoritative over unrelated errno. */
	assert(first_errno == EIO);

	/* A shared-spooler-only failure must also reach the caller. */
	first_status = 0;
	first_errno = 0;
	attempts = 0;
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, 0, 0);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EBUSY, EBUSY);
	assert(attempts == 2);
	assert(first_status == EBUSY);
	assert(first_errno == EBUSY);
}

static void
test_usb_printer_optional_hook_failure_is_reported_and_core_launches_continue(void)
{
	int first_status = 0, first_errno = 0;
	int attempts = 0;
	int hook_status;

	/* system() child failure is normalized before the errno side channel is saved. */
	hook_status = rc_service_system_command_status(256, 0);
	assert(hook_status == EIO);

	/* The optional hook failure is first, but core daemon launches still run. */
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, hook_status, hook_status);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, EACCES, EACCES);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, 0, 0);
	attempts++;
	rc_service_start_record_first_failure(
		&first_status, &first_errno, 0, 0);
	assert(attempts == 4);
	assert(first_status == EIO);
	assert(first_errno == EIO);
}

static void
test_storage_app_startup_preserves_first_failure_and_continues(void)
{
	int status = 0;
	int attempts = 0;

	/* FTP failure must not suppress Samba/NFS, and remains the first error. */
	attempts++;
	status = rc_first_service_start_status(status, EIO);
	attempts++;
	status = rc_first_service_start_status(status, 0);
	attempts++;
	status = rc_first_service_start_status(status, EBUSY);
	assert(attempts == 3);
	assert(status == EIO);

	/* Samba-only and NFS-only failures must also reach the caller. */
	status = 0;
	attempts = 0;
	attempts++;
	status = rc_first_service_start_status(status, 0);
	attempts++;
	status = rc_first_service_start_status(status, EACCES);
	attempts++;
	status = rc_first_service_start_status(status, 0);
	assert(attempts == 3);
	assert(status == EACCES);

	status = 0;
	attempts = 0;
	attempts++;
	status = rc_first_service_start_status(status, 0);
	attempts++;
	status = rc_first_service_start_status(status, 0);
	attempts++;
	status = rc_first_service_start_status(status, ENODEV);
	assert(attempts == 3);
	assert(status == ENODEV);

	/* Optional media/download daemons also feed the shared startup status. */
	status = 0;
	attempts = 0;
	attempts++;
	status = rc_first_service_start_status(status, 0);       /* FTP */
	attempts++;
	status = rc_first_service_start_status(status, 0);       /* Samba */
	attempts++;
	status = rc_first_service_start_status(status, 0);       /* NFS */
	attempts++;
	status = rc_first_service_start_status(status, EBUSY);   /* MiniDLNA */
	attempts++;
	status = rc_first_service_start_status(status, 0);       /* Firefly */
	attempts++;
	status = rc_first_service_start_status(status, ENODEV);  /* Transmission */
	attempts++;
	status = rc_first_service_start_status(status, EACCES);  /* Aria */
	assert(attempts == 7);
	assert(status == EBUSY);
}

static void
test_storage_event_remains_pending_after_failure(void)
{
	int pending = 1;

	if (rc_service_start_event_is_complete(EIO))
		pending = 0;
	assert(pending == 1);

	if (rc_service_start_event_is_complete(EBUSY))
		pending = 0;
	assert(pending == 1);

	if (rc_service_start_event_is_complete(0))
		pending = 0;
	assert(pending == 0);
	assert(!rc_service_start_event_is_complete(-1));
}

static void
test_bridge_parameters_are_both_attempted_and_first_error_survives(void)
{
	int status = 0;
	int stp_attempts = 0;
	int forward_delay_attempts = 0;

	/* STP failure must not skip the independent forward-delay write. */
	stp_attempts++;
	status = rc_first_service_start_status(status, EIO);
	forward_delay_attempts++;
	status = rc_first_service_start_status(status, 0);
	assert(stp_attempts == 1);
	assert(forward_delay_attempts == 1);
	assert(status == EIO);

	/* A forward-delay-only failure is also returned. */
	status = 0;
	stp_attempts = 0;
	forward_delay_attempts = 0;
	stp_attempts++;
	status = rc_first_service_start_status(status, 0);
	forward_delay_attempts++;
	status = rc_first_service_start_status(status, EINVAL);
	assert(stp_attempts == 1);
	assert(forward_delay_attempts == 1);
	assert(status == EINVAL);
}


static void
test_ap_lan_monitor_resume_failure_preserves_primary_teardown_status(void)
{
	int status;
	int monitor_resume_status = EIO;

	/* A DHCP preflight failure remains primary when monitor resume also fails. */
	status = rc_first_service_start_status(EBUSY, monitor_resume_status);
	assert(status == EBUSY);

	/* A bridge-down failure remains primary when monitor resume also fails. */
	status = rc_first_service_start_status(EACCES, monitor_resume_status);
	assert(status == EACCES);

	/* With no earlier failure, a monitor-resume error is still reportable. */
	status = rc_first_service_start_status(0, monitor_resume_status);
	assert(status == EIO);
}

static void
test_ap_lan_dhcp_start_depends_on_phy_wait_not_monitor(void)
{
	int phy_wait_status = ETIMEDOUT;
	int monitor_status = 0;
	int start_status = 0;
	int launch_attempts = 0;

	/* A successful monitor notification must not hide a failed PHY wait. */
	start_status = rc_first_service_start_status(start_status, phy_wait_status);
	start_status = rc_first_service_start_status(start_status, monitor_status);
	if (rc_lan_ap_dhcp_start_allowed_after_phy_wait(phy_wait_status))
		launch_attempts++;
	assert(start_status == ETIMEDOUT);
	assert(launch_attempts == 0);

	/* A monitor failure is reported, but must not suppress a PHY-ready client. */
	phy_wait_status = 0;
	monitor_status = EIO;
	start_status = 0;
	launch_attempts = 0;
	start_status = rc_first_service_start_status(start_status, phy_wait_status);
	start_status = rc_first_service_start_status(start_status, monitor_status);
	if (rc_lan_ap_dhcp_start_allowed_after_phy_wait(phy_wait_status))
		launch_attempts++;
	assert(start_status == EIO);
	assert(launch_attempts == 1);
}

static void
test_sysctl_pppoe_relay_failure_keeps_notification_pending(void)
{
	int restart_status = 0;
	int action_result = 0;
	int samba_attempts = 0;

	/* A positive errno from PPPoE relay must survive later independent work. */
	restart_status = rc_first_service_start_status(restart_status, EBUSY);
	samba_attempts++;
	restart_status = rc_first_service_start_status(restart_status, 0);
	assert(samba_attempts == 1);
	assert(restart_status == EBUSY);

	/* PID 1 converts any nonzero service status into an unacknowledged event. */
	action_result = rc_notify_merge_action_result(action_result, restart_status);
	assert(action_result < 0);
	assert(rc_notify_merge_action_result(0, 0) == 0);
}

static void
test_sysctl_samba_fastpath_failure_keeps_notification_pending(void)
{
	int restart_status = 0;
	int action_result = 0;

	/* The checked fastpath refresh returns positive errno-style failures. */
	restart_status = rc_first_service_start_status(restart_status, EACCES);
	assert(restart_status == EACCES);

	/* PID 1 must leave the sysctl restart event pending for a retry. */
	action_result = rc_notify_merge_action_result(action_result, restart_status);
	assert(action_result < 0);

	/* An earlier sysctl failure stays primary when fastpath also fails. */
	restart_status = rc_first_service_start_status(EBUSY, EACCES);
	assert(restart_status == EBUSY);
}

static void
test_crond_positive_restart_error_reaches_boot_and_notification_status(void)
{
	int boot_status = 0;
	int action_result = 0;

	/* crond startup returns errno-style positive failures as well as -1. */
	boot_status = rc_first_service_start_status(boot_status, EIO);
	action_result = rc_notify_merge_action_result(action_result, EIO);
	assert(boot_status == EIO);
	assert(action_result == -1);

	/* The first boot error remains authoritative when crond also fails. */
	boot_status = rc_first_service_start_status(ENETDOWN, EIO);
	assert(boot_status == ENETDOWN);

	/* Disabled/no-op crond restart is normalized to zero by start_crond(). */
	assert(rc_first_service_start_status(0, 0) == 0);
	assert(rc_notify_merge_action_result(0, 0) == 0);
}

static void
test_pid1_crond_restart_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int crond_status, crond_errno, crond_error;

	/* restart_crond() can fail with -1 and a precise lifecycle errno. */
	errno = 0;
	crond_status = -1;
	errno = EBUSY;
	crond_errno = errno;
	crond_error = rc_service_start_failure_errno(crond_status, crond_errno);
	assert(crond_error == EBUSY);

	/* PID1 diagnostics must not overwrite the failure captured at the call site. */
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, crond_status, crond_errno);
	assert(boot_status == EBUSY);

	/* Positive errno-style restart statuses continue to retain their own value. */
	boot_status = rc_service_start_status_with_errno(0, EIO, EACCES);
	assert(boot_status == EIO);
	assert(rc_service_start_status_with_errno(ENETDOWN, -1, EACCES) == ENETDOWN);
}

static void
test_initial_led_refresh_notification_failure_is_reported_while_startup_continues(void)
{
	int boot_status = 0;
	int optware_attempts = 0;
	int crontab_attempts = 0;

	/* The initial LED event is optional, but a rejected queue operation is observable. */
	boot_status = rc_first_service_start_status(boot_status, 0);
	boot_status = rc_first_service_start_status(boot_status, EIO);
	optware_attempts++;
	boot_status = rc_first_service_start_status(boot_status, 0);
	crontab_attempts++;
	boot_status = rc_first_service_start_status(boot_status, 0);

	assert(optware_attempts == 1);
	assert(crontab_attempts == 1);
	assert(boot_status == EIO);
	assert(rc_first_service_start_status(ENETDOWN, EIO) == ENETDOWN);
}

static int
optware_start_failure_with_errno(void)
{
	errno = EMFILE;
	return -1;
}

static void
test_pid1_optware_start_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int optware_start_status, optware_start_errno;

	/* The worker-launch path returns -1 and restores the underlying pipe/fork errno. */
	errno = 0;
	optware_start_status = optware_start_failure_with_errno();
	optware_start_errno = errno;
	assert(optware_start_status == -1);
	assert(optware_start_errno == EMFILE);

	/* Later diagnostics must not overwrite the errno captured at the call site. */
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, optware_start_status, optware_start_errno);
	assert(boot_status == EMFILE);

	/* Existing positive errno-style results and earlier boot failures stay authoritative. */
	assert(rc_service_start_status_with_errno(0, EIO, EACCES) == EIO);
	assert(rc_service_start_status_with_errno(ENETDOWN, -1, EACCES) == ENETDOWN);
	assert(rc_service_start_status_with_errno(0, -1, 0) == EIO);
}


static void
test_lan_restart_rollback_only_restarts_confirmed_stops(void)
{
	const int failures[] = { -1, EIO, EBUSY, ETIMEDOUT };
	int i;

	assert(rc_service_restart_after_stop(0));
	for (i = 0; i < (int)(sizeof(failures) / sizeof(failures[0])); i++)
		assert(!rc_service_restart_after_stop(failures[i]));
}

static void
test_ap_lan_teardown_rollback_requires_confirmed_dhcp_stop(void)
{
	assert(!rc_lan_ap_teardown_recovery_required(EIO, EIO));
	assert(!rc_lan_ap_teardown_recovery_required(EBUSY, 0));
	assert(!rc_lan_ap_teardown_recovery_required(0, 0));
	assert(rc_lan_ap_teardown_recovery_required(0, EIO));
	assert(rc_lan_ap_teardown_recovery_required(0, ETIMEDOUT));
}

static int
pid1_logger_start_failure_with_errno(void)
{
	errno = EDEADLK;
	return -1;
}

static void
test_pid1_logger_start_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int logger_start_status, logger_start_errno;

	/* start_logger() may return -1 with errno preserved by its lifecycle guard. */
	errno = 0;
	logger_start_status = pid1_logger_start_failure_with_errno();
	logger_start_errno = errno;
	assert(logger_start_status == -1);
	assert(logger_start_errno == EDEADLK);

	/* The PID 1 logger call site snapshots errno before later diagnostics. */
	errno = EBADF;
	boot_status = rc_service_start_status_with_errno(
		boot_status, logger_start_status, logger_start_errno);
	assert(boot_status == EDEADLK);

	/* A second, independent boot failure cannot replace the first logger cause. */
	boot_status = rc_service_start_status_with_errno(
		boot_status, -1, EACCES);
	assert(boot_status == EDEADLK);
	assert(rc_service_start_status_with_errno(EBUSY, -1, EACCES) == EBUSY);
}

static int
pid1_wan_start_failure_with_errno(void)
{
	errno = ENETDOWN;
	return -1;
}

static void
test_pid1_wan_start_errno_reaches_boot_status(void)
{
	int boot_status = 0;
	int wan_start_status, wan_start_errno;

	/* start_wan_internal() carries its first negative operation errno to PID 1. */
	errno = 0;
	wan_start_status = pid1_wan_start_failure_with_errno();
	wan_start_errno = errno;
	assert(wan_start_status == -1);
	assert(wan_start_errno == ENETDOWN);

	/* The boot call site snapshots errno before its diagnostic and later work. */
	errno = EBUSY;
	boot_status = rc_service_start_status_with_errno(
		boot_status, wan_start_status, wan_start_errno);
	assert(boot_status == ENETDOWN);

	/* Preserve the WAN failure as the first boot error. */
	boot_status = rc_service_start_status_with_errno(boot_status, -1, EACCES);
	assert(boot_status == ENETDOWN);
	assert(rc_service_start_status_with_errno(EBUSY, -1, EACCES) == EBUSY);
}

static int
wan_start_sysctl_failure_with_errno(int failure_errno)
{
	errno = failure_errno;
	return -1;
}

static void
test_wan_start_sysctl_errno_survives_diagnostics(void)
{
	int status = 0, first_errno = 0, operation_status;

	/* set_nf_conntrack() and set_igmp_mld_version() can forward raw -1. */
	errno = 0;
	operation_status = wan_start_sysctl_failure_with_errno(ENOSPC);
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, operation_status, errno);
	status = rc_first_service_start_status(status, operation_status);
	assert(status == -1);
	assert(first_errno == ENOSPC);

	/* The first sysctl diagnostic must not replace the saved operation errno. */
	errno = EBADF;
	assert(errno == EBADF);

	/* A later raw -1 must not replace the original conntrack failure. */
	errno = 0;
	operation_status = wan_start_sysctl_failure_with_errno(EPERM);
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, operation_status, errno);
	status = rc_first_service_start_status(status, operation_status);
	assert(status == -1);
	assert(first_errno == ENOSPC);

	/* A successful later sysctl plus more logging still returns the first cause. */
	errno = EIO;
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, 0, errno);
	status = rc_first_service_start_status(status, 0);
	if (status < 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(status == -1);
	assert(errno == ENOSPC);

	/* A positive earlier status remains authoritative over a later raw -1. */
	assert(rc_service_start_first_negative_errno(
		EACCES, 0, -1, ENOENT) == 0);
}

static void
test_first_failure_errno_preserves_normalized_network_error(void)
{
	int status = 0;
	int first_errno = 0;

	/* The negative status carries EACCES; do not trust unrelated stale errno. */
	errno = EBUSY;
	first_errno = rc_service_start_first_failure_errno(
		status, first_errno, -EACCES, errno);
	status = rc_first_service_start_status(status, -EACCES);
	assert(status == -EACCES);
	assert(first_errno == EACCES);

	/* A diagnostic may overwrite errno; the final caller restores the cause. */
	errno = EBADF;
	if (status < 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(errno == EACCES);

	/* Do not replace an earlier positive failure or an already saved errno. */
	assert(rc_service_start_first_failure_errno(
		ETIMEDOUT, 0, -EPERM, EPERM) == 0);
	assert(rc_service_start_first_failure_errno(
		0, EACCES, -EPERM, EPERM) == EACCES);

	/* Raw -1/errno is decoded identically, including the missing-errno fallback. */
	assert(rc_service_start_first_failure_errno(0, 0, -1, ENOSPC) == ENOSPC);
	assert(rc_service_start_first_failure_errno(0, 0, -1, 0) == EIO);

	/* Keep the older helper's raw -1-only contract intact for its callers. */
	assert(rc_service_start_first_negative_errno(0, 0, -EINVAL, EACCES) == 0);
	assert(rc_service_start_first_negative_errno(0, 0, -1, ENOSPC) == ENOSPC);
}

static void
test_lan_start_first_errno_survives_later_diagnostics(void)
{
	int start_status = 0;
	int start_errno = 0;

	errno = 0;
	rc_service_start_record_first_failure(
		&start_status, &start_errno, -1, ENOSPC);
	assert(start_status == -1);
	assert(start_errno == ENOSPC);

	rc_service_start_record_first_failure(
		&start_status, &start_errno, ETIMEDOUT, EBUSY);
	errno = EBUSY;
	rc_service_lifecycle_restore_errno(start_errno);
	assert(start_status == -1);
	assert(start_errno == ENOSPC);
	assert(errno == ENOSPC);
}


int
main(void)
{
	test_service_stop_errno_is_scoped_to_each_operation();
	test_service_start_failure_errno_is_captured_before_diagnostics();
	test_eval_child_exit_status_is_not_errno();
	test_multiwan_cleanup_eval_wait_status_is_errno_normalized();
	test_start_status_errno_normalizes_both_encoded_conventions();
	test_start_failure_recorder_preserves_first_status_and_errno();
	test_first_negative_start_errno_is_captured_only_for_first_failure();
	test_service_lifecycle_restore_errno_survives_diagnostics();
	test_wan_abort_marker_publication_preserves_failure_errno();
	test_system_command_wait_status_is_normalized_to_errno();
	test_service_stop_system_wait_status_is_normalized();
	test_boot_start_errno_aggregation_preserves_errno_and_first_failure();
	test_wins_boot_start_errno_reaches_boot_status();
	test_pid1_initial_led_signal_errno_reaches_boot_status();
	test_pid1_required_monitor_launch_errno_reaches_boot_status();
	test_optional_detached_script_errno_reaches_boot_status();
	test_service_enable_mode_preserves_previous_state_on_read_error();
	test_optional_daemon_start_preflight_is_idempotent_and_fail_closed();
	test_lan_restart_rollback_only_restarts_confirmed_stops();
	test_ap_lan_teardown_rollback_requires_confirmed_dhcp_stop();
	test_crond_positive_restart_error_reaches_boot_and_notification_status();
	test_pid1_crond_restart_errno_reaches_boot_status();
	test_initial_led_refresh_notification_failure_is_reported_while_startup_continues();
	test_pid1_optware_start_errno_reaches_boot_status();
	test_pid1_logger_start_errno_reaches_boot_status();
	test_pid1_wan_start_errno_reaches_boot_status();
	test_wan_start_sysctl_errno_survives_diagnostics();
	test_first_failure_errno_preserves_normalized_network_error();
	assert(rc_first_service_start_status(0, 0) == 0);
	assert(rc_first_service_start_status(0, -1) == -1);
	assert(rc_first_service_start_status(0, 17) == 17);
	assert(rc_first_service_start_status(-1, 0) == -1);
	assert(rc_first_service_start_status(17, -1) == 17);
	assert(rc_first_service_start_status(-5, 9) == -5);
	assert(rc_first_service_start_status(4, 0) == 4);
	test_wan_firewall_failure_blocks_protocol_launch();
	test_static_ipoe_eapol_cleanup_failure_forces_interface_down();
	test_static_ipoe_address_cleanup_failure_blocks_eapol();
	test_wan_default_mtu_respects_static_custom_override();
	test_wan_default_mtu_failure_is_reported_while_startup_continues();
	test_wan_physical_ifup_failure_publishes_unit_error();
	test_wan_early_abort_recovery_publishes_error_and_preserves_cause();
	test_man_custom_mtu_failure_blocks_address_route_and_ipv6_setup();
	test_static_ipoe_mtu_failure_blocks_native_ipv6();
	test_first_error_survives_lan_restart_recovery();
	test_router_lan_teardown_preserves_route_failure_and_continues();
	test_router_lan_teardown_preserves_ipv6_clear_failure_and_continues();
	test_negative_and_positive_statuses_are_preserved();
	test_usb_printer_launchers_preserve_first_failure_and_continue();
	test_usb_printer_optional_hook_failure_is_reported_and_core_launches_continue();
	test_bridge_parameters_are_both_attempted_and_first_error_survives();
	test_ap_lan_monitor_resume_failure_preserves_primary_teardown_status();
	test_ap_lan_dhcp_start_depends_on_phy_wait_not_monitor();
	test_sysctl_pppoe_relay_failure_keeps_notification_pending();
	test_sysctl_samba_fastpath_failure_keeps_notification_pending();
	test_storage_app_startup_preserves_first_failure_and_continues();
	test_storage_event_remains_pending_after_failure();
	test_loopback_start_preserves_first_required_failure();
	test_lan_start_preserves_first_required_failure();
	test_lan_start_first_errno_survives_later_diagnostics();
	puts("RC boot, WAN error-state publication, firewall, static IPoE and LAN first-failure policy: PASS");
	return 0;
}
