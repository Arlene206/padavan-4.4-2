#include "wireless_radio_policy.h"
#include "service_start_status.h"
#include "wireless_restart_policy.h"

#include <limits.h>
#include <stdio.h>

typedef struct wireless_apcli_cleanup_test_context {
	int events[2];
	int event_count;
	int down_status;
	int detach_status;
} wireless_apcli_cleanup_test_context_t;

static int
wireless_apcli_test_bring_down(void *opaque)
{
	wireless_apcli_cleanup_test_context_t *context =
		(wireless_apcli_cleanup_test_context_t *)opaque;

	if (context->event_count < 2)
		context->events[context->event_count++] = 1;
	return context->down_status;
}

static int
wireless_apcli_test_detach(void *opaque)
{
	wireless_apcli_cleanup_test_context_t *context =
		(wireless_apcli_cleanup_test_context_t *)opaque;

	if (context->event_count < 2)
		context->events[context->event_count++] = 2;
	return context->detach_status;
}

static int
test_apcli_rollback_keeps_bridge_when_interface_stop_fails(void)
{
	static const wireless_apcli_cleanup_ops_t ops = {
		wireless_apcli_test_bring_down,
		wireless_apcli_test_detach
	};
	wireless_apcli_cleanup_test_context_t context;
	int down_status = 0, detach_status = 0;
	int status;

	context.events[0] = context.events[1] = 0;
	context.event_count = 0;
	context.down_status = -EBUSY;
	context.detach_status = -EACCES;
	status = wireless_apcli_start_cleanup_run(
		-ENETDOWN, &ops, &context, &down_status, &detach_status);
	if (status != -ENETDOWN || context.event_count != 1 ||
	    context.events[0] != 1 || down_status != -EBUSY ||
	    detach_status != 0)
		return 1;

	context.event_count = 0;
	context.down_status = -EBUSY;
	context.detach_status = -EACCES;
	status = wireless_apcli_start_cleanup_run(
		0, &ops, &context, &down_status, &detach_status);
	if (status != -EBUSY || context.event_count != 1 ||
	    context.events[0] != 1 || detach_status != 0)
		return 1;

	/* A confirmed-down interface is detached, and detach errors are kept. */
	context.event_count = 0;
	context.down_status = 0;
	context.detach_status = -EACCES;
	status = wireless_apcli_start_cleanup_run(
		0, &ops, &context, &down_status, &detach_status);
	if (status != -EACCES || context.event_count != 2 ||
	    context.events[0] != 1 || context.events[1] != 2 ||
	    down_status != 0 || detach_status != -EACCES)
		return 1;

	/* ENODEV is an already-down interface and may safely be detached. */
	context.event_count = 0;
	context.down_status = ENODEV;
	context.detach_status = 0;
	status = wireless_apcli_start_cleanup_run(
		0, &ops, &context, &down_status, &detach_status);
	if (status != 0 || context.event_count != 2 ||
	    context.events[0] != 1 || context.events[1] != 2 ||
	    down_status != 0 || detach_status != 0)
		return 1;

	return wireless_apcli_start_cleanup_run(
		0, NULL, &context, &down_status, &detach_status) != EINVAL;
}

static int
test_apcli_cleanup_failure_is_separate_from_primary_start_failure(void)
{
	static const wireless_apcli_cleanup_ops_t ops = {
		wireless_apcli_test_bring_down,
		wireless_apcli_test_detach
	};
	wireless_apcli_cleanup_test_context_t context;
	int interface_status = 0, bridge_status = 0, cleanup_status;
	int status;

	context.events[0] = context.events[1] = 0;
	context.event_count = 0;
	context.down_status = 0;
	context.detach_status = 0;
	status = wireless_apcli_start_cleanup_run(
		-ENETDOWN, &ops, &context, &interface_status, &bridge_status);
	cleanup_status = wireless_apcli_start_cleanup_failure_status(
		interface_status, bridge_status);
	if (status != -ENETDOWN || cleanup_status != 0)
		return 1;

	context.event_count = 0;
	context.down_status = -EBUSY;
	context.detach_status = -EACCES;
	status = wireless_apcli_start_cleanup_run(
		-ENETDOWN, &ops, &context, &interface_status, &bridge_status);
	cleanup_status = wireless_apcli_start_cleanup_failure_status(
		interface_status, bridge_status);
	if (status != -ENETDOWN || cleanup_status != -EBUSY ||
	    context.event_count != 1 || bridge_status != 0)
		return 1;

	context.event_count = 0;
	context.down_status = 0;
	context.detach_status = -EACCES;
	status = wireless_apcli_start_cleanup_run(
		-ENETDOWN, &ops, &context, &interface_status, &bridge_status);
	cleanup_status = wireless_apcli_start_cleanup_failure_status(
		interface_status, bridge_status);
	return status != -ENETDOWN || cleanup_status != -EACCES ||
		context.event_count != 2;
}

static int
test_apcli_failure_errno_preserves_primary_and_cleanup_causes(void)
{
	int status;

	if (wireless_apcli_start_failure_errno(-EACCES, -EBUSY, EINTR) !=
		    EACCES ||
	    wireless_apcli_start_failure_errno(EACCES, -EBUSY, EINTR) !=
		    EACCES)
		return 1;

	/* A raw interface error is normalized before rollback can replace errno. */
	status = wireless_radio_shutdown_operation_status(-1, EACCES);
	if (status != -EACCES ||
	    wireless_apcli_start_failure_errno(status, -EBUSY, EINTR) != EACCES)
		return 1;
	status = wireless_radio_shutdown_operation_status(EHOSTUNREACH, EINTR);
	if (status != -EHOSTUNREACH ||
	    wireless_apcli_start_failure_errno(status, -EBUSY, EINTR) != EHOSTUNREACH)
		return 1;
	status = wireless_radio_shutdown_operation_status(-1, 0);
	if (status != -EIO ||
	    wireless_apcli_start_failure_errno(status, 0, EINTR) != EIO)
		return 1;

	/* Cleanup is authoritative only when startup itself succeeded. */
	if (wireless_apcli_start_failure_errno(0, -EBUSY, EINTR) !=
		    EBUSY ||
	    wireless_apcli_start_failure_errno(0, EBUSY, EINTR) !=
		    EBUSY)
		return 1;

	/* Raw -1 uses only errno captured before diagnostics. */
	if (wireless_apcli_start_failure_errno(-1, -EBUSY, ENOENT) !=
		    ENOENT ||
	    wireless_apcli_start_failure_errno(-1, -EBUSY, 0) != EIO)
		return 1;

	if (wireless_apcli_start_failure_errno(INT_MIN, -EBUSY, EINTR) != EIO ||
	    wireless_apcli_start_failure_errno(0, INT_MIN, EINTR) != EIO)
		return 1;

	return wireless_apcli_start_failure_errno(0, 0, 0) != EIO;
}

static int
test_apcli_cleanup_normalizes_absent_interface_and_bridge(void)
{
	if (wireless_apcli_cleanup_interface_status(0) != 0 ||
	    wireless_apcli_cleanup_interface_status(ENODEV) != 0 ||
	    wireless_apcli_cleanup_interface_status(EBUSY) != EBUSY)
		return 1;

	/* The real ifconfig wrapper can return either ENODEV or -1 plus errno. */
	if (wireless_apcli_cleanup_interface_operation_status(0, 0) != 0 ||
	    wireless_apcli_cleanup_interface_operation_status(ENODEV, 0) != 0 ||
	    wireless_apcli_cleanup_interface_operation_status(-1, ENODEV) != 0 ||
	    wireless_apcli_cleanup_interface_operation_status(-ENODEV, 0) != 0)
		return 1;
	if (wireless_apcli_cleanup_interface_operation_status(-1, EACCES) != -EACCES ||
	    wireless_apcli_cleanup_interface_operation_status(-1, 0) != -EIO ||
	    wireless_apcli_cleanup_interface_operation_status(EBUSY, 0) != -EBUSY)
		return 1;

	if (wireless_apcli_cleanup_bridge_status(1, 0) != 0 ||
	    wireless_apcli_cleanup_bridge_status(1, -ENODEV) != 0 ||
	    wireless_apcli_cleanup_bridge_status(1, -EIO) != -EIO ||
	    wireless_apcli_cleanup_bridge_status(0, -EIO) != 0)
		return 1;

	return 0;
}

static int
test_apcli_wisp_config_fails_closed(void)
{
	int ssid_configured = 1, is_wisp = 1;
	if (wireless_apcli_start_config_status(EACCES, 1, 0, 0,
					       &ssid_configured, &is_wisp) != EACCES ||
	    ssid_configured || is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 0, EIO, 1,
					       &ssid_configured, &is_wisp) != 0 ||
	    ssid_configured || is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 1, EIO, 1,
					       &ssid_configured, &is_wisp) != EIO ||
	    ssid_configured || is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 1, 0, 1,
					       &ssid_configured, &is_wisp) != 0 ||
	    !ssid_configured || !is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 1, 0, 0,
					       &ssid_configured, &is_wisp) != 0 ||
	    !ssid_configured || is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 2, 0, 0,
					       &ssid_configured, &is_wisp) != EINVAL ||
	    ssid_configured || is_wisp)
		return 1;
	if (wireless_apcli_start_config_status(0, 1, 0, 0,
					       NULL, &is_wisp) != EINVAL)
		return 1;
	return 0;
}

static int
test_wireless_radio_mode_x_status(void)
{
	int mode, resolved_mode = -1;

	for (mode = 0; mode <= 4; ++mode) {
		if (wireless_radio_mode_x_status(mode) != 0 ||
		    wireless_radio_mode_x_resolve(0, mode, &resolved_mode) != 0 ||
		    resolved_mode != mode)
			return 1;
	}

	resolved_mode = 99;
	if (wireless_radio_mode_x_status(-1) != EINVAL ||
	    wireless_radio_mode_x_resolve(0, -1, &resolved_mode) != EINVAL ||
	    resolved_mode != 0)
		return 1;
	resolved_mode = 99;
	if (wireless_radio_mode_x_status(5) != EINVAL ||
	    wireless_radio_mode_x_resolve(0, 5, &resolved_mode) != EINVAL ||
	    resolved_mode != 0)
		return 1;
	resolved_mode = 99;
	if (wireless_radio_mode_x_resolve(0, INT_MIN, &resolved_mode) != EINVAL ||
	    resolved_mode != 0)
		return 1;
	resolved_mode = 99;
	if (wireless_radio_mode_x_resolve(0, INT_MAX, &resolved_mode) != EINVAL ||
	    resolved_mode != 0)
		return 1;
	resolved_mode = 99;
	if (wireless_radio_mode_x_resolve(EIO, 3, &resolved_mode) != EIO ||
	    resolved_mode != 0)
		return 1;
	return wireless_radio_mode_x_resolve(0, 3, NULL) != EINVAL;
}

static int
test_wireless_ap_mode_snapshot_resolve_is_binary_and_fails_closed(void)
{
	int is_ap_mode = -1;

	if (wireless_ap_startup_ap_mode_resolve(0, 0, &is_ap_mode) != 0 ||
	    is_ap_mode != 0)
		return 1;
	if (wireless_ap_startup_ap_mode_resolve(0, 1, &is_ap_mode) != 0 ||
	    is_ap_mode != 1)
		return 1;
	is_ap_mode = -1;
	if (wireless_ap_startup_ap_mode_resolve(EIO, 1, &is_ap_mode) != EIO ||
	    is_ap_mode != 0)
		return 1;
	is_ap_mode = -1;
	if (wireless_ap_startup_ap_mode_resolve(0, -1, &is_ap_mode) != EINVAL ||
	    is_ap_mode != 0)
		return 1;
	is_ap_mode = -1;
	if (wireless_ap_startup_ap_mode_resolve(0, 2, &is_ap_mode) != EINVAL ||
	    is_ap_mode != 0)
		return 1;
	return wireless_ap_startup_ap_mode_resolve(0, 1, NULL) != EINVAL;
}

static int
test_apcli_start_snapshot_resolve_is_coherent_and_fails_closed(void)
{
	int mode = 99, ssid_configured = 1, is_wisp = 1;
	int is_ap_mode = 1, sta_auto = 7;

	if (wireless_apcli_start_snapshot_resolve(
		EIO, 3, 1, 0, 1, 0, 1, 0, 1, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EIO ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* Invalid radio state must not be interpreted as enabled. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 2, 0, 1, 0, 1, 0, 1, 0, "IP_Bridged", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EINVAL ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, -1, 0, 1, 0, 1, 0, 1, 0, "IP_Bridged", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EINVAL ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* Negative and unknown future selectors must not become ordinary AP mode. */
	if (wireless_apcli_start_snapshot_resolve(
		0, -1, 1, 0, 0, 0, 0, 0, 0, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EINVAL ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 5, 1, 0, 0, 0, 0, 0, 0, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EINVAL ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* Non-APCLI mode and radio-off transitions skip AP-client-only reads. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 2, 1, EACCES, 1, EIO, 1, EIO, 1, EIO, NULL, 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 2 || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 0, EACCES, 1, EIO, 1, EIO, 1, EIO, NULL, 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 3 || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, EACCES, 0, 0, 0, 0, 0, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EACCES ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, EIO, 0, 0, 0, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EIO ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* Empty SSID keeps the no-autoconnect/no-WISP defaults. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 4, 1, 0, 0, EIO, 1, EIO, 1, EIO, NULL, 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 4 || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* A configured SSID requires a checked auto-connect setting. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 1, EACCES, 1, 0, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EACCES ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;

	/* WISP bridge membership requires router mode from the same generation. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 1, 0, 1, EIO, "", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EIO ||
	    mode || ssid_configured || is_wisp || is_ap_mode || sta_auto)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 1, 0, 3, 0, "IP_Bridged", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 3 || !ssid_configured || !is_wisp || !is_ap_mode || sta_auto != 3)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 4, 1, 0, 1, 0, 0, 0, 2, 0, "IP_Routed", 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 4 || !ssid_configured || is_wisp || is_ap_mode || sta_auto != 2)
		return 1;

	/* MII and non-WISP AP-clients don't depend on AP/router mode. */
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 1, EIO, 1, EIO, NULL, 0,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 3 || !ssid_configured || !is_wisp || is_ap_mode || sta_auto != 0)
		return 1;
	if (wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 0, 0, 5, EIO, NULL, 1,
		&mode, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != 0 ||
	    mode != 3 || !ssid_configured || is_wisp || is_ap_mode || sta_auto != 5)
		return 1;

	return wireless_apcli_start_snapshot_resolve(
		0, 3, 1, 0, 1, 0, 1, 0, 1, 0, "IP_Bridged", 1,
		NULL, &ssid_configured, &is_wisp, &is_ap_mode, &sta_auto) != EINVAL;
}


static int
test_apcli_reconnect_snapshot_resolve_is_coherent_and_fails_closed(void)
{
	int mode = 99, sta_auto = 9;

	if (wireless_apcli_reconnect_snapshot_resolve(
		EIO, 3, 0, 1, 1, &mode, &sta_auto) != EIO || mode || sta_auto)
		return 1;

	/* Non-AP-client modes must not consume an AP-client-only selector. */
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 2, EACCES, 1, 1, &mode, &sta_auto) != 0 ||
	    mode != 2 || sta_auto)
		return 1;

	/* An active AP-client requires a verified AutoConnect selector. */
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 3, EACCES, 1, 1, &mode, &sta_auto) != EACCES ||
	    mode || sta_auto)
		return 1;
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 3, 0, 4, 1, &mode, &sta_auto) != 0 ||
	    mode != 3 || sta_auto != 1)
		return 1;
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 4, 0, 0, 1, &mode, &sta_auto) != 0 ||
	    mode != 4 || sta_auto)
		return 1;

	/* RT3352 MII preserves its historical no-AutoConnect-read behavior. */
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 3, EIO, 1, 0, &mode, &sta_auto) != 0 ||
	    mode != 3 || sta_auto)
		return 1;

	if (wireless_apcli_reconnect_snapshot_resolve(
		0, -1, 0, 0, 1, &mode, &sta_auto) != EINVAL ||
	    mode || sta_auto)
		return 1;
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 5, 0, 0, 1, &mode, &sta_auto) != EINVAL ||
	    mode || sta_auto)
		return 1;
	if (wireless_apcli_reconnect_snapshot_resolve(
		0, 3, 0, 0, 2, &mode, &sta_auto) != EINVAL)
		return 1;
	return wireless_apcli_reconnect_snapshot_resolve(
		0, 3, 0, 0, 1, NULL, &sta_auto) != EINVAL;
}


static int
test_apcli_wisp_config_resolve_preserves_staged_read_errors(void)
{
	int active = 1;

	if (wireless_apcli_wisp_config_resolve(
		EACCES, 3, 0, 1, 0, 1, &active) != EACCES || active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 5, 0, 1, 0, 1, &active) != EINVAL || active)
		return 1;
	/* Non-STA mode must not depend on later, intentionally unread fields. */
	if (wireless_apcli_wisp_config_resolve(
		0, 2, EIO, 1, EIO, 1, &active) != 0 || active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 3, EACCES, 1, 0, 1, &active) != EACCES || active)
		return 1;
	/* The selected WISP identity must survive a radio-off target. The
	 * resolver deliberately has no radio_x argument: manual setters persist
	 * that target before the restart callback needs this identity. */
	if (wireless_apcli_wisp_config_resolve(
		0, 4, 0, 1, 0, 1, &active) != 0 || !active)
		return 1;
	/* A disabled WISP selector does not need an SSID read. */
	if (wireless_apcli_wisp_config_resolve(
		0, 3, 0, 0, EIO, 1, &active) != 0 || active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 3, 0, 1, EIO, 1, &active) != EIO || active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 3, 0, 1, 0, 2, &active) != EINVAL || active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 3, 0, 1, 0, 1, &active) != 0 || !active)
		return 1;
	if (wireless_apcli_wisp_config_resolve(
		0, 4, 0, 1, 0, 0, &active) != 0 || active)
		return 1;
	return wireless_apcli_wisp_config_resolve(
		0, 3, 0, 1, 0, 1, NULL) != EINVAL;
}

static int
test_apcli_wisp_active_resolve_preserves_radio_gate(void)
{
	int active = 1;

	if (wireless_apcli_wisp_active_resolve(
		EACCES, 3, 0, 1, 0, 1, 0, 1, &active) != EACCES || active)
		return 1;
	/* Non-STA mode short-circuits radio and selector reads. */
	if (wireless_apcli_wisp_active_resolve(
		0, 2, EIO, 1, EIO, 1, EIO, 1, &active) != 0 || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, EIO, 1, 0, 1, 0, 1, &active) != EIO || active)
		return 1;
	/* Radio-off means inactive; selector/SSID errors are intentionally skipped. */
	if (wireless_apcli_wisp_active_resolve(
		0, 4, 0, 0, EIO, 1, EIO, 1, &active) != 0 || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, EACCES, 1, 0, 1, &active) != EACCES || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, 0, 0, EIO, 1, &active) != 0 || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, 0, 1, EIO, 1, &active) != EIO || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, 0, 1, 0, 2, &active) != EINVAL || active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, 0, 1, 0, 1, &active) != 0 || !active)
		return 1;
	if (wireless_apcli_wisp_active_resolve(
		0, 4, 0, 1, 0, 1, 0, 0, &active) != 0 || active)
		return 1;
	return wireless_apcli_wisp_active_resolve(
		0, 3, 0, 1, 0, 1, 0, 1, NULL) != EINVAL;
}


static int
test_apcli_wisp_bridge_membership_fails_closed(void)
{
	int attach_to_lan = 0;

	/* Non-WISP AP-clients do not depend on the router-mode read. */
	if (wireless_apcli_bridge_attach_status(0, EIO, 0, &attach_to_lan) != 0 ||
	    !attach_to_lan)
		return 1;
	if (wireless_apcli_bridge_attach_status(0, 0, 0, &attach_to_lan) != 0 ||
	    !attach_to_lan)
		return 1;

	/* WISP is attached only when AP/bridge mode was positively verified. */
	if (wireless_apcli_bridge_attach_status(1, 0, 1, &attach_to_lan) != 0 ||
	    !attach_to_lan)
		return 1;
	if (wireless_apcli_bridge_attach_status(1, 0, 0, &attach_to_lan) != 0 ||
	    attach_to_lan)
		return 1;
	attach_to_lan = 1;
	if (wireless_apcli_bridge_attach_status(1, EIO, 1, &attach_to_lan) != EIO ||
	    attach_to_lan)
		return 1;
	if (wireless_apcli_bridge_attach_status(1, EACCES, 0, &attach_to_lan) != EACCES ||
	    attach_to_lan)
		return 1;
	return wireless_apcli_bridge_attach_status(1, 0, 1, NULL) != EINVAL;
}

static int
test_wds_interface_selection_matches_configured_count(void)
{
	int wds_count;
	int interface_index;

	for (wds_count = 0; wds_count <= 4; ++wds_count) {
		for (interface_index = 0; interface_index < 4; ++interface_index) {
			if (wireless_radio_wds_interface_selected(
				wds_count, interface_index) !=
			    (interface_index < wds_count))
				return 1;
		}
	}

	if (wireless_radio_wds_interface_selected(-1, 0) ||
	    wireless_radio_wds_interface_selected(5, 0) ||
	    wireless_radio_wds_interface_selected(1, -1) ||
	    wireless_radio_wds_interface_selected(4, 4))
		return 1;

	return 0;
}

static int
test_wds_config_defaults_and_checked_count_validation(void)
{
	int count = -1;

	if (wireless_radio_wds_config_resolve(0, 0, EIO, 99, &count) != 0 || count != 4)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 2, ENODEV, 99, &count) != EINVAL || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, -1, ENODEV, 99, &count) != EINVAL || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(EIO, 1, 0, 3, &count) != EIO || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, ENODEV, 3, &count) != ENODEV || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, 0, -1, &count) != EINVAL || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, 0, 5, &count) != EINVAL || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, 0, 0, &count) != 0 || count != 0)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, 0, 4, &count) != 0 || count != 4)
		return 1;
	if (wireless_radio_wds_config_resolve(0, 1, 0, 3, NULL) != EINVAL)
		return 1;
	return 0;
}

static int
test_wds_start_snapshot_resolve_uses_one_coherent_active_configuration(void)
{
	int mode_x = 99, wds_count = 99;

	/* A failed mode read never publishes a partial mode/count tuple. */
	if (wireless_radio_wds_start_snapshot_resolve(
		EACCES, 1, 1, 0, 1, 0, 2, &mode_x, &wds_count) != EACCES ||
	    mode_x != 0 || wds_count != 0)
		return 1;

	/* Invalid mode selectors are not treated as the non-WDS default. */
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 5, 1, 0, 1, 0, 2, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, INT_MIN, 1, 0, 1, 0, 2, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, INT_MAX, 1, 0, 1, 0, 2, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;

	/* Radio-off and non-WDS modes do not consume WDS-only fields. */
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 0, EIO, 2, EACCES, -1, &mode_x, &wds_count) != 0 ||
	    mode_x != 1 || wds_count != 4)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 3, 1, EIO, 2, EACCES, -1, &mode_x, &wds_count) != 0 ||
	    mode_x != 3 || wds_count != 4)
		return 1;

	/* Active WDS mode must verify both selector and count. */
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 2, 1, EACCES, 1, 0, 2, &mode_x, &wds_count) != EACCES ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 2, 1, 0, 2, 0, 2, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 1, EIO, 2, &mode_x, &wds_count) != EIO ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 1, 0, 5, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 0, EIO, 99, &mode_x, &wds_count) != 0 ||
	    mode_x != 1 || wds_count != 4)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 1, 0, 3, &mode_x, &wds_count) != 0 ||
		    mode_x != 1 || wds_count != 3)
		return 1;

	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 2, 0, 0, 0, 4, &mode_x, &wds_count) != EINVAL ||
	    mode_x != 0 || wds_count != 0)
		return 1;
	if (wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 0, 0, 4, NULL, &wds_count) != EINVAL)
		return 1;
	return wireless_radio_wds_start_snapshot_resolve(
		0, 1, 1, 0, 0, 0, 4, &mode_x, NULL) != EINVAL;
}

static int
test_wds_startup_errno_matches_returned_status(void)
{
	if (wireless_radio_startup_failure_errno(EACCES, -EIO) != EACCES ||
	    wireless_radio_startup_failure_errno(EACCES, -EBUSY) != EACCES)
		return 1;
	if (wireless_radio_startup_failure_errno(0, -EIO) != EIO ||
	    wireless_radio_startup_failure_errno(0, -EACCES) != EACCES)
		return 1;
	if (wireless_radio_startup_failure_errno(0, EBUSY) != EBUSY ||
	    wireless_radio_startup_failure_errno(0, 0) != EIO ||
	    wireless_radio_startup_failure_errno(INT_MIN, -EACCES) != EIO ||
	    wireless_radio_startup_failure_errno(0, INT_MIN) != EIO)
		return 1;
	return 0;
}

static int
test_inic_start_enable_gate_fails_closed(void)
{
	int enabled = 1;

	if (wireless_inic_start_enabled(EACCES, 0, &enabled) != EACCES ||
	    enabled != 0)
		return 1;
	if (wireless_inic_start_enabled(0, 0, &enabled) != 0 || enabled != 1)
		return 1;
	if (wireless_inic_start_enabled(0, 1, &enabled) != 0 || enabled != 0)
		return 1;
	if (wireless_inic_start_enabled(0, 2, &enabled) != 0 || enabled != 1)
		return 1;
	return wireless_inic_start_enabled(0, 0, NULL) != EINVAL;
}

enum wireless_radio_state_test_event {
	WIRELESS_TEST_READ_STATE = 1,
	WIRELESS_TEST_POWER_ON,
	WIRELESS_TEST_POWER_OFF,
	WIRELESS_TEST_PUBLISH_ON,
	WIRELESS_TEST_PUBLISH_OFF
};

typedef struct wireless_radio_state_test_context {
	int events[5];
	int event_count;
	int power_calls;
	int read_status;
	int initial_power;
	int power_status[2];
	int publish_status;
	int publish_rollback_status;
	int publish_calls;
	int publish_commit_on_error[2];
	int published_state;
} wireless_radio_state_test_context_t;

static int
wireless_radio_test_get_power(void *opaque, int *is_on)
{
	wireless_radio_state_test_context_t *context =
		(wireless_radio_state_test_context_t *)opaque;

	if (!is_on || context->event_count >= 5)
		return EINVAL;
	context->events[context->event_count++] = WIRELESS_TEST_READ_STATE;
	if (context->read_status != 0)
		return context->read_status;
	*is_on = context->initial_power;
	context->published_state = context->initial_power;
	return 0;
}

static int
wireless_radio_test_set_power(void *opaque, int is_on)
{
	wireless_radio_state_test_context_t *context =
		(wireless_radio_state_test_context_t *)opaque;
	int call = context->power_calls++;

	if (call >= 2 || context->event_count >= 5)
		return EOVERFLOW;
	context->events[context->event_count++] =
		is_on ? WIRELESS_TEST_POWER_ON : WIRELESS_TEST_POWER_OFF;
	return context->power_status[call];
}

static int
wireless_radio_test_publish_state(void *opaque, int is_on)
{
	wireless_radio_state_test_context_t *context =
		(wireless_radio_state_test_context_t *)opaque;
	int call = context->publish_calls++;
	int status;

	if (call >= 2 || context->event_count >= 5)
		return EOVERFLOW;
	context->events[context->event_count++] =
		is_on ? WIRELESS_TEST_PUBLISH_ON : WIRELESS_TEST_PUBLISH_OFF;
	status = call == 0 ? context->publish_status :
		context->publish_rollback_status;
	if (status == 0 || context->publish_commit_on_error[call])
		context->published_state = !!is_on;
	return status;
}

static const wireless_radio_state_ops_t wireless_radio_test_ops = {
	wireless_radio_test_get_power,
	wireless_radio_test_set_power,
	wireless_radio_test_publish_state
};

static int
test_wireless_radio_error_status_is_negative_and_lossless(void)
{
	return wireless_radio_normalize_error(0) != 0 ||
	       wireless_radio_normalize_error(EACCES) != -EACCES ||
	       wireless_radio_normalize_error(ENODEV) != -ENODEV ||
	       wireless_radio_normalize_error(-EBUSY) != -EBUSY ||
	       wireless_radio_normalize_error(INT_MIN) != -EIO ||
	       wireless_radio_error_status(INT_MIN) != -EIO ||
	       wireless_radio_error_errno(INT_MIN) != EIO ||
	       wireless_radio_status_merge(0, INT_MIN) != -EIO ||
	       wireless_radio_status_merge(INT_MIN, -EBUSY) != -EIO;
}

static int
test_radio_state_transition_reads_state_before_power(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 0, { 0, 0 }, 0, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = -1;

	if (wireless_radio_state_transition(
		    1, &wireless_radio_test_ops, &context, &rollback_status) != 0)
		return 1;
	return rollback_status != 0 || context.event_count != 3 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_ON ||
	       context.events[2] != WIRELESS_TEST_PUBLISH_ON;
}

static int
test_radio_state_transition_restores_previous_power_after_publish_failure(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 1, { 0, 0 }, EIO, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = -1;

	context.publish_commit_on_error[0] = 1;
	if (wireless_radio_state_transition(
		    0, &wireless_radio_test_ops, &context, &rollback_status) != EIO)
		return 1;
	return rollback_status != 0 || context.event_count != 5 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_OFF ||
	       context.events[2] != WIRELESS_TEST_PUBLISH_OFF ||
	       context.events[3] != WIRELESS_TEST_POWER_ON ||
	       context.events[4] != WIRELESS_TEST_PUBLISH_ON ||
	       context.published_state != 1;
}

static int
test_radio_state_transition_restores_already_on_state_after_publish_failure(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 1, { 0, 0 }, EACCES, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = -1;

	context.publish_commit_on_error[0] = 1;
	if (wireless_radio_state_transition(
		    1, &wireless_radio_test_ops, &context, &rollback_status) != EACCES)
		return 1;
	return rollback_status != 0 || context.event_count != 5 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_ON ||
	       context.events[2] != WIRELESS_TEST_PUBLISH_ON ||
	       context.events[3] != WIRELESS_TEST_POWER_ON ||
	       context.events[4] != WIRELESS_TEST_PUBLISH_ON ||
	       context.published_state != 1;
}

static int
test_radio_state_transition_preserves_primary_and_rollback_errors(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 0, { 0, EBUSY }, EACCES, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = 0;

	context.publish_commit_on_error[0] = 1;
	if (wireless_radio_state_transition(
		    1, &wireless_radio_test_ops, &context, &rollback_status) != EACCES)
		return 1;
	return rollback_status != EBUSY || context.event_count != 4 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_ON ||
	       context.events[2] != WIRELESS_TEST_PUBLISH_ON ||
	       context.events[3] != WIRELESS_TEST_POWER_OFF;
}

static int
test_radio_state_transition_reports_failed_previous_state_publication(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 0, { 0, 0 }, EACCES, ENOSPC, 0, { 0, 0 }, 0
	};
	int rollback_status = 0;

	context.publish_commit_on_error[0] = 1;
	if (wireless_radio_state_transition(
		    1, &wireless_radio_test_ops, &context, &rollback_status) != EACCES)
		return 1;
	return rollback_status != ENOSPC || context.event_count != 5 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_ON ||
	       context.events[2] != WIRELESS_TEST_PUBLISH_ON ||
	       context.events[3] != WIRELESS_TEST_POWER_OFF ||
	       context.events[4] != WIRELESS_TEST_PUBLISH_OFF ||
	       context.published_state != 1;
}

static int
test_radio_state_transition_restores_previous_power_after_command_failure(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, 0, 0, { ENODEV, 0 }, 0, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = -1;

	if (wireless_radio_state_transition(
		    1, &wireless_radio_test_ops, &context, &rollback_status) != ENODEV)
		return 1;
	return rollback_status != 0 || context.event_count != 3 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.events[1] != WIRELESS_TEST_POWER_ON ||
	       context.events[2] != WIRELESS_TEST_POWER_OFF;
}

static int
test_radio_state_transition_read_failure_prevents_power_change(void)
{
	wireless_radio_state_test_context_t context = {
		{ 0 }, 0, 0, EACCES, 1, { 0, 0 }, 0, 0, 0, { 0, 0 }, 0
	};
	int rollback_status = -1;

	if (wireless_radio_state_transition(
		    0, &wireless_radio_test_ops, &context, &rollback_status) != EACCES)
		return 1;
	return rollback_status != 0 || context.event_count != 1 ||
	       context.events[0] != WIRELESS_TEST_READ_STATE ||
	       context.power_calls != 0;
}

static int
test_radio_state_transition_rejects_incomplete_operations(void)
{
	wireless_radio_state_ops_t incomplete = {
		wireless_radio_test_get_power,
		wireless_radio_test_set_power,
		NULL
	};
	wireless_radio_state_ops_t missing_reader = {
		NULL,
		wireless_radio_test_set_power,
		wireless_radio_test_publish_state
	};
	int rollback_status = 0;

	return wireless_radio_state_transition(
		       1, &incomplete, NULL, &rollback_status) != EINVAL ||
	       wireless_radio_state_transition(
		       1, &missing_reader, NULL, &rollback_status) != EINVAL ||
	       rollback_status != 0;
}

static int
test_success_is_published(void)
{
	return !wireless_radio_status_success(0);
}

static int
test_interface_failures_are_not_published(void)
{
	return wireless_radio_status_success(-1) ||
	       wireless_radio_status_success(1) ||
	       wireless_radio_status_success(256);
}

static int
test_interface_and_hw_nat_failures_preserve_first_error(void)
{
	return wireless_radio_status_merge(0, 0) != 0 ||
	       wireless_radio_status_merge(0, EIO) != EIO ||
	       wireless_radio_status_merge(0, 256) != 256 ||
	       wireless_radio_status_merge(-ENODEV, EIO) != -ENODEV ||
	       wireless_radio_status_merge(7, 0) != 7;
}

static int
test_early_marker_error_precedes_later_restart_failures(void)
{
	int restart_status;
	int isolation_status = -EACCES;

	/* The reload marker is published before guest isolation, WAN and IAPP. */
	restart_status = wireless_radio_restart_status(0, -EIO);
	if (restart_status != -EIO)
		return 1;

	/* A later error must not replace the marker failure from the earlier phase. */
	if (wireless_radio_restart_status(restart_status, isolation_status) !=
	    restart_status)
		return 1;

	/* The helper normalizes a new operation failure to -EIO. The real
	 * isolation_status is already accumulated and retains its own errno.
	 */
	if (wireless_radio_restart_status(0, isolation_status) != -EIO)
		return 1;
	/* Reversing the merge would let this later -EACCES mask the marker. */
	if (wireless_radio_restart_status(isolation_status, restart_status) !=
	    isolation_status)
		return 1;
	return wireless_radio_restart_status(restart_status, isolation_status) !=
	       restart_status;
}

struct fake_wireless_interface_down {
	int calls;
	int status;
	char ifname[32];
};

static int
fake_wireless_interface_down(void *opaque, const char *ifname)
{
	struct fake_wireless_interface_down *fake =
		(struct fake_wireless_interface_down *)opaque;

	++fake->calls;
	snprintf(fake->ifname, sizeof(fake->ifname), "%s", ifname);
	return fake->status;
}

static int
test_hw_nat_module_probe_fails_closed(void)
{
	int module_loaded = 1;

	if (wireless_radio_module_presence_resolve(0, &module_loaded) != 0 ||
	    module_loaded != 0)
		return 1;
	if (wireless_radio_module_presence_resolve(1, &module_loaded) != 0 ||
	    module_loaded != 1)
		return 1;
	if (wireless_radio_module_presence_resolve(-EACCES, &module_loaded) !=
		    -EACCES || module_loaded != 0)
		return 1;
	if (wireless_radio_module_presence_resolve(-EIO, &module_loaded) !=
		    -EIO || module_loaded != 0)
		return 1;
	if (wireless_radio_module_presence_resolve(INT_MIN, &module_loaded) !=
		    -EIO || module_loaded != 0)
		return 1;
	if (wireless_radio_module_presence_resolve(2, &module_loaded) != -EIO ||
	    module_loaded != 0)
		return 1;
	return wireless_radio_module_presence_resolve(1, NULL) != -EINVAL;
}

static int
test_hw_nat_registration_failure_rolls_back_interface_activation(void)
{
	struct fake_wireless_interface_down fake;
	int rollback_status = -1;
	int status;

	memset(&fake, 0, sizeof(fake));
	status = wireless_radio_registration_failure_rollback(
		"rai0", 0, fake_wireless_interface_down, &fake, &rollback_status);
	if (status != 0 || fake.calls != 0 || rollback_status != 0)
		return 1;

	fake.status = 0;
	status = wireless_radio_registration_failure_rollback(
		"rai0", EIO, fake_wireless_interface_down, &fake, &rollback_status);
	if (status != EIO || fake.calls != 1 || rollback_status != 0 ||
	    strcmp(fake.ifname, "rai0") != 0)
		return 1;

	fake.status = EBUSY;
	status = wireless_radio_registration_failure_rollback(
		"rai0", EACCES, fake_wireless_interface_down, &fake, &rollback_status);
	if (status != EACCES || fake.calls != 2 || rollback_status != EBUSY)
		return 1;

	status = wireless_radio_registration_failure_rollback(
		"rai0", EPERM, NULL, &fake, &rollback_status);
	return status != EPERM || rollback_status != EINVAL || fake.calls != 2;
}

static int
test_main_ap_bridge_attach_failure_rolls_back_interface(void)
{
	struct fake_wireless_interface_down fake;
	int rollback_status = -1;
	int status;

	memset(&fake, 0, sizeof(fake));
	status = wireless_radio_bridge_attach_failure_rollback(
		"ra0", 0, fake_wireless_interface_down, &fake, &rollback_status);
	if (status != 0 || fake.calls != 0 || rollback_status != 0)
		return 1;

	fake.status = 0;
	status = wireless_radio_bridge_attach_failure_rollback(
		"ra0", -ENODEV, fake_wireless_interface_down, &fake,
		&rollback_status);
	if (status != -ENODEV || fake.calls != 1 ||
	    strcmp(fake.ifname, "ra0") != 0 || rollback_status != 0)
		return 1;

	/* Compensation failure is reported separately, never substituted. */
	fake.status = EBUSY;
	status = wireless_radio_bridge_attach_failure_rollback(
		"rai0", -EIO, fake_wireless_interface_down, &fake,
		&rollback_status);
	if (status != -EIO || fake.calls != 2 ||
	    strcmp(fake.ifname, "rai0") != 0 || rollback_status != EBUSY)
		return 1;

	status = wireless_radio_bridge_attach_failure_rollback(
		"rai0", -EACCES, NULL, &fake, &rollback_status);
	return status != -EACCES || rollback_status != EINVAL || fake.calls != 2;
}


static int
test_ap_bridge_startup_result_preserves_errno(void)
{
	int bridge_status;

	bridge_status = wireless_radio_bridge_membership_operation_status(
		1, -1, EACCES);
	if (bridge_status != -EACCES ||
	    wireless_radio_startup_result_with_status(
		    0, bridge_status) != -EACCES ||
	    wireless_radio_startup_failure_errno(0, bridge_status) != EACCES)
		return 1;

	/* A later rollback failure remains secondary to the bridge attach error. */
	if (wireless_radio_startup_result_with_status(0, -ENODEV) != -ENODEV)
		return 1;

	/* Optional APCLI cleanup must retain its exact cause through the result API. */
	if (wireless_radio_startup_result_with_status(0, -ENODEV) != -ENODEV ||
	    wireless_radio_startup_failure_errno(0, -ENODEV) != ENODEV)
		return 1;

	return wireless_radio_startup_result_with_status(1, 0) != 0 ||
	       wireless_radio_startup_result_with_status(0, 0) != -EIO;
}

static int
test_main_ap_m2u_failure_rolls_back_interface(void)
{
	struct fake_wireless_interface_down fake;
	int rollback_status = -1;
	int status;

	memset(&fake, 0, sizeof(fake));
	status = wireless_radio_registration_failure_rollback(
		"rai0", -EIO, fake_wireless_interface_down, &fake,
		&rollback_status);
	if (status != -EIO || fake.calls != 1 || rollback_status != 0 ||
	    strcmp(fake.ifname, "rai0") != 0)
		return 1;

	/* A failed compensation is separate and must block LAN bridge readiness. */
	fake.status = EBUSY;
	status = wireless_radio_registration_failure_rollback(
		"ra0", -EACCES, fake_wireless_interface_down, &fake,
		&rollback_status);
	return status != -EACCES || fake.calls != 2 ||
		rollback_status != EBUSY ||
		wireless_radio_rollback_error_status(rollback_status) != -EBUSY ||
		strcmp(fake.ifname, "ra0") != 0;
}

static int
test_m2u_operation_errno_is_preserved_by_startup_result(void)
{
	int status;

	status = wireless_radio_shutdown_operation_status(-1, EACCES);
	if (status != -EACCES ||
	    wireless_radio_startup_result_with_status(0, status) != -EACCES ||
	    wireless_radio_startup_failure_errno(0, status) != EACCES)
		return 1;
	status = wireless_radio_shutdown_operation_status(-1, 0);
	return status != -EIO ||
	       wireless_radio_startup_result_with_status(0, status) != -EIO;
}

static int
test_guest_isolation_failure_preserves_errno(void)
{
	return wireless_radio_startup_result_with_status(0, -EACCES) != -EACCES ||
	       wireless_radio_startup_failure_errno(0, -EACCES) != EACCES;
}

static int
test_radio_rollback_error_status_is_negative_and_lossless(void)
{
	return wireless_radio_rollback_error_status(0) != 0 ||
	       wireless_radio_rollback_error_status(EIO) != -EIO ||
	       wireless_radio_rollback_error_status(EBUSY) != -EBUSY ||
	       wireless_radio_rollback_error_status(-EACCES) != -EACCES ||
	       wireless_radio_rollback_error_status(INT_MIN) != -EIO ||
	       wireless_radio_bridge_membership_status(1, INT_MIN) != -EIO;
}

static int
test_shutdown_failure_is_sticky(void)
{
	int all_stopped = 1;

	all_stopped = wireless_radio_shutdown_status(all_stopped, 1);
	if (!all_stopped)
		return 1;

	all_stopped = wireless_radio_shutdown_status(all_stopped, 0);
	if (all_stopped)
		return 1;

	/* A later successful stop must not erase an earlier failure. */
	all_stopped = wireless_radio_shutdown_status(all_stopped, 1);
	return all_stopped;
}

static int
test_shutdown_first_error_is_lossless(void)
{
	int first_error = 0;

	first_error = wireless_radio_shutdown_error_status(first_error, EBUSY, 0);
	if (first_error != -EBUSY)
		return 1;
	first_error = wireless_radio_shutdown_error_status(first_error, EACCES, 0);
	if (first_error != -EBUSY)
		return 1;

	if (wireless_radio_shutdown_error_status(0, -1, EAGAIN) != -EAGAIN ||
	    wireless_radio_shutdown_error_status(0, -1, 0) != -EIO ||
	    wireless_radio_shutdown_error_status(0, -EHOSTUNREACH, 0) != -EHOSTUNREACH)
		return 1;

	return wireless_radio_shutdown_result_with_status(1, 0) != 0 ||
		wireless_radio_shutdown_result_with_status(0, 0) != -EIO ||
		wireless_radio_shutdown_result_with_status(0, -EBUSY) != -EBUSY;
}

static int
test_wds_startup_preserves_first_interface_and_bridge_error(void)
{
	int first_error = 0;
	int all_started = 1;
	int status, result;

	/* The first VIF-up errno must survive later bridge and cleanup errors. */
	status = wireless_radio_shutdown_operation_status(-1, EACCES);
	first_error = wireless_radio_shutdown_error_status(
		first_error, status, 0);
	all_started = wireless_radio_startup_status(
		all_started, status == 0);
	first_error = wireless_radio_shutdown_error_status(
		first_error, wireless_radio_bridge_membership_operation_status(
			1, -1, ENODEV), 0);
	first_error = wireless_radio_shutdown_error_status(
		first_error, -EBUSY, 0);
	first_error = wireless_radio_shutdown_error_status(
		first_error, -EIO, 0);
	result = wireless_radio_shutdown_result_with_status(
		all_started, first_error);
	if (first_error != -EACCES || result != -EACCES ||
	    wireless_radio_startup_failure_errno(0, result) != EACCES)
		return 1;

	/* A bridge attach may itself be the first concrete WDS failure. */
	first_error = wireless_radio_shutdown_error_status(
		0, wireless_radio_bridge_membership_operation_status(
			1, -1, ENODEV), 0);
	first_error = wireless_radio_shutdown_error_status(
		first_error, -EBUSY, 0);
	result = wireless_radio_shutdown_result_with_status(0, first_error);
	return first_error != -ENODEV || result != -ENODEV ||
		wireless_radio_startup_failure_errno(0, result) != ENODEV;
}

static int
test_inic_monitor_shutdown_failure_still_attempts_safe_teardown(void)
{
	int all_stopped = 1;

	/* Isolate first, then continue teardown even if the monitor cannot stop. */
	all_stopped = wireless_radio_shutdown_status(all_stopped, 1); /* isolate */
	all_stopped = wireless_radio_shutdown_status(
		all_stopped, wireless_radio_status_success(EIO)); /* monitor */
	if (all_stopped)
		return 1;

	all_stopped = wireless_radio_shutdown_status(all_stopped, 1); /* guest VIF */
	all_stopped = wireless_radio_shutdown_status(all_stopped, 1); /* main VIF */
	all_stopped = wireless_radio_shutdown_status(all_stopped, 1); /* disable RGMII */

	return all_stopped || wireless_radio_shutdown_result(all_stopped) != -EIO;
}

static int
test_incomplete_shutdown_is_reported(void)
{
	return wireless_radio_shutdown_result(1) != 0 ||
	       wireless_radio_shutdown_result(0) >= 0;
}

typedef struct wireless_radio_disable_test_context {
	const char *failed_ifname;
	const char *const *expected_ifnames;
	size_t expected_count;
	size_t call_count;
	int order_mismatch;
} wireless_radio_disable_test_context_t;

static int
wireless_radio_test_disable_interface(void *opaque, const char *ifname)
{
	wireless_radio_disable_test_context_t *context =
		(wireless_radio_disable_test_context_t *)opaque;
	const char *expected = NULL;

	if (!context || !ifname)
		return 0;
	if (context->call_count < context->expected_count)
		expected = context->expected_ifnames[context->call_count];
	if (!expected || strcmp(expected, ifname) != 0)
		context->order_mismatch = 1;
	++context->call_count;
	return !context->failed_ifname ||
		strcmp(context->failed_ifname, ifname) != 0;
}

static int
test_inactive_vif_cleanup_attempts_every_interface(void)
{
	static const char *const ifnames[] = {
		"wds3", "wds2", "wds1", "wds0"
	};
	wireless_radio_disable_test_context_t context = {
		"wds2", ifnames, sizeof(ifnames) / sizeof(ifnames[0]), 0, 0
	};
	int all_stopped;

	all_stopped = wireless_radio_disable_interfaces(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		wireless_radio_test_disable_interface, &context, 1);
	if (all_stopped || context.call_count != 4 || context.order_mismatch)
		return 1;

	context.failed_ifname = NULL;
	context.call_count = 0;
	context.order_mismatch = 0;
	all_stopped = wireless_radio_disable_interfaces(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		wireless_radio_test_disable_interface, &context, 1);
	if (!all_stopped || context.call_count != 4 || context.order_mismatch)
		return 1;

	context.call_count = 0;
	context.order_mismatch = 0;
	all_stopped = wireless_radio_disable_interfaces(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		wireless_radio_test_disable_interface, &context, 0);
	if (all_stopped || context.call_count != 4 || context.order_mismatch)
		return 1;

	return wireless_radio_disable_interfaces(
		NULL, 1, wireless_radio_test_disable_interface, &context, 1) != 0 ||
		wireless_radio_disable_interfaces(ifnames, 4, NULL, &context, 1) != 0;
}

static int
test_startup_cleanup_status_is_independent_of_primary_failure(void)
{
	static const char *const ifnames[] = { "apcli0" };
	wireless_radio_disable_test_context_t context = {
		NULL, ifnames, sizeof(ifnames) / sizeof(ifnames[0]), 0, 0
	};
	int all_started = 0;
	int all_stopped, cleanup_status;

	/* Successful cleanup stays independently successful after startup failed. */
	all_stopped = wireless_radio_disable_interfaces(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		wireless_radio_test_disable_interface, &context, 1);
	all_started = wireless_radio_shutdown_status(all_started, all_stopped);
	cleanup_status = wireless_radio_shutdown_result(all_stopped);
	if (all_started || cleanup_status != 0 ||
	    context.call_count != 1 || context.order_mismatch)
		return 1;

	/* A failed inactive-VIF stop must be reported even with that same prior failure. */
	context.failed_ifname = "apcli0";
	context.call_count = 0;
	context.order_mismatch = 0;
	all_stopped = wireless_radio_disable_interfaces(
		ifnames, sizeof(ifnames) / sizeof(ifnames[0]),
		wireless_radio_test_disable_interface, &context, 1);
	all_started = wireless_radio_shutdown_status(all_started, all_stopped);
	cleanup_status = wireless_radio_shutdown_result(all_stopped);
	return all_started || cleanup_status != -EIO ||
	       context.call_count != 1 || context.order_mismatch;
}

static int
test_startup_failure_is_sticky(void)
{
	int all_started = 1;

	all_started = wireless_radio_startup_status(all_started, 1);
	if (!all_started)
		return 1;

	all_started = wireless_radio_startup_status(all_started, 0);
	if (all_started)
		return 1;

	/* A later successful WDS interface must not erase an earlier failure. */
	all_started = wireless_radio_startup_status(all_started, 1);
	return all_started;
}

static int
test_mlme_publish_failure_is_reported(void)
{
	int all_started = 1;

	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(EIO));
	if (all_started)
		return 1;

	/* A later successful interface must not hide a failed NVRAM publish. */
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(0));
	return wireless_radio_startup_result(all_started) != -EIO;
}

static int
test_incomplete_startup_is_reported(void)
{
	return wireless_radio_startup_result(1) != 0 ||
	       wireless_radio_startup_result(0) >= 0;
}

static int
test_restart_failure_wait_status_is_normalized_and_sticky(void)
{
	return wireless_radio_restart_status(0, 0) != 0 ||
	       wireless_radio_restart_status(0, -1) >= 0 ||
	       wireless_radio_restart_status(0, 1) >= 0 ||
	       wireless_radio_restart_status(0, 256) >= 0 ||
	       wireless_radio_restart_status(-EACCES, 0) != -EACCES ||
	       wireless_radio_restart_status(-EACCES, 256) != -EACCES ||
	       wireless_radio_restart_status(INT_MIN, 0) != -EIO;
}

static int
test_apcli_autoconnect_failure_is_reported(void)
{
	int status = 0;

	status = wireless_radio_restart_status(status, 0);
	status = wireless_radio_restart_status(status, 256);
	if (status != -EIO)
		return 1;

	/* A later successful command must not erase the first failure. */
	status = wireless_radio_restart_status(status, 0);
	return status != -EIO;
}

static int
test_apcli_forced_reenable_failure_is_reported(void)
{
	int status = 0;

	status = wireless_radio_restart_status(status, 0);
	status = wireless_radio_restart_status(status, -1);
	return status != -EIO;
}


static int
test_startup_cleanup_failure_triggers_guest_fail_closed(void)
{
	if (!wireless_restart_start_failure_requires_guest_fail_closed(-EIO, -EBUSY) ||
	    !wireless_restart_start_failure_requires_guest_fail_closed(EIO, -ENODEV) ||
	    wireless_restart_start_failure_requires_guest_fail_closed(-EIO, 0) ||
	    wireless_restart_start_failure_requires_guest_fail_closed(0, -EIO) ||
	    wireless_restart_start_failure_requires_guest_fail_closed(-EIO, 1))
		return 1;

	return 0;
}

static int
test_apcli_wan_action_stops_unavailable_selected_radio(void)
{
	if (wireless_restart_apcli_wan_transition_action(
		    1, 0, 1, 0, 0, 0, 1) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 1, 0, 0, 0, 1) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 1, 0, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 1, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 1, 1, 1, 0) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 0, 1, 0, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_KEEP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 0, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_KEEP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 1, 1, 1, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    wireless_restart_apcli_wan_transition_action(
		    2, 1, 1, 1, 1, 1, 1) != WIRELESS_RESTART_APCLI_WAN_KEEP ||
	    /* A peer failure alone does not stop a primary that stayed up. */
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 1, 1, 1, 1, 0) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    /* A restored peer WISP remains usable when the primary restore fails. */
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 0, 1, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 1, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    /* A restored primary remains usable when only the peer restore fails. */
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 0, 1, 1, 1, 0) != WIRELESS_RESTART_APCLI_WAN_RECONNECT ||
	    /* DBDC peer-start failure rolls both radios back: stop either WISP. */
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 1, 1, 1, 0, 0) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 0, 1, 1, 0, 0) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 0, 1, 1, 0, 0) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    wireless_restart_apcli_wan_transition_action(
		    0, 1, 1, 1, 1, 0, 0) != WIRELESS_RESTART_APCLI_WAN_STOP ||
	    /* The selected peer itself is stopped when its startup failed. */
	    wireless_restart_apcli_wan_transition_action(
		    1, 1, 0, 1, 1, 1, 0) != WIRELESS_RESTART_APCLI_WAN_STOP)
		return 1;

	return 0;
}
static int
test_apcli_wan_recovery_failure_is_reported(void)
{
	/* Both full WAN restart and AP-client reconnect failures are nonzero. */
	if (wireless_radio_restart_status(0, EIO) != -EIO ||
	    wireless_radio_restart_status(0, -ENETDOWN) != -EIO)
		return 1;

	/* A WAN failure must not replace an earlier guest-isolation failure. */
	return wireless_radio_restart_status(-EACCES, EIO) != -EACCES;
}

static int
test_inic_monitor_launch_failure_is_sticky(void)
{
	int all_started = 1;

	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(-EIO));
	if (all_started)
		return 1;

	/* A later successful interface must not erase the monitor failure. */
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(0));
	return all_started;
}

static int
test_inic_force_disable_interface_failure_is_sticky(void)
{
	int all_started = 1;

	/* A failed rai0 ifconfig-down must remain visible after safe teardown succeeds. */
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(-EIO));
	if (all_started)
		return 1;

	all_started = wireless_radio_startup_status(all_started, 1);
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(0));
	all_started = wireless_radio_startup_status(
		all_started, wireless_radio_status_success(0));
	return all_started;
}

static int
test_radio_notification_noop_is_success_only_when_already_at_target(void)
{
	return wireless_radio_notification_result(0, 0, 0) != 0 ||
	       wireless_radio_notification_result(1, 1, 0) != 0;
}

static int
test_radio_notification_successful_transitions(void)
{
	return wireless_radio_notification_result(0, 1, 1) != 0 ||
	       wireless_radio_notification_result(1, 0, 1) != 0;
}

static int
test_radio_notification_failed_transitions_remain_pending(void)
{
	return wireless_radio_notification_result(0, 1, 0) != -EIO ||
	       wireless_radio_notification_result(1, 0, 0) != -EIO ||
	       wireless_radio_notification_result(0, 1, 2) != -EIO;
}

static int
test_manual_toggle_uses_checked_operation_snapshot(void)
{
	return wireless_radio_manual_toggle_result(1, 0, 0, 1) != 0 ||
	       wireless_radio_manual_toggle_result(1, 1, 0, 1) != 0 ||
	       wireless_radio_manual_toggle_result(1, -EACCES, 0, 1) != -EACCES ||
	       wireless_radio_manual_toggle_result(1, INT_MIN, 0, 1) != -EIO ||
	       wireless_radio_manual_toggle_result(1, 2, 0, 1) != -EIO ||
	       wireless_radio_manual_toggle_result(0, 0, 0, 0) != 0 ||
	       wireless_radio_manual_toggle_result(0, 0, 0, 1) != -EIO ||
	       wireless_radio_manual_toggle_result(0, 1, 0, 1) != -EIO ||
	       wireless_radio_manual_toggle_result(0, -EIO, 1, 0) != -EIO;
}

static int
test_disabled_manual_toggle_can_reconcile_power_off(void)
{
	return wireless_radio_manual_toggle_result(0, 1, 1, 0) != 0 ||
	       wireless_radio_manual_toggle_result(0, 0, 1, 0) != 0 ||
	       wireless_radio_manual_toggle_result(0, -EACCES, 1, 0) != -EACCES ||
	       wireless_radio_manual_toggle_result(0, 2, 1, 0) != -EIO ||
	       wireless_radio_manual_toggle_result(0, 0, 0, 1) != -EIO ||
	       wireless_radio_manual_toggle_result(0, 0, 1, 1) != 0;
}

static int
test_manual_toggle_off_survives_radio_flag_read_failure(void)
{
	int enabled = 9;

	/* Explicit OFF does not require a readable radio_x authorization flag. */
	if (wireless_radio_manual_toggle_enable_gate(
		    -EIO, 0, 0, &enabled) != 0 || enabled != 0)
		return 1;

	/* A toggle from an actually powered radio resolves to OFF, too. */
	enabled = 9;
	if (wireless_radio_manual_toggle_enable_gate(
		    -EACCES, 0, 0, &enabled) != 0 || enabled != 0)
		return 1;

	/* An invalid negative read must not leak through the authorization gate. */
	enabled = 9;
	if (wireless_radio_manual_toggle_enable_gate(
		    INT_MIN, 0, 1, &enabled) != -EIO || enabled != 0)
		return 1;

	/* Unknown enable state must never authorize a transition to ON. */
	enabled = 9;
	if (wireless_radio_manual_toggle_enable_gate(
		    -EIO, 0, 1, &enabled) != -EIO || enabled != 0)
		return 1;
	if (wireless_radio_manual_toggle_enable_gate(
		    EACCES, 0, 1, &enabled) != -EACCES || enabled != 0)
		return 1;

	/* A healthy read continues to enforce the disabled-band ON gate. */
	enabled = 9;
	if (wireless_radio_manual_toggle_enable_gate(
		    0, 0, 1, &enabled) != 0 || enabled != 0)
		return 1;
	enabled = 9;
	if (wireless_radio_manual_toggle_enable_gate(
		    0, 1, 1, &enabled) != 0 || enabled != 1)
		return 1;

	return wireless_radio_manual_toggle_enable_gate(
		-EIO, 0, 0, NULL) != -EINVAL;
}
static int
test_radio_control_accepts_already_aligned_state_and_preserves_errors(void)
{
	return wireless_radio_control_result(0) != 0 ||
	       wireless_radio_control_result(1) != 0 ||
	       wireless_radio_control_result(-EACCES) != -EACCES ||
	       wireless_radio_control_result(-EIO) != -EIO ||
	       wireless_radio_control_result(INT_MIN) != -EIO ||
	       wireless_radio_control_result(2) != -EIO;
}

static int
test_radio_notification_status_errors_never_become_noop_success(void)
{
	return wireless_radio_notification_status_result(EIO, 0, 0, 0) != -EIO ||
	       wireless_radio_notification_status_result(-EACCES, 0, 0, 0) != -EACCES ||
	       wireless_radio_notification_status_result(0, -EBUSY, 0, 0) != -EBUSY ||
	       wireless_radio_notification_status_result(INT_MIN, 0, 0, 0) != -EIO ||
	       wireless_radio_notification_status_result(0, INT_MIN, 0, 0) != -EIO ||
	       wireless_radio_notification_status_result(0, 0, 0, 0) != 0 ||
	       wireless_radio_notification_status_result(0, 1, 0, 1) != 0 ||
	       wireless_radio_notification_status_result(0, 0, 0, 1) != -EIO;
}

enum inic_radio_test_event {
	INIC_EVENT_RADIO_ON = 1, INIC_EVENT_RADIO_OFF, INIC_EVENT_PREPARE_ON,
	INIC_EVENT_UNISOLATE, INIC_EVENT_ISOLATE, INIC_EVENT_PUBLISH_ON,
	INIC_EVENT_PUBLISH_OFF
};
typedef struct inic_radio_test_context {
	int radio_on_status, radio_off_status, isolate_status, unisolate_status;
	int isolate_rollback_status, radio_off_rollback_status, radio_on_seen;
	int prepare_status, publish_status, publish_rollback_status;
	int event_count, events[8], publish_count, published_state;
	int publish_commit_on_error[2];
} inic_radio_test_context_t;
static void inic_radio_record(inic_radio_test_context_t *c, int e)
{
	if (c->event_count < (int)(sizeof(c->events) / sizeof(c->events[0])))
		c->events[c->event_count++] = e;
}
static int inic_radio_test_set_power(void *p, int on)
{
	inic_radio_test_context_t *c = (inic_radio_test_context_t *)p;

	inic_radio_record(c, on ? INIC_EVENT_RADIO_ON : INIC_EVENT_RADIO_OFF);
	if (on) {
		c->radio_on_seen = 1;
		return c->radio_on_status;
	}
	if (c->radio_on_seen && c->radio_off_rollback_status != 0)
		return c->radio_off_rollback_status;
	return c->radio_off_status;
}
static int inic_radio_test_set_isolation(void *p, int isolated)
{
	inic_radio_test_context_t *c = (inic_radio_test_context_t *)p;

	inic_radio_record(c, isolated ? INIC_EVENT_ISOLATE : INIC_EVENT_UNISOLATE);
	if (isolated && c->radio_on_seen && c->isolate_rollback_status != 0)
		return c->isolate_rollback_status;
	return isolated ? c->isolate_status : c->unisolate_status;
}
static int inic_radio_test_prepare_on(void *p)
{
	inic_radio_test_context_t *c = (inic_radio_test_context_t *)p;
	inic_radio_record(c, INIC_EVENT_PREPARE_ON);
	return c->prepare_status;
}
static int inic_radio_test_publish(void *p, int on)
{
	inic_radio_test_context_t *c = (inic_radio_test_context_t *)p;
	int call = c->publish_count++;
	int status;

	if (call >= 2)
		return EOVERFLOW;
	inic_radio_record(c, on ? INIC_EVENT_PUBLISH_ON : INIC_EVENT_PUBLISH_OFF);
	status = call == 0 ? c->publish_status : c->publish_rollback_status;
	if (status == 0 || c->publish_commit_on_error[call])
		c->published_state = !!on;
	return status;
}
static const wireless_inic_radio_ops_t inic_radio_test_ops = {
	inic_radio_test_set_power, inic_radio_test_set_isolation,
	inic_radio_test_prepare_on, inic_radio_test_publish
};
static int inic_radio_events_equal(const inic_radio_test_context_t *c,
				   const int *expected, int count)
{
	int i;
	if (c->event_count != count) return 0;
	for (i = 0; i < count; i++) if (c->events[i] != expected[i]) return 0;
	return 1;
}
static int test_inic_radio_enable_orders_power_before_unisolation_and_publication(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE, INIC_EVENT_PUBLISH_ON };
	if (wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != 0) return 1;
	return !inic_radio_events_equal(&c, e, 5) || c.publish_count != 1 || c.published_state != 1;
}
static int test_inic_radio_disable_isolates_before_power_off_and_publication(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF, INIC_EVENT_PUBLISH_OFF };
	if (wireless_inic_radio_transition(0, &inic_radio_test_ops, &c) != 0) return 1;
	return !inic_radio_events_equal(&c, e, 3) || c.publish_count != 1 || c.published_state != 0;
}
static int test_inic_radio_power_on_failure_rolls_back_without_publishing(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON, INIC_EVENT_RADIO_OFF };
	c.radio_on_status = EIO;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EIO ||
	       !inic_radio_events_equal(&c, e, 3) || c.publish_count != 0;
}
static int test_inic_radio_unisolation_failure_rolls_back_and_preserves_cause(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.unisolate_status = EACCES;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EACCES ||
	       !inic_radio_events_equal(&c, e, 6) || c.publish_count != 0;
}

static int
test_inic_radio_unisolation_rollback_failures_are_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	c.unisolate_status = EACCES;
	c.isolate_rollback_status = ENOSPC;
	c.radio_off_rollback_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    1, &inic_radio_test_ops, &c, &cleanup_status) != EACCES)
		return 1;
	return cleanup_status != ENOSPC ||
	       !inic_radio_events_equal(&c, e, 6) || c.publish_count != 0;
}

static int
test_inic_radio_disable_cleanup_failure_is_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	c.isolate_status = EACCES;
	c.radio_off_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    0, &inic_radio_test_ops, &c, &cleanup_status) != EACCES)
		return 1;
	return cleanup_status != EBUSY ||
	       !inic_radio_events_equal(&c, e, 2) || c.publish_count != 0;
}

static int
test_inic_radio_publish_rollback_failures_are_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_PUBLISH_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	c.publish_status = EIO;
	c.publish_commit_on_error[0] = 1;
	c.isolate_rollback_status = ENOSPC;
	c.radio_off_rollback_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    1, &inic_radio_test_ops, &c, &cleanup_status) != EIO)
		return 1;
	return cleanup_status != ENOSPC ||
	       !inic_radio_events_equal(&c, e, 7) || c.publish_count != 1 ||
	       c.published_state != 1;
}

static int test_inic_radio_isolation_failure_still_powers_off_without_publishing(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.isolate_status = EACCES;
	return wireless_inic_radio_transition(0, &inic_radio_test_ops, &c) != EACCES ||
	       !inic_radio_events_equal(&c, e, 2) || c.publish_count != 0;
}
static int
test_inic_radio_start_disable_attempts_power_off_after_isolation_failure(void)
{
	inic_radio_test_context_t isolate_failure = { 0 };
	inic_radio_test_context_t power_failure = { 0 };
	inic_radio_test_context_t success = { 0 };
	const int events[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	isolate_failure.isolate_status = EACCES;
	if (wireless_inic_radio_disable_hardware(
		    &inic_radio_test_ops, &isolate_failure) != EACCES ||
	    !inic_radio_events_equal(&isolate_failure, events, 2) ||
	    isolate_failure.publish_count != 0)
		return 1;

	power_failure.radio_off_status = EBUSY;
	if (wireless_inic_radio_disable_hardware(
		    &inic_radio_test_ops, &power_failure) != EBUSY ||
	    !inic_radio_events_equal(&power_failure, events, 2) ||
	    power_failure.publish_count != 0)
		return 1;

	return wireless_inic_radio_disable_hardware(
		       &inic_radio_test_ops, &success) != 0 ||
	       !inic_radio_events_equal(&success, events, 2) ||
	       success.publish_count != 0;
}

static int test_inic_radio_power_off_failure_does_not_publish(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.radio_off_status = EBUSY;
	return wireless_inic_radio_transition(0, &inic_radio_test_ops, &c) != EBUSY ||
	       !inic_radio_events_equal(&c, e, 2) || c.publish_count != 0;
}

static int
test_inic_start_failure_preserves_primary_errno(void)
{
	int bridge_attach_status;

	bridge_attach_status = wireless_radio_bridge_membership_operation_status(
		1, -1, EACCES);
	return wireless_inic_start_failure_result(EACCES, EBUSY) != -EACCES ||
	       wireless_inic_start_failure_result(-EBUSY, EACCES) != -EBUSY ||
	       wireless_inic_start_failure_result(-1, ENOENT) != -ENOENT ||
	       wireless_inic_start_failure_result(-1, 0) != -EIO ||
	       wireless_inic_start_failure_result(INT_MIN, EACCES) != -EIO ||
	       wireless_inic_start_failure_result(0, EIO) != -EIO ||
	       bridge_attach_status != -EACCES ||
	       wireless_inic_start_failure_result(
		       bridge_attach_status, EACCES) != -EACCES;
}

static int
test_inic_start_cleanup_failure_is_separate_from_primary(void)
{
	/* Cleanup must not replace the startup error returned to the caller. */
	if (wireless_inic_start_failure_result(-EBUSY, EACCES) != -EBUSY)
		return 1;

	/* All cleanup steps succeeding leaves optional AP startup degradable. */
	if (wireless_inic_start_cleanup_failure_status(0, 0, 0) != 0)
		return 1;

	/* The first failed action wins; later rollback attempts remain accounted. */
	if (wireless_inic_start_cleanup_failure_status(EBUSY, EACCES, ENOSPC) !=
	    -EBUSY)
		return 1;
	if (wireless_inic_start_cleanup_failure_status(0, EACCES, ENOSPC) !=
	    -EACCES)
		return 1;
	if (wireless_inic_start_cleanup_failure_status(0, 0, ENOSPC) !=
	    -ENOSPC)
		return 1;

	/* Negative statuses from lower-level helpers are preserved as well. */
	return wireless_inic_start_cleanup_failure_status(0, -EIO, 0) != -EIO;
}

static int
test_inic_force_disable_failure_is_reported_to_bridge(void)
{
	int cleanup_failure_status_out = 0;
	int cleanup_status;

	cleanup_status = wireless_inic_start_cleanup_failure_status(
		0, EACCES, ENOSPC);
	if (cleanup_status != -EACCES)
		return 1;

	cleanup_failure_status_out = wireless_radio_status_merge(
		cleanup_failure_status_out, cleanup_status);
	if (cleanup_failure_status_out != cleanup_status)
		return 1;

	/* A previous cleanup failure keeps precedence over this later failure. */
	cleanup_failure_status_out = wireless_radio_status_merge(
		-EBUSY, cleanup_status);
	return cleanup_failure_status_out != -EBUSY;
}

static int
test_radio_command_wait_status_is_not_misreported_as_errno(void)
{
	return wireless_radio_command_error_status(0, EACCES) != 0 ||
	       wireless_radio_command_error_status(-1, ENOENT) != -ENOENT ||
	       wireless_radio_command_error_status(-1, 0) != -EIO ||
	       wireless_radio_command_error_status(256, 0) != -EIO ||
	       wireless_radio_command_error_status(1, ENOSPC) != -EIO ||
	       wireless_radio_command_status_merge(INT_MIN, 0, 0) != -EIO ||
	       wireless_radio_wait_status_merge(INT_MIN, 0, 0) != -EIO;
}

static int
test_8021x_eval_child_exit_status_is_normalized_before_radio_errno(void)
{
	int result_status;

	result_status = rc_service_eval_failure_errno(1, 0);
	if (result_status != EIO ||
	    wireless_radio_startup_failure_errno(0, result_status) != EIO)
		return 1;
	result_status = rc_service_eval_failure_errno(17, 0);
	if (result_status != EIO ||
	    wireless_radio_startup_failure_errno(0, result_status) != EIO)
		return 1;
	result_status = rc_service_eval_failure_errno(127, 0);
	if (result_status != EIO ||
	    wireless_radio_startup_failure_errno(0, result_status) != EIO)
		return 1;
	result_status = rc_service_eval_failure_errno(255, 0);
	if (result_status != EIO ||
	    wireless_radio_startup_failure_errno(0, result_status) != EIO)
		return 1;

	/* A captured syscall errno remains authoritative; success clears stale errno. */
	result_status = rc_service_eval_failure_errno(-1, ENOENT);
	if (result_status != ENOENT ||
	    wireless_radio_startup_failure_errno(0, result_status) != ENOENT ||
	    rc_service_eval_failure_errno(0, EBUSY) != 0)
		return 1;
	return 0;
}

static int
test_apcli_command_and_wait_errors_preserve_first_errno(void)
{
	return wireless_radio_command_status_merge(0, 0, EACCES) != 0 ||
	       wireless_radio_command_status_merge(0, -1, ENOENT) != -ENOENT ||
	       wireless_radio_command_status_merge(0, -1, 0) != -EIO ||
	       wireless_radio_command_status_merge(0, 256, ENOSPC) != -EIO ||
	       wireless_radio_command_status_merge(-EBUSY, -1, ENOENT) != -EBUSY ||
	       wireless_radio_wait_status_merge(0, 0, ETIMEDOUT) != 0 ||
	       wireless_radio_wait_status_merge(0, -1, ETIMEDOUT) != -ETIMEDOUT ||
	       wireless_radio_wait_status_merge(0, 1, 0) != -EIO ||
	       wireless_radio_wait_status_merge(-EBUSY, -1, ETIMEDOUT) != -EBUSY;
}
static int test_inic_radio_initial_isolation_failure_prevents_power_on(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.isolate_status = EACCES;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EACCES ||
	       !inic_radio_events_equal(&c, e, 2) || c.publish_count != 0;
}

static int test_inic_radio_txpower_failure_rolls_back_without_unisolation(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.prepare_status = EIO;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EIO ||
	       !inic_radio_events_equal(&c, e, 5) || c.publish_count != 0;
}

static int
test_inic_radio_initial_isolation_rollback_failure_is_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	c.isolate_status = EACCES;
	c.radio_off_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    1, &inic_radio_test_ops, &c, &cleanup_status) != EACCES)
		return 1;
	return cleanup_status != EBUSY ||
	       !inic_radio_events_equal(&c, e, 2) || c.publish_count != 0;
}

static int
test_inic_radio_power_enable_rollback_failure_is_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_RADIO_OFF };

	c.radio_on_status = EACCES;
	c.radio_off_rollback_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    1, &inic_radio_test_ops, &c, &cleanup_status) != EACCES)
		return 1;
	return cleanup_status != EBUSY ||
	       !inic_radio_events_equal(&c, e, 3) || c.publish_count != 0;
}

static int
test_inic_radio_txpower_rollback_failures_are_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };

	c.prepare_status = EACCES;
	c.isolate_rollback_status = ENOSPC;
	c.radio_off_rollback_status = EBUSY;
	if (wireless_inic_radio_transition_report_cleanup(
		    1, &inic_radio_test_ops, &c, &cleanup_status) != EACCES)
		return 1;
	return cleanup_status != ENOSPC ||
	       !inic_radio_events_equal(&c, e, 5) || c.publish_count != 0;
}

static int test_inic_radio_enable_publication_failure_rolls_back(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_PUBLISH_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF,
		INIC_EVENT_PUBLISH_OFF };
	c.publish_status = ENOSPC;
	c.publish_commit_on_error[0] = 1;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != ENOSPC ||
	       !inic_radio_events_equal(&c, e, 8) || c.publish_count != 2 ||
	       c.published_state != 0;
}

static int test_inic_radio_disable_publication_failure_is_reported(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF,
		INIC_EVENT_PUBLISH_OFF, INIC_EVENT_PUBLISH_OFF };
	c.publish_status = EIO;
	c.publish_commit_on_error[0] = 1;
	return wireless_inic_radio_transition(0, &inic_radio_test_ops, &c) != EIO ||
	       !inic_radio_events_equal(&c, e, 4) || c.publish_count != 2 ||
	       c.published_state != 0;
}

static int
test_inic_radio_disable_publish_retry_failure_is_reported_separately(void)
{
	inic_radio_test_context_t c = { 0 };
	int cleanup_status = 0;
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF,
		INIC_EVENT_PUBLISH_OFF, INIC_EVENT_PUBLISH_OFF };

	/* Keep the old published ON state when both OFF writes fail. */
	c.published_state = 1;
	c.publish_status = EIO;
	c.publish_rollback_status = ENOSPC;
	if (wireless_inic_radio_transition_report_cleanup(
		    0, &inic_radio_test_ops, &c, &cleanup_status) != EIO)
		return 1;
	return cleanup_status != ENOSPC ||
	       !inic_radio_events_equal(&c, e, 4) || c.publish_count != 2 ||
	       c.published_state != 1;
}

static int
test_inic_radio_enable_publication_rollback_write_failure_preserves_cause(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_PUBLISH_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF,
		INIC_EVENT_PUBLISH_OFF };
	c.publish_status = EIO;
	c.publish_rollback_status = ENOSPC;
	c.publish_commit_on_error[0] = 1;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EIO ||
	       !inic_radio_events_equal(&c, e, 8) || c.publish_count != 2 ||
	       c.published_state != 1;
}

static int
test_inic_radio_enable_publish_retry_skipped_when_power_rollback_fails(void)
{
	inic_radio_test_context_t c = { 0 };
	const int e[] = { INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_ON,
		INIC_EVENT_PREPARE_ON, INIC_EVENT_UNISOLATE,
		INIC_EVENT_PUBLISH_ON, INIC_EVENT_ISOLATE, INIC_EVENT_RADIO_OFF };
	c.publish_status = EIO;
	c.radio_off_status = EBUSY;
	c.publish_commit_on_error[0] = 1;
	return wireless_inic_radio_transition(1, &inic_radio_test_ops, &c) != EIO ||
	       !inic_radio_events_equal(&c, e, 7) || c.publish_count != 1 ||
	       c.published_state != 1;
}

static int test_inic_radio_policy_rejects_incomplete_operations(void)
{
	return wireless_inic_radio_transition(1, NULL, NULL) != -EINVAL;
}

static int
test_txpower_nvram_read_status_fails_closed(void)
{
	int configured = -1;

	/* Missing, empty and whitespace-only values preserve the shared 100 default. */
	if (wireless_txpower_nvram_resolve(0, 0, NULL, &configured) != 0 ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "", &configured) != 0 ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "  \t ", &configured) != 0 ||
	    configured != 100)
		return 1;

	/* Zero is a valid minimum-power setting, not a missing-value sentinel. */
	if (wireless_txpower_nvram_resolve(1, 0, "0", &configured) != 0 ||
	    configured != 0)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, " 73 \t", &configured) != 0 ||
	    configured != 73)
		return 1;

	/* Numeric values outside the supported range retain the legacy 100 clamp. */
	if (wireless_txpower_nvram_resolve(1, 0, "-4", &configured) != 0 ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "101", &configured) != 0 ||
	    configured != 100)
		return 1;

	/* Backend, API-contract and malformed-value errors never become a setting. */
	if (wireless_txpower_nvram_resolve(-1, EACCES, "73", &configured) != EACCES ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(-1, 0, "73", &configured) != EIO ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(2, 0, "73", &configured) != EIO ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, NULL, &configured) != EIO ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "73dBm", &configured) != EINVAL ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "2147483648", &configured) != EINVAL ||
	    configured != 100)
		return 1;
	if (wireless_txpower_nvram_resolve(1, 0, "-2147483649", &configured) != EINVAL ||
	    configured != 100)
		return 1;
	return wireless_txpower_nvram_resolve(1, 0, "73", NULL) != EINVAL;
}

static int
test_gtk_rekey_missing_value_keeps_3600_default(void)
{
	int configured = -1;

	if (wireless_radio_nvram_int_status(
		    0, 0, NULL, 3600, &configured) != 0 ||
	    configured != 3600)
		return 1;
	if (wireless_radio_nvram_int_status(
		    1, 0, "", 3600, &configured) != 0 ||
	    configured != 3600)
		return 1;
	if (wireless_radio_nvram_int_status(
		    1, 0, "  \t ", 3600, &configured) != 0 ||
	    configured != 3600)
		return 1;
	if (wireless_radio_nvram_int_status(
		    1, 0, "0", 3600, &configured) != 0 ||
	    configured != 0)
		return 1;
	if (wireless_radio_nvram_int_status(
		    -1, EIO, NULL, 3600, &configured) != EIO ||
	    configured != 3600)
		return 1;
	return 0;
}

static int
test_txpower_config_value_is_normalized(void)
{
	return wireless_txpower_config_value(INT_MIN) != 100 ||
	       wireless_txpower_config_value(-1) != 100 ||
	       wireless_txpower_config_value(0) != 0 ||
	       wireless_txpower_config_value(1) != 1 ||
	       wireless_txpower_config_value(100) != 100 ||
	       wireless_txpower_config_value(101) != 100 ||
	       wireless_txpower_config_value(INT_MAX) != 100;
}

static int
test_wireless_radio_snapshot_finish_preserves_first_error(void)
{
	if (wireless_radio_snapshot_finish_status(0, 0) != 0)
		return 1;
	if (wireless_radio_snapshot_finish_status(0, EIO) != EIO)
		return 1;
	if (wireless_radio_snapshot_finish_status(EACCES, 0) != EACCES)
		return 1;
	return wireless_radio_snapshot_finish_status(EACCES, EIO) != EACCES;
}

static int
test_8021x_target_follows_radio_schedule(void)
{
	int radio_on = -1;

	/* A configured-on radio outside its schedule must not start 802.1X. */
	if (wireless_radio_restart_target_resolve(
		    0, 1, 0, 0, &radio_on) != 0 || radio_on != 0)
		return 1;
	if (wireless_radio_restart_target_resolve(
		    0, 1, 0, 1, &radio_on) != 0 || radio_on != 1)
		return 1;
	if (wireless_radio_restart_target_resolve(
		    EIO, 1, 0, 1, &radio_on) != EIO || radio_on != 0)
		return 1;
	return 0;
}

static int
test_radio_restart_target_resolve_fails_closed(void)
{
	int radio_on = 1;

	if (wireless_radio_restart_target_resolve(EIO, 0, 0, 1,
						  &radio_on) != EIO || radio_on)
		return 1;
	/* Disabled radios do not need a schedule and remain explicitly off. */
	if (wireless_radio_restart_target_resolve(0, 0, EACCES, 1,
						  &radio_on) != 0 || radio_on)
		return 1;
	if (wireless_radio_restart_target_resolve(0, 1, EACCES, 1,
						  &radio_on) != EACCES || radio_on)
		return 1;
	if (wireless_radio_restart_target_resolve(0, 1, 0, 1,
						  &radio_on) != 0 || radio_on != 1)
		return 1;
	if (wireless_radio_restart_target_resolve(0, 1, 0, 0,
						  &radio_on) != 0 || radio_on)
		return 1;
	return wireless_radio_restart_target_resolve(0, 1, 0, 1, NULL) != EINVAL;
}

static int
test_radio_nvram_flag_status_fails_closed(void)
{
	int enabled = 9;

	if (wireless_radio_nvram_flag_status(0, 0, NULL, &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "   ", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "0", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "1", &enabled) != 0 ||
	    enabled != 1)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, " 2 ", &enabled) != 0 ||
	    enabled != 1)
		return 1;
	if (wireless_radio_nvram_flag_status(-1, EACCES, "1", &enabled) != EACCES ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(-1, 0, "1", &enabled) != EIO ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(2, 0, "1", &enabled) != EIO ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "on", &enabled) != EINVAL ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_flag_status(1, 0, "1x", &enabled) != EINVAL ||
	    enabled != 0)
		return 1;
	return wireless_radio_nvram_flag_status(1, 0, "1", NULL) != EINVAL;
}


static int
test_radio_nvram_binary_flag_status_rejects_nonbinary_values(void)
{
	static const char * const invalid_values[] = {
		"-1", "2", "256", "-2147483648", "2147483647"
	};
	int enabled = 9;
	unsigned int i;

	if (wireless_radio_nvram_binary_flag_status(0, 0, NULL, &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, "", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, "   ", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, "0", &enabled) != 0 ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, "1", &enabled) != 0 ||
	    enabled != 1)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, " 1 ", &enabled) != 0 ||
	    enabled != 1)
		return 1;

	for (i = 0; i < sizeof(invalid_values) / sizeof(invalid_values[0]); ++i) {
		enabled = 9;
		if (wireless_radio_nvram_binary_flag_status(
			    1, 0, invalid_values[i], &enabled) != EINVAL ||
		    enabled != 0)
			return 1;
	}

	if (wireless_radio_nvram_binary_flag_status(-1, EACCES, "1",
						    &enabled) != EACCES ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(-1, 0, "1",
						    &enabled) != EIO ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(2, 0, "1",
						    &enabled) != EIO ||
	    enabled != 0)
		return 1;
	if (wireless_radio_nvram_binary_flag_status(1, 0, "on",
						    &enabled) != EINVAL ||
	    enabled != 0)
		return 1;
	return wireless_radio_nvram_binary_flag_status(1, 0, "1", NULL) != EINVAL;
}

static int
test_manual_flag_target_status_checks_before_toggling(void)
{
	int target = 9, should_write = 9;

	/* Unknown current state must not be inverted into a guessed target. */
	if (wireless_radio_nvram_flag_target_status(EACCES, 0, -1,
						    &target, &should_write) != EACCES ||
	    target != 0 || should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_target_status(-EIO, 1, -1,
						    &target, &should_write) != EIO ||
	    target != 1 || should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_target_status(INT_MIN, 1, -1,
						    &target, &should_write) != EIO ||
	    target != 1 || should_write != 0)
		return 1;

	/* Checked state toggles exactly once in either direction. */
	if (wireless_radio_nvram_flag_target_status(0, 0, -1,
						    &target, &should_write) != 0 ||
	    target != 1 || should_write != 1)
		return 1;
	if (wireless_radio_nvram_flag_target_status(0, 1, -1,
						    &target, &should_write) != 0 ||
	    target != 0 || should_write != 1)
		return 1;

	/* Explicit requests retain no-op and changed-target behavior. */
	if (wireless_radio_nvram_flag_target_status(0, 2, 1,
						    &target, &should_write) != 0 ||
		    target != 1 || should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_target_status(0, 0, 1,
						    &target, &should_write) != 0 ||
		    target != 1 || should_write != 1)
		return 1;

	return wireless_radio_nvram_flag_target_status(0, 0, -1,
						      NULL, &should_write) != EINVAL ||
	       wireless_radio_nvram_flag_target_status(0, 0, -1,
						      &target, NULL) != EINVAL;
}

static int
test_manual_change_plan_reconciles_persisted_noop(void)
{
	int target = 9, should_write = 9, should_apply = 9;

	if (wireless_radio_manual_change_plan_status(
		    0, 1, 1, &target, &should_write, &should_apply) != 0 ||
	    target != 1 || should_write != 0 || should_apply != 1)
		return 1;
	if (wireless_radio_manual_change_plan_status(
		    0, 0, 1, &target, &should_write, &should_apply) != 0 ||
	    target != 1 || should_write != 1 || should_apply != 1)
		return 1;
	/* Guest-disable commands must also reapply teardown when already saved off. */
	if (wireless_radio_manual_change_plan_status(
		    0, 0, 0, &target, &should_write, &should_apply) != 0 ||
	    target != 0 || should_write != 0 || should_apply != 1)
		return 1;
	/* Explicit OFF can still be persisted after an unreadable prior flag. */
	if (wireless_radio_manual_change_plan_status(
		    EACCES, 1, 0, &target, &should_write, &should_apply) != 0 ||
	    target != 0 || should_write != 1 || should_apply != 1)
		return 1;
	/* ON and toggle requests still require a trustworthy prior snapshot. */
	if (wireless_radio_manual_change_plan_status(
		    EACCES, 1, 1, &target, &should_write, &should_apply) != EACCES ||
	    should_write != 0 || should_apply != 0)
		return 1;
	if (wireless_radio_manual_change_plan_status(
		    EACCES, 1, -1, &target, &should_write, &should_apply) != EACCES ||
	    should_write != 0 || should_apply != 0)
		return 1;
	return wireless_radio_manual_change_plan_status(
		0, 1, 1, &target, &should_write, NULL) != EINVAL;
}

static int
test_radio_nvram_write_runtime_reconciliation_requires_readback(void)
{
	/* A successful write needs no readback to authorize runtime apply. */
	if (!wireless_radio_nvram_write_allows_runtime_apply(0, EIO, 0, 1))
		return 1;
	/* A reported failure is reconcilable only after target state is confirmed. */
	if (!wireless_radio_nvram_write_allows_runtime_apply(-1, 0, 1, 1) ||
	    !wireless_radio_nvram_write_allows_runtime_apply(-1, 0, 7, 1) ||
	    !wireless_radio_nvram_write_allows_runtime_apply(-1, 0, 0, 0))
		return 1;
	/* Mismatch and failed readback remain fail-closed. */
	if (wireless_radio_nvram_write_allows_runtime_apply(-1, 0, 0, 1) ||
	    wireless_radio_nvram_write_allows_runtime_apply(-1, EACCES, 1, 1) ||
	    wireless_radio_nvram_write_allows_runtime_apply(-1, 0, 1, 0))
		return 1;
	return 0;
}

static int
test_guest_flag_change_gate_fails_closed_and_detects_changes(void)
{
	int should_write = 9;

	if (wireless_radio_nvram_flag_change_status(EACCES, 0, 0,
						    &should_write) != EACCES ||
	    should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_change_status(-EIO, 0, 1,
						    &should_write) != EIO ||
	    should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_change_status(INT_MIN, 0, 1,
						    &should_write) != EIO ||
	    should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_change_status(0, 0, 0,
						    &should_write) != 0 ||
	    should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_change_status(0, 2, 1,
						    &should_write) != 0 ||
	    should_write != 0)
		return 1;
	if (wireless_radio_nvram_flag_change_status(0, 0, 1,
						    &should_write) != 0 ||
	    should_write != 1)
		return 1;
	if (wireless_radio_nvram_flag_change_status(0, 1, 0,
						    &should_write) != 0 ||
	    should_write != 1)
		return 1;

	return wireless_radio_nvram_flag_change_status(0, 0, 1, NULL) != EINVAL;
}

static int
test_optional_bridge_port_detach_is_idempotent(void)
{
	if (wireless_radio_bridge_membership_status(0, 0) != 0 ||
	    wireless_radio_bridge_membership_status(0, -ENODEV) != 0)
		return 1;

	/* Adding an absent VIF and non-absence detach failures remain fatal. */
	if (wireless_radio_bridge_membership_status(1, -ENODEV) != -ENODEV ||
	    wireless_radio_bridge_membership_status(0, -EIO) != -EIO ||
	    wireless_radio_bridge_membership_status(0, -EACCES) != -EACCES)
		return 1;

	return 0;
}

static int
test_bridge_membership_operation_status_preserves_errno(void)
{
	static const wireless_apcli_cleanup_ops_t ops = {
		wireless_apcli_test_bring_down,
		wireless_apcli_test_detach
	};
	wireless_apcli_cleanup_test_context_t context;
	int interface_status = 0, bridge_status = 0, cleanup_status;
	int status;

	if (wireless_radio_bridge_membership_operation_status(1, -1, EACCES) !=
	    -EACCES ||
	    wireless_radio_bridge_membership_operation_status(1, -1, 0) !=
	    -EIO ||
	    wireless_radio_bridge_membership_operation_status(1, -ENODEV, 0) !=
	    -ENODEV ||
	    wireless_radio_bridge_membership_operation_status(0, -ENODEV, 0) !=
	    0 ||
	    wireless_radio_bridge_membership_operation_status(0, -1, ENODEV) !=
	    0 ||
	    wireless_radio_bridge_membership_operation_status(0, -1, EACCES) !=
	    -EACCES ||
	    wireless_radio_bridge_membership_operation_status(1, EACCES, 0) !=
	    -EACCES ||
	    wireless_radio_bridge_membership_operation_status(1, 0, EIO) != 0)
		return 1;

	/*
	 * APCLI teardown first confirms interface-down, then normalizes the
	 * bridge ioctl's -1/errno pair before treating an absent port as success.
	 */
	if (wireless_apcli_cleanup_bridge_status(
		    1, wireless_radio_bridge_membership_operation_status(
			    0, -1, ENODEV)) != 0 ||
	    wireless_apcli_cleanup_bridge_status(
		    1, wireless_radio_bridge_membership_operation_status(
			    0, -1, EACCES)) != -EACCES ||
	    wireless_apcli_cleanup_bridge_status(
		    1, wireless_radio_bridge_membership_operation_status(
			    0, -1, 0)) != -EIO)
		return 1;

	context.events[0] = context.events[1] = 0;
	context.event_count = 0;
	context.down_status = 0;
	context.detach_status = 0;
	status = wireless_apcli_start_cleanup_run(
		wireless_radio_bridge_membership_operation_status(1, -1, EBUSY),
		&ops, &context, &interface_status, &bridge_status);
	cleanup_status = wireless_apcli_start_cleanup_failure_status(
		interface_status, bridge_status);
	if (status != -EBUSY || cleanup_status != 0 ||
	    context.event_count != 2)
		return 1;

	return 0;
}

static int
test_radio_interface_stop_accepts_absent_vifs_only(void)
{
	if (!wireless_radio_interface_stop_succeeded(0) ||
	    !wireless_radio_interface_stop_succeeded(ENODEV))
		return 1;

	/* Permission, device I/O and generic syscall failures must remain fatal. */
	if (wireless_radio_interface_stop_succeeded(EACCES) ||
	    wireless_radio_interface_stop_succeeded(EPERM) ||
	    wireless_radio_interface_stop_succeeded(EIO) ||
	    wireless_radio_interface_stop_succeeded(-1))
		return 1;

	return 0;
}

static int
test_wireless_radio_main_ap_vif_gate_ignores_other_vifs(void)
{
	int main_ap_ready = -1;

	/* This is the exact main AP sample, not an aggregate of all VIFs. */
	if (wireless_radio_main_ap_vif_ready(0x1, 0, ENODEV, 0x1,
					     &main_ap_ready) != 0 || !main_ap_ready)
		return 1;
	if (wireless_radio_main_ap_vif_ready(0, 0, ENODEV, 0x1,
					     &main_ap_ready) != 0 || main_ap_ready)
		return 1;
	if (wireless_radio_main_ap_vif_ready(-1, ENODEV, ENODEV, 0x1,
					     &main_ap_ready) != 0 || main_ap_ready)
		return 1;
	if (wireless_radio_main_ap_vif_ready(-1, EACCES, ENODEV, 0x1,
					     &main_ap_ready) != -EACCES || main_ap_ready)
		return 1;
	if (wireless_radio_main_ap_vif_ready(-1, 0, ENODEV, 0x1,
					     &main_ap_ready) != -EIO || main_ap_ready)
		return 1;
	return wireless_radio_main_ap_vif_ready(-1, 0, ENODEV, 0x1,
						NULL) != -EINVAL;
}

static int
test_wireless_radio_main_ap_recheck_detects_up_to_down_race(void)
{
	if (wireless_radio_main_ap_recheck_status(1, 1) != 0)
		return 1;
	if (wireless_radio_main_ap_recheck_status(1, 0) != -ENETDOWN)
		return 1;
	/* A disabled/absent main AP is still an allowed initial state. */
	if (wireless_radio_main_ap_recheck_status(0, 0) != 0)
		return 1;
	/* A main AP that appears during VIF discovery may start normally. */
	return wireless_radio_main_ap_recheck_status(0, 1) != 0;
}

static int
test_radio_interface_state_preserves_probe_errors(void)
{
	int is_up = 9;

	/* Successful flags samples retain the actual link state. */
	if (wireless_radio_interface_state(0, 0, ENODEV, 0x1, &is_up) != 0 ||
	    is_up != 0)
		return 1;
	if (wireless_radio_interface_state(0x1, 0, ENODEV, 0x1, &is_up) != 0 ||
	    is_up != 1)
		return 1;

	/* A missing optional interface is the only failed probe treated as off. */
	is_up = 9;
	if (wireless_radio_interface_state(-1, ENODEV, ENODEV, 0x1, &is_up) != 0 ||
	    is_up != 0)
		return 1;

	/* Other failures must not collapse into a false "radio off" snapshot. */
	is_up = 9;
	if (wireless_radio_interface_state(-1, EACCES, ENODEV, 0x1, &is_up) != -EACCES ||
	    is_up != 0)
		return 1;
	if (wireless_radio_interface_state(-1, EPERM, ENODEV, 0x1, &is_up) != -EPERM ||
	    is_up != 0)
		return 1;
	if (wireless_radio_interface_state(-1, EIO, ENODEV, 0x1, &is_up) != -EIO ||
	    is_up != 0)
		return 1;
	if (wireless_radio_interface_state(-1, 0, ENODEV, 0x1, &is_up) != -EIO ||
	    is_up != 0)
		return 1;

	return wireless_radio_interface_state(-1, 0, ENODEV, 0x1, NULL) != -EINVAL;
}

static int
test_radio_interface_aggregate_preserves_or_semantics_and_probe_errors(void)
{
	wireless_radio_interface_snapshot_t snapshots[7];
	int i;
	int is_up = 9;

	/* Any known-up VIF proves ON despite an unrelated failed probe. */
	snapshots[0].status = -EACCES;
	snapshots[0].is_up = 0;
	snapshots[1].status = 0;
	snapshots[1].is_up = 1;
	snapshots[2].status = 0;
	snapshots[2].is_up = 0;
	if (wireless_radio_interfaces_any_up_status(snapshots, 3, &is_up) != 0 ||
	    is_up != 1)
		return 1;

	/*
	 * Exercise each production VIF slot as the sole known-UP interface:
	 * main AP, guest AP, AP-client and WDS0–WDS3. In particular, each
	 * WDS VIF must keep an MLME-backed radio from being classified OFF.
	 */
	for (i = 0; i < 7; ++i) {
		snapshots[i].status = 0;
		snapshots[i].is_up = 0;
	}
	for (i = 0; i < 7; ++i) {
		snapshots[i].is_up = 1;
		if (wireless_radio_interfaces_any_up_status(
			snapshots, 7, &is_up) != 0 || is_up != 1)
			return 1;
		snapshots[i].is_up = 0;
	}

	/* With no known-up VIF, preserve the first permission/ioctl failure. */
	snapshots[0].status = 0;
	snapshots[0].is_up = 0;
	snapshots[1].status = -EACCES;
	snapshots[1].is_up = 0;
	snapshots[2].status = -EIO;
	snapshots[2].is_up = 0;
	is_up = 9;
	if (wireless_radio_interfaces_any_up_status(snapshots, 3, &is_up) != -EACCES ||
	    is_up != 0)
		return 1;
	snapshots[1].status = INT_MIN;
	if (wireless_radio_interfaces_any_up_status(snapshots, 3, &is_up) != -EIO ||
	    is_up != 0)
		return 1;

	/*
	 * The checked interface probe already normalizes ENODEV to success/down;
	 * its aggregate snapshot therefore contains only status 0 for absence.
	 */
	snapshots[0].status = 0;
	snapshots[0].is_up = 0;
	snapshots[1].status = 0;
	snapshots[1].is_up = 0;
	snapshots[2].status = 0;
	snapshots[2].is_up = 0;
	if (wireless_radio_interfaces_any_up_status(snapshots, 3, &is_up) != 0 ||
	    is_up != 0)
		return 1;
	if (wireless_radio_interfaces_any_up_status(NULL, 0, &is_up) != 0 ||
	    is_up != 0)
		return 1;

	return wireless_radio_interfaces_any_up_status(NULL, 1, &is_up) != -EINVAL ||
	       wireless_radio_interfaces_any_up_status(snapshots, 1, NULL) != -EINVAL;
}

static int
test_radio_display_power_value_fails_closed(void)
{
	if (!wireless_radio_display_power_value(0, 1) ||
	    wireless_radio_display_power_value(0, 0) ||
	    wireless_radio_display_power_value(-EIO, 1) ||
	    wireless_radio_display_power_value(EIO, 1))
		return 1;

	return 0;
}


enum {
	WIRELESS_PEER_EVENT_RESTORE = 1,
	WIRELESS_PEER_EVENT_AUTH_START,
	WIRELESS_PEER_EVENT_AUTH_STOP,
	WIRELESS_PEER_EVENT_INTERFACE_STOP,
	WIRELESS_PEER_EVENT_FAIL_CLOSED
};

typedef struct wireless_peer_restore_test_context {
	int events[8];
	int event_count;
	int restore_status;
	int auth_start_status;
	int auth_stop_status;
	int interface_stop_status;
	int fail_closed_count;
	int fail_closed_status;
} wireless_peer_restore_test_context_t;

static void
wireless_peer_restore_test_record(wireless_peer_restore_test_context_t *context,
				  int event)
{
	if (context->event_count <
	    (int)(sizeof(context->events) / sizeof(context->events[0])))
		context->events[context->event_count++] = event;
}

static int
wireless_peer_restore_test_restore(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	wireless_peer_restore_test_record(context, WIRELESS_PEER_EVENT_RESTORE);
	return context->restore_status;
}

static int
wireless_peer_restore_test_start_auth(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	wireless_peer_restore_test_record(context, WIRELESS_PEER_EVENT_AUTH_START);
	return context->auth_start_status;
}

static int
wireless_peer_restore_test_stop_auth(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	wireless_peer_restore_test_record(context, WIRELESS_PEER_EVENT_AUTH_STOP);
	return context->auth_stop_status;
}

static int
wireless_peer_restore_test_stop_interfaces(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	wireless_peer_restore_test_record(context, WIRELESS_PEER_EVENT_INTERFACE_STOP);
	return context->interface_stop_status;
}

static void
wireless_peer_restore_test_fail_closed(void *opaque, int status)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	wireless_peer_restore_test_record(context, WIRELESS_PEER_EVENT_FAIL_CLOSED);
	context->fail_closed_count++;
	context->fail_closed_status = status;
}

static void
wireless_peer_restore_test_reset(wireless_peer_restore_test_context_t *context)
{
	int i;

	for (i = 0; i < (int)(sizeof(context->events) / sizeof(context->events[0])); i++)
		context->events[i] = 0;
	context->event_count = 0;
	context->restore_status = 0;
	context->auth_start_status = 0;
	context->auth_stop_status = 0;
	context->interface_stop_status = 0;
	context->fail_closed_count = 0;
	context->fail_closed_status = 0;
}

static int
wireless_peer_restore_test_events_match(
	const wireless_peer_restore_test_context_t *context,
	const int *expected, int expected_count)
{
	int i;

	if (context->event_count != expected_count)
		return 0;
	for (i = 0; i < expected_count; i++) {
		if (context->events[i] != expected[i])
			return 0;
	}
	return 1;
}

static int
test_dbdc_peer_restore_orders_cleanup_and_fails_closed(void)
{
	static const wireless_restart_peer_restore_ops_t operations = {
		wireless_peer_restore_test_restore,
		wireless_peer_restore_test_start_auth,
		wireless_peer_restore_test_stop_auth,
		wireless_peer_restore_test_stop_interfaces,
		wireless_peer_restore_test_fail_closed
	};
	wireless_peer_restore_test_context_t context;
	int auth_start_status, auth_cleanup_status, interface_cleanup_status;
	int status;
	int expected[5];

	wireless_peer_restore_test_reset(&context);
	auth_start_status = auth_cleanup_status = interface_cleanup_status = -1;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	expected[0] = WIRELESS_PEER_EVENT_RESTORE;
	expected[1] = WIRELESS_PEER_EVENT_AUTH_START;
	if (status != 0 || auth_start_status != 0 || auth_cleanup_status != 0 ||
	    interface_cleanup_status != 0 || context.fail_closed_count != 0 ||
	    !wireless_peer_restore_test_events_match(&context, expected, 2))
		return 1;

	/* A failed interface restore must stop partial VIFs before returning. */
	wireless_peer_restore_test_reset(&context);
	context.restore_status = -ENETDOWN;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	expected[0] = WIRELESS_PEER_EVENT_RESTORE;
	expected[1] = WIRELESS_PEER_EVENT_INTERFACE_STOP;
	if (status != -ENETDOWN || auth_start_status != 0 ||
	    auth_cleanup_status != 0 || interface_cleanup_status != 0 ||
	    context.fail_closed_count != 0 ||
	    !wireless_peer_restore_test_events_match(&context, expected, 2))
		return 1;

	/* Failed partial-interface cleanup must invoke fail-closed exactly once. */
	wireless_peer_restore_test_reset(&context);
	context.restore_status = -ENETDOWN;
	context.interface_stop_status = -EBUSY;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	expected[0] = WIRELESS_PEER_EVENT_RESTORE;
	expected[1] = WIRELESS_PEER_EVENT_INTERFACE_STOP;
	expected[2] = WIRELESS_PEER_EVENT_FAIL_CLOSED;
	if (status != -ENETDOWN || interface_cleanup_status != -EBUSY ||
	    context.fail_closed_count != 1 || context.fail_closed_status != -EBUSY ||
	    !wireless_peer_restore_test_events_match(&context, expected, 3))
		return 1;

	/* Interface shutdown must precede authenticator shutdown. */
	wireless_peer_restore_test_reset(&context);
	context.auth_start_status = -EIO;
	context.auth_stop_status = -EACCES;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	expected[0] = WIRELESS_PEER_EVENT_RESTORE;
	expected[1] = WIRELESS_PEER_EVENT_AUTH_START;
	expected[2] = WIRELESS_PEER_EVENT_INTERFACE_STOP;
	expected[3] = WIRELESS_PEER_EVENT_AUTH_STOP;
	expected[4] = WIRELESS_PEER_EVENT_FAIL_CLOSED;
	if (status != -EIO || auth_start_status != -EIO ||
	    auth_cleanup_status != -EACCES || interface_cleanup_status != 0 ||
	    context.fail_closed_count != 1 || context.fail_closed_status != -EACCES ||
	    !wireless_peer_restore_test_events_match(&context, expected, 5))
		return 1;

	/* Never stop 802.1X while interface shutdown is uncertain. */
	wireless_peer_restore_test_reset(&context);
	context.auth_start_status = -EIO;
	context.auth_stop_status = 0;
	context.interface_stop_status = -EBUSY;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	expected[0] = WIRELESS_PEER_EVENT_RESTORE;
	expected[1] = WIRELESS_PEER_EVENT_AUTH_START;
	expected[2] = WIRELESS_PEER_EVENT_INTERFACE_STOP;
	expected[3] = WIRELESS_PEER_EVENT_FAIL_CLOSED;
	if (status != -EIO || auth_start_status != -EIO ||
	    auth_cleanup_status != -ECANCELED || interface_cleanup_status != -EBUSY ||
	    context.fail_closed_count != 1 || context.fail_closed_status != -EBUSY ||
	    !wireless_peer_restore_test_events_match(&context, expected, 4))
		return 1;

	/* An auth stop error must not override a failed VIF shutdown. */
	wireless_peer_restore_test_reset(&context);
	context.auth_start_status = -EIO;
	context.auth_stop_status = -EACCES;
	context.interface_stop_status = -EBUSY;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EIO || auth_cleanup_status != -ECANCELED ||
	    interface_cleanup_status != -EBUSY || context.fail_closed_count != 1 ||
	    context.fail_closed_status != -EBUSY ||
	    !wireless_peer_restore_test_events_match(&context, expected, 4))
		return 1;

	/* The helper rejects incomplete operations/output contracts. */
	if (wireless_restart_peer_restore_run(
		    NULL, &context, &auth_start_status,
		    &auth_cleanup_status, &interface_cleanup_status) != -EINVAL ||
	    wireless_restart_peer_restore_run(
		    &operations, &context, NULL,
		    &auth_cleanup_status, &interface_cleanup_status) != -EINVAL)
		return 1;

	return 0;
}

static int
test_dbdc_authenticator_restore_mask_requires_confirmed_stops(void)
{
	if (wireless_restart_authenticator_stop_status(-EIO, 1, 0, EIO) != 0 ||
	    wireless_restart_authenticator_stop_status(-EIO, 0, 1, 0) != -EIO ||
	    wireless_restart_authenticator_stop_status(0, 0, 1, 0) != -EBUSY ||
	    wireless_restart_authenticator_stop_status(0, 0, 0, EACCES) != -EACCES)
		return 1;

	if (wireless_restart_authenticator_stop_errno(-EIO, EACCES, 1, ENOENT) != EACCES ||
	    wireless_restart_authenticator_stop_errno(0, 0, 1, 0) != EBUSY ||
	    wireless_restart_authenticator_stop_errno(0, 0, 0, ENOENT) != ENOENT ||
	    wireless_restart_authenticator_stop_errno(0, 0, 0, 0) != EIO ||
	    wireless_restart_authenticator_stop_errno(1, 0, 1, 0) != 1)
		return 1;

	if (wireless_restart_auth_restore_mask(0, 0, 0) !=
		    WIRELESS_RESTART_AUTH_RESTORE_PRIMARY ||
	    wireless_restart_auth_restore_mask(0, 1, 0) !=
		    (WIRELESS_RESTART_AUTH_RESTORE_PRIMARY |
		     WIRELESS_RESTART_AUTH_RESTORE_PEER) ||
	    wireless_restart_auth_restore_mask(-EIO, 1, 0) !=
		    WIRELESS_RESTART_AUTH_RESTORE_PEER ||
	    wireless_restart_auth_restore_mask(0, 1, -EIO) !=
		    WIRELESS_RESTART_AUTH_RESTORE_PRIMARY ||
	    wireless_restart_auth_restore_mask(0, 2, 0) != 0)
		return 1;

	return 0;
}


static int
test_restart_failure_status_and_errno_preserve_initiator(void)
{
    return wireless_restart_failure_status(-EACCES, EBUSY) != -EACCES ||
           wireless_restart_failure_status(-1, ENOSPC) != -ENOSPC ||
           wireless_restart_failure_status(-1, 0) != -EIO ||
           wireless_restart_failure_status(ENOSPC, EACCES) != -ENOSPC ||
           wireless_restart_failure_status(0, EBUSY) != 0 ||
           wireless_restart_failure_errno(-EACCES, EBUSY) != EACCES ||
           wireless_restart_failure_errno(-1, ENOSPC) != ENOSPC ||
           wireless_restart_failure_errno(-1, 0) != EIO ||
           wireless_restart_failure_errno(ENOSPC, EACCES) != ENOSPC ||
           wireless_restart_failure_errno(0, EBUSY) != 0;
}

static int
test_watchdog_schedule_snapshot_resolve_keeps_radio_and_guest_status_separate(void)
{
	wireless_watchdog_schedule_snapshot_t snapshot;

	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, 0, 1, 0, 1, 0, &snapshot) != 0 ||
	    snapshot.radio_status != 0 || snapshot.guest_status != 0 ||
	    snapshot.radio_enabled != 1 || snapshot.radio_on != 1 ||
	    snapshot.guest_on != 1)
		return 1;

	/* Disabled or scheduled-OFF radios do not request guest settings. */
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 0, EIO, 1, 0, EACCES, 1, EIO, 1, 0, &snapshot) != 0 ||
	    snapshot.radio_status != 0 || snapshot.guest_status != 0 ||
	    snapshot.radio_enabled || snapshot.radio_on || snapshot.guest_on)
		return 1;
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 0, 0, EACCES, 1, EIO, 1, 0, &snapshot) != 0 ||
	    snapshot.radio_status != 0 || snapshot.guest_status != 0 ||
	    snapshot.radio_enabled != 1 || snapshot.radio_on || snapshot.guest_on)
		return 1;

	/* A radio read/schedule failure prevents a partial guest publication. */
	if (wireless_watchdog_schedule_snapshot_resolve(
		    EACCES, 1, EIO, 1, 0, 0, 1, 0, 1, EBUSY, &snapshot) != 0 ||
	    snapshot.radio_status != EACCES || snapshot.guest_status != 0 ||
	    snapshot.radio_enabled || snapshot.radio_on || snapshot.guest_on)
		return 1;
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, EINVAL, 1, 0, 0, 1, 0, 1, 0, &snapshot) != 0 ||
	    snapshot.radio_status != EINVAL || snapshot.guest_status != 0 ||
	    snapshot.radio_enabled || snapshot.radio_on)
		return 1;

	/* A guest failure must not suppress a valid radio transition. */
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, EACCES, 0, 0, 0, 0, &snapshot) != 0 ||
	    snapshot.radio_status != 0 || snapshot.guest_status != EACCES ||
	    snapshot.radio_enabled != 1 || snapshot.radio_on != 1 ||
	    snapshot.guest_on)
		return 1;
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, 0, 1, EINVAL, 1, 0, &snapshot) != 0 ||
	    snapshot.radio_status != 0 || snapshot.guest_status != EINVAL ||
	    snapshot.radio_on != 1 || snapshot.guest_on)
		return 1;

	/* One close failure invalidates both consumers that used the transaction. */
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, 0, 1, 0, 1, EIO, &snapshot) != 0 ||
	    snapshot.radio_status != EIO || snapshot.guest_status != EIO ||
	    snapshot.radio_enabled || snapshot.radio_on || snapshot.guest_on)
		return 1;
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, 0, 0, 0, 0, EIO, &snapshot) != 0 ||
	    snapshot.radio_status != EIO || snapshot.guest_status != EIO)
		return 1;
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 0, 0, 0, 0, 0, 0, EIO, &snapshot) != 0 ||
	    snapshot.radio_status != EIO || snapshot.guest_status != 0)
		return 1;

	/* The first guest read error wins over a later transaction-close error. */
	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, EACCES, 1, EIO, 1, EIO, &snapshot) != 0 ||
	    snapshot.radio_status != EIO || snapshot.guest_status != EACCES)
		return 1;

	if (wireless_watchdog_schedule_snapshot_resolve(
		    0, 1, 0, 1, 1, 0, 1, 0, 1, 0, NULL) != EINVAL)
		return 1;
	return 0;
}

int
main(void)
{
	if (test_watchdog_schedule_snapshot_resolve_keeps_radio_and_guest_status_separate() ||
	    test_wireless_radio_mode_x_status() ||
	    test_wireless_ap_mode_snapshot_resolve_is_binary_and_fails_closed() ||
	    test_apcli_rollback_keeps_bridge_when_interface_stop_fails() ||
	    test_apcli_cleanup_failure_is_separate_from_primary_start_failure() ||
	    test_apcli_failure_errno_preserves_primary_and_cleanup_causes() ||
	    test_apcli_cleanup_normalizes_absent_interface_and_bridge() ||
	    test_apcli_wisp_config_fails_closed() ||
	    test_apcli_start_snapshot_resolve_is_coherent_and_fails_closed() ||
	    test_apcli_reconnect_snapshot_resolve_is_coherent_and_fails_closed() ||
	    test_apcli_wisp_config_resolve_preserves_staged_read_errors() ||
	    test_apcli_wisp_active_resolve_preserves_radio_gate() ||
	    test_apcli_wisp_bridge_membership_fails_closed() ||
	    test_wds_interface_selection_matches_configured_count() ||
	    test_wds_config_defaults_and_checked_count_validation() ||
	    test_wds_start_snapshot_resolve_uses_one_coherent_active_configuration() ||
	    test_wds_startup_errno_matches_returned_status() ||
	    test_wireless_radio_error_status_is_negative_and_lossless() ||
	    test_radio_state_transition_reads_state_before_power() ||
	    test_radio_state_transition_restores_previous_power_after_publish_failure() ||
	    test_radio_state_transition_restores_already_on_state_after_publish_failure() ||
	    test_radio_state_transition_preserves_primary_and_rollback_errors() ||
	    test_radio_state_transition_reports_failed_previous_state_publication() ||
	    test_radio_state_transition_restores_previous_power_after_command_failure() ||
	    test_radio_state_transition_read_failure_prevents_power_change() ||
	    test_radio_state_transition_rejects_incomplete_operations() ||
	    test_manual_flag_target_status_checks_before_toggling() ||
	    test_manual_change_plan_reconciles_persisted_noop() ||
	    test_radio_nvram_write_runtime_reconciliation_requires_readback() ||
	    test_guest_flag_change_gate_fails_closed_and_detects_changes() ||
	    test_optional_bridge_port_detach_is_idempotent() ||
	    test_bridge_membership_operation_status_preserves_errno() ||
	    test_radio_interface_stop_accepts_absent_vifs_only() ||
	    test_wireless_radio_main_ap_vif_gate_ignores_other_vifs() ||
	    test_wireless_radio_main_ap_recheck_detects_up_to_down_race() ||
    test_radio_interface_state_preserves_probe_errors() ||
	    test_radio_interface_aggregate_preserves_or_semantics_and_probe_errors() ||
	    test_radio_display_power_value_fails_closed() ||
	    test_wireless_radio_snapshot_finish_preserves_first_error() ||
    test_8021x_target_follows_radio_schedule() ||
    test_radio_restart_target_resolve_fails_closed() ||
	    test_radio_nvram_flag_status_fails_closed() ||
	    test_radio_nvram_binary_flag_status_rejects_nonbinary_values() ||
	    test_txpower_nvram_read_status_fails_closed() ||
	    test_gtk_rekey_missing_value_keeps_3600_default() ||
	    test_inic_start_enable_gate_fails_closed() ||
	    test_txpower_config_value_is_normalized() ||
	    test_success_is_published() ||
	    test_interface_failures_are_not_published() ||
	    test_interface_and_hw_nat_failures_preserve_first_error() ||
    test_early_marker_error_precedes_later_restart_failures() ||
	    test_hw_nat_module_probe_fails_closed() ||
	    test_hw_nat_registration_failure_rolls_back_interface_activation() ||
	    test_main_ap_bridge_attach_failure_rolls_back_interface() ||
	    test_ap_bridge_startup_result_preserves_errno() ||
	    test_main_ap_m2u_failure_rolls_back_interface() ||
	    test_m2u_operation_errno_is_preserved_by_startup_result() ||
	    test_guest_isolation_failure_preserves_errno() ||
	    test_radio_rollback_error_status_is_negative_and_lossless() ||
	    test_shutdown_failure_is_sticky() ||
	    test_shutdown_first_error_is_lossless() ||
    test_wds_startup_preserves_first_interface_and_bridge_error() ||
	    test_inic_monitor_shutdown_failure_still_attempts_safe_teardown() ||
	    test_incomplete_shutdown_is_reported() ||
	    test_inactive_vif_cleanup_attempts_every_interface() ||
	    test_startup_cleanup_status_is_independent_of_primary_failure() ||
	    test_startup_failure_is_sticky() ||
	    test_mlme_publish_failure_is_reported() ||
	    test_incomplete_startup_is_reported() ||
	    test_restart_failure_wait_status_is_normalized_and_sticky() ||
	    test_apcli_autoconnect_failure_is_reported() ||
	    test_apcli_forced_reenable_failure_is_reported() ||
	    test_apcli_wan_action_stops_unavailable_selected_radio() ||
	    test_apcli_wan_recovery_failure_is_reported() ||
	    test_startup_cleanup_failure_triggers_guest_fail_closed() ||
	    test_inic_monitor_launch_failure_is_sticky() ||
	    test_inic_force_disable_interface_failure_is_sticky() ||
	    test_radio_notification_noop_is_success_only_when_already_at_target() ||
	    test_radio_notification_successful_transitions() ||
	    test_radio_notification_failed_transitions_remain_pending() ||
	    test_radio_notification_status_errors_never_become_noop_success() ||
	    test_manual_toggle_uses_checked_operation_snapshot() ||
	    test_disabled_manual_toggle_can_reconcile_power_off() ||
	    test_manual_toggle_off_survives_radio_flag_read_failure() ||
	    test_radio_control_accepts_already_aligned_state_and_preserves_errors() ||
	    test_inic_radio_enable_orders_power_before_unisolation_and_publication() ||
	    test_inic_radio_disable_isolates_before_power_off_and_publication() ||
	    test_inic_radio_power_on_failure_rolls_back_without_publishing() ||
	    test_inic_radio_power_enable_rollback_failure_is_reported_separately() ||
	    test_inic_radio_unisolation_failure_rolls_back_and_preserves_cause() ||
	    test_inic_radio_unisolation_rollback_failures_are_reported_separately() ||
	    test_inic_radio_isolation_failure_still_powers_off_without_publishing() ||
	    test_inic_radio_disable_cleanup_failure_is_reported_separately() ||
	    test_inic_radio_start_disable_attempts_power_off_after_isolation_failure() ||
	    test_inic_radio_power_off_failure_does_not_publish() ||
	    test_inic_start_failure_preserves_primary_errno() ||
	    test_inic_start_cleanup_failure_is_separate_from_primary() ||
	    test_inic_force_disable_failure_is_reported_to_bridge() ||
	    test_radio_command_wait_status_is_not_misreported_as_errno() ||
	    test_8021x_eval_child_exit_status_is_normalized_before_radio_errno() ||
	    test_apcli_command_and_wait_errors_preserve_first_errno() ||
	    test_inic_radio_initial_isolation_failure_prevents_power_on() ||
	    test_inic_radio_initial_isolation_rollback_failure_is_reported_separately() ||
	    test_inic_radio_txpower_failure_rolls_back_without_unisolation() ||
	    test_inic_radio_txpower_rollback_failures_are_reported_separately() ||
	    test_inic_radio_enable_publication_failure_rolls_back() ||
	    test_inic_radio_publish_rollback_failures_are_reported_separately() ||
	    test_inic_radio_disable_publication_failure_is_reported() ||
	    test_inic_radio_disable_publish_retry_failure_is_reported_separately() ||
	    test_inic_radio_enable_publication_rollback_write_failure_preserves_cause() ||
	    test_inic_radio_enable_publish_retry_skipped_when_power_rollback_fails() ||
	    test_inic_radio_policy_rejects_incomplete_operations() ||
	test_dbdc_peer_restore_orders_cleanup_and_fails_closed() ||
	test_dbdc_authenticator_restore_mask_requires_confirmed_stops() ||
	    test_restart_failure_status_and_errno_preserve_initiator()) {
		fprintf(stderr, "Wireless interface status policy: FAIL\n");
		return 1;
	}

	printf("Wireless radio and interface lifecycle policies: PASS\n");
	return 0;
}
