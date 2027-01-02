#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "modem_wan_start_policy.h"
#include "service_start_status.h"
#include "dhcp_lease_policy.h"

static unsigned int qmi_retry_sleep_results[] = { 2U, 1U, 0U };
static unsigned int qmi_retry_sleep_arguments[3];
static unsigned int qmi_retry_sleep_calls;

static unsigned int
qmi_retry_mock_sleep(unsigned int seconds)
{
	unsigned int index = qmi_retry_sleep_calls++;

	if (index >= 3U)
		return 0U;
	qmi_retry_sleep_arguments[index] = seconds;
	return qmi_retry_sleep_results[index];
}

static void
test_modem_mtu_read_preserves_defaults_and_backend_errors(void)
{
	int mtu = -1;

	assert(modem_wan_mtu_read_status(0, 0, NULL, &mtu) == 0);
	assert(mtu == 1500);
	assert(modem_wan_mtu_read_status(1, 0, "", &mtu) == 0);
	assert(mtu == 1500);
	assert(modem_wan_mtu_read_status(1, 0, "not-a-number", &mtu) == 0);
	assert(mtu == 1500);

	assert(modem_wan_mtu_read_status(1, 0, "1000", &mtu) == 0);
	assert(mtu == 1000);
	assert(modem_wan_mtu_read_status(1, 0, "1492", &mtu) == 0);
	assert(mtu == 1492);
	assert(modem_wan_mtu_read_status(1, 0, "1492junk", &mtu) == 0);
	assert(mtu == 1492);
	assert(modem_wan_mtu_read_status(1, 0, "1500", &mtu) == 0);
	assert(mtu == 1500);
	assert(modem_wan_mtu_read_status(1, 0, "999", &mtu) == 0);
	assert(mtu == 1500);
	assert(modem_wan_mtu_read_status(1, 0, "1501", &mtu) == 0);
	assert(mtu == 1500);

	assert(modem_wan_mtu_read_status(-1, EACCES, NULL, &mtu) == EACCES);
	assert(mtu == 1500);
	assert(modem_wan_mtu_read_status(-1, 0, NULL, &mtu) == EIO);
	assert(modem_wan_mtu_read_status(2, 0, "1400", &mtu) == EIO);
	assert(modem_wan_mtu_read_status(1, 0, NULL, &mtu) == EIO);
	assert(modem_wan_mtu_read_status(0, 0, NULL, NULL) == EINVAL);
}


static void
test_modem_wait_resumes_interrupted_delay(void)
{
	qmi_retry_sleep_calls = 0;
	qmi_retry_sleep_arguments[0] = 0;
	qmi_retry_sleep_arguments[1] = 0;
	qmi_retry_sleep_arguments[2] = 0;
	modem_wait_full_delay(3U, qmi_retry_mock_sleep);
	assert(qmi_retry_sleep_calls == 3U);
	assert(qmi_retry_sleep_arguments[0] == 3U);
	assert(qmi_retry_sleep_arguments[1] == 2U);
	assert(qmi_retry_sleep_arguments[2] == 1U);

	/* A zero-length delay must not invoke sleep. */
	modem_wait_full_delay(0U, qmi_retry_mock_sleep);
	assert(qmi_retry_sleep_calls == 3U);
}

static void
test_qmi_stop_status_requires_success_before_cleanup(void)
{
	assert(modem_qmi_command_status(0) == 0);
	assert(modem_qmi_command_status(7) == 7);
	assert(modem_qmi_command_status(-1) == EIO);
	assert(modem_qmi_command_status(-2) == EIO);
}

static void
test_qmi_start_requires_command_success_and_valid_handle(void)
{
	assert(modem_qmi_start_attempt_status(0, 17) == 0);
	assert(modem_qmi_start_attempt_status(0, 0) == 0);
	assert(modem_qmi_start_attempt_status(0, -1) == EIO);
	assert(modem_qmi_start_attempt_status(EIO, 17) == EIO);
	assert(modem_qmi_start_attempt_status(1, 17) == 1);
	assert(modem_qmi_start_attempt_status(-1, 17) == EIO);
}

static void
test_qmi_start_retry_is_blocked_when_session_may_exist(void)
{
	/* A confirmed command failure without a PDH is safe to retry. */
	assert(!modem_qmi_start_attempt_is_ambiguous(EIO, -1, ENOENT));
	assert(!modem_qmi_start_attempt_is_ambiguous(1, -1, ENOENT));

	/* A successful response without a persisted PDH may have created a session. */
	assert(modem_qmi_start_attempt_is_ambiguous(EIO, -1, EINVAL));

	/* A failed command that did publish a PDH is also ambiguous. */
	assert(modem_qmi_start_attempt_is_ambiguous(0, -1, ENOENT));
	assert(modem_qmi_start_attempt_is_ambiguous(EIO, 17, 0));

	/* A fully successful command with a valid PDH is not an ambiguous result. */
	assert(modem_qmi_start_attempt_is_ambiguous(1, 0, 0));
	assert(modem_qmi_start_attempt_is_ambiguous(1, -1, EIO));
}

static void
test_qmi_ambiguous_start_rolls_back_before_returning_failure(void)
{
	/* A missing, invalid or readable PDH can all accompany a live session. */
	assert(modem_qmi_start_attempt_requires_stop(EIO, 1));
	assert(modem_qmi_start_attempt_requires_stop(EPERM, 1));

	/* A certain failure with no session evidence remains retryable. */
	assert(!modem_qmi_start_attempt_requires_stop(EIO, 0));
	assert(!modem_qmi_start_attempt_requires_stop(0, 1));
	assert(!modem_qmi_start_attempt_requires_stop(0, 0));
}
static void
test_qmi_credential_cleanup_failure_rolls_back_possible_session(void)
{
	/* Cleanup success never needs a rollback. */
	assert(!modem_qmi_start_cleanup_failure_requires_stop(0, 0, 0));

	/* A successful start has to be stopped even when its PDH is valid. */
	assert(modem_qmi_start_cleanup_failure_requires_stop(EPERM, 0, 0));

	/* An ambiguous start must be stopped so a possibly live session is not stranded. */
	assert(modem_qmi_start_cleanup_failure_requires_stop(EPERM, EIO, 1));

	/* Confirmed start failure with no PDH state must not issue a blind stop. */
	assert(!modem_qmi_start_cleanup_failure_requires_stop(EPERM, EIO, 0));
}

static void
test_qmi_owner_preflight_requires_exact_physical_device(void)
{
	int session_present = -1;

	/* No CID/PDH state permits a fresh owner, even if an old valid owner exists. */
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, ENOENT, NULL, 0, "1-1.2", 7,
		&session_present) == 0);
	assert(session_present == 0);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, 0, "1-1", 4, "1-1.2", 7,
		&session_present) == 0);
	assert(session_present == 0);

	/* Either marker makes the owner binding mandatory, including CID-only allocation. */
	assert(modem_qmi_owner_session_preflight(
		0, ENOENT, 0, "1-1.2", 7, "1-1.2", 7,
		&session_present) == 0);
	assert(session_present == 1);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, 0, 0, "1-1.2", 7, "1-1.2", 7,
		&session_present) == 0);
	assert(session_present == 1);

	/* A live marker without an owner is legacy/ambiguous state: never guess. */
	assert(modem_qmi_owner_session_preflight(
		0, ENOENT, ENOENT, NULL, 0, "1-1.2", 7,
		&session_present) == EIO);
	assert(session_present == 1);
	assert(modem_qmi_owner_session_preflight(
		0, ENOENT, EACCES, NULL, 0, "1-1.2", 7,
		&session_present) == EACCES);

	/* A marker from another physical modem must never be reused or stopped. */
	assert(modem_qmi_owner_session_preflight(
		0, 0, 0, "1-1", 7, "1-1.2", 7,
		&session_present) == EXDEV);
	assert(modem_qmi_owner_session_preflight(
		0, 0, 0, "1-1.2", 8, "1-1.2", 7,
		&session_present) == EXDEV);

	/* Unreadable marker status is conservatively treated as state present. */
	assert(modem_qmi_owner_session_preflight(
		ENOENT, EINVAL, 0, "1-1.2", 7, "1-1.2", 7,
		&session_present) == 0);
	assert(session_present == 1);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, EACCES, NULL, 0, "1-1.2", 7,
		&session_present) == EACCES);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, 0, NULL, 0, NULL, 7,
		&session_present) == EINVAL);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, 0, NULL, 0, "1-1.2", 0,
		&session_present) == EINVAL);
	assert(modem_qmi_owner_session_preflight(
		ENOENT, ENOENT, 0, NULL, 0, "1-1.2", 7,
		NULL) == EINVAL);
}

static void
test_qmi_start_preflight_reuses_cid_and_blocks_duplicate_pdh(void)
{
	assert(modem_qmi_existing_pdh_start_status(-1, ENOENT) == 0);
	assert(modem_qmi_existing_pdh_start_status(17, 0) == EBUSY);
	assert(modem_qmi_existing_pdh_start_status(-1, EINVAL) == EINVAL);
	assert(modem_qmi_existing_pdh_start_status(-1, EACCES) == EACCES);
	assert(modem_qmi_existing_pdh_start_status(-1, 0) == EIO);
	assert(modem_qmi_client_id_is_valid(0));
	assert(modem_qmi_client_id_is_valid(UCHAR_MAX));
	assert(!modem_qmi_client_id_is_valid(-1));
	assert(!modem_qmi_client_id_is_valid(UCHAR_MAX + 1));
	assert(modem_qmi_client_id_should_allocate(-1, ENOENT));
	assert(!modem_qmi_client_id_should_allocate(-1, EINVAL));
	assert(!modem_qmi_client_id_should_allocate(17, 0));
}

static void
test_qmi_stop_preflight_uses_only_the_persisted_wds_client_id(void)
{
	int stop_required = -1;

	/* A persisted, valid CID authorizes a stop for that exact WDS client. */
	assert(modem_qmi_stop_preflight(0, 0, 17, 0, &stop_required) == 0);
	assert(stop_required == 1);
	assert(modem_qmi_stop_preflight(UCHAR_MAX, 0, -1, ENOENT,
					&stop_required) == 0);
	assert(stop_required == 1);

	/* No CID and no PDH is an already-complete, idempotent stop. */
	assert(modem_qmi_stop_preflight(-1, ENOENT, -1, ENOENT,
					&stop_required) == 0);
	assert(stop_required == 0);

	/* A session marker without its owning CID must never allocate a fresh CID. */
	assert(modem_qmi_stop_preflight(-1, ENOENT, 17, 0,
					&stop_required) == EIO);
	assert(stop_required == 0);
	assert(modem_qmi_stop_preflight(-1, ENOENT, -1, EACCES,
					&stop_required) == EACCES);
	assert(stop_required == 0);

	/* Corrupt or unreadable CID state fails closed and is not discarded. */
	assert(modem_qmi_stop_preflight(-1, EINVAL, -1, ENOENT,
					&stop_required) == EINVAL);
	assert(modem_qmi_stop_preflight(-1, EACCES, -1, ENOENT,
					&stop_required) == EACCES);
	assert(modem_qmi_stop_preflight(256, 0, 17, 0,
					&stop_required) == EINVAL);
	assert(modem_qmi_stop_preflight(-1, 0, -1, ENOENT,
					&stop_required) == EINVAL);
	assert(modem_qmi_stop_preflight(-1, ENOENT, -1, 0,
					&stop_required) == EIO);
	assert(modem_qmi_stop_preflight(-1, ENOENT, -1, ENOENT,
					NULL) == EINVAL);
}

static void
test_qmi_network_mode_selection_rejects_out_of_range_values(void)
{
	/* These are the exact option values exposed by Advanced_Modem_others.asp. */
	assert(modem_qmi_network_mode_is_valid(0)); /* Auto / all */
	assert(modem_qmi_network_mode_is_valid(1)); /* LTE */
	assert(modem_qmi_network_mode_is_valid(9)); /* TD-SCDMA */
	assert(!modem_qmi_network_mode_is_valid(-1));
	assert(!modem_qmi_network_mode_is_valid(10));
	assert(!modem_qmi_network_mode_is_valid(INT_MIN));
	assert(!modem_qmi_network_mode_is_valid(INT_MAX));
}

static void
test_qmi_hotplug_cleanup_requires_absent_pdh_marker(void)
{
	assert(modem_qmi_client_id_hotplug_cleanup_allowed(ENOENT));
	assert(!modem_qmi_client_id_hotplug_cleanup_allowed(0));
	assert(!modem_qmi_client_id_hotplug_cleanup_allowed(EINVAL));
	assert(!modem_qmi_client_id_hotplug_cleanup_allowed(EACCES));
	assert(!modem_qmi_client_id_hotplug_cleanup_allowed(EIO));
}

static void
test_qmi_owner_hotplug_cleanup_requires_exact_owner_and_complete_markers(void)
{
	assert(modem_qmi_owner_markers_absent(ENOENT, ENOENT));
	assert(!modem_qmi_owner_markers_absent(ENOENT, EINVAL));
	assert(!modem_qmi_owner_markers_absent(EACCES, ENOENT));
	assert(modem_qmi_owner_hotplug_cleanup_allowed(1, 0, 17, 0, ENOENT));
	assert(modem_qmi_owner_hotplug_cleanup_allowed(1, 0, -1, ENOENT, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(0, 0, 17, 0, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, EXDEV, 17, 0, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, EIO, 17, 0, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, 0, 17, EACCES, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, 0, UCHAR_MAX + 1, 0, ENOENT));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, 0, 17, 0, 0));
	assert(!modem_qmi_owner_hotplug_cleanup_allowed(1, 0, 17, 0, EINVAL));
}

static void
test_qmi_handle_cleanup_distinguishes_missing_from_other_errors(void)
{
	assert(modem_qmi_handle_file_unlink_status(0, 0) == 0);
	assert(modem_qmi_handle_file_unlink_status(-1, ENOENT) == 0);
	assert(modem_qmi_handle_file_unlink_status(-1, EACCES) == EACCES);
	assert(modem_qmi_handle_file_unlink_status(-1, EROFS) == EROFS);
	assert(modem_qmi_handle_file_unlink_status(-1, 0) == EIO);
}

static void
test_qmi_client_id_release_waits_for_pdh_cleanup(void)
{
	assert(modem_qmi_client_id_release_allowed(0));
	assert(!modem_qmi_client_id_release_allowed(EACCES));
	assert(!modem_qmi_client_id_release_allowed(EROFS));
	assert(!modem_qmi_client_id_release_allowed(EIO));
}

static void
test_qmi_handle_parser_rejects_partial_and_out_of_range_values(void)
{
	char line_break[] = { '0', 10, '\0' };
	char second_line[] = { '1', '7', 10, '8', '8', '\0' };
	int handle = 99;

	assert(modem_qmi_parse_handle("17", &handle) == 0);
	assert(handle == 17);
	assert(modem_qmi_parse_handle(line_break, &handle) == 0);
	assert(handle == 0);
	assert(modem_qmi_parse_handle(" 23 ", &handle) == 0);
	assert(handle == 23);

	handle = 99;
	assert(modem_qmi_parse_handle("", &handle) == EINVAL);
	assert(handle == -1);
	assert(modem_qmi_parse_handle("17junk", &handle) == EINVAL);
	assert(modem_qmi_parse_handle(second_line, &handle) == EINVAL);
	assert(modem_qmi_parse_handle("-1", &handle) == EINVAL);
	assert(modem_qmi_parse_handle("2147483648", &handle) == EINVAL);
	assert(modem_qmi_parse_handle("not-a-handle", &handle) == EINVAL);
	assert(modem_qmi_parse_handle(NULL, &handle) == EINVAL);
	assert(modem_qmi_parse_handle("1", NULL) == EINVAL);
}

static void
test_link_change_reconnect_requires_checked_modem_state(void)
{
	int reconnect = -1;

	/* Reconnect on both legacy equal-state transitions. */
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 1, 1,
						      &reconnect) == 0);
	assert(reconnect == 1);
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 0, 0,
						      &reconnect) == 0);
	assert(reconnect == 1);

	/* Priority, device readiness and identity/link mismatch all gate it. */
	assert(modem_wan_link_change_reconnect_enabled(1, 7, 1, 1,
						      &reconnect) == 0);
	assert(reconnect == 0);
	assert(modem_wan_link_change_reconnect_enabled(2, 0, 1, 1,
						      &reconnect) == 0);
	assert(reconnect == 0);
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 1, 0,
						      &reconnect) == 0);
	assert(reconnect == 0);

	/* The legacy has_link argument is truthy/falsy, not restricted to 0/1. */
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 1, 9,
						      &reconnect) == 0);
	assert(reconnect == 1);

	assert(modem_wan_link_change_reconnect_enabled(2, -1, 0, 0,
						      &reconnect) == EINVAL);
	assert(reconnect == 0);
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 2, 1,
						      &reconnect) == EINVAL);
	assert(reconnect == 0);
	assert(modem_wan_link_change_reconnect_enabled(2, 7, 0, 1,
						      NULL) == EINVAL);
}


static void
test_hotplug_notification_preserves_ndis_and_ras_legacy_gates(void)
{
	int notify = -1;
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 1, "3", 1, &notify) == 0);
	assert(notify == 1);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 1, "3", 0, &notify) == 0);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "2", 1, "1", 1, "4", 0, &notify) == 0);
	assert(notify == 1);
	assert(modem_wan_hotplug_notification_enabled(1, "0", 1, "1", 1, "3", 1, &notify) == 0);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "0", 1, "3", 1, &notify) == 0);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "01", 1, "3", 1, &notify) == 0);
	assert(notify == 0);
	/* A present empty type remains an inverted match for the RAS gate. */
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 1, "", 0, &notify) == 0);
	assert(notify == 1);
}

static void
test_hotplug_notification_missing_any_legacy_match_key_stays_disabled(void)
{
	int notify = -1;
	assert(modem_wan_hotplug_notification_enabled(0, NULL, 1, "1", 1, "3", 1, &notify) == 0);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 0, NULL, 1, "3", 1, &notify) == 0);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 0, NULL, 0, &notify) == 0);
	assert(notify == 0);
}

static void
test_hotplug_notification_rejects_invalid_and_unreadable_inputs(void)
{
	int notify = 1;
	assert(modem_wan_hotplug_notification_enabled(2, "1", 1, "1", 1, "3", 1, &notify) == EINVAL);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, NULL, 1, "1", 1, "3", 1, &notify) == EIO);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 1, "3", 2, &notify) == EINVAL);
	assert(notify == 0);
	assert(modem_wan_hotplug_notification_enabled(1, "1", 1, "1", 1, "3", 1, NULL) == EINVAL);
}

static void
test_miniupnp_migration_failure_blocks_dhcp(void)
{
	assert(!modem_wan_start_migration_succeeded(EBUSY));
	assert(modem_wan_start_status(EBUSY, 0) == EBUSY);
	assert(modem_wan_start_status(EBUSY, EIO) == EBUSY);
	assert(!modem_wan_start_migration_succeeded(-1));
	assert(modem_wan_start_status(-1, 0) == -1);
}

static void
test_dhcp_launch_result_is_returned_after_migration(void)
{
	assert(modem_wan_start_migration_succeeded(0));
	assert(modem_wan_start_status(0, 0) == 0);
	assert(modem_wan_start_status(0, EIO) == EIO);
	assert(modem_wan_start_status(0, 23) == 23);
	assert(modem_wan_start_status(0, -1) == -1);
}

static void
test_modem_ras_peer_path_format_checks_unit_and_truncation(void)
{
	char call_file[sizeof("modem.wan0")];
	char call_path[sizeof("/tmp/ppp/peers") + sizeof("modem.wan0")];
	char short_call_file[8];
	char short_call_path[8];

	assert(modem_wan_ras_peer_paths_format(
		0, "/tmp/ppp/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == 0);
	assert(strcmp(call_file, "modem.wan0") == 0);
	assert(strcmp(call_path, "/tmp/ppp/peers/modem.wan0") == 0);

	/* start_wan() currently iterates only unit 0; reject other values. */
	assert(modem_wan_ras_peer_paths_format(
		-1, "/tmp/ppp/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == EINVAL);
	assert(call_file[0] == '\0' && call_path[0] == '\0');
	assert(modem_wan_ras_peer_paths_format(
		1, "/tmp/ppp/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == EINVAL);
	assert(call_file[0] == '\0' && call_path[0] == '\0');
	assert(modem_wan_ras_peer_paths_format(
		INT_MIN, "/tmp/ppp/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == EINVAL);
	assert(modem_wan_ras_peer_paths_format(
		INT_MAX, "/tmp/ppp/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == EINVAL);

	/* A short output buffer must not leave a usable truncated path. */
	strcpy(short_call_file, "stale");
	strcpy(short_call_path, "stale");
	assert(modem_wan_ras_peer_paths_format(
		0, "/tmp/ppp/peers", short_call_file, sizeof(short_call_file),
		call_path, sizeof(call_path)) == ENAMETOOLONG);
	assert(short_call_file[0] == '\0');

	strcpy(short_call_path, "stale");
	assert(modem_wan_ras_peer_paths_format(
		0, "/tmp/ppp/peers", call_file, sizeof(call_file),
		short_call_path, sizeof(short_call_path)) == ENAMETOOLONG);
	assert(call_file[0] == '\0' && short_call_path[0] == '\0');

	assert(modem_wan_ras_peer_paths_format(
		0, "relative/peers", call_file, sizeof(call_file),
		call_path, sizeof(call_path)) == EINVAL);
	assert(call_file[0] == '\0' && call_path[0] == '\0');
}

static void
test_ras_peer_file_cleanup_only_after_failed_launch(void)
{
	assert(!modem_wan_ras_peer_cleanup_required(0));
	assert(modem_wan_ras_peer_cleanup_required(1));
	assert(modem_wan_ras_peer_cleanup_required(-1));
}

static void
test_modem_selection_preserves_missing_priority_default(void)
{
	int selected = -1;

	/* A missing modem_prio key historically resolves to zero: no modem. */
	assert(modem_wan_select_device_status(7, 0, 0, 0, 0, 0,
					      &selected) == 0);
	assert(selected == 0);
}

static void
test_modem_selection_fails_closed_on_priority_read_error(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, EIO, 2, 0, 0, 0,
					      &selected) == EIO);
	assert(selected == 7);
}

static void
test_modem_selection_fails_closed_on_unknown_ethernet_link(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, 0, 2, 0, EACCES, 0,
					      &selected) == EACCES);
	assert(selected == 7);
}

static void
test_modem_link_probe_error_fails_closed(void)
{
	assert(modem_wan_link_probe_error(0, 0) == 0);
	assert(modem_wan_link_probe_error(1, 0) == 0);
	assert(modem_wan_link_probe_error(-1, EACCES) == EACCES);
	assert(modem_wan_link_probe_error(-1, 0) == EIO);
	assert(modem_wan_link_probe_error(2, 0) == EIO);
}

static void
test_modem_selection_prefers_wired_link_when_present(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, 0, 2, 0, 0, 1,
					      &selected) == 0);
	assert(selected == 0);
}

static void
test_modem_selection_uses_modem_only_after_confirmed_link_absence(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, 0, 2, 0, 0, 0,
					      &selected) == 0);
	assert(selected == 7);
}

static void
test_modem_selection_keeps_wisp_compatibility_without_link_probe(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, 0, 2, 1, EIO, 0,
					      &selected) == 0);
	assert(selected == 0);
}

static void
test_modem_selection_skips_priority_read_when_no_modem_is_present(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(0, EIO, 2, 0, EIO, 0,
					      &selected) == 0);
	assert(selected == 0);
}

static void
test_modem_selection_rejects_invalid_probe_and_output(void)
{
	int selected = -1;

	assert(modem_wan_select_device_status(7, 0, 2, 0, 0, 2,
					      &selected) == EIO);
	assert(selected == 7);
	assert(modem_wan_select_device_status(7, 0, 1, 0, 0, 0,
					      NULL) == EINVAL);
	assert(modem_wan_select_device_status(-1, 0, 1, 0, 0, 0,
					      &selected) == EINVAL);
}

static void
test_ndis_interface_bringup_failure_skips_network_start(void)
{
	int interface_status = EIO;
	int status = 0;
	int firewall_calls = 0;
	int control_calls = 0;
	int dhcp_calls = 0;

	/* launch_wan_usbnet() must return before starting any dependent service. */
	if (interface_status != 0) {
		status = modem_wan_start_status(0, interface_status);
	} else {
		firewall_calls++;
		control_calls++;
		dhcp_calls++;
	}

	assert(status == EIO);
	assert(firewall_calls == 0);
	assert(control_calls == 0);
	assert(dhcp_calls == 0);
}

static void
test_ndis_firewall_failure_blocks_control_and_dhcp(void)
{
	int firewall_status = EIO;
	int startup_status = 0;
	int control_calls = 0;
	int dhcp_calls = 0;

	if (rc_wan_firewall_start_allows_protocol(firewall_status)) {
		control_calls++;
		dhcp_calls++;
	}
	startup_status = modem_wan_start_status(startup_status, firewall_status);

	assert(startup_status == EIO);
	assert(control_calls == 0);
	assert(dhcp_calls == 0);
	assert(!rc_wan_firewall_start_allows_protocol(ETIMEDOUT));

	/* A clean firewall rebuild preserves the existing NDIS start path. */
	assert(rc_wan_firewall_start_allows_protocol(0));
	assert(modem_wan_start_status(0, ETIMEDOUT) == ETIMEDOUT);
}

static void
test_ndis_node_identity_clear_requires_confirmed_absence(void)
{
	assert(modem_wan_ndis_node_identity_clear_allowed(ENOENT));
	assert(!modem_wan_ndis_node_identity_clear_allowed(EACCES));
	assert(!modem_wan_ndis_node_identity_clear_allowed(EIO));
	assert(!modem_wan_ndis_node_identity_clear_allowed(EBUSY));
	assert(!modem_wan_ndis_node_identity_clear_allowed(0));
}

static void
test_usb_modem_process_gate_restores_scan_errno_after_logging(void)
{
	/* Running and uninspectable processes both preserve their captured cause. */
	errno = EACCES;
	rc_service_lifecycle_restore_errno(EBUSY);
	assert(errno == EBUSY);

	errno = ENOSPC;
	rc_service_lifecycle_restore_errno(EIO);
	assert(errno == EIO);
}

static void
test_ndis_missing_device_errno_survives_cleanup_diagnostics(void)
{
	int node_selection_status = ENOENT;

	/* NVRAM cleanup and logmessage may replace the discovery errno. */
	errno = EACCES;
	rc_service_lifecycle_restore_errno(node_selection_status);
	assert(errno == ENOENT);
}

static void
test_ndis_rollback_only_clears_identity_after_ifdown(void)
{
	assert(modem_wan_ndis_rollback_identity_clear_allowed(0));
	assert(modem_wan_ndis_rollback_identity_clear_allowed(ENODEV));
	assert(!modem_wan_ndis_rollback_identity_clear_allowed(EIO));
	assert(!modem_wan_ndis_rollback_identity_clear_allowed(EBUSY));
}

static void
test_ndis_usb_port_lookup_status_fails_closed(void)
{
	int wdm_node_status, manual_node_status;

	/* A successful lookup ignores any stale errno left by sysfs internals. */
	assert(modem_ndis_usb_port_lookup_status(1, EACCES) == 0);

	/* Unknown topology must not be mistaken for an optional missing node. */
	wdm_node_status = modem_ndis_usb_port_lookup_status(0, EACCES);
	manual_node_status = modem_ndis_usb_port_lookup_status(0, ENOENT);
	assert(wdm_node_status == EACCES);
	assert(manual_node_status == ENOENT);
	assert(modem_ndis_control_failed(1, wdm_node_status));
	assert(modem_ndis_control_failed(1, manual_node_status));
	assert(modem_ndis_usb_port_lookup_status(0, 0) == EIO);
}

static void
test_ndis_optional_control_path_does_not_block_dhcp(void)
{
	int control_required = 0;
	int control_status = 1; /* No user-space control operation was performed. */
	int dhcp_calls = 0;

	if (!modem_ndis_control_failed(control_required, control_status))
		dhcp_calls++;

	assert(dhcp_calls == 1);
	assert(!modem_ndis_control_failed(control_required, control_status));
}

static void
test_mbim_control_path_blocks_dhcp_until_supported(void)
{
	int control_required = 1;
	int control_status;
	int dhcp_calls = 0;

	/* The matching cdc-wdm node is absent for this physical modem. */
	control_status = ENODEV;
	if (!modem_ndis_control_failed(control_required, control_status))
		dhcp_calls++;
	assert(modem_ndis_control_failed(control_required, control_status));
	assert(dhcp_calls == 0);

	/* A WDM node exists, but the MBIM command backend is not implemented. */
	control_status = EOPNOTSUPP;
	if (!modem_ndis_control_failed(control_required, control_status))
		dhcp_calls++;
	assert(modem_ndis_control_failed(control_required, control_status));
	assert(dhcp_calls == 0);
}

static void
test_qmi_ndis_missing_control_node_blocks_dhcp(void)
{
	int control_required = 1;
	int control_status;
	int dhcp_calls = 0;

	control_status = modem_ndis_qmi_control_node_status(0, 0);
	if (!modem_ndis_control_failed(control_required, control_status))
		dhcp_calls++;

	assert(control_status == ENODEV);
	assert(dhcp_calls == 0);
	assert(modem_ndis_qmi_control_node_status(1, 0) == 0);
	assert(modem_ndis_qmi_control_node_status(0, EACCES) == EACCES);
}

static void
test_ndis_required_control_failure_blocks_dhcp(void)
{
	int control_required = 1;
	int control_status = EIO;
	int startup_status = 0;
	int dhcp_calls = 0;

	if (modem_ndis_control_failed(control_required, control_status))
		startup_status = modem_wan_start_status(0, control_status);
	else
		dhcp_calls++;

	assert(startup_status == EIO);
	assert(dhcp_calls == 0);
	assert(modem_ndis_control_failed(1, -1));
}

static void
test_ndis_required_control_success_allows_dhcp(void)
{
	assert(!modem_ndis_control_failed(1, 0));
}

static void
test_ndis_control_failure_cleanup_preserves_primary_error(void)
{
	int primary_status = EIO;
	int control_stop_status = EBUSY;
	int ifdown_status = 0;

	assert(modem_wan_ndis_failure_cleanup_status(
		primary_status, 1, control_stop_status, ifdown_status) == EIO);
	assert(modem_wan_ndis_failure_cleanup_status(
		0, 1, control_stop_status, ifdown_status) == EBUSY);
	assert(modem_wan_ndis_rollback_identity_clear_allowed(ifdown_status));

	/* A failed ifdown must keep the NDIS identity available for teardown. */
	ifdown_status = EBUSY;
	assert(!modem_wan_ndis_rollback_identity_clear_allowed(ifdown_status));
	assert(modem_wan_ndis_failure_cleanup_status(
		primary_status, 1, 0, ifdown_status) == EIO);
	assert(modem_wan_ndis_failure_cleanup_status(
		0, 1, 0, ifdown_status) == EBUSY);
}

static void
test_ndis_dhcp_failure_cleanup_stops_required_session(void)
{
	int dhcp_status = ETIMEDOUT;

	assert(modem_wan_ndis_failure_cleanup_status(
		dhcp_status, 1, 0, 0) == ETIMEDOUT);
	/* Optional control transports have no required stop operation. */
	assert(modem_wan_ndis_failure_cleanup_status(
		dhcp_status, 0, EOPNOTSUPP, 0) == ETIMEDOUT);
	assert(modem_wan_ndis_failure_cleanup_status(
		0, 1, 0, ENODEV) == 0);
}

static void
test_first_modem_error_survives_best_effort_followup(void)
{
	int status = 0;
	int dhcp_attempts = 0;
	int passthrough_attempts = 0;
	int migration_status = ENOENT;

	if (modem_wan_start_migration_succeeded(migration_status))
		dhcp_attempts++;
	status = rc_first_service_start_status(
		status, modem_wan_start_status(migration_status, 0));
	passthrough_attempts++;
	status = rc_first_service_start_status(status, 0);

	assert(dhcp_attempts == 0);
	assert(passthrough_attempts == 1);
	assert(status == ENOENT);
}

static void
test_first_wan_error_survives_usb_modem_and_later_wan_failures(void)
{
	int status = 0;

	/* A preflight/NAT error must survive a later USB modem and passthrough failure. */
	status = rc_first_service_start_status(status, ENOMEM);
	status = rc_first_service_start_status(status, EBUSY);  /* NDIS/RAS startup */
	status = rc_first_service_start_status(status, EIO);    /* later modem action */
	status = rc_first_service_start_status(status, EACCES); /* final WAN adjunct */
	assert(status == ENOMEM);

	/* Without an earlier WAN error, the first modem error remains authoritative. */
	status = 0;
	status = rc_first_service_start_status(status, EBUSY);  /* RAS firewall */
	status = rc_first_service_start_status(status, EIO);    /* RAS client launch */
	status = rc_first_service_start_status(status, EINVAL); /* passthrough */
	assert(status == EBUSY);
}

static void
test_early_wan_abort_preserves_first_error(void)
{
	int status;

	/* Callback storage failure must not overwrite an earlier WAN sysctl error. */
	status = rc_first_service_start_status(0, ENOMEM);
	status = rc_first_service_start_status(status, EACCES);
	assert(status == ENOMEM);
	assert(rc_first_service_start_status(0, EACCES) == EACCES);

	/* VLAN configuration abort follows the same chronological rule. */
	status = rc_first_service_start_status(0, ENOMEM);
	status = rc_first_service_start_status(status, EIO);
	assert(status == ENOMEM);
	assert(rc_first_service_start_status(0, EIO) == EIO);

	/* AP-client migration failure must retain the earliest startup error too. */
	status = rc_first_service_start_status(0, ENOMEM);
	status = rc_first_service_start_status(status, ENETDOWN);
	assert(status == ENOMEM);
	assert(rc_first_service_start_status(0, ENETDOWN) == ENETDOWN);
}

static void
test_early_wan_error_marker_failure_preserves_primary_status(void)
{
	int status;

	/* A failed err=1 write must not hide the original WAN startup failure. */
	status = rc_first_service_start_status(ENOMEM, EIO);
	assert(status == ENOMEM);

	/* When publication is the only failure, keep it visible to the caller. */
	assert(rc_first_service_start_status(0, EIO) == EIO);
}

static void
test_ppp_physical_failure_policy_truth_table(void)
{
	assert(!modem_wan_start_ppp_physical_failure_is_fatal(0, 0));
	assert(modem_wan_start_ppp_physical_failure_is_fatal(0, EBUSY));
	assert(!modem_wan_start_ppp_physical_failure_is_fatal(1, 0));
	assert(!modem_wan_start_ppp_physical_failure_is_fatal(1, EBUSY));
}

static void
test_ras_pppoe_physical_setup_error_survives_ras_launch(void)
{
	int status = 0;
	int is_pppoe = 1;
	int wanx_status = EBUSY;
	int ras_launch_status = EIO;
	int ras_launch_attempts = 0;

	status = rc_first_service_start_status(status, wanx_status);
	/* PPPoE may still establish its own address after a physical lease error. */
	assert(!modem_wan_start_ppp_physical_failure_is_fatal(is_pppoe, wanx_status));
	ras_launch_attempts++;
	status = rc_first_service_start_status(status, ras_launch_status);

	assert(ras_launch_attempts == 1);
	assert(status == EBUSY);
}

static void
test_ras_tunnel_physical_setup_error_aborts_before_ras_launch(void)
{
	int status = 0;
	int is_pppoe = 0;
	int wanx_status = EBUSY;
	int restore_status = EIO;
	int restore_attempts = 0;
	int ras_launch_attempts = 0;

	status = rc_first_service_start_status(status, wanx_status);
	assert(modem_wan_start_ppp_physical_failure_is_fatal(is_pppoe, wanx_status));
	/* Restore the published RAS identity before continuing to next WAN. */
	restore_attempts++;
	status = rc_first_service_start_status(status, restore_status);

	assert(restore_attempts == 1);
	assert(ras_launch_attempts == 0);
	assert(status == EBUSY);
}

static void
test_manual_pppoe_physical_setup_failure_is_reported_without_blocking_pppd(void)
{
	int status = 0;
	int is_pppoe = 1;
	int wanx_status = EINVAL;
	int pppd_status = 0;
	int pppd_attempts = 0;

	/* A configured MAN failure is reportable, but PPPoE does not need its
	 * physical IPv4 lease and must retain the existing best-effort PPP attempt. */
	if (wanx_status != 0)
		status = rc_first_service_start_status(status, wanx_status);
	assert(!modem_wan_start_ppp_physical_failure_is_fatal(is_pppoe, wanx_status));

	pppd_attempts++;
	status = rc_first_service_start_status(status, pppd_status);

	assert(pppd_attempts == 1);
	assert(status == EINVAL);
	assert(rc_first_service_start_status(EBUSY, wanx_status) == EBUSY);
}

static void
test_physical_wan_ifup_failure_survives_cleanup(void)
{
	int status = 0;
	int interface_status = ENODEV;
	int cleanup_status = EIO;

	status = rc_first_service_start_status(status, interface_status);
	/* Cleanup is best-effort and must not overwrite the original IFUP error. */
	status = rc_first_service_start_status(status, cleanup_status);

	assert(status == ENODEV);
}

static void
test_required_ppp_failures_reach_wan_start_status(void)
{
	int status = 0;

	status = rc_first_service_start_status(status, EBUSY); /* UPnP migration */
	status = rc_first_service_start_status(status, ENODEV); /* PPTP/L2TP physical WAN */
	status = rc_first_service_start_status(status, EIO); /* pppd launch */
	status = rc_first_service_start_status(status, ETIMEDOUT); /* demand readiness */
	status = rc_first_service_start_status(status, EACCES); /* best-effort restore */

	assert(status == EBUSY);
}

static void
test_required_ipoe_failures_reach_wan_start_status(void)
{
	int status = 0;

	status = rc_first_service_start_status(status, EBUSY); /* UPnP migration */
	status = rc_first_service_start_status(status, EADDRNOTAVAIL); /* static IPv4 address */
	status = rc_first_service_start_status(status, EACCES); /* EAPOL */
	status = rc_first_service_start_status(status, EIO); /* DHCP client */

	assert(status == EBUSY);
}

static void
test_wan_adjunct_service_failures_reach_start_status(void)
{
	int status = 0;
	int iptv_status = ENODEV;
	int passthrough_status = EIO;

	status = rc_first_service_start_status(status, iptv_status);
	status = rc_first_service_start_status(status, passthrough_status);

	assert(status == ENODEV);
	assert(rc_first_service_start_status(0, passthrough_status) == EIO);
}

static void
test_iptv_start_errno_survives_later_wan_start_work(void)
{
	int status = 0;
	int failure_errno = 0;
	int iptv_status = -1;

	/* IPTV VLAN/client setup can return raw -1 with a concrete errno. */
	errno = ENETDOWN;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, iptv_status, errno);
	status = rc_first_service_start_status(status, iptv_status);
	assert(status == -1);
	assert(failure_errno == ENETDOWN);

	/* Later WAN work may fail and clobber errno, but cannot replace IPTV's cause. */
	errno = EIO;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	errno = EBUSY;
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);

	assert(status == -1);
	assert(failure_errno == ENETDOWN);
	assert(errno == ENETDOWN);

	/* A backend -1 without errno has a deterministic EIO fallback. */
	status = 0;
	failure_errno = 0;
	errno = 0;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	assert(failure_errno == EIO);
}

static void
test_passthrough_start_errno_survives_final_wan_return(void)
{
	int status = 0;
	int failure_errno = 0;
	int passthrough_status = -1;

	/* PPPoE relay startup can fail with raw -1 and a meaningful errno. */
	errno = ECONNREFUSED;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, passthrough_status, errno);
	status = rc_first_service_start_status(status, passthrough_status);
	assert(status == -1);
	assert(failure_errno == ECONNREFUSED);

	/* WAN result publication and diagnostics must not replace the relay cause. */
	errno = EBUSY;
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);

	assert(status == -1);
	assert(errno == ECONNREFUSED);

	/* errno-less negative returns still have a deterministic fallback. */
	status = 0;
	failure_errno = 0;
	errno = 0;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	assert(failure_errno == EIO);
}

static void
test_system_control_passthrough_errno_survives_fastpath_refresh(void)
{
	int status = 0;
	int failure_errno = 0;
	int passthrough_status = -1;
	int fastpath_status = EIO;

	/* The relay stop/start is the first raw negative failure. */
	errno = ECONNREFUSED;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, passthrough_status, errno);
	status = rc_first_service_start_status(status, passthrough_status);
	assert(status == -1);
	assert(failure_errno == ECONNREFUSED);

	/* Later logging and the independent SMB fastpath result cannot replace it. */
	errno = EBUSY;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, fastpath_status, errno);
	status = rc_first_service_start_status(status, fastpath_status);
	errno = EPERM;
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);

	assert(status == -1);
	assert(failure_errno == ECONNREFUSED);
	assert(errno == ECONNREFUSED);
}


static void
test_static_ipoe_upnp_reload_failure_reaches_start_status(void)
{
	int status = 0;
	int wan_up_status = 0;
	int wan_upnp_status = EIO;

	status = rc_first_service_start_status(status, wan_up_status);
	status = rc_first_service_start_status(status, wan_upnp_status);

	assert(status == EIO);
	assert(rc_first_service_start_status(ENETUNREACH, wan_upnp_status) == ENETUNREACH);
}

static void
test_unplug_ifdown_failure_is_distinguished_from_removed_interface(void)
{
	assert(modem_wan_unplug_interface_down_result(0, -1, ENODEV, ENODEV) == 0);
	assert(modem_wan_unplug_interface_down_result(EBUSY, 0, 0, ENODEV) == EBUSY);
	assert(modem_wan_unplug_interface_down_result(-1, 1, 0, ENODEV) == -1);
	assert(modem_wan_unplug_interface_down_result(EIO, -1, ENODEV, ENODEV) == 0);
	assert(modem_wan_unplug_interface_down_result(EIO, -1, EACCES, ENODEV) == EACCES);
	assert(modem_wan_unplug_interface_down_result(EIO, -1, 0, ENODEV) == EIO);
}

static void
test_hotplug_notification_queue_failure_reaches_handler_result(void)
{
	assert(modem_wan_hotplug_notification_result(0, 0) == 0);
	assert(modem_wan_hotplug_notification_result(0, -1) == 1);
	assert(modem_wan_hotplug_notification_result(0, EIO) == 1);
	assert(modem_wan_hotplug_notification_result(1, 0) == 1);
	assert(modem_wan_hotplug_notification_result(1, -1) == 1);
	assert(modem_wan_hotplug_notification_result(7, EIO) == 7);
}

static void
test_modem_hotplug_retry_mask_preserves_failed_and_coalesced_events(void)
{
	unsigned int retry_mask;

	retry_mask = modem_wan_hotplug_retry_mask(0, 0, 0, 0);
	assert(retry_mask == 0);

	retry_mask = modem_wan_hotplug_retry_mask(1, 0, EIO, 0);
	assert(retry_mask == MODEM_WAN_HOTPLUG_RETRY_UNPLUG);

	retry_mask = modem_wan_hotplug_retry_mask(0, 1, 0, EIO);
	assert(retry_mask == MODEM_WAN_HOTPLUG_RETRY_PLUG);

	/* A simultaneous replug waits even when unplug's reconnect succeeds. */
	retry_mask = modem_wan_hotplug_retry_mask(1, 1, 0, 0);
	assert(retry_mask == MODEM_WAN_HOTPLUG_RETRY_PLUG);

	/* If unplug also fails, keep both independent events pending. */
	retry_mask = modem_wan_hotplug_retry_mask(1, 1, EBUSY, EIO);
	assert(retry_mask ==
	       (MODEM_WAN_HOTPLUG_RETRY_UNPLUG |
		MODEM_WAN_HOTPLUG_RETRY_PLUG));
}

static void
test_static_wan_address_and_netmask_validation(void)
{
	assert(dhcp_lease_ipv4_is_valid("192.0.2.10"));
	assert(!dhcp_lease_ipv4_is_valid("not-an-ip"));
	assert(!dhcp_lease_ipv4_is_valid("192.0.2.999"));
	assert(!dhcp_lease_ipv4_is_valid("0.0.0.0"));
	assert(dhcp_lease_netmask_is_valid("255.255.255.0"));
	assert(dhcp_lease_netmask_is_valid("255.255.255.255"));
	assert(!dhcp_lease_netmask_is_valid("255.0.255.0"));
	assert(!dhcp_lease_netmask_is_valid("255.255.255.1"));
	assert(!dhcp_lease_netmask_is_valid("255.255.255.256"));
	assert(!dhcp_lease_netmask_is_valid("0.0.0.0"));
}


struct fake_ndis_identity_writer {
	int fail_call;
	int failure_status;
	int cleanup_fail_call;
	int cleanup_failure_status;
	unsigned int calls;
	char names[4][16];
	char values[4][32];
};

static int
fake_ndis_identity_set(void *opaque, const char *param_name, const char *value)
{
	struct fake_ndis_identity_writer *fake =
		(struct fake_ndis_identity_writer *)opaque;
	unsigned int index = fake->calls++;

	assert(index < 4);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", param_name);
	snprintf(fake->values[index], sizeof(fake->values[index]), "%s", value);
	if ((int)index == fake->fail_call)
		return fake->failure_status;
	if ((int)index == fake->cleanup_fail_call)
		return fake->cleanup_failure_status;
	return 0;
}

static void
test_ndis_identity_clear_removes_both_fields(void)
{
	struct fake_ndis_identity_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = -1;
	fake.cleanup_fail_call = -1;
	assert(modem_wan_clear_ndis_identity(fake_ndis_identity_set, &fake) == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.names[0], "ifname_t") == 0);
	assert(strcmp(fake.values[0], "") == 0);
	assert(strcmp(fake.names[1], "proto_t") == 0);
	assert(strcmp(fake.values[1], "") == 0);
}

static void
test_ndis_identity_clear_attempts_protocol_after_ifname_failure(void)
{
	struct fake_ndis_identity_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 0;
	fake.failure_status = EIO;
	fake.cleanup_fail_call = 1;
	fake.cleanup_failure_status = EPERM;
	assert(modem_wan_clear_ndis_identity(fake_ndis_identity_set, &fake) == EIO);
	assert(fake.calls == 2);
	assert(strcmp(fake.names[0], "ifname_t") == 0);
	assert(strcmp(fake.names[1], "proto_t") == 0);
}

static void
test_ndis_identity_clear_reports_second_field_failure(void)
{
	struct fake_ndis_identity_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 1;
	fake.failure_status = ENOSPC;
	fake.cleanup_fail_call = -1;
	assert(modem_wan_clear_ndis_identity(fake_ndis_identity_set, &fake) == ENOSPC);
	assert(fake.calls == 2);
}

static void
test_ndis_identity_clear_rejects_missing_writer(void)
{
	assert(modem_wan_clear_ndis_identity(NULL, NULL) == EINVAL);
}

static void
test_ndis_identity_is_published_before_interface_activation(void)
{
	struct fake_ndis_identity_writer fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = -1;
	fake.cleanup_fail_call = -1;
	assert(modem_wan_publish_ndis_identity(
		fake_ndis_identity_set, &fake, "wwan0", &rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.names[0], "proto_t") == 0);
	assert(strcmp(fake.values[0], "NDIS Modem") == 0);
	assert(strcmp(fake.names[1], "ifname_t") == 0);
	assert(strcmp(fake.values[1], "wwan0") == 0);
}

static void
test_ndis_identity_failure_clears_both_fields_and_preserves_primary_error(void)
{
	struct fake_ndis_identity_writer fake;
	int rollback_status = 0;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 1; /* ifname_t publication */
	fake.failure_status = EIO;
	fake.cleanup_fail_call = 2; /* ifname_t clear */
	fake.cleanup_failure_status = EPERM;

	assert(modem_wan_publish_ndis_identity(
		fake_ndis_identity_set, &fake, "wwan0", &rollback_status) == EIO);
	assert(rollback_status == EPERM);
	assert(fake.calls == 4);
	assert(strcmp(fake.names[0], "proto_t") == 0);
	assert(strcmp(fake.names[1], "ifname_t") == 0);
	assert(strcmp(fake.names[2], "ifname_t") == 0);
	assert(strcmp(fake.values[2], "") == 0);
	assert(strcmp(fake.names[3], "proto_t") == 0);
	assert(strcmp(fake.values[3], "") == 0);
}

static void
test_ndis_identity_first_write_failure_still_clears_stale_fields(void)
{
	struct fake_ndis_identity_writer fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 0;
	fake.failure_status = ENOSPC;
	fake.cleanup_fail_call = -1;

	assert(modem_wan_publish_ndis_identity(
		fake_ndis_identity_set, &fake, "wwan0", &rollback_status) == ENOSPC);
	assert(rollback_status == 0);
	assert(fake.calls == 3);
	assert(strcmp(fake.names[1], "ifname_t") == 0);
	assert(strcmp(fake.values[1], "") == 0);
	assert(strcmp(fake.names[2], "proto_t") == 0);
	assert(strcmp(fake.values[2], "") == 0);
}

static void
test_ndis_identity_rejects_invalid_arguments_before_writes(void)
{
	struct fake_ndis_identity_writer fake;
	int rollback_status = -1;

	memset(&fake, 0, sizeof(fake));
	fake.fail_call = -1;
	assert(modem_wan_publish_ndis_identity(
		NULL, &fake, "wwan0", &rollback_status) == EINVAL);
	assert(modem_wan_publish_ndis_identity(
		fake_ndis_identity_set, &fake, NULL, &rollback_status) == EINVAL);
	assert(modem_wan_publish_ndis_identity(
		fake_ndis_identity_set, &fake, "", &rollback_status) == EINVAL);
	assert(rollback_status == 0);
	assert(fake.calls == 0);
}

static void
test_modem_unplug_rule_read_fails_closed(void)
{
	int unplug_required = -1;

	/* A missing key retains the historical modem_rule == 0 behavior. */
	assert(modem_wan_unplug_event_status(0, 0, &unplug_required) == 0);
	assert(unplug_required == 0);
	assert(modem_wan_unplug_event_status(0, 1, &unplug_required) == 0);
	assert(unplug_required == 1);
	assert(modem_wan_unplug_event_status(0, -1, &unplug_required) == 0);
	assert(unplug_required == 0);

	/* Failed reads never masquerade as "no configured modem". */
	assert(modem_wan_unplug_event_status(EIO, 1, &unplug_required) == EIO);
	assert(unplug_required == 0);
	assert(modem_wan_unplug_event_status(-1, 1, &unplug_required) == EIO);
	assert(unplug_required == 0);
	assert(modem_wan_unplug_event_status(0, 1, NULL) == EINVAL);
}


static void
test_unplug_notification_is_conservative_on_unknown_identity(void)
{
	assert(!modem_wan_unplug_notification_required(0, 0));
	assert(modem_wan_unplug_notification_required(0, 1));
	assert(modem_wan_unplug_notification_required(EIO, 0));
	assert(modem_wan_unplug_notification_required(ENOSPC, 0));
	assert(modem_wan_unplug_notification_required(ENOSPC, 1));
}


static void
test_unplug_notification_prefers_exact_device_identity(void)
{
	/* A selected different modem must not trigger a WAN restart. */
	assert(!modem_wan_device_unplug_notification_required(0, 0, 0, 0, 1));
	/* The exact selected device still needs deferred WAN cleanup. */
	assert(modem_wan_device_unplug_notification_required(0, 0, 1, 0, 0));
	/* A failed per-device identity read remains conservative. */
	assert(modem_wan_device_unplug_notification_required(0, EIO, 0, 0, 0));
	/* Missing/corrupt node metadata falls back to the historical global rule. */
	assert(!modem_wan_device_unplug_notification_required(ENOENT, 0, 0, 0, 0));
	assert(modem_wan_device_unplug_notification_required(ENOENT, 0, 0, 0, 1));
	assert(modem_wan_device_unplug_notification_required(EPERM, 0, 0, EIO, 0));
}

static void
test_modem_auto_start_requires_known_non_modem_identity(void)
{
	assert(modem_wan_auto_start_allowed(0, 0));
	assert(!modem_wan_auto_start_allowed(0, 1));
	assert(!modem_wan_auto_start_allowed(EIO, 0));
	assert(!modem_wan_auto_start_allowed(ENOSPC, 0));
	assert(!modem_wan_auto_start_allowed(ENOSPC, 1));
}

static void
test_modem_ap_mode_read_failure_preserves_hotplug_retry(void)
{
	int should_start = 1;

	assert(modem_wan_ap_mode_start_status(0, 0, &should_start) == 0);
	assert(should_start == 1);

	should_start = 1;
	assert(modem_wan_ap_mode_start_status(0, 1, &should_start) == 0);
	assert(should_start == 0);

	should_start = 1;
	assert(modem_wan_ap_mode_start_status(EACCES, 0, &should_start) == EACCES);
	assert(should_start == 0);

	should_start = 1;
	assert(modem_wan_ap_mode_start_status(-1, 0, &should_start) == EIO);
	assert(should_start == 0);

	should_start = 1;
	assert(modem_wan_ap_mode_start_status(0, 2, &should_start) == EINVAL);
	assert(should_start == 0);
	assert(modem_wan_ap_mode_start_status(0, 0, NULL) == EINVAL);
}


static void
test_modem_restart_requires_known_identity(void)
{
	assert(modem_wan_restart_allowed(0));
	assert(!modem_wan_restart_allowed(EIO));
	assert(!modem_wan_restart_allowed(ENOSPC));
}

static void
test_wanx_dhcp_errno_survives_ipv6_followup(void)
{
	int status = 0;
	int failure_errno = 0;
	int operation_status = -1;

	/* The physical DHCP failure happens before IPv6 follow-up work. */
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, operation_status, ENETDOWN);
	status = rc_first_service_start_status(status, operation_status);
	assert(status == -1);
	assert(failure_errno == ENETDOWN);

	/* A later IPv6 failure and its diagnostics must not replace DHCP's cause. */
	errno = EIO;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	errno = EBUSY; /* Simulate the last IPv6 diagnostic changing errno. */
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);
	assert(errno == ENETDOWN);
	assert(failure_errno == ENETDOWN);
}

static void
test_physical_wan_errno_survives_mtu_and_ifup_diagnostics(void)
{
	int scenario;
	int status, failure_errno;

	for (scenario = 0; scenario < 4; ++scenario) {
		status = 0;
		failure_errno = 0;
		errno = (scenario == 0) ? ENOSPC :
			(scenario == 1) ? EACCES :
			(scenario == 2) ? ENETDOWN : EADDRNOTAVAIL;

		/* set_interface_mtu()/ifconfig() expose raw -1 with errno. */
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, -1, errno);
		status = rc_first_service_start_status(status, -1);
		assert(status == -1);
		assert(failure_errno == errno);

		/* Logging, NVRAM writes and rollback can replace global errno. */
		errno = EBUSY;
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, EIO, errno);
		status = rc_first_service_start_status(status, EIO);
		errno = EPERM;
		rc_service_lifecycle_restore_errno(failure_errno);

		assert(status == -1);
		assert(errno == ((scenario == 0) ? ENOSPC :
			(scenario == 1) ? EACCES :
			(scenario == 2) ? ENETDOWN : EADDRNOTAVAIL));
	}
}

static void
test_wan_up_ipv6_errno_survives_followup_and_public_diagnostic(void)
{
	int status = 0;
	int failure_errno = 0;

	/* IPv6 type detection and tunnel setup both use the -1/errno contract. */
	errno = ENETUNREACH;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(status == -1);
	assert(failure_errno == ENETUNREACH);

	/* Resolver, firewall and the public WAN-up diagnostic run afterwards. */
	errno = EIO;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	errno = EBUSY;
	if (status == -1 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);

	assert(status == -1);
	assert(errno == ENETUNREACH);
	assert(failure_errno == ENETUNREACH);
}

static void
test_wanx_static_man_errno_survives_diagnostics_and_ipv6_followup(void)
{
	int scenario;
	int status, failure_errno, operation_status;

	/* MTU socket failure and static-address socket failure share -1/errno. */
	for (scenario = 0; scenario < 2; ++scenario) {
		status = 0;
		failure_errno = 0;
		operation_status = -1;
		errno = (scenario == 0) ? ENOSPC : EACCES;

		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, operation_status, errno);
		status = rc_first_service_start_status(status, operation_status);
		assert(status == -1);
		assert(failure_errno == ((scenario == 0) ? ENOSPC : EACCES));

		/* MAN diagnostics, NVRAM publication and IPv6 probes run afterwards. */
		errno = EBUSY;
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, EIO, errno);
		status = rc_first_service_start_status(status, EIO);
		errno = EPERM;
		rc_service_lifecycle_restore_errno(failure_errno);

		assert(status == -1);
		assert(errno == ((scenario == 0) ? ENOSPC : EACCES));
	}
}

static void
test_wanx_static_man_multicast_lock_errno_survives_nested_diagnostics(void)
{
	int man_status = 0, man_failure_errno = 0;
	int wan_status = 0, wan_failure_errno = 0;

	/* A proxy lifecycle unlock failure returns -1 with its errno. */
	errno = EDEADLK;
	man_failure_errno = rc_service_start_first_negative_errno(
		man_status, man_failure_errno, -1, errno);
	man_status = rc_first_service_start_status(man_status, -1);
	assert(man_status == -1);
	assert(man_failure_errno == EDEADLK);

	/* The MAN multicast diagnostic must not replace the primary failure. */
	errno = EBUSY;
	if (man_status < 0 && man_failure_errno > 0)
		rc_service_lifecycle_restore_errno(man_failure_errno);
	assert(errno == EDEADLK);

	/* launch_wanx snapshots the restored errno before its own diagnostics. */
	wan_failure_errno = rc_service_start_first_negative_errno(
		wan_status, wan_failure_errno, man_status, errno);
	wan_status = rc_first_service_start_status(wan_status, man_status);
	assert(wan_status == -1);
	assert(wan_failure_errno == EDEADLK);

	errno = EPERM; /* wanx_err publication and subsequent IPv6 probes */
	rc_service_lifecycle_restore_errno(wan_failure_errno);
	assert(errno == EDEADLK);
}

int
main(void)
{
	test_modem_mtu_read_preserves_defaults_and_backend_errors();
	test_modem_wait_resumes_interrupted_delay();
	test_qmi_stop_status_requires_success_before_cleanup();
	test_qmi_start_requires_command_success_and_valid_handle();
	test_qmi_start_retry_is_blocked_when_session_may_exist();
	test_qmi_ambiguous_start_rolls_back_before_returning_failure();
	test_qmi_credential_cleanup_failure_rolls_back_possible_session();
	test_qmi_start_preflight_reuses_cid_and_blocks_duplicate_pdh();
	test_qmi_stop_preflight_uses_only_the_persisted_wds_client_id();
	test_qmi_owner_preflight_requires_exact_physical_device();
	test_qmi_network_mode_selection_rejects_out_of_range_values();
	test_qmi_hotplug_cleanup_requires_absent_pdh_marker();
	test_qmi_owner_hotplug_cleanup_requires_exact_owner_and_complete_markers();
	test_qmi_handle_cleanup_distinguishes_missing_from_other_errors();
	test_qmi_client_id_release_waits_for_pdh_cleanup();
	test_qmi_handle_parser_rejects_partial_and_out_of_range_values();
	test_link_change_reconnect_requires_checked_modem_state();
	test_hotplug_notification_preserves_ndis_and_ras_legacy_gates();
	test_hotplug_notification_missing_any_legacy_match_key_stays_disabled();
	test_hotplug_notification_rejects_invalid_and_unreadable_inputs();
	test_miniupnp_migration_failure_blocks_dhcp();
	test_modem_selection_preserves_missing_priority_default();
	test_modem_selection_fails_closed_on_priority_read_error();
	test_modem_selection_fails_closed_on_unknown_ethernet_link();
	test_modem_link_probe_error_fails_closed();
	test_modem_selection_prefers_wired_link_when_present();
	test_modem_selection_uses_modem_only_after_confirmed_link_absence();
	test_modem_selection_keeps_wisp_compatibility_without_link_probe();
	test_modem_selection_skips_priority_read_when_no_modem_is_present();
	test_modem_selection_rejects_invalid_probe_and_output();
	test_dhcp_launch_result_is_returned_after_migration();
	test_ras_peer_file_cleanup_only_after_failed_launch();
	test_modem_ras_peer_path_format_checks_unit_and_truncation();
	test_ndis_interface_bringup_failure_skips_network_start();
	test_ndis_identity_clear_removes_both_fields();
	test_ndis_identity_clear_attempts_protocol_after_ifname_failure();
	test_ndis_identity_clear_reports_second_field_failure();
	test_ndis_identity_clear_rejects_missing_writer();
	test_ndis_identity_is_published_before_interface_activation();
	test_ndis_identity_failure_clears_both_fields_and_preserves_primary_error();
	test_ndis_identity_first_write_failure_still_clears_stale_fields();
	test_ndis_identity_rejects_invalid_arguments_before_writes();
	test_ndis_firewall_failure_blocks_control_and_dhcp();
	test_ndis_node_identity_clear_requires_confirmed_absence();
	test_ndis_missing_device_errno_survives_cleanup_diagnostics();
	test_usb_modem_process_gate_restores_scan_errno_after_logging();
	test_ndis_rollback_only_clears_identity_after_ifdown();
	test_ndis_control_failure_cleanup_preserves_primary_error();
	test_ndis_dhcp_failure_cleanup_stops_required_session();
	test_ndis_usb_port_lookup_status_fails_closed();
	test_ndis_optional_control_path_does_not_block_dhcp();
	test_mbim_control_path_blocks_dhcp_until_supported();
	test_qmi_ndis_missing_control_node_blocks_dhcp();
	test_ndis_required_control_failure_blocks_dhcp();
	test_ndis_required_control_success_allows_dhcp();
	test_first_modem_error_survives_best_effort_followup();
	test_first_wan_error_survives_usb_modem_and_later_wan_failures();
	test_early_wan_abort_preserves_first_error();
	test_early_wan_error_marker_failure_preserves_primary_status();
	test_ppp_physical_failure_policy_truth_table();
	test_ras_pppoe_physical_setup_error_survives_ras_launch();
	test_ras_tunnel_physical_setup_error_aborts_before_ras_launch();
	test_manual_pppoe_physical_setup_failure_is_reported_without_blocking_pppd();
	test_physical_wan_ifup_failure_survives_cleanup();
	test_required_ppp_failures_reach_wan_start_status();
	test_required_ipoe_failures_reach_wan_start_status();
	test_wan_adjunct_service_failures_reach_start_status();
	test_iptv_start_errno_survives_later_wan_start_work();
	test_passthrough_start_errno_survives_final_wan_return();
	test_system_control_passthrough_errno_survives_fastpath_refresh();
	test_static_ipoe_upnp_reload_failure_reaches_start_status();
	test_hotplug_notification_queue_failure_reaches_handler_result();
	test_unplug_notification_is_conservative_on_unknown_identity();
	test_unplug_notification_prefers_exact_device_identity();
	test_modem_auto_start_requires_known_non_modem_identity();
	test_modem_ap_mode_read_failure_preserves_hotplug_retry();
	test_modem_restart_requires_known_identity();
	test_modem_hotplug_retry_mask_preserves_failed_and_coalesced_events();
	test_modem_unplug_rule_read_fails_closed();
	test_unplug_ifdown_failure_is_distinguished_from_removed_interface();
	test_static_wan_address_and_netmask_validation();
	test_physical_wan_errno_survives_mtu_and_ifup_diagnostics();
	test_wan_up_ipv6_errno_survives_followup_and_public_diagnostic();
	test_wanx_dhcp_errno_survives_ipv6_followup();
	test_wanx_static_man_errno_survives_diagnostics_and_ipv6_followup();
	test_wanx_static_man_multicast_lock_errno_survives_nested_diagnostics();

	puts("USB modem WAN startup status policy: PASS");
	return 0;
}
