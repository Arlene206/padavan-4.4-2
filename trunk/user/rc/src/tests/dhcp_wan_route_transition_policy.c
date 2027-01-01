#include <assert.h>
#include <errno.h>
#include <string.h>

#include "dhcp_wan_route_transition_policy.h"
#include "route_status_policy.h"
#include "service_start_status.h"
#include <limits.h>



enum {
	TRANSITION_DELETE_HOST = 1,
	TRANSITION_DELETE_DEFAULT,
	TRANSITION_DELETE_DHCP,
	TRANSITION_RESTORE_ADDRESS,
	TRANSITION_RESTORE_ROUTES
};

struct dhcp_wan_route_transition_fixture {
	int delete_host_status;
	int delete_default_status;
	int delete_dhcp_status;
	int restore_address_status;
	int restore_routes_status;
	int order[8];
	unsigned int call_count;
};

static int
dhcp_wan_transition_record(
	struct dhcp_wan_route_transition_fixture *fixture, int operation,
	int operation_status)
{
	if (!fixture)
		return EINVAL;
	if (fixture->call_count >=
	    sizeof(fixture->order) / sizeof(fixture->order[0]))
		return EOVERFLOW;
	fixture->order[fixture->call_count++] = operation;
	return operation_status;
}

static int
dhcp_wan_transition_delete_host(void *opaque)
{
	struct dhcp_wan_route_transition_fixture *fixture =
		(struct dhcp_wan_route_transition_fixture *)opaque;

	return dhcp_wan_transition_record(
		fixture, TRANSITION_DELETE_HOST, fixture->delete_host_status);
}

static int
dhcp_wan_transition_delete_default(void *opaque)
{
	struct dhcp_wan_route_transition_fixture *fixture =
		(struct dhcp_wan_route_transition_fixture *)opaque;

	return dhcp_wan_transition_record(
		fixture, TRANSITION_DELETE_DEFAULT,
		fixture->delete_default_status);
}

static int
dhcp_wan_transition_delete_dhcp(void *opaque)
{
	struct dhcp_wan_route_transition_fixture *fixture =
		(struct dhcp_wan_route_transition_fixture *)opaque;

	return dhcp_wan_transition_record(
		fixture, TRANSITION_DELETE_DHCP, fixture->delete_dhcp_status);
}

static int
dhcp_wan_transition_restore_address(void *opaque)
{
	struct dhcp_wan_route_transition_fixture *fixture =
		(struct dhcp_wan_route_transition_fixture *)opaque;

	return dhcp_wan_transition_record(
		fixture, TRANSITION_RESTORE_ADDRESS,
		fixture->restore_address_status);
}

static int
dhcp_wan_transition_restore_routes(void *opaque)
{
	struct dhcp_wan_route_transition_fixture *fixture =
		(struct dhcp_wan_route_transition_fixture *)opaque;

	return dhcp_wan_transition_record(
		fixture, TRANSITION_RESTORE_ROUTES,
		fixture->restore_routes_status);
}

struct dhcp_wan_route_snapshot_fixture {
	const char *prefix;
	const char *routes;
	const char *routes_rfc;
	const char *routes_ms;
	int status;
	unsigned int calls;
};

static int
dhcp_wan_route_snapshot_fixture_restore(
	void *opaque, const char *prefix, const char *routes,
	const char *routes_rfc, const char *routes_ms)
{
	struct dhcp_wan_route_snapshot_fixture *fixture =
		(struct dhcp_wan_route_snapshot_fixture *)opaque;

	if (!fixture)
		return EINVAL;
	fixture->prefix = prefix;
	fixture->routes = routes;
	fixture->routes_rfc = routes_rfc;
	fixture->routes_ms = routes_ms;
	++fixture->calls;
	return fixture->status;
}


static const struct dhcp_wan_route_transition_ops
dhcp_wan_transition_test_ops = {
	dhcp_wan_transition_delete_host,
	dhcp_wan_transition_delete_default,
	dhcp_wan_transition_delete_dhcp,
	dhcp_wan_transition_restore_address,
	dhcp_wan_transition_restore_routes
};

static void
test_previous_gateway_cleanup_requires_usable_unicast(void)
{
	assert(dhcp_wan_route_transition_old_gateway_is_valid("192.0.2.1"));
	assert(dhcp_wan_route_transition_old_gateway_is_valid("10.0.0.1"));
	/* Prior firmware snapshots may use inet_aton() shorthand/octal forms. */
	assert(dhcp_wan_route_transition_old_gateway_is_valid("192.0.2"));
	assert(dhcp_wan_route_transition_old_gateway_is_valid(
		"0300.0000.0002.0001"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid(NULL));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid(""));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("0.0.0.0"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("127.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("224.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("240.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("255.255.255.255"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid("192.0.2.999"));
}

static void
test_old_gateway_snapshot_requires_empty_or_safe_value(void)
{
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status("", 0) == 0);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"192.0.2.1", 0) == 0);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"192.0.2.1", 1) == 0);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"192.0.2", 0) == 0);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"0.0.0.0", 1) == 0);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		NULL, 1) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"0.0.0.0", 0) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"127.0.0.1", 1) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"224.0.0.1", 1) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"255.255.255.255", 1) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"192.0.2.999", 1) == EINVAL);
	assert(dhcp_wan_route_transition_old_gateway_snapshot_status(
		"192.0.2.1", 2) == EINVAL);
}

static void
test_man_gateway_snapshot_requires_complete_address_tuple(void)
{
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"", 1, 0, 0) == 0);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"0.0.0.0", 1, 0, 0) == 0);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 1, 1, 1) == 0);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2", 1, 1, 1) == 0);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 0, 1, 1) == 0);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 1, 0, 1) == EINVAL);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 1, 1, 0) == EINVAL);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 1, 0, 0) == EINVAL);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"0.0.0.0", 0, 1, 1) == EINVAL);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.999", 1, 1, 1) == EINVAL);
	assert(dhcp_wan_route_transition_man_gateway_snapshot_status(
		"192.0.2.1", 1, 2, 1) == EINVAL);
}

static void
test_zero_conf_requires_previous_dhcp_routes_to_be_cleared(void)
{
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "", "", "") == 0);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"192.0.2.1", "", "", "", "") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "198.51.100.53", "", "", "") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "10.0.0.0/8 192.0.2.1", "", "") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "", "10.0.0.0/8 192.0.2.1", "") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "", "", "0.0.0.0/0 0.0.0.0") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"0.0.0.0", "", "", "", "") == EBUSY);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		NULL, "", "", "", "") == EINVAL);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", NULL, "", "", "") == EINVAL);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", NULL, "", "") == EINVAL);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "", NULL, "") == EINVAL);
	assert(dhcp_wan_route_transition_zero_conf_previous_state_status(
		"", "", "", "", NULL) == EINVAL);
}

static void
test_classless_direct_default_suppresses_legacy_gateway_route(void)
{
	assert(dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "0.0.0.0/0 0.0.0.0", ""));
	assert(dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "", "0.0.0.0/0 0.0.0.0"));
	/* Matching unicast classless routes do not replace interface-metric defaults. */
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"192.0.2.1", "0.0.0.0/0 192.0.2.1", ""));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"192.0.2.1", "", "0.0.0.0/0 192.0.2.1"));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"192.0.2.2", "0.0.0.0/0 192.0.2.1", ""));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "0.0.0.0/0 192.0.2.1", ""));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"192.0.2.1", "192.0.2.0/24 192.0.2.1", ""));
	/* A non-empty RFC3442 list takes precedence over option 249. */
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "192.0.2.0/24 192.0.2.2",
		"0.0.0.0/0 0.0.0.0"));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "", ""));
	assert(!dhcp_wan_route_transition_old_default_is_manifest_direct(
		"0.0.0.0", "", "malformed"));

	assert(!dhcp_wan_route_transition_old_gateway_is_valid("0.0.0.0"));
	assert(dhcp_wan_route_transition_old_gateway_is_valid_or_direct("0.0.0.0"));
	assert(dhcp_wan_route_transition_old_gateway_is_valid_or_direct("192.0.2.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct(NULL));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct(""));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("0.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("127.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("224.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("240.0.0.1"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("255.255.255.255"));
	assert(!dhcp_wan_route_transition_old_gateway_is_valid_or_direct("192.0.2.999"));
}

static void
test_rollback_restores_only_confirmed_deleted_routes(void)
{
	assert(dhcp_wan_route_transition_delete_removed(0));
	assert(!dhcp_wan_route_transition_delete_removed(ESRCH));
	assert(!dhcp_wan_route_transition_delete_removed(ENOENT));
	assert(!dhcp_wan_route_transition_delete_removed(EIO));
}

static void
test_route_transition_attempts_all_deletes_and_both_rollbacks(void)
{
	struct dhcp_wan_route_transition_fixture fixture;
	int rollback_status = EDOM;

	memset(&fixture, 0, sizeof(fixture));
	fixture.delete_host_status = EIO;
	fixture.delete_default_status = EBUSY;
	fixture.delete_dhcp_status = ENOENT;
	fixture.restore_address_status = EACCES;
	fixture.restore_routes_status = ENOSPC;

	assert(dhcp_wan_route_transition_apply(
		1, 1, 1, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == EIO);
	assert(rollback_status == EACCES);
	assert(fixture.call_count == 5U);
	assert(fixture.order[0] == TRANSITION_DELETE_HOST);
	assert(fixture.order[1] == TRANSITION_DELETE_DEFAULT);
	assert(fixture.order[2] == TRANSITION_DELETE_DHCP);
	assert(fixture.order[3] == TRANSITION_RESTORE_ADDRESS);
	assert(fixture.order[4] == TRANSITION_RESTORE_ROUTES);
}

static void
test_route_transition_treats_absent_routes_as_success(void)
{
	struct dhcp_wan_route_transition_fixture fixture;
	int rollback_status = EDOM;

	memset(&fixture, 0, sizeof(fixture));
	fixture.delete_host_status = ESRCH;
	fixture.delete_default_status = ESRCH;
	fixture.delete_dhcp_status = ESRCH;

	assert(dhcp_wan_route_transition_apply(
		1, 1, 1, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fixture.call_count == 3U);
	assert(fixture.order[0] == TRANSITION_DELETE_HOST);
	assert(fixture.order[1] == TRANSITION_DELETE_DEFAULT);
	assert(fixture.order[2] == TRANSITION_DELETE_DHCP);
}

static void
test_transition_replays_the_captured_old_route_strings(void)
{
	struct dhcp_wan_route_snapshot_fixture fixture;
	const char *old_routes = "198.51.100.0/24 198.51.100.1";
	const char *old_routes_rfc = "0.0.0.0/0 0.0.0.0";
	const char *old_routes_ms = "203.0.113.0/24 203.0.113.1";

	memset(&fixture, 0, sizeof(fixture));
	assert(dhcp_wan_route_transition_restore_dhcp_snapshot(
		"wanx_", old_routes, old_routes_rfc, old_routes_ms,
		dhcp_wan_route_snapshot_fixture_restore, &fixture) == 0);
	assert(fixture.calls == 1U);
	assert(strcmp(fixture.prefix, "wanx_") == 0);
	assert(strcmp(fixture.routes, old_routes) == 0);
	assert(strcmp(fixture.routes_rfc, old_routes_rfc) == 0);
	assert(strcmp(fixture.routes_ms, old_routes_ms) == 0);

	fixture.status = EIO;
	assert(dhcp_wan_route_transition_restore_dhcp_snapshot(
		"manv_", "", "0.0.0.0/0 0.0.0.0", "",
		dhcp_wan_route_snapshot_fixture_restore, &fixture) == EIO);
	assert(fixture.calls == 2U);
	assert(strcmp(fixture.prefix, "manv_") == 0);
	assert(strcmp(fixture.routes_rfc, "0.0.0.0/0 0.0.0.0") == 0);
	assert(dhcp_wan_route_transition_restore_dhcp_snapshot(
		NULL, "", "", "", dhcp_wan_route_snapshot_fixture_restore,
		&fixture) == EINVAL);
	assert(dhcp_wan_route_transition_restore_dhcp_snapshot(
		"wanx_", NULL, "", "", dhcp_wan_route_snapshot_fixture_restore,
		&fixture) == EINVAL);
	assert(dhcp_wan_route_transition_restore_dhcp_snapshot(
		"wanx_", "", "", "", NULL, &fixture) == EINVAL);
}


static void
test_route_transition_snapshot_abort_keeps_primary_error(void)
{
	struct dhcp_wan_route_transition_fixture fixture;
	int rollback_status = EDOM;

	memset(&fixture, 0, sizeof(fixture));
	fixture.restore_address_status = EBUSY;
	fixture.restore_routes_status = ENOSPC;

	assert(dhcp_wan_route_transition_abort_snapshot(
		EIO, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == EIO);
	assert(rollback_status == EBUSY);
	assert(fixture.call_count == 2U);
	assert(fixture.order[0] == TRANSITION_RESTORE_ADDRESS);
	assert(fixture.order[1] == TRANSITION_RESTORE_ROUTES);

	/* A successful snapshot does not trigger any network rollback. */
	assert(dhcp_wan_route_transition_abort_snapshot(
		0, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fixture.call_count == 2U);
}

static void
test_route_transition_rejects_invalid_requests_before_mutation(void)
{
	struct dhcp_wan_route_transition_fixture fixture;
	struct dhcp_wan_route_transition_ops incomplete_ops =
		dhcp_wan_transition_test_ops;
	int rollback_status = EDOM;

	memset(&fixture, 0, sizeof(fixture));
	assert(dhcp_wan_route_transition_apply(
		2, 0, 0, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == EINVAL);
	assert(rollback_status == 0);
	assert(fixture.call_count == 0U);
	assert(dhcp_wan_route_transition_apply(
		1, 0, 0, NULL, &fixture, &rollback_status) == EINVAL);
	assert(fixture.call_count == 0U);

	incomplete_ops.delete_host_route = NULL;
	assert(dhcp_wan_route_transition_apply(
		1, 0, 0, &incomplete_ops, &fixture,
		&rollback_status) == EINVAL);
	assert(fixture.call_count == 0U);

	/* A transition with no old route inventory is a true no-op. */
	assert(dhcp_wan_route_transition_apply(
		0, 0, 0, &dhcp_wan_transition_test_ops, &fixture,
		&rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fixture.call_count == 0U);
}

static void
test_bound_callback_status_ignores_auxiliary_service_failures(void)
{
	/* Zero means route and MTU application succeeded; ancillary statuses
	 * are intentionally not arguments to this policy. */
	assert(dhcp_bound_callback_status(0, 0) == 0);
	assert(dhcp_bound_callback_status(EIO, 0) == EIO);
	assert(dhcp_bound_callback_status(0, EBUSY) == EBUSY);
	assert(dhcp_bound_callback_status(EIO, EBUSY) == EIO);
}

static void
test_bound_callback_errno_survives_later_diagnostics(void)
{
	int callback_failure_errno = 0;
	int callback_status;
	int route_errno = 0, mtu_errno = 0, publish_errno = 0;

	errno = EHOSTUNREACH;
	callback_failure_errno = rc_service_start_first_failure_errno(
		0, callback_failure_errno, -1, errno);
	assert(callback_failure_errno == EHOSTUNREACH);

	/* A later route/marker operation and diagnostic may overwrite errno. */
	errno = EBADF;
	callback_status = route_status_accumulate(-1, EIO);
	assert(callback_status == -1);
	rc_service_lifecycle_restore_errno(rc_service_start_status_errno(
		callback_status, callback_failure_errno));
	assert(errno == EHOSTUNREACH);

	/* Route setup outranks an earlier MTU failure in the callback result. */
	errno = EACCES;
	mtu_errno = rc_service_start_first_negative_errno(0, mtu_errno, -1, errno);
	errno = ENETUNREACH;
	route_errno = rc_service_start_first_negative_errno(0, route_errno, -1, errno);
	assert(dhcp_bound_callback_status(-1, -1) == -1);
	assert(dhcp_bound_callback_errno(-1, route_errno, -1, mtu_errno,
					0, publish_errno) == ENETUNREACH);

	/* With no route error, MTU outranks retry-marker publication failure. */
	route_errno = 0;
	mtu_errno = 0;
	publish_errno = 0;
	errno = EACCES;
	mtu_errno = rc_service_start_first_negative_errno(0, mtu_errno, -1, errno);
	errno = ENOSPC;
	publish_errno = rc_service_start_first_negative_errno(0, publish_errno, -1, errno);
	assert(dhcp_bound_callback_errno(0, route_errno, -1, mtu_errno,
					-1, publish_errno) == EACCES);

	/* Negative errno-style route statuses are already self-describing. */
	assert(dhcp_bound_callback_errno(-EHOSTUNREACH, 0, -1, EACCES,
					EIO, 0) == EHOSTUNREACH);
	assert(dhcp_bound_callback_errno(0, 0, 0, 0, -ENOSPC, 0) == ENOSPC);
	assert(rc_service_start_status_errno(-EINTR, EACCES) == EINTR);
	assert(rc_service_start_status_errno(EIO, EBADF) == EIO);
	assert(rc_service_start_status_errno(INT_MIN, EACCES) == EIO);
}

static void
test_lease_error_forces_renew_rebind(void)
{
	assert(!dhcp_wan_bound_retry_required(0, 0, 0));
	assert(dhcp_wan_bound_retry_required(EADDRINUSE, 0, 0));
	assert(dhcp_wan_bound_retry_required(0, EIO, 0));
	assert(dhcp_wan_bound_retry_required(EADDRINUSE, EIO, 0));
	assert(dhcp_wan_bound_retry_required(0, 0, EIO));
	assert(dhcp_wan_bound_retry_required(0, EIO, EBUSY));
}

static void
test_retry_decision_fails_closed_on_each_status_read_error(void)
{
	int retry_required = 1;

	assert(dhcp_wan_bound_retry_decide(EACCES, 0, 0, 0, 0, 0,
					   &retry_required) == EACCES);
	assert(retry_required == 0);
	retry_required = 1;
	assert(dhcp_wan_bound_retry_decide(0, EIO, 0, 0, 0, 0,
					   &retry_required) == EIO);
	assert(retry_required == 0);
	retry_required = 1;
	assert(dhcp_wan_bound_retry_decide(0, 0, ENOENT, 0, 0, 0,
					   &retry_required) == ENOENT);
	assert(retry_required == 0);
	assert(dhcp_wan_bound_retry_decide(EACCES, EIO, ENOENT, 0, 0, 0,
					   &retry_required) == EACCES);
	assert(retry_required == 0);
	assert(dhcp_wan_bound_retry_decide(0, 0, 0, 0, 0, 0, NULL) == EINVAL);
}

static void
test_retry_decision_requires_a_complete_checked_tuple(void)
{
	int retry_required = -1;

	assert(dhcp_wan_bound_retry_decide(0, 0, 0, 0, 0, 0,
					   &retry_required) == 0);
	assert(retry_required == 0);
	assert(dhcp_wan_bound_retry_decide(0, 0, 0, EADDRINUSE, 0, 0,
					   &retry_required) == 0);
	assert(retry_required == 1);
	assert(dhcp_wan_bound_retry_decide(0, 0, 0, 0, EIO, 0,
					   &retry_required) == 0);
	assert(retry_required == 1);
	assert(dhcp_wan_bound_retry_decide(0, 0, 0, 0, 0, EBUSY,
					   &retry_required) == 0);
	assert(retry_required == 1);
}


struct dhcp_retry_marker_fixture {
	int values[DHCP_WAN_RETRY_MARKER_COUNT];
	unsigned int writes[DHCP_WAN_RETRY_MARKER_COUNT];
	int fail_marker;
	int fail_all;
};

static int
dhcp_retry_marker_fixture_write(void *opaque, unsigned int marker, int value)
{
	struct dhcp_retry_marker_fixture *fixture =
		(struct dhcp_retry_marker_fixture *)opaque;

	if (!fixture || marker >= DHCP_WAN_RETRY_MARKER_COUNT)
		return EINVAL;
	++fixture->writes[marker];
	if (fixture->fail_all || (int)marker == fixture->fail_marker)
		return EIO;
	fixture->values[marker] = value;
	return 0;
}

static void
test_retry_marker_write_failure_keeps_followup_retry_latched(void)
{
	unsigned int failed_marker;
	int retry_required, marker;

	for (failed_marker = 0; failed_marker < DHCP_WAN_RETRY_MARKER_COUNT;
	     ++failed_marker) {
		struct dhcp_retry_marker_fixture fixture = {
			{ 0, 0, 0 }, { 0, 0, 0 }, (int)failed_marker, 0
		};

		assert(dhcp_wan_bound_retry_markers_publish(
			0, 0, 0, dhcp_retry_marker_fixture_write, &fixture) == EIO);
		assert(fixture.writes[failed_marker] == 2U);
		for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker)
			assert(fixture.writes[marker] == 2U);

		retry_required = 0;
		assert(dhcp_wan_bound_retry_decide(
			0, 0, 0, fixture.values[DHCP_WAN_RETRY_MARKER_LEASE],
			fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE],
			fixture.values[DHCP_WAN_RETRY_MARKER_MTU],
			&retry_required) == 0);
		assert(retry_required == 1);
	}

	{
		struct dhcp_retry_marker_fixture fixture = {
			{ 0, 0, 0 }, { 0, 0, 0 }, -1, 0
		};

		assert(dhcp_wan_bound_retry_markers_publish(
			0, EHOSTUNREACH, 0, dhcp_retry_marker_fixture_write,
			&fixture) == 0);
		assert(fixture.values[DHCP_WAN_RETRY_MARKER_LEASE] == 0);
		assert(fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE] == EHOSTUNREACH);
		assert(fixture.values[DHCP_WAN_RETRY_MARKER_MTU] == 0);
		retry_required = 0;
		assert(dhcp_wan_bound_retry_decide(
			0, 0, 0, fixture.values[DHCP_WAN_RETRY_MARKER_LEASE],
			fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE],
			fixture.values[DHCP_WAN_RETRY_MARKER_MTU],
			&retry_required) == 0);
		assert(retry_required == 1);
	}
	assert(dhcp_wan_bound_retry_markers_publish(0, 0, 0, NULL, NULL) == EINVAL);
}


static void
test_retry_intent_is_latched_before_any_network_mutation(void)
{
	struct dhcp_retry_marker_fixture fixture;
	int retry_required, marker, mutation_count, status;

	/* A successful preflight marks all three independent failure dimensions. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_marker = -1;
	status = dhcp_wan_bound_retry_markers_prepare(
		dhcp_retry_marker_fixture_write, &fixture);
	assert(status == 0);
	for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker) {
		assert(fixture.values[marker] == 1);
		assert(fixture.writes[marker] == 1U);
	}
	retry_required = 0;
	assert(dhcp_wan_bound_retry_decide(
		0, 0, 0, fixture.values[DHCP_WAN_RETRY_MARKER_LEASE],
		fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE],
		fixture.values[DHCP_WAN_RETRY_MARKER_MTU],
		&retry_required) == 0);
	assert(retry_required == 1);

	/* A persistent single-key fault still leaves other retry dimensions latched. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_marker = DHCP_WAN_RETRY_MARKER_ROUTE;
	status = dhcp_wan_bound_retry_markers_prepare(
		dhcp_retry_marker_fixture_write, &fixture);
	assert(status == EIO);
	assert(fixture.values[DHCP_WAN_RETRY_MARKER_LEASE] == 1);
	assert(fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE] == 0);
	assert(fixture.values[DHCP_WAN_RETRY_MARKER_MTU] == 1);
	for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker)
		assert(fixture.writes[marker] == 2U);
	retry_required = 0;
	assert(dhcp_wan_bound_retry_decide(
		0, 0, 0, fixture.values[DHCP_WAN_RETRY_MARKER_LEASE],
		fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE],
		fixture.values[DHCP_WAN_RETRY_MARKER_MTU],
		&retry_required) == 0);
	assert(retry_required == 1);

	/*
	 * If every write fails, no retry marker can be trusted. The callback must
	 * return before its first address/route mutation instead of continuing.
	 */
	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_marker = -1;
	fixture.fail_all = 1;
	mutation_count = 0;
	status = dhcp_wan_bound_retry_markers_prepare(
		dhcp_retry_marker_fixture_write, &fixture);
	if (status == 0)
		++mutation_count;
	assert(status == EIO);
	assert(mutation_count == 0);
	for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker) {
		assert(fixture.values[marker] == 0);
		assert(fixture.writes[marker] == 2U);
	}
	assert(dhcp_wan_bound_retry_markers_prepare(NULL, NULL) == EINVAL);
}

static void
test_conflicting_renewal_preserves_last_good_lease_retry_intent(void)
{
	struct dhcp_retry_marker_fixture fixture;
	int retry_required, marker, status;

	assert(!dhcp_wan_bound_overlap_is_rejected_renewal(0, 0, 0));
	assert(!dhcp_wan_bound_overlap_is_rejected_renewal(0, 1, 0));
	assert(!dhcp_wan_bound_overlap_is_rejected_renewal(1, 0, 0));
	assert(dhcp_wan_bound_overlap_is_rejected_renewal(1, 1, 0));
	/* A LAN change can make the last-known-good address unsafe too. */
	assert(!dhcp_wan_bound_overlap_is_rejected_renewal(1, 1, 1));
	/* Invalid/missing old tuple cannot prove that the active address is safe. */
	assert(!dhcp_wan_bound_overlap_is_rejected_renewal(1, 1, -1));

	/* A newly conflicting candidate is rejected while the previous address
	 * remains safe. If that previous address has become conflicting too, the
	 * caller must run full BOUND teardown rather than preserving it. The
	 * rejected-RENEW marker contract remains unchanged for the safe case. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_marker = -1;
	status = dhcp_wan_bound_retry_markers_prepare(
		dhcp_retry_marker_fixture_write, &fixture);
	assert(status == 0);
	for (marker = 0; marker < DHCP_WAN_RETRY_MARKER_COUNT; ++marker)
		assert(fixture.values[marker] == 1);

	retry_required = 0;
	assert(dhcp_wan_bound_retry_decide(
		0, 0, 0, fixture.values[DHCP_WAN_RETRY_MARKER_LEASE],
		fixture.values[DHCP_WAN_RETRY_MARKER_ROUTE],
		fixture.values[DHCP_WAN_RETRY_MARKER_MTU],
		&retry_required) == 0);
	assert(retry_required == 1);
}


int
main(void)
{
	test_previous_gateway_cleanup_requires_usable_unicast();
	test_old_gateway_snapshot_requires_empty_or_safe_value();
	test_man_gateway_snapshot_requires_complete_address_tuple();
	test_zero_conf_requires_previous_dhcp_routes_to_be_cleared();
	test_classless_direct_default_suppresses_legacy_gateway_route();
	test_rollback_restores_only_confirmed_deleted_routes();
	test_route_transition_attempts_all_deletes_and_both_rollbacks();
	test_route_transition_treats_absent_routes_as_success();
	test_route_transition_snapshot_abort_keeps_primary_error();
	test_transition_replays_the_captured_old_route_strings();
	test_route_transition_rejects_invalid_requests_before_mutation();
	test_bound_callback_status_ignores_auxiliary_service_failures();
	test_bound_callback_errno_survives_later_diagnostics();
	test_lease_error_forces_renew_rebind();
	test_retry_decision_fails_closed_on_each_status_read_error();
	test_retry_decision_requires_a_complete_checked_tuple();
	test_retry_marker_write_failure_keeps_followup_retry_latched();
	test_retry_intent_is_latched_before_any_network_mutation();
	test_conflicting_renewal_preserves_last_good_lease_retry_intent();
	return 0;
}
