#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_nvram_match_policy.h"
#include "sshd_daemon_policy.h"
#include "service_start_status.h"

static void
test_public_stop_errno_is_normalized(void)
{
	assert(rc_service_stop_failure_errno(0, EACCES) == 0);
	assert(rc_service_stop_failure_errno(-1, EACCES) == EACCES);
	assert(rc_service_stop_failure_errno(-1, 0) == EIO);
	/* A positive system() wait status is not itself an errno. */
	assert(rc_service_stop_failure_errno(256, 0) == EIO);
}

static void
test_selected_ssh_binary_preflight_is_required_before_restart(void)
{
	assert(sshd_binary_preflight_status(0, ENOENT, 0, EACCES) == 0);
	assert(sshd_binary_preflight_status(1, 0, 1, 0) == 0);
	assert(sshd_binary_preflight_status(2, 0, 1, 0) == 0);
	assert(sshd_binary_preflight_status(1, ENOENT, 0, 0) == ENOENT);
	assert(sshd_binary_preflight_status(2, EACCES, 0, 0) == EACCES);
	assert(sshd_binary_preflight_status(1, 0, 0, 0) == EACCES);
	assert(sshd_binary_preflight_status(2, 0, 1, EACCES) == EACCES);
	assert(sshd_binary_preflight_status(1, -1, 1, 0) == EIO);
	assert(sshd_binary_preflight_status(2, 0, 1, -1) == EIO);
	assert(sshd_binary_preflight_status(3, 0, 1, 0) == EINVAL);
}

static void test_process_name_selection_follows_enabled_mode(void)
{
	assert(strcmp(sshd_process_name_for_mode(1), "dropbear") == 0);
	assert(strcmp(sshd_process_name_for_mode(2), "sshd") == 0);
	assert(sshd_process_name_for_mode(0) == NULL);
	assert(sshd_process_name_for_mode(3) == NULL);
}

static void test_process_inventory_merges_both_backends_fail_closed(void)
{
	assert(sshd_process_presence_merge(PROCESS_PRESENCE_ABSENT,
					   PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(sshd_process_presence_merge(PROCESS_PRESENCE_RUNNING,
					   PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(sshd_process_presence_merge(PROCESS_PRESENCE_ABSENT,
					   PROCESS_PRESENCE_RUNNING) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(sshd_process_presence_merge(PROCESS_PRESENCE_RUNNING,
					   PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(sshd_process_presence_merge(PROCESS_PRESENCE_ABSENT,
					   PROCESS_PRESENCE_UNKNOWN) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(sshd_process_presence_merge((enum process_presence)9,
					   PROCESS_PRESENCE_ABSENT) ==
	       PROCESS_PRESENCE_UNKNOWN);
}

static void
test_process_inventory_error_preserves_nonretryable_backend_failure(void)
{
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_UNKNOWN, EAGAIN,
					   PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_UNKNOWN, EACCES,
					   PROCESS_PRESENCE_UNKNOWN, EAGAIN) == EACCES);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_UNKNOWN, EAGAIN,
					   PROCESS_PRESENCE_ABSENT, 0) == EAGAIN);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_RUNNING, 0,
					   PROCESS_PRESENCE_UNKNOWN, EAGAIN) == EAGAIN);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_UNKNOWN, 0,
					   PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_UNKNOWN, EAGAIN,
					   (enum process_presence)9, 0) == EIO);
	assert(sshd_process_inventory_error(PROCESS_PRESENCE_ABSENT, 0,
					   PROCESS_PRESENCE_ABSENT, 0) == EIO);
}

static void test_start_is_idempotent_only_for_selected_backend(void)
{
	assert(sshd_start_already_satisfied(1, PROCESS_PRESENCE_RUNNING,
					    PROCESS_PRESENCE_ABSENT));
	assert(sshd_start_already_satisfied(2, PROCESS_PRESENCE_ABSENT,
					    PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_already_satisfied(1, PROCESS_PRESENCE_ABSENT,
					     PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_already_satisfied(2, PROCESS_PRESENCE_RUNNING,
					     PROCESS_PRESENCE_ABSENT));
	assert(!sshd_start_already_satisfied(1, PROCESS_PRESENCE_RUNNING,
					     PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_already_satisfied(2, PROCESS_PRESENCE_UNKNOWN,
					     PROCESS_PRESENCE_RUNNING));
}

static void test_restart_final_snapshot_requires_configured_backend(void)
{
	assert(sshd_restart_mode_postcondition(0, PROCESS_PRESENCE_ABSENT,
					       PROCESS_PRESENCE_ABSENT));
	assert(!sshd_restart_mode_postcondition(0, PROCESS_PRESENCE_RUNNING,
						PROCESS_PRESENCE_ABSENT));
	assert(!sshd_restart_mode_postcondition(0, PROCESS_PRESENCE_ABSENT,
						PROCESS_PRESENCE_RUNNING));
	assert(sshd_restart_mode_postcondition(1, PROCESS_PRESENCE_RUNNING,
					       PROCESS_PRESENCE_ABSENT));
	assert(!sshd_restart_mode_postcondition(1, PROCESS_PRESENCE_ABSENT,
						PROCESS_PRESENCE_RUNNING));
	assert(!sshd_restart_mode_postcondition(1, PROCESS_PRESENCE_RUNNING,
						PROCESS_PRESENCE_RUNNING));
	assert(!sshd_restart_mode_postcondition(1, PROCESS_PRESENCE_UNKNOWN,
						PROCESS_PRESENCE_ABSENT));
	assert(sshd_restart_mode_postcondition(2, PROCESS_PRESENCE_ABSENT,
					       PROCESS_PRESENCE_RUNNING));
	assert(!sshd_restart_mode_postcondition(2, PROCESS_PRESENCE_RUNNING,
						PROCESS_PRESENCE_ABSENT));
	assert(!sshd_restart_mode_postcondition(2, PROCESS_PRESENCE_ABSENT,
						PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_restart_mode_postcondition(3, PROCESS_PRESENCE_ABSENT,
						PROCESS_PRESENCE_ABSENT));
}

static void
test_restart_final_state_failure_triggers_fail_closed_stop(void)
{
	assert(!sshd_restart_final_state_requires_stop(
		0, 1, PROCESS_PRESENCE_ABSENT));
	assert(!sshd_restart_final_state_requires_stop(
		0, 1, PROCESS_PRESENCE_RUNNING));
	assert(sshd_restart_final_state_requires_stop(
		0, 0, PROCESS_PRESENCE_RUNNING));
	assert(sshd_restart_final_state_requires_stop(
		0, 0, PROCESS_PRESENCE_UNKNOWN));
	assert(sshd_restart_final_state_requires_stop(
		0, 1, PROCESS_PRESENCE_UNKNOWN));
	assert(sshd_restart_final_state_requires_stop(
		EIO, 1, PROCESS_PRESENCE_RUNNING));
	assert(sshd_restart_final_state_requires_stop(
		0, 0, (enum process_presence)9));
}

static void test_direct_start_requires_confirmed_absence(void)
{
	assert(sshd_start_allowed(PROCESS_PRESENCE_ABSENT));
	assert(!sshd_start_allowed(PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_allowed(PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_start_allowed((enum process_presence)9));
}

static void test_restart_initial_inventory_gates_name_based_stop(void)
{
	assert(sshd_restart_before_state_allows_stop(PROCESS_PRESENCE_ABSENT));
	assert(sshd_restart_before_state_allows_stop(PROCESS_PRESENCE_RUNNING));
	assert(!sshd_restart_before_state_allows_stop(PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_restart_before_state_allows_stop((enum process_presence)9));

	assert(!sshd_restart_requires_stop(PROCESS_PRESENCE_ABSENT));
	assert(sshd_restart_requires_stop(PROCESS_PRESENCE_RUNNING));
	assert(!sshd_restart_requires_stop(PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_restart_requires_stop((enum process_presence)9));
}

static void test_detached_start_requires_running_child(void)
{
	assert(sshd_start_postcondition(0, PROCESS_PRESENCE_RUNNING) == 0);
	assert(sshd_start_postcondition(0, PROCESS_PRESENCE_ABSENT) == -1);
	assert(sshd_start_postcondition(0, PROCESS_PRESENCE_UNKNOWN) == -1);
	assert(sshd_start_postcondition(0, (enum process_presence)9) == -1);
	assert(sshd_start_postcondition(EACCES, PROCESS_PRESENCE_RUNNING) == EACCES);
}

static void test_stop_error_is_compensated_only_by_confirmed_absence(void)
{
	assert(sshd_start_after_stop_allowed(-1, PROCESS_PRESENCE_ABSENT));
	assert(sshd_start_after_stop_allowed(EPERM, PROCESS_PRESENCE_ABSENT));
	assert(!sshd_start_after_stop_allowed(-1, PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_after_stop_allowed(-1, PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_start_after_stop_allowed(-1, (enum process_presence)9));
}

static void
test_mode_switch_start_requires_confirmed_absence_after_stop(void)
{
	assert(sshd_start_after_stop_allowed(EPERM, PROCESS_PRESENCE_ABSENT));
	assert(sshd_start_after_stop_allowed(-1, PROCESS_PRESENCE_ABSENT));
	assert(!sshd_start_after_stop_allowed(0, PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_after_stop_allowed(EPERM, PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_after_stop_allowed(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_start_after_stop_allowed(EPERM, PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_start_after_stop_allowed(0, (enum process_presence)9));
}

static void test_running_or_unknown_blocks_start(void)
{
	assert(!sshd_start_after_stop_allowed(0, PROCESS_PRESENCE_RUNNING));
	assert(!sshd_start_after_stop_allowed(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_start_after_stop_allowed(0, (enum process_presence)9));
}

static void test_confirmed_absence_allows_start(void)
{
	assert(sshd_start_after_stop_allowed(0, PROCESS_PRESENCE_ABSENT));
}

static void
test_sshd_firewall_config_read_preserves_match_and_backend_errors(void)
{
	int matches = 77;

	assert(firewall_nvram_match_status(1, 0, "1", "1", 0,
					   &matches) == 0);
	assert(matches == 1);
	assert(firewall_nvram_match_status(1, 0, "01", "1", 0,
					   &matches) == 0);
	assert(matches == 0);
	assert(firewall_nvram_match_status(1, 0, " 1", "1", 0,
					   &matches) == 0);
	assert(matches == 0);
	assert(firewall_nvram_match_status(0, 0, NULL, "1", 0,
					   &matches) == 0);
	assert(matches == 0);
	matches = 7;
	assert(firewall_nvram_match_status(-1, EACCES, NULL, "1", 0,
					   &matches) == EACCES);
	assert(matches == 7);
	assert(firewall_nvram_match_status(0, 0, "1", "1", 0,
					   &matches) == EIO);
	assert(matches == 7);
}

static void test_firewall_failure_requires_listener_shutdown(void)
{
	assert(!sshd_firewall_failure_requires_stop(0, PROCESS_PRESENCE_RUNNING));
	assert(!sshd_firewall_failure_requires_stop(0, PROCESS_PRESENCE_UNKNOWN));
	assert(!sshd_firewall_failure_requires_stop(1, PROCESS_PRESENCE_ABSENT));
	assert(sshd_firewall_failure_requires_stop(1, PROCESS_PRESENCE_RUNNING));
	assert(sshd_firewall_failure_requires_stop(-1, PROCESS_PRESENCE_UNKNOWN));
	assert(sshd_firewall_failure_requires_stop(1, (enum process_presence)9));
}

static void
test_failed_start_rollback_reports_unconfirmed_absence(void)
{
	assert(!sshd_failed_start_preserve_running_state(PROCESS_PRESENCE_ABSENT));
	assert(sshd_failed_start_preserve_running_state(PROCESS_PRESENCE_RUNNING));
	assert(sshd_failed_start_preserve_running_state(PROCESS_PRESENCE_UNKNOWN));
	assert(sshd_failed_start_preserve_running_state((enum process_presence)9));
}

static void test_firewall_refresh_policy(void)
{
	assert(!sshd_firewall_refresh_required(PROCESS_PRESENCE_ABSENT,
					       PROCESS_PRESENCE_ABSENT));
	assert(!sshd_firewall_refresh_required(PROCESS_PRESENCE_RUNNING,
					       PROCESS_PRESENCE_RUNNING));
	assert(sshd_firewall_refresh_required(PROCESS_PRESENCE_RUNNING,
					      PROCESS_PRESENCE_ABSENT));
	assert(sshd_firewall_refresh_required(PROCESS_PRESENCE_ABSENT,
					      PROCESS_PRESENCE_RUNNING));
	assert(sshd_firewall_refresh_required(PROCESS_PRESENCE_UNKNOWN,
					      PROCESS_PRESENCE_ABSENT));
	assert(sshd_firewall_refresh_required(PROCESS_PRESENCE_RUNNING,
					      PROCESS_PRESENCE_UNKNOWN));
}


static void test_checked_sshd_enable_mode_read(void)
{
    int mode = 77;

    assert(sshd_nvram_mode_status(1, 0, "1", &mode) == 0);
    assert(mode == 1);
    assert(sshd_nvram_mode_status(1, 0, "2", &mode) == 0);
    assert(mode == 2);
    assert(sshd_nvram_mode_status(1, 0, "0", &mode) == 0);
    assert(mode == 0);
    assert(sshd_nvram_mode_status(0, 0, NULL, &mode) == 0);
    assert(mode == 0);
    assert(sshd_nvram_mode_status(1, 0, "", &mode) == 0);
    assert(mode == 0);
    assert(sshd_nvram_mode_status(1, 0, " 2 \t", &mode) == 0);
    assert(mode == 2);

    mode = 77;
    assert(sshd_nvram_mode_status(-1, EACCES, NULL, &mode) == EACCES);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(-1, 0, NULL, &mode) == EIO);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(0, 0, "1", &mode) == EIO);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(1, 0, NULL, &mode) == EIO);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(2, 0, "1", &mode) == EIO);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(1, 0, "2junk", &mode) == EINVAL);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(1, 0, "9999999999999999999",
                                  &mode) == ERANGE);
    assert(mode == 77);
    assert(sshd_nvram_mode_status(1, 0, "1", NULL) == EINVAL);
}

static void
test_sshd_enable_mode_rejects_unsupported_values(void)
{
	int mode = 77;

	assert(sshd_nvram_mode_status(1, 0, "-1", &mode) == EINVAL);
	assert(mode == 77);
	assert(sshd_nvram_mode_status(1, 0, "3", &mode) == EINVAL);
	assert(mode == 77);
	assert(sshd_nvram_mode_status(1, 0, "-2147483648", &mode) == EINVAL);
	assert(mode == 77);
	assert(sshd_nvram_mode_status(1, 0, "2147483647", &mode) == EINVAL);
	assert(mode == 77);
}

int main(void)
{
	test_public_stop_errno_is_normalized();
	test_checked_sshd_enable_mode_read();
	test_sshd_enable_mode_rejects_unsupported_values();
	test_selected_ssh_binary_preflight_is_required_before_restart();
	test_process_name_selection_follows_enabled_mode();
	test_process_inventory_merges_both_backends_fail_closed();
	test_process_inventory_error_preserves_nonretryable_backend_failure();
	test_start_is_idempotent_only_for_selected_backend();
	test_restart_final_snapshot_requires_configured_backend();
	test_restart_final_state_failure_triggers_fail_closed_stop();
	test_direct_start_requires_confirmed_absence();
	test_restart_initial_inventory_gates_name_based_stop();
	test_detached_start_requires_running_child();
	test_stop_error_is_compensated_only_by_confirmed_absence();
	test_mode_switch_start_requires_confirmed_absence_after_stop();
	test_running_or_unknown_blocks_start();
	test_confirmed_absence_allows_start();
	test_failed_start_rollback_reports_unconfirmed_absence();
	test_firewall_refresh_policy();
	test_sshd_firewall_config_read_preserves_match_and_backend_errors();
	test_firewall_failure_requires_listener_shutdown();
	puts("sshd tri-state stop-before-start and firewall reconciliation policy: PASS");
	return 0;
}
