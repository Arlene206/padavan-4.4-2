#include <assert.h>
#include <stddef.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lan_dhcp_callback_policy.h"

static void
test_static_lan_interface_tuple_requires_canonical_unicast_host_and_mask(void)
{
	assert(lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.10", "255.255.255.0"));
	assert(lan_dhcp_static_interface_tuple_is_valid(
		"10.0.0.1", "255.255.255.252"));
	assert(lan_dhcp_static_interface_tuple_is_valid(
		"198.51.100.7", "255.255.255.255"));
	/* Both endpoints remain usable under RFC 3021 point-to-point /31. */
	assert(lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.10", "255.255.255.254"));
	assert(lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.11", "255.255.255.254"));

	/* A subnet's network and directed-broadcast addresses are not hosts. */
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.0", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.255", "255.255.255.0"));

	/* Do not inherit inet_aton() shorthand, octal or hexadecimal forms. */
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"0300.0000.0002.0012", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"0xc000020a", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"127.0.0.1", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"224.0.0.1", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"0.0.0.0", "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.10", "0.0.0.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.10", "255.0.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(
		"192.0.2.10", "255.255.255"));
	assert(!lan_dhcp_static_interface_tuple_is_valid(NULL, "255.255.255.0"));
	assert(!lan_dhcp_static_interface_tuple_is_valid("192.0.2.10", NULL));
}

static void
test_deconfig_metadata_restores_static_values_and_clears_dhcp_options(void)
{
	struct dhcp_lease_nvram_value values[LAN_DHCP_DECONFIG_METADATA_COUNT];

	lan_dhcp_deconfig_metadata_prepare(
		values, "192.0.2.10", "255.255.255.0", "192.0.2.1",
		"router.example", "198.51.100.10", "255.255.255.128",
		"198.51.100.1", "lease.example", "203.0.113.53",
		"203.0.113.54", "3600", "10.0.0.0/8 192.0.2.1",
		"192.168.0.0/16 192.0.2.2", "172.16.0.0/12 192.0.2.3");

	assert(LAN_DHCP_DECONFIG_METADATA_COUNT == 10);
	assert(strcmp(values[0].name, "lan_ipaddr_t") == 0);
	assert(strcmp(values[0].value, "192.0.2.10") == 0);
	assert(strcmp(values[0].previous_value, "198.51.100.10") == 0);
	assert(strcmp(values[1].name, "lan_netmask_t") == 0);
	assert(strcmp(values[1].value, "255.255.255.0") == 0);
	assert(strcmp(values[1].previous_value, "255.255.255.128") == 0);
	assert(strcmp(values[2].name, "lan_gateway_t") == 0);
	assert(strcmp(values[2].value, "192.0.2.1") == 0);
	assert(strcmp(values[2].previous_value, "198.51.100.1") == 0);
	assert(strcmp(values[3].name, "lan_domain_t") == 0);
	assert(strcmp(values[3].value, "router.example") == 0);
	assert(strcmp(values[3].previous_value, "lease.example") == 0);
	assert(strcmp(values[4].name, "lan_dns_t") == 0);
	assert(strcmp(values[4].value, "") == 0);
	assert(strcmp(values[4].previous_value, "203.0.113.53") == 0);
	assert(strcmp(values[5].name, "lan_wins_t") == 0);
	assert(strcmp(values[5].value, "") == 0);
	assert(strcmp(values[5].previous_value, "203.0.113.54") == 0);
	assert(strcmp(values[6].name, "lan_lease_t") == 0);
	assert(strcmp(values[6].value, "") == 0);
	assert(strcmp(values[6].previous_value, "3600") == 0);
	assert(strcmp(values[7].name, "lanv_routes") == 0);
	assert(strcmp(values[7].value, "") == 0);
	assert(strcmp(values[7].previous_value, "10.0.0.0/8 192.0.2.1") == 0);
	assert(strcmp(values[8].name, "lanv_routes_rfc") == 0);
	assert(strcmp(values[8].value, "") == 0);
	assert(strcmp(values[8].previous_value, "192.168.0.0/16 192.0.2.2") == 0);
	assert(strcmp(values[9].name, "lanv_routes_ms") == 0);
	assert(strcmp(values[9].value, "") == 0);
	assert(strcmp(values[9].previous_value, "172.16.0.0/12 192.0.2.3") == 0);
}

static void
test_deconfig_retry_recognizes_committed_static_metadata(void)
{
	assert(lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"", "", "", "", "", ""));

	/* A live lease or any remaining DHCP-only state is not post-commit. */
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"", "", "3600", "", "", ""));
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "198.51.100.1", "router.example",
		"", "", "", "", "", ""));
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"203.0.113.53", "", "", "", "", ""));
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"", "", "", "10.0.0.0/8 192.0.2.1", "", ""));
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "not-an-ip", "router.example",
		"192.0.2.10", "255.255.255.0", "not-an-ip", "router.example",
		"", "", "", "", "", ""));
	assert(!lan_dhcp_deconfig_metadata_is_static(
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"192.0.2.10", "255.255.255.0", "192.0.2.1", "router.example",
		"", "", NULL, "", "", ""));
}

static void
test_deconfig_legacy_gateway_cleanup_skips_manifest_direct_default(void)
{
	/* The manifest owns this tuple; a shared route must survive this owner. */
	assert(!lan_dhcp_deconfig_legacy_gateway_delete_required("0.0.0.0", 1));
	/* Ordinary and upgrade-compatible legacy gateways retain their cleanup. */
	assert(lan_dhcp_deconfig_legacy_gateway_delete_required("192.0.2.1", 1));
	assert(lan_dhcp_deconfig_legacy_gateway_delete_required("192.0.2.1", 1));
	assert(!lan_dhcp_deconfig_legacy_gateway_delete_required("192.0.2.1", 0));
	assert(!lan_dhcp_deconfig_legacy_gateway_delete_required("", 1));
	assert(!lan_dhcp_deconfig_legacy_gateway_delete_required(NULL, 1));
}

static void
test_lan_lease_duration_requires_canonical_client_value(void)
{
	unsigned int seconds = 0;

	/* No DHCP option means udhcpc uses its one-hour fallback. */
	assert(lan_dhcp_effective_lease_seconds(NULL, &seconds) == 0);
	assert(seconds == LAN_DHCP_DEFAULT_LEASE_SECONDS);
	assert(lan_dhcp_effective_lease_seconds("16", &seconds) == 0);
	assert(seconds == 16U);
	assert(lan_dhcp_effective_lease_seconds("3600", &seconds) == 0);
	assert(seconds == 3600U);
	assert(lan_dhcp_effective_lease_seconds("268435455", &seconds) == 0);
	assert(seconds == LAN_DHCP_MAX_LEASE_SECONDS);

	/* Raw/out-of-range, multi-value or malformed script values are rejected. */
	assert(lan_dhcp_effective_lease_seconds("", &seconds) == EINVAL);
	assert(seconds == LAN_DHCP_DEFAULT_LEASE_SECONDS);
	assert(lan_dhcp_effective_lease_seconds("0", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("15", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("268435456", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("4294967295", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("3600 7200", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("15x", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("4294967296", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("-1", &seconds) == EINVAL);
	assert(lan_dhcp_effective_lease_seconds("12345678901", &seconds) == EINVAL);
	assert(seconds == LAN_DHCP_DEFAULT_LEASE_SECONDS);
	assert(lan_dhcp_effective_lease_seconds("3600", NULL) == EINVAL);
}

static void
test_successful_lease_commit_ignores_ancillary_refresh_failure(void)
{
	/* Route replay is post-commit; a transient route error must not make
	 * BusyBox retain an old lease while the new tuple is already published. */
	const int ancillary_failures[] = {
		EIO, ENOSPC, ETIMEDOUT, ECHILD, ENETUNREACH, EHOSTUNREACH
	};
	size_t i;

	assert(lan_dhcp_bound_callback_status(0, 0) == 0);
	for (i = 0; i < sizeof(ancillary_failures) / sizeof(ancillary_failures[0]); i++)
		assert(lan_dhcp_bound_callback_status(0, ancillary_failures[i]) == 0);
}

static void
test_watchdog_and_monitor_notification_failures_are_ancillary(void)
{
	/* The lease tuple and network transaction have committed before these
	 * notifications. Their failures must be logged, not returned to BusyBox. */
	assert(lan_dhcp_bound_callback_status(0, EIO) == 0);
	assert(lan_dhcp_bound_callback_status(0, ETIMEDOUT) == 0);
	assert(lan_dhcp_bound_callback_status(0, ENOBUFS) == 0);
	assert(lan_dhcp_bound_callback_status(EIO, ETIMEDOUT) == EIO);
}

static void
test_ap_same_value_renew_always_refreshes_hosts(void)
{
	assert(lan_dhcp_hosts_refresh_required(1, 1, 0, 0) == 1);
	assert(lan_dhcp_hosts_refresh_required(0, 0, 0, 0) == 1);
	assert(lan_dhcp_hosts_refresh_required(0, 1, 0, 0) == 0);
	/* AP renew remains a periodic fallback when the immediate queue cannot retry. */
	assert(lan_dhcp_hosts_refresh_required(0, 1, 1, 0) == 1);
	assert(lan_dhcp_hosts_refresh_required(1, 1, 1, 0) == 1);
}

static void
test_router_same_value_renew_retries_failed_hosts_publication(void)
{
	int retry_pending;

	assert(lan_dhcp_hosts_retry_required(0, 0, NULL) == 0);
	assert(lan_dhcp_hosts_retry_required(1, 0, NULL) == 1);
	assert(lan_dhcp_hosts_retry_required(-EIO, 0, NULL) == 1);
	retry_pending = lan_dhcp_hosts_retry_required(0, 1, "1");
	assert(lan_dhcp_hosts_refresh_required(0, 1, 0, retry_pending) == 1);
	/* A verified absent marker keeps an unchanged router renewal inexpensive. */
	assert(lan_dhcp_hosts_refresh_required(0, 1, 0, 0) == 0);
	/* AP mode still refreshes every renewal even without a retry marker. */
	assert(lan_dhcp_hosts_refresh_required(0, 1, 1, 0) == 1);
}

struct lan_dhcp_hosts_retry_fixture {
	int publish_status;
	int publish_errno;
	int queue_status[2];
	int queue_errno[2];
	int fallback_status[2];
	int fallback_errno[2];
	int queue_calls;
	int fallback_calls;
	int publish_calls;
	int queue_pending;
	int fallback_pending;
	char events[16];
	unsigned int event_count;
};

static int
lan_dhcp_hosts_retry_test_publish(void *opaque)
{
	struct lan_dhcp_hosts_retry_fixture *fixture =
		(struct lan_dhcp_hosts_retry_fixture *)opaque;

	++fixture->publish_calls;
	fixture->events[fixture->event_count++] = 'P';
	fixture->events[fixture->event_count] = '\0';
	if (fixture->publish_errno)
		errno = fixture->publish_errno;
	return fixture->publish_status;
}

static int
lan_dhcp_hosts_retry_test_queue_marker(void *opaque, int retry_pending)
{
	struct lan_dhcp_hosts_retry_fixture *fixture =
		(struct lan_dhcp_hosts_retry_fixture *)opaque;
	int index = fixture->queue_calls++;

	fixture->events[fixture->event_count++] =
		retry_pending ? 'Q' : 'q';
	fixture->events[fixture->event_count] = '\0';
	if (index < 2 && fixture->queue_status[index] != 0) {
		errno = fixture->queue_errno[index];
		return fixture->queue_status[index];
	}
	fixture->queue_pending = retry_pending;
	return 0;
}

static int
lan_dhcp_hosts_retry_test_fallback_marker(void *opaque, int retry_pending)
{
	struct lan_dhcp_hosts_retry_fixture *fixture =
		(struct lan_dhcp_hosts_retry_fixture *)opaque;
	int index = fixture->fallback_calls++;

	fixture->events[fixture->event_count++] =
		retry_pending ? 'F' : 'f';
	fixture->events[fixture->event_count] = '\0';
	if (index < 2 && fixture->fallback_status[index] != 0) {
		errno = fixture->fallback_errno[index];
		return fixture->fallback_status[index];
	}
	fixture->fallback_pending = retry_pending;
	return 0;
}

static void
test_hosts_retry_marker_failure_keeps_fallback(void)
{
	int marker_status;
	struct lan_dhcp_hosts_retry_fixture fixture;

	assert(lan_dhcp_hosts_retry_required(0, 0, NULL) == 0);
	assert(lan_dhcp_hosts_retry_required(1, 0, NULL) == 1);
	assert(lan_dhcp_hosts_retry_required(-EIO, 0, NULL) == 1);
	assert(lan_dhcp_hosts_retry_required(0, -EIO, NULL) == 1);
	assert(lan_dhcp_hosts_retry_required(0, 2, "0") == 1);
	assert(lan_dhcp_hosts_retry_required(0, 1, NULL) == 1);
	assert(lan_dhcp_hosts_retry_required(0, 1, "0") == 0);
	assert(lan_dhcp_hosts_retry_required(0, 1, "1") == 1);
	assert(lan_dhcp_hosts_retry_required(0, 1, "invalid") == 1);
	assert(lan_dhcp_hosts_retry_fallback_update_status(0, 0) == 0);
	assert(lan_dhcp_hosts_retry_fallback_update_status(-1, ENOSPC) == ENOSPC);
	assert(lan_dhcp_hosts_retry_fallback_update_status(EIO, 0) == EIO);
	assert(lan_dhcp_hosts_retry_fallback_update_status(-1, 0) == EIO);

	/*
	 * One durable retry record is enough to protect a partial publication.
	 * A transient failure to latch the other record can be reconciled by the
	 * post-publication update and must not suppress the host-file refresh.
	 */
	memset(&fixture, 0, sizeof(fixture));
	fixture.queue_status[0] = -1;
	fixture.queue_errno[0] = EBUSY;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == 0);
	assert(strcmp(fixture.events, "QFPqf") == 0);
	assert(fixture.publish_calls == 1);
	assert(!fixture.queue_pending && !fixture.fallback_pending);
	assert(marker_status == 0 && errno == 0);

	memset(&fixture, 0, sizeof(fixture));
	fixture.fallback_status[0] = -1;
	fixture.fallback_errno[0] = ENOSPC;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == 0);
	assert(strcmp(fixture.events, "QFPqf") == 0);
	assert(fixture.publish_calls == 1);
	assert(!fixture.queue_pending && !fixture.fallback_pending);
	assert(marker_status == 0 && errno == 0);

	/*
	 * If neither persistent mechanism can latch the retry before publication,
	 * fail closed: a partial hosts update must never start without recovery.
	 */
	memset(&fixture, 0, sizeof(fixture));
	fixture.queue_status[0] = -1;
	fixture.queue_errno[0] = EBUSY;
	fixture.fallback_status[0] = -1;
	fixture.fallback_errno[0] = ENOSPC;
	marker_status = 0;
	errno = 0;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == EBUSY);
	assert(strcmp(fixture.events, "QF") == 0);
	assert(fixture.queue_calls == 1 && fixture.fallback_calls == 1);
	assert(fixture.publish_calls == 0);
	assert(!fixture.queue_pending && !fixture.fallback_pending);
	assert(marker_status == EBUSY && errno == EBUSY);

	memset(&fixture, 0, sizeof(fixture));
	fixture.publish_status = EIO;
	fixture.publish_errno = EIO;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == EIO);
	assert(strcmp(fixture.events, "QFPQF") == 0);
	assert(fixture.queue_pending == 1 && fixture.fallback_pending == 1);
	assert(fixture.publish_calls == 1 && marker_status == 0);
	assert(errno == EIO);

	/* Failed queue marker update must leave the independent fallback latched. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.publish_status = EIO;
	fixture.publish_errno = EIO;
	fixture.queue_status[1] = -1;
	fixture.queue_errno[1] = EBUSY;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == EIO);
	assert(strcmp(fixture.events, "QFPQF") == 0);
	assert(fixture.fallback_pending == 1 && marker_status == EBUSY);
	assert(errno == EIO);

	/* If queue marker clearing fails after publish, it remains retryable. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.queue_status[1] = -1;
	fixture.queue_errno[1] = EBUSY;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == 0);
	assert(strcmp(fixture.events, "QFPqf") == 0);
	assert(fixture.queue_pending == 1 && !fixture.fallback_pending);
	assert(marker_status == EBUSY && errno == EBUSY);

	/* If NVRAM fallback clearing fails, the queue marker is still cleared. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.fallback_status[1] = -1;
	fixture.fallback_errno[1] = ENOSPC;
	assert(lan_dhcp_hosts_publish_with_retry_markers(
		lan_dhcp_hosts_retry_test_publish,
		lan_dhcp_hosts_retry_test_queue_marker,
		lan_dhcp_hosts_retry_test_fallback_marker,
		&fixture, &marker_status) == 0);
	assert(strcmp(fixture.events, "QFPqf") == 0);
	assert(!fixture.queue_pending && fixture.fallback_pending == 1);
	assert(marker_status == ENOSPC && errno == ENOSPC);
}

static void
test_host_refresh_treats_unknown_mode_as_ap(void)
{
	int refresh_as_ap = 0;

	assert(lan_dhcp_hosts_refresh_ap_mode_resolve(0, 0, &refresh_as_ap) == 0);
	assert(refresh_as_ap == 0);
	assert(lan_dhcp_hosts_refresh_ap_mode_resolve(0, 1, &refresh_as_ap) == 0);
	assert(refresh_as_ap == 1);

	/* A read failure must preserve the AP retry opportunity. */
	refresh_as_ap = 0;
	assert(lan_dhcp_hosts_refresh_ap_mode_resolve(EIO, 0, &refresh_as_ap) == EIO);
	assert(refresh_as_ap == 1);
	refresh_as_ap = 0;
	assert(lan_dhcp_hosts_refresh_ap_mode_resolve(ENODEV, 0, &refresh_as_ap) == ENODEV);
	assert(refresh_as_ap == 1);
	assert(lan_dhcp_hosts_refresh_ap_mode_resolve(0, 1, NULL) == EINVAL);
}

static void
test_networkmap_refreshes_changed_address_renewals(void)
{
	assert(lan_dhcp_networkmap_refresh_required(0, 0) == 1);
	assert(lan_dhcp_networkmap_refresh_required(0, 1) == 0);
	assert(lan_dhcp_networkmap_refresh_required(1, 1) == 1);
}

static void
test_networkmap_pending_refresh_retries_unchanged_renew(void)
{
	assert(lan_dhcp_networkmap_request_required(0, 1, 0) == 0);
	assert(lan_dhcp_networkmap_request_required(0, 1, 1) == 1);
	assert(lan_dhcp_networkmap_request_required(1, 1, 0) == 1);
	assert(lan_dhcp_networkmap_request_required(0, 0, 0) == 1);
}

static void
test_networkmap_probe_failure_conservatively_requeues(void)
{
	/* Both retry stores must affirmatively report clear before suppressing. */
	assert(lan_dhcp_networkmap_retry_required(0, 0, NULL) == 0);
	assert(lan_dhcp_networkmap_retry_required(1, 0, NULL) == 1);
	assert(lan_dhcp_networkmap_retry_required(-EIO, 0, NULL) == 1);
	assert(lan_dhcp_networkmap_retry_required(0, -EIO, NULL) == 1);
	assert(lan_dhcp_networkmap_retry_required(0, 2, "0") == 1);
	assert(lan_dhcp_networkmap_retry_required(0, 1, NULL) == 1);
	assert(lan_dhcp_networkmap_retry_required(0, 1, "0") == 0);
	assert(lan_dhcp_networkmap_retry_required(0, 1, "1") == 1);
	assert(lan_dhcp_networkmap_retry_required(0, 1, "invalid") == 1);
}

static void
test_iapp_restart_retries_failed_unchanged_renew(void)
{
	assert(lan_dhcp_iapp_restart_required(0, 0, 1, 0) == 0);
	assert(lan_dhcp_iapp_restart_required(0, 0, 1, 1) == 1);
	assert(lan_dhcp_iapp_restart_required(1, 0, 1, 0) == 1);
	assert(lan_dhcp_iapp_restart_required(0, 1, 1, 0) == 1);
	assert(lan_dhcp_iapp_restart_required(0, 0, 0, 0) == 1);
}

static void
test_iapp_restart_probe_failure_conservatively_retries(void)
{
	assert(lan_dhcp_iapp_restart_retry_required(0, 0, NULL) == 0);
	assert(lan_dhcp_iapp_restart_retry_required(1, 0, NULL) == 1);
	assert(lan_dhcp_iapp_restart_retry_required(-EIO, 0, NULL) == 1);
	assert(lan_dhcp_iapp_restart_retry_required(0, -EIO, NULL) == 1);
	assert(lan_dhcp_iapp_restart_retry_required(0, 2, "0") == 1);
	assert(lan_dhcp_iapp_restart_retry_required(0, 1, NULL) == 1);
	assert(lan_dhcp_iapp_restart_retry_required(0, 1, "0") == 0);
	assert(lan_dhcp_iapp_restart_retry_required(0, 1, "1") == 1);
	assert(lan_dhcp_iapp_restart_retry_required(0, 1, "invalid") == 1);

	assert(lan_dhcp_retry_fallback_update_status(0, 0) == 0);
	assert(lan_dhcp_retry_fallback_update_status(-1, ENOSPC) == ENOSPC);
	assert(lan_dhcp_retry_fallback_update_status(EIO, 0) == EIO);
	assert(lan_dhcp_retry_fallback_update_status(-1, 0) == EIO);
}

struct lan_dhcp_retry_marker_fixture {
	int queue_status;
	int queue_errno;
	int fallback_status;
	int fallback_errno;
	int queue_calls;
	int fallback_calls;
	int queue_pending;
	int fallback_pending;
};

static int
lan_dhcp_retry_test_queue_marker(void *opaque, int retry_pending)
{
	struct lan_dhcp_retry_marker_fixture *fixture =
		(struct lan_dhcp_retry_marker_fixture *)opaque;

	++fixture->queue_calls;
	if (fixture->queue_status != 0) {
		errno = fixture->queue_errno;
		return fixture->queue_status;
	}
	fixture->queue_pending = retry_pending;
	return 0;
}

static int
lan_dhcp_retry_test_fallback_marker(void *opaque, int retry_pending)
{
	struct lan_dhcp_retry_marker_fixture *fixture =
		(struct lan_dhcp_retry_marker_fixture *)opaque;

	++fixture->fallback_calls;
	if (fixture->fallback_status != 0) {
		errno = fixture->fallback_errno;
		return fixture->fallback_status;
	}
	fixture->fallback_pending = retry_pending;
	return 0;
}

static void
test_retry_markers_update_independently(void)
{
	struct lan_dhcp_retry_marker_fixture fixture;
	int marker_status;

	memset(&fixture, 0, sizeof(fixture));
	marker_status = -1;
	assert(lan_dhcp_retry_markers_update_with_ops(
		EIO, lan_dhcp_retry_test_queue_marker,
		lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == 0);
	assert(fixture.queue_calls == 1 && fixture.fallback_calls == 1);
	assert(fixture.queue_pending == 1 && fixture.fallback_pending == 1);
	assert(marker_status == 0 && errno == 0);

	assert(lan_dhcp_retry_markers_update_with_ops(
		0, lan_dhcp_retry_test_queue_marker,
		lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == 0);
	assert(fixture.queue_pending == 0 && fixture.fallback_pending == 0);
	assert(fixture.queue_calls == 2 && fixture.fallback_calls == 2);

	memset(&fixture, 0, sizeof(fixture));
	fixture.queue_status = -1;
	fixture.queue_errno = ENOSPC;
	marker_status = 0;
	assert(lan_dhcp_retry_markers_update_with_ops(
		EIO, lan_dhcp_retry_test_queue_marker,
		lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == ENOSPC);
	assert(fixture.queue_calls == 1 && fixture.fallback_calls == 1);
	assert(fixture.fallback_pending == 1);
	assert(marker_status == ENOSPC && errno == ENOSPC);

	memset(&fixture, 0, sizeof(fixture));
	fixture.fallback_status = -1;
	fixture.fallback_errno = EROFS;
	marker_status = 0;
	assert(lan_dhcp_retry_markers_update_with_ops(
		0, lan_dhcp_retry_test_queue_marker,
		lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == EROFS);
	assert(fixture.queue_calls == 1 && fixture.fallback_calls == 1);
	assert(fixture.queue_pending == 0);
	assert(marker_status == EROFS && errno == EROFS);

	memset(&fixture, 0, sizeof(fixture));
	fixture.queue_status = -1;
	fixture.queue_errno = EBUSY;
	fixture.fallback_status = -1;
	fixture.fallback_errno = EIO;
	marker_status = 0;
	assert(lan_dhcp_retry_markers_update_with_ops(
		EIO, lan_dhcp_retry_test_queue_marker,
		lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == EBUSY);
	assert(fixture.queue_calls == 1 && fixture.fallback_calls == 1);
	assert(marker_status == EBUSY && errno == EBUSY);

	assert(lan_dhcp_retry_markers_update_with_ops(
		-1, NULL, lan_dhcp_retry_test_fallback_marker, &fixture,
		&marker_status) == EINVAL);
	assert(marker_status == EINVAL && errno == EINVAL);
}

struct lan_dhcp_networkmap_retry_fixture {
	int lock_status;
	int lock_errno;
	int marker_status;
	int marker_errno;
	int clear_status;
	int clear_errno;
	int unlock_status;
	int unlock_errno;
	int lock_calls;
	int marker_calls;
	int clear_calls;
	int unlock_calls;
};

static int
lan_dhcp_networkmap_retry_test_lock(void *opaque)
{
	struct lan_dhcp_networkmap_retry_fixture *fixture =
		(struct lan_dhcp_networkmap_retry_fixture *)opaque;

	++fixture->lock_calls;
	if (fixture->lock_status != 0)
		errno = fixture->lock_errno;
	return fixture->lock_status;
}

static int
lan_dhcp_networkmap_retry_test_marker(void *opaque)
{
	struct lan_dhcp_networkmap_retry_fixture *fixture =
		(struct lan_dhcp_networkmap_retry_fixture *)opaque;

	++fixture->marker_calls;
	if (fixture->marker_status != 0)
		errno = fixture->marker_errno;
	return fixture->marker_status;
}

static int
lan_dhcp_networkmap_retry_test_clear(void *opaque)
{
	struct lan_dhcp_networkmap_retry_fixture *fixture =
		(struct lan_dhcp_networkmap_retry_fixture *)opaque;

	++fixture->clear_calls;
	if (fixture->clear_status != 0)
		errno = fixture->clear_errno;
	return fixture->clear_status;
}

static int
lan_dhcp_networkmap_retry_test_unlock(void *opaque)
{
	struct lan_dhcp_networkmap_retry_fixture *fixture =
		(struct lan_dhcp_networkmap_retry_fixture *)opaque;

	++fixture->unlock_calls;
	if (fixture->unlock_status != 0)
		errno = fixture->unlock_errno;
	return fixture->unlock_status;
}

static void
test_failed_networkmap_queue_persists_retry_marker(void)
{
	struct lan_dhcp_networkmap_retry_fixture fixture = {0};

	/* A successful queue clears only the private retry marker. */
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		0, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == 0);
	assert(fixture.lock_calls == 1 && fixture.marker_calls == 0);
	assert(fixture.clear_calls == 1 && fixture.unlock_calls == 1);

	/* A failed queue creates a separate marker under the shared lock. */
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		-1, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == 0);
	assert(fixture.lock_calls == 2 && fixture.marker_calls == 1);
	assert(fixture.clear_calls == 1 && fixture.unlock_calls == 2);

	/* Lock failure must not try to publish or clear an unlocked marker. */
	fixture.lock_status = -1;
	fixture.lock_errno = EACCES;
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		-1, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == EACCES);
	assert(fixture.marker_calls == 1 && fixture.clear_calls == 1);
	assert(fixture.unlock_calls == 2);
	assert(errno == EACCES);

	/* Marker creation failure still releases the shared lock. */
	fixture.lock_status = 0;
	fixture.marker_status = -1;
	fixture.marker_errno = ENOSPC;
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		-1, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == ENOSPC);
	assert(fixture.unlock_calls == 3);
	assert(errno == ENOSPC);

	/* Stale-marker cleanup failure is reported, without skipping unlock. */
	fixture.marker_status = 0;
	fixture.clear_status = -1;
	fixture.clear_errno = EBUSY;
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		0, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == EBUSY);
	assert(fixture.clear_calls == 2 && fixture.unlock_calls == 4);
	assert(errno == EBUSY);

	/* A failed unlock is reported even after the marker operation succeeds. */
	fixture.clear_status = 0;
	fixture.unlock_status = -1;
	fixture.unlock_errno = EIO;
	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		-1, lan_dhcp_networkmap_retry_test_lock,
		lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == EIO);
	assert(errno == EIO);

	assert(lan_dhcp_networkmap_retry_marker_update_with_ops(
		-1, NULL, lan_dhcp_networkmap_retry_test_marker,
		lan_dhcp_networkmap_retry_test_clear,
		lan_dhcp_networkmap_retry_test_unlock, &fixture) == EINVAL);
}

static void
test_transaction_failure_remains_fatal(void)
{
	assert(lan_dhcp_bound_callback_status(EIO, 0) == EIO);
	assert(lan_dhcp_bound_callback_status(ENOSPC, EIO) == ENOSPC);
}

static void
test_runtime_metadata_refresh_prepares_atomic_four_key_tuple(void)
{
	struct dhcp_lease_nvram_value values[LAN_DHCP_STATUS_METADATA_COUNT];

	lan_dhcp_status_metadata_prepare(
		values, "192.0.2.10", "255.255.255.0", "router.example",
		"192.0.2.1", "198.51.100.10", "255.255.255.128",
		"old.example", "198.51.100.1");

	assert(LAN_DHCP_STATUS_METADATA_COUNT == 4);
	assert(strcmp(values[0].name, "lan_ipaddr_t") == 0);
	assert(strcmp(values[0].value, "192.0.2.10") == 0);
	assert(strcmp(values[0].previous_value, "198.51.100.10") == 0);
	assert(strcmp(values[1].name, "lan_netmask_t") == 0);
	assert(strcmp(values[1].value, "255.255.255.0") == 0);
	assert(strcmp(values[1].previous_value, "255.255.255.128") == 0);
	assert(strcmp(values[2].name, "lan_domain_t") == 0);
	assert(strcmp(values[2].value, "router.example") == 0);
	assert(strcmp(values[2].previous_value, "old.example") == 0);
	assert(strcmp(values[3].name, "lan_gateway_t") == 0);
	assert(strcmp(values[3].value, "192.0.2.1") == 0);
	assert(strcmp(values[3].previous_value, "198.51.100.1") == 0);
}

static void
test_ap_lan_protocol_mode_read_failure_fails_closed(void)
{
	int use_dhcp = 0;

	assert(lan_dhcp_ap_mode_resolve(0, 1, &use_dhcp) == 0);
	assert(use_dhcp == 1);
	assert(lan_dhcp_ap_mode_resolve(0, 0, &use_dhcp) == 0);
	assert(use_dhcp == 0);

	/* A backend error must not be converted into manual/static mode. */
	use_dhcp = 1;
	assert(lan_dhcp_ap_mode_resolve(EIO, 1, &use_dhcp) == EIO);
	assert(use_dhcp == 0);
	use_dhcp = 1;
	assert(lan_dhcp_ap_mode_resolve(ENODEV, 1, &use_dhcp) == ENODEV);
	assert(use_dhcp == 0);
	assert(lan_dhcp_ap_mode_resolve(0, 1, NULL) == EINVAL);
}

static void
test_deconfig_resolver_waits_for_static_gateway_route(void)
{
	assert(dhcp_lease_deconfig_resolver_ready(0, 0, 0));
	assert(dhcp_lease_deconfig_resolver_ready(ESRCH, 0, 0));
	assert(!dhcp_lease_deconfig_resolver_ready(0, 0, EHOSTUNREACH));
	assert(!dhcp_lease_deconfig_resolver_ready(0, EADDRNOTAVAIL, 0));
	assert(!dhcp_lease_deconfig_resolver_ready(ENETUNREACH, 0, 0));
}


static void
test_runtime_gateway_mode_uses_coherent_snapshot(void)
{
	int is_ap_mode = -1;
	int dhcpd_enabled = -1;

	/* Router DHCP enablement uses the same exact-value match as DNSMasq. */
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, "1", &is_ap_mode, &dhcpd_enabled) == 0);
	assert(is_ap_mode == 0 && dhcpd_enabled == 1);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, "0", &is_ap_mode, &dhcpd_enabled) == 0);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, "", &is_ap_mode, &dhcpd_enabled) == 0);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, "true", &is_ap_mode, &dhcpd_enabled) == 0);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);

	/* AP mode uses its independent LAN gateway and needs no router selector. */
	assert(lan_dhcp_runtime_mode_resolve(
		0, 1, NULL, &is_ap_mode, &dhcpd_enabled) == 0);
	assert(is_ap_mode == 1 && dhcpd_enabled == 0);

	/* Failed or invalid mode resolution must not publish a partial decision. */
	is_ap_mode = -1;
	dhcpd_enabled = -1;
	assert(lan_dhcp_runtime_mode_resolve(
		EACCES, 0, "1", &is_ap_mode, &dhcpd_enabled) == EACCES);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 2, "1", &is_ap_mode, &dhcpd_enabled) == EINVAL);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, NULL, &is_ap_mode, &dhcpd_enabled) == EINVAL);
	assert(is_ap_mode == 0 && dhcpd_enabled == 0);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 0, "1", NULL, &dhcpd_enabled) == EINVAL);
	assert(lan_dhcp_runtime_mode_resolve(
		0, 1, NULL, &is_ap_mode, NULL) == EINVAL);
}


static void
test_runtime_snapshot_failure_requires_verified_startup_identity(void)
{
	const char *address = "192.0.2.1";
	const char *netmask = "255.255.255.0";
	const char *route_mode = "IP_Routed";

	assert(!lan_dhcp_runtime_snapshot_failure_requires_startup_identity(
		NULL, NULL, NULL));
	assert(lan_dhcp_runtime_snapshot_failure_requires_startup_identity(
		address, netmask, route_mode));
	/* Incomplete startup tuples are also fail-closed, never legacy refreshes. */
	assert(lan_dhcp_runtime_snapshot_failure_requires_startup_identity(
		address, NULL, NULL));
}


static void
test_runtime_snapshot_must_match_configured_interface_generation(void)
{
	const char *address = "192.0.2.1";
	const char *netmask = "255.255.255.0";
	const char *route_mode = "IP_Routed";

	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, netmask, route_mode, address, netmask, route_mode) == 0);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, netmask, route_mode, "192.0.2.2", netmask,
		route_mode) == EAGAIN);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, netmask, route_mode, address, "255.255.0.0",
		route_mode) == EAGAIN);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, netmask, route_mode, address, netmask,
		"IP_Bridged") == EAGAIN);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, NULL, route_mode, address, netmask, route_mode) == EINVAL);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		address, netmask, route_mode, address, netmask, "") == EINVAL);
	assert(lan_dhcp_runtime_snapshot_matches_startup_interface(
		NULL, NULL, NULL, NULL, NULL, NULL) == 0);
}

static void
test_runtime_gateway_selection_preserves_unknown_dhcp_state(void)
{
	const char *gateway = "stale";
	const char *ap_gateway = "192.0.2.1";
	const char *dhcp_gateway = "198.51.100.1";
	const char *static_gateway = "192.0.2.254";

	/* AP gateway selection is independent of router DHCP configuration. */
	assert(lan_dhcp_runtime_gateway_resolve(
		1, EIO, 0, ap_gateway, NULL, NULL, &gateway) == 0);
	assert(gateway == ap_gateway);

	/* A verified router DHCP service publishes the lease router. */
	gateway = NULL;
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 1, ap_gateway, dhcp_gateway, static_gateway, &gateway) == 0);
	assert(gateway == dhcp_gateway);

	/* Disabled DHCP or a lease without a router uses static LAN address. */
	gateway = NULL;
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 0, ap_gateway, dhcp_gateway, static_gateway, &gateway) == 0);
	assert(gateway == static_gateway);
	gateway = NULL;
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 1, ap_gateway, "", static_gateway, &gateway) == 0);
	assert(gateway == static_gateway);

	/* Empty and zero-address are supported "no gateway" sentinels. */
	gateway = NULL;
	assert(lan_dhcp_runtime_gateway_resolve(
		1, 0, 0, "0.0.0.0", NULL, NULL, &gateway) == 0);
	assert(strcmp(gateway, "0.0.0.0") == 0);
	gateway = NULL;
	assert(lan_dhcp_runtime_gateway_resolve(
		1, 0, 0, "", NULL, NULL, &gateway) == 0);
	assert(strcmp(gateway, "") == 0);

	/* A corrupt AP gateway must not be published as runtime metadata. */
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		1, 0, 0, "192.0.2", NULL, NULL, &gateway) == EINVAL);
	assert(gateway == NULL);
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		1, 0, 0, "127.0.0.1", NULL, NULL, &gateway) == EINVAL);
	assert(gateway == NULL);
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		1, 0, 0, "224.0.0.1", NULL, NULL, &gateway) == EINVAL);
	assert(gateway == NULL);

	/* The selected router DHCP gateway is validated before publication. */
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 1, ap_gateway, "0300.0000.0002.0001",
		static_gateway, &gateway) == EINVAL);
	assert(gateway == NULL);
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 1, ap_gateway, "0xc0000201",
		static_gateway, &gateway) == EINVAL);
	assert(gateway == NULL);
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 1, ap_gateway, "255.255.255.255",
		static_gateway, &gateway) == EINVAL);
	assert(gateway == NULL);

	/* An NVRAM read error is UNKNOWN, never a static-gateway selection. */
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		0, EIO, 0, ap_gateway, dhcp_gateway, static_gateway, &gateway) == EIO);
	assert(gateway == NULL);
	gateway = "stale";
	assert(lan_dhcp_runtime_gateway_resolve(
		0, ENODEV, 1, ap_gateway, dhcp_gateway, static_gateway, &gateway) == ENODEV);
	assert(gateway == NULL);

	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 0, ap_gateway, NULL, static_gateway, &gateway) == EINVAL);
	assert(gateway == NULL);
	assert(lan_dhcp_runtime_gateway_resolve(
		0, 0, 0, ap_gateway, dhcp_gateway, static_gateway, NULL) == EINVAL);
}

static void
test_lan_route_cleanup_errno_survives_followup_failures(void)
{
	int route_cleanup_errno;

	/* Route ownership may return raw -1 with errno rather than a positive code. */
	errno = ENOSPC;
	route_cleanup_errno = dhcp_lease_status_errno(-1, errno);
	assert(route_cleanup_errno == ENOSPC);

	/* Later diagnostic and rollback failures must not replace the first cause. */
	errno = EBADF;
	errno = route_cleanup_errno;
	assert(errno == ENOSPC);

	/* Positive errno-style statuses remain authoritative over stale errno. */
	assert(dhcp_lease_status_errno(EHOSTUNREACH, EBADF) == EHOSTUNREACH);
	assert(dhcp_lease_status_errno(-1, 0) == EIO);
}

static void
test_lan_bound_network_apply_reconciles_gateway_on_renew(void)
{
	int required = -1;

	/* The default gateway is excluded from the classless-route manifest. */
	assert(lan_dhcp_bound_network_apply_required(0, 1, 1, &required) == 0);
	assert(required == 1);
	/* No unicast gateway means classless/on-link routes reconcile separately. */
	assert(lan_dhcp_bound_network_apply_required(0, 1, 0, &required) == 0);
	assert(required == 0);
	assert(lan_dhcp_bound_network_apply_required(1, 1, 0, &required) == 0);
	assert(required == 1);
	assert(lan_dhcp_bound_network_apply_required(0, 0, 0, &required) == 0);
	assert(required == 1);
	assert(lan_dhcp_bound_network_apply_required(2, 1, 0, &required) == EINVAL);
	assert(required == 0);
	assert(lan_dhcp_bound_network_apply_required(0, 1, 2, &required) == EINVAL);
	assert(required == 0);
	assert(lan_dhcp_bound_network_apply_required(0, 1, 1, NULL) == EINVAL);
}


static void
test_lan_route_transition_rebuilds_only_for_new_or_changed_tuple(void)
{
	int required = -1;

	assert(lan_dhcp_route_transition_required(0, 0, &required) == 0);
	assert(required == 1);
	assert(lan_dhcp_route_transition_required(1, 1, &required) == 0);
	assert(required == 1);
	assert(lan_dhcp_route_transition_required(0, 1, &required) == 0);
	assert(required == 0);
	assert(lan_dhcp_route_transition_required(1, 0, &required) == 0);
	assert(required == 1);
	assert(lan_dhcp_route_transition_required(2, 1, &required) == EINVAL);
	assert(required == 0);
	assert(lan_dhcp_route_transition_required(0, 2, &required) == EINVAL);
	assert(lan_dhcp_route_transition_required(0, 1, NULL) == EINVAL);
}


static void
test_lan_dhcp_bound_callback_requires_current_ap_dhcp_mode(void)
{
	assert(lan_dhcp_bound_callback_mode_status("IP_Bridged", "1") == 0);
	assert(lan_dhcp_bound_callback_mode_status("IP_Routed", "1") == ENODEV);
	assert(lan_dhcp_bound_callback_mode_status("", "1") == ENODEV);
	assert(lan_dhcp_bound_callback_mode_status("IP_Bridged", "0") == ENODEV);
	assert(lan_dhcp_bound_callback_mode_status("IP_Bridged", "") == ENODEV);
	assert(lan_dhcp_bound_callback_mode_status("ip_bridged", "1") == ENODEV);
	assert(lan_dhcp_bound_callback_mode_status(NULL, "1") == EINVAL);
	assert(lan_dhcp_bound_callback_mode_status("IP_Bridged", NULL) == EINVAL);
}

static void
test_lan_dhcp_callback_rejects_unexpected_interface(void)
{
	assert(lan_dhcp_callback_interface_matches("br0", "br0"));
	assert(!lan_dhcp_callback_interface_matches("eth3", "br0"));
	assert(!lan_dhcp_callback_interface_matches("usb0", "br0"));
	assert(!lan_dhcp_callback_interface_matches("br0.1", "br0"));
	assert(!lan_dhcp_callback_interface_matches("", "br0"));
	assert(!lan_dhcp_callback_interface_matches(NULL, "br0"));
	assert(!lan_dhcp_callback_interface_matches("br0", ""));
	assert(!lan_dhcp_callback_interface_matches("br0", NULL));
}

int
main(void)
{
	test_static_lan_interface_tuple_requires_canonical_unicast_host_and_mask();
	test_lan_dhcp_bound_callback_requires_current_ap_dhcp_mode();
	test_lan_dhcp_callback_rejects_unexpected_interface();
	test_deconfig_metadata_restores_static_values_and_clears_dhcp_options();
	test_deconfig_retry_recognizes_committed_static_metadata();
	test_deconfig_legacy_gateway_cleanup_skips_manifest_direct_default();
	test_lan_route_transition_rebuilds_only_for_new_or_changed_tuple();
	test_lan_bound_network_apply_reconciles_gateway_on_renew();
	test_lan_route_cleanup_errno_survives_followup_failures();
	test_deconfig_resolver_waits_for_static_gateway_route();
	test_lan_lease_duration_requires_canonical_client_value();
	test_ap_lan_protocol_mode_read_failure_fails_closed();
	test_host_refresh_treats_unknown_mode_as_ap();
	test_runtime_metadata_refresh_prepares_atomic_four_key_tuple();
	test_runtime_gateway_mode_uses_coherent_snapshot();
	test_runtime_snapshot_failure_requires_verified_startup_identity();
	test_runtime_snapshot_must_match_configured_interface_generation();
	test_runtime_gateway_selection_preserves_unknown_dhcp_state();
	test_successful_lease_commit_ignores_ancillary_refresh_failure();
	test_watchdog_and_monitor_notification_failures_are_ancillary();
	test_ap_same_value_renew_always_refreshes_hosts();
	test_router_same_value_renew_retries_failed_hosts_publication();
	test_hosts_retry_marker_failure_keeps_fallback();
	test_networkmap_refreshes_changed_address_renewals();
	test_networkmap_pending_refresh_retries_unchanged_renew();
	test_networkmap_probe_failure_conservatively_requeues();
	test_iapp_restart_retries_failed_unchanged_renew();
	test_iapp_restart_probe_failure_conservatively_retries();
	test_retry_markers_update_independently();
	test_failed_networkmap_queue_persists_retry_marker();
	test_transaction_failure_remains_fatal();
	puts("LAN DHCP runtime/deconfig metadata, networkmap and ancillary callback policy: PASS");
	return 0;
}
