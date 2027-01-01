#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>
#include "wan_teardown_policy.h"
#include "service_start_status.h"

struct fake_context {
	const char *seen[3];
	int results[3];
	unsigned int calls;
};

static int
fake_ifdown(void *opaque, const char *ifname)
{
	struct fake_context *context = (struct fake_context *)opaque;
	assert(context->calls < 3);
	context->seen[context->calls] = ifname;
	return context->results[context->calls++];
}

struct errno_fake_context {
	unsigned int calls;
};

static int
fake_ifdown_with_errno(void *opaque, const char *ifname)
{
	struct errno_fake_context *context = (struct errno_fake_context *)opaque;

	if (context->calls++ == 0) {
		assert(strcmp(ifname, "eth2.1") == 0);
		errno = EACCES;
		return -1;
	}
	assert(strcmp(ifname, "eth2.2") == 0);
	errno = EBUSY;
	return -1;
}

static const struct wan_teardown_interface_ops fake_ops = {
	fake_ifdown
};

static void
test_wired_interfaces_both_succeed_without_usbnet(void)
{
	struct fake_context context = { { NULL, NULL, NULL }, { 0, 0, 0 }, 0 };
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", NULL,
					      &fake_ops, &context) == 0);
	assert(context.calls == 2);
	assert(strcmp(context.seen[0], "eth2.1") == 0);
	assert(strcmp(context.seen[1], "eth2.2") == 0);
}

static void
test_usbnet_interface_is_checked(void)
{
	struct fake_context context = { { NULL, NULL, NULL }, { 0, 0, 0 }, 0 };
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", "wwan0",
					      &fake_ops, &context) == 0);
	assert(context.calls == 3);
	assert(strcmp(context.seen[2], "wwan0") == 0);
}

static void
test_first_failure_does_not_skip_remaining_interfaces(void)
{
	struct fake_context context = { { NULL, NULL, NULL }, { -1, 0, 0 }, 0 };
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", "wwan0",
					      &fake_ops, &context) == -1);
	assert(context.calls == 3);
	assert(strcmp(context.seen[1], "eth2.2") == 0);
	assert(strcmp(context.seen[2], "wwan0") == 0);
}

static void
test_ifdown_preserves_first_errno_across_remaining_interfaces(void)
{
	struct errno_fake_context context = { 0 };
	const struct wan_teardown_interface_ops ops = {
		fake_ifdown_with_errno
	};

	errno = 0;
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", NULL,
					      &ops, &context) == -1);
	assert(context.calls == 2);
	assert(errno == EACCES);
}

static void
test_second_or_third_failure_is_reported(void)
{
	struct fake_context second = { { NULL, NULL, NULL }, { 0, 5, 0 }, 0 };
	struct fake_context third = { { NULL, NULL, NULL }, { 0, 0, -1 }, 0 };
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", "wwan0",
					      &fake_ops, &second) == -1);
	assert(second.calls == 3);
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", "wwan0",
					      &fake_ops, &third) == -1);
	assert(third.calls == 3);
}

static void
test_duplicate_names_are_attempted_once(void)
{
	struct fake_context first_third = { { NULL, NULL, NULL }, { 0, 0, 0 }, 0 };
	struct fake_context all_same = { { NULL, NULL, NULL }, { 0, 0, 0 }, 0 };
	assert(wan_teardown_ifdown_interfaces("wwan0", "eth2.2", "wwan0",
					      &fake_ops, &first_third) == 0);
	assert(first_third.calls == 2);
	assert(strcmp(first_third.seen[1], "eth2.2") == 0);
	assert(wan_teardown_ifdown_interfaces("wwan0", "wwan0", "wwan0",
					      &fake_ops, &all_same) == 0);
	assert(all_same.calls == 1);
}

static void
test_empty_management_interface_still_tears_down_wan_targets(void)
{
	struct fake_context missing_management = {
		{ NULL, NULL, NULL }, { 0, 0, 0 }, 0
	};
	struct fake_context empty_management = {
		{ NULL, NULL, NULL }, { 0, 0, 0 }, 0
	};

	assert(wan_teardown_ifdown_interfaces(NULL, "eth2.2", "wwan0",
					      &fake_ops, &missing_management) == 0);
	assert(missing_management.calls == 2);
	assert(strcmp(missing_management.seen[0], "eth2.2") == 0);
	assert(strcmp(missing_management.seen[1], "wwan0") == 0);

	assert(wan_teardown_ifdown_interfaces("", "eth2.2", NULL,
					      &fake_ops, &empty_management) == 0);
	assert(empty_management.calls == 1);
	assert(strcmp(empty_management.seen[0], "eth2.2") == 0);
}

static void
test_authenticators_stop_only_after_all_wan_interfaces_are_down(void)
{
	assert(wan_teardown_authenticator_stop_allowed(0) == 1);
	assert(wan_teardown_authenticator_stop_allowed(-1) == 0);
	assert(wan_teardown_authenticator_stop_allowed(EIO) == 0);
	assert(wan_teardown_authenticator_stop_allowed(EBUSY) == 0);
}

static void
test_wpacli_action_link_removal_requires_confirmed_eapol_stop(void)
{
	assert(wan_teardown_wpacli_callback_remove_allowed(0, 0) == 1);
	assert(wan_teardown_wpacli_callback_remove_allowed(-1, 0) == 0);
	assert(wan_teardown_wpacli_callback_remove_allowed(EBUSY, 0) == 0);
	assert(wan_teardown_wpacli_callback_remove_allowed(0, -1) == 0);
	assert(wan_teardown_wpacli_callback_remove_allowed(0, EIO) == 0);
}

static void
test_route_authenticator_stop_is_deferred_for_whole_wan_teardown(void)
{
	assert(wan_teardown_route_authenticator_stop_allowed(0, 1) == 1);
	assert(wan_teardown_route_authenticator_stop_allowed(1, 1) == 0);
	assert(wan_teardown_route_authenticator_stop_allowed(0, 0) == 0);
	assert(wan_teardown_route_authenticator_stop_allowed(1, 0) == 0);
}

static void
test_invalid_required_inputs_fail_without_side_effects(void)
{
	struct fake_context context = { { NULL, NULL, NULL }, { 0, 0, 0 }, 0 };
	assert(wan_teardown_ifdown_interfaces("eth2.1", NULL, NULL,
					      &fake_ops, &context) == -1);
	assert(wan_teardown_ifdown_interfaces("eth2.1", "", NULL,
					      &fake_ops, &context) == -1);
	assert(wan_teardown_ifdown_interfaces("eth2.1", "eth2.2", NULL,
					      NULL, &context) == -1);
	assert(wan_teardown_ifdown_interfaces(NULL, "eth2.2", NULL,
					      NULL, &context) == -1);
	assert(context.calls == 0);
}

static void
test_wan_bridge_lookup_distinguishes_absence_from_errors(void)
{
	assert(wan_teardown_bridge_lookup_status(1, EIO) == 1);
	assert(wan_teardown_bridge_lookup_status(27, ENODEV) == 1);
	assert(wan_teardown_bridge_lookup_status(-1, ENODEV) == 0);
	assert(wan_teardown_bridge_lookup_status(-1, EACCES) == -1);
	assert(wan_teardown_bridge_lookup_status(-1, EPERM) == -1);
	assert(wan_teardown_bridge_lookup_status(-1, EIO) == -1);
	assert(wan_teardown_bridge_lookup_status(-1, 0) == -1);
	assert(wan_teardown_bridge_lookup_status(0, 0) == -1);
}

static void
test_status_update_handles_errno_and_ioctl_failures(void)
{
	assert(wan_teardown_status_update(0, 0) == 0);
	assert(wan_teardown_status_update(0, EIO) == -1);
	assert(wan_teardown_status_update(0, -1) == -1);
	assert(wan_teardown_status_update(-1, 0) == -1);
	assert(wan_teardown_status_update(-1, EIO) == -1);
}


static void
test_bridge_cleanup_preserves_first_errno_across_operations(void)
{
	int status = 0, first_errno = 0;

	/* A raw ifconfig() failure remains primary after later bridge work fails. */
	errno = ENODEV;
	first_errno = wan_teardown_first_error_errno(first_errno, -1, errno);
	status = wan_teardown_status_update(status, -1);
	errno = EBUSY;
	first_errno = wan_teardown_first_error_errno(first_errno, EIO, errno);
	status = wan_teardown_status_update(status, EIO);
	errno = EBADF;
	if (status != 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(status == -1);
	assert(errno == ENODEV);

	/* A failed bridge lookup has no later interface operation to preserve. */
	status = 0;
	first_errno = 0;
	first_errno = wan_teardown_first_error_errno(first_errno, -1, EACCES);
	status = wan_teardown_status_update(status, -1);
	errno = EIO;
	if (status != 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(status == -1);
	assert(errno == EACCES);

	/* Normalize a negative callback that did not supply errno. */
	assert(wan_teardown_first_error_errno(0, -1, 0) == EIO);
}


static void
test_man_dns_route_policy_fails_closed_on_unknown_protocol(void)
{
	assert(wan_man_dns_route_add_allowed(0, 0, 1, 0) == 1);
	assert(wan_man_dns_route_add_allowed(0, 1, 1, 0) == 0);
	assert(wan_man_dns_route_add_allowed(EIO, 0, 1, 0) == 0);
	assert(wan_man_dns_route_add_allowed(0, 0, 0, 0) == 0);
	assert(wan_man_dns_route_add_allowed(0, 0, 1, 1) == 0);
	assert(wan_man_dns_route_remove_allowed(0, 0, 1, 0) == 1);
	assert(wan_man_dns_route_remove_allowed(0, 1, 1, 0) == 0);
	assert(wan_man_dns_route_remove_allowed(EIO, 1, 1, 0) == 1);
	assert(wan_man_dns_route_remove_allowed(EIO, 0, 1, 1) == 0);
	assert(wan_man_dns_route_remove_allowed(0, 0, 0, 0) == 0);
}

static void
test_man_dns_route_removal_options_allow_cleanup_with_unknown_selectors(void)
{
	int proto, modem_active, dns_auto;

	assert(wan_teardown_man_dns_route_remove_options_resolve(
		0, 7, 0, 0, 0, 1,
		&proto, &modem_active, &dns_auto) == 0);
	assert(proto == 7 && modem_active == 0 && dns_auto == 1);
	assert(wan_man_dns_route_remove_allowed(
		0, 1, dns_auto, modem_active) == 0);

	/*
	 * Selector reads fail independently, but cleanup is idempotent: discard
	 * stale protocol, do not assume modem ownership, and attempt stale DNS
	 * route removal when the DNS mode cannot be determined.
	 */
	assert(wan_teardown_man_dns_route_remove_options_resolve(
		EIO, 7, EACCES, 1, EIO, 0,
		&proto, &modem_active, &dns_auto) == 0);
	assert(proto == 0 && modem_active == 0 && dns_auto == 1);
	assert(wan_man_dns_route_remove_allowed(
		EIO, 1, dns_auto, modem_active) == 1);

	/* Confirmed modem ownership or manual DNS still suppresses DNS cleanup. */
	assert(wan_teardown_man_dns_route_remove_options_resolve(
		0, 7, 0, 1, 0, 1,
		&proto, &modem_active, &dns_auto) == 0);
	assert(wan_man_dns_route_remove_allowed(
		0, 0, dns_auto, modem_active) == 0);
	assert(wan_teardown_man_dns_route_remove_options_resolve(
		0, 7, 0, 0, 0, 0,
		&proto, &modem_active, &dns_auto) == 0);
	assert(wan_man_dns_route_remove_allowed(
		0, 0, dns_auto, modem_active) == 0);

	assert(wan_teardown_man_dns_route_remove_options_resolve(
		0, 7, 0, 2, 0, 1,
		&proto, &modem_active, &dns_auto) == EINVAL);
	assert(wan_teardown_man_dns_route_remove_options_resolve(
		0, 7, 0, 0, 0, 1,
		NULL, &modem_active, &dns_auto) == EINVAL);
}

static void
test_man_dns_route_options_resolve_from_one_generation(void)
{
	int proto, modem_active, dns_auto;

	assert(wan_teardown_man_dns_route_options_resolve(
		0, 7, 0, 0, 0, 1, &proto, &modem_active, &dns_auto) == 0);
	assert(proto == 7 && modem_active == 0 && dns_auto == 1);

	/* A protocol error must not leave a stale PPPoE selection. */
	assert(wan_teardown_man_dns_route_options_resolve(
		EIO, 7, 0, 0, 0, 1, &proto, &modem_active, &dns_auto) == 0);
	assert(proto == 0 && modem_active == 0 && dns_auto == 1);

	/* Unknown modem ownership suppresses optional DNS route additions. */
	assert(wan_teardown_man_dns_route_options_resolve(
		0, 7, EACCES, 0, 0, 1, &proto, &modem_active, &dns_auto) == 0);
	assert(proto == 7 && modem_active == 1 && dns_auto == 1);

	/* Unknown DNS mode defaults to manual DNS and adds no DNS routes. */
	assert(wan_teardown_man_dns_route_options_resolve(
		0, 7, 0, 0, EIO, 1, &proto, &modem_active, &dns_auto) == 0);
	assert(proto == 7 && modem_active == 0 && dns_auto == 0);

	assert(wan_teardown_man_dns_route_options_resolve(
		0, 7, 0, 2, 0, 1, &proto, &modem_active, &dns_auto) == EINVAL);
	assert(wan_teardown_man_dns_route_options_resolve(
		0, 7, 0, 0, 0, 1, NULL, &modem_active, &dns_auto) == EINVAL);
}

static void
test_full_wan_pause_failure_preserves_errno_across_logging(void)
{
	int pause_errno;

	/* Inventory errors may be returned as status with errno unset. */
	pause_errno = wan_teardown_first_error_errno(0, EACCES, 0);
	assert(pause_errno == EACCES);

	/* A diagnostic which changes errno must not replace the captured failure. */
	errno = pause_errno;
	errno = EBADF;
	errno = pause_errno;
	assert(errno == EACCES);

	/* A signal failure's errno takes precedence over an opaque negative status. */
	assert(wan_teardown_first_error_errno(0, -1, EBUSY) == EBUSY);
}

static void
test_man_down_igmp_lock_errno_survives_diagnostic(void)
{
	int status = 0, failure_errno = 0;

	/* stop_igmpproxy() can return raw -1 when its lifecycle lock won't release. */
	errno = 0;
	errno = EDEADLK;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(status == -1);
	assert(failure_errno == EDEADLK);

	/* The MAN multicast diagnostic must not replace the lock-release errno. */
	errno = EBUSY;
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);
	assert(errno == EDEADLK);

	/* An earlier positive route error remains primary over a later raw -1. */
	assert(rc_service_start_first_negative_errno(
		EACCES, 0, -1, EDEADLK) == 0);
}


static void
test_wan_down_igmp_lock_errno_survives_auth_and_later_cleanup(void)
{
	int status = 0, failure_errno = 0, saved_errno;

	/* Releasing the IPTV proxy lifecycle lock can fail with raw -1. */
	errno = EBUSY;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(status == -1);
	assert(failure_errno == EBUSY);

	/* Authenticator shutdown and IPv6 cleanup must not replace that errno. */
	errno = EPERM;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	errno = EIO;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(failure_errno == EBUSY);

	/* Preserve it through both the internal restore and public diagnostic. */
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);
	saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;
	errno = EBADF;
	if (saved_errno > 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == EBUSY);
}


static void
test_wan_down_notification_errno_survives_ipv6_and_interface_cleanup(void)
{
	int status = 0, failure_errno = 0, saved_errno;

	/* The notification queue failure occurs before the IPv6 callback. */
	errno = ENOSPC;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(status == -1);
	assert(failure_errno == ENOSPC);

	/* Later IPv6 and forced ifdown failures must not replace that errno. */
	errno = EIO;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	errno = EACCES;
	failure_errno = rc_service_start_first_negative_errno(
		status, failure_errno, -1, errno);
	status = rc_first_service_start_status(status, -1);
	assert(failure_errno == ENOSPC);

	/* Model both internal cleanup and the public WAN-down diagnostic. */
	if (status < 0 && failure_errno > 0)
		rc_service_lifecycle_restore_errno(failure_errno);
	saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;
	errno = EBADF;
	if (saved_errno > 0)
		rc_service_lifecycle_restore_errno(saved_errno);
	assert(errno == ENOSPC);
}


static void
test_wan_down_ipv6_errno_survives_followup_and_public_diagnostic(void)
{
	/* An IPv6 type-read failure remains primary across best-effort wan6_down. */
	{
		int status = 0, failure_errno = 0, saved_errno;

		errno = ENETUNREACH;
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, -1, errno);
		status = rc_first_service_start_status(status, -1);
		assert(status == -1);
		assert(failure_errno == ENETUNREACH);

		errno = EIO;
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, -1, errno);
		status = rc_first_service_start_status(status, -1);
		assert(failure_errno == ENETUNREACH);

		/* Later teardown work and the public diagnostic both clobber errno. */
		if (status < 0 && failure_errno > 0)
			rc_service_lifecycle_restore_errno(failure_errno);
		saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;
		errno = EBUSY;
		if (saved_errno > 0)
			rc_service_lifecycle_restore_errno(saved_errno);
		assert(errno == ENETUNREACH);
	}

	/* A clean transport read followed by wan6_down failure is also preserved. */
	{
		int status = 0, failure_errno = 0, saved_errno;

		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, 0, 0);
		assert(failure_errno == 0);
		errno = EACCES;
		failure_errno = rc_service_start_first_negative_errno(
			status, failure_errno, -1, errno);
		status = rc_first_service_start_status(status, -1);
		assert(status == -1);
		assert(failure_errno == EACCES);

		errno = EIO;
		if (status < 0 && failure_errno > 0)
			rc_service_lifecycle_restore_errno(failure_errno);
		saved_errno = (status == -1) ? (errno > 0 ? errno : EIO) : 0;
		errno = EBADF;
		if (saved_errno > 0)
			rc_service_lifecycle_restore_errno(saved_errno);
		assert(errno == EACCES);
	}
}

static void
test_protocol_error_survives_successful_independent_wan_teardown(void)
{
	assert(wan_teardown_first_error_status(0, EIO, 0, 0) == EIO);
	assert(wan_teardown_first_error_status(0, EBUSY, EIO, EACCES) == EBUSY);
	assert(wan_teardown_first_error_status(0, 0, EIO, EACCES) == EIO);
	assert(wan_teardown_first_error_status(0, 0, 0, EACCES) == EACCES);
	assert(wan_teardown_first_error_status(EBUSY, EIO, 0, 0) == EBUSY);
	assert(wan_teardown_first_error_status(0, 0, 0, 0) == 0);
}

static void
test_abort_status_preserves_primary_and_reports_resume_failures(void)
{
	assert(wan_teardown_abort_status(EIO, 0) == EIO);
	assert(wan_teardown_abort_status(EIO, EBUSY) == EIO);
	assert(wan_teardown_abort_status(-1, EBUSY) == -1);
	assert(wan_teardown_abort_status(0, EBUSY) == EBUSY);
	assert(wan_teardown_abort_status(0, 0) == -1);
}

static void
test_teardown_abort_errno_preserves_primary_and_normalizes_failures(void)
{
	assert(wan_teardown_first_error_errno(0, EACCES, EIO) == EIO);
	assert(wan_teardown_first_error_errno(EACCES, EBUSY, EPERM) == EACCES);
	assert(wan_teardown_first_error_errno(0, EBUSY, 0) == EBUSY);
	assert(wan_teardown_first_error_errno(0, -1, 0) == EIO);
	assert(wan_teardown_first_error_errno(0, 0, EACCES) == 0);

	assert(wan_teardown_abort_errno(EACCES, EACCES, EIO, EBUSY) == EACCES);
	assert(wan_teardown_abort_errno(-1, 0, EIO, EBUSY) == EIO);
	assert(wan_teardown_abort_errno(0, 0, EBUSY, EACCES) == EACCES);
	assert(wan_teardown_abort_errno(0, 0, -1, 0) == EIO);
	assert(wan_teardown_abort_errno(0, 0, 0, 0) == EIO);

	/* A logger/resume helper may clobber errno after the primary error was saved. */
	{
		int primary_errno = wan_teardown_first_error_errno(0, -1, EACCES);

		errno = EBADF;
		errno = wan_teardown_abort_errno(-1, primary_errno, -1, EBUSY);
		assert(errno == EACCES);
	}
}

static void
test_transport_interface_snapshot_fails_closed_and_selects_targets(void)
{
	int manual_uses_transport = 1;
	const char *usbnet_ifname = "stale";

	assert(wan_teardown_select_interfaces(EIO, "eth2.1", "eth2.1",
					      1, 1, &manual_uses_transport,
					      &usbnet_ifname) == EIO);
	assert(manual_uses_transport == 0);
	assert(usbnet_ifname == NULL);

	assert(wan_teardown_select_interfaces(0, "eth2.1", "eth2.1",
					      0, 0, &manual_uses_transport,
					      &usbnet_ifname) == 0);
	assert(manual_uses_transport == 1);
	assert(usbnet_ifname == NULL);

	assert(wan_teardown_select_interfaces(0, "eth2.1", "wwan0",
					      1, 1, &manual_uses_transport,
					      &usbnet_ifname) == 0);
	assert(manual_uses_transport == 0);
	assert(usbnet_ifname != NULL);
	assert(strcmp(usbnet_ifname, "wwan0") == 0);

	assert(wan_teardown_select_interfaces(0, "eth2.1", "wwan0",
					      1, 0, &manual_uses_transport,
					      &usbnet_ifname) == 0);
	assert(usbnet_ifname == NULL);
	assert(wan_teardown_select_interfaces(0, "", "",
					      0, 0, &manual_uses_transport,
					      &usbnet_ifname) == 0);
	assert(manual_uses_transport == 0);
	assert(usbnet_ifname == NULL);
	assert(wan_teardown_select_interfaces(0, NULL, "wwan0",
					      1, 1, &manual_uses_transport,
					      &usbnet_ifname) == EINVAL);
	assert(wan_teardown_select_interfaces(0, "eth2.1", "wwan0",
					      1, 1, NULL, &usbnet_ifname) == EINVAL);
	assert(wan_teardown_select_interfaces(0, "eth2.1", "wwan0",
					      1, 1, &manual_uses_transport, NULL) == EINVAL);
}

static void
test_pppoe_mwan_default_route_is_not_deleted_by_legacy_ioctl(void)
{
	/* A non-MWAN PPP WAN may still remove its own default route. */
	assert(wan_teardown_legacy_default_route_delete_allowed(0, 0, 0) == 1);
	assert(wan_teardown_legacy_default_route_delete_allowed(3, 0, 0) == 1);

	/* Never match one peer through the legacy multipath route ioctl. */
	assert(wan_teardown_legacy_default_route_delete_allowed(0, 0, 1) == 0);
	assert(wan_teardown_legacy_default_route_delete_allowed(3, 0, 1) == 0);

	/* An unreadable enable flag must not authorize a destructive PPP ioctl. */
	assert(wan_teardown_legacy_default_route_delete_allowed(0, EIO, 0) == 0);
	assert(wan_teardown_legacy_default_route_delete_allowed(0, EACCES, 1) == 0);

	/* A non-PPP default is outside the PPPoE-MWAN multipath route. */
	assert(wan_teardown_legacy_default_route_delete_allowed(-1, EIO, 0) == 1);
	assert(wan_teardown_legacy_default_route_delete_allowed(-1, 0, 1) == 1);
}
static void
test_gateway_host_route_requires_a_complete_checked_snapshot(void)
{
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 1, 1, 1, -1, 1) == 1);
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 1, 1, 1, -1, 0) == 0);
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 1, 1, 1, 2, 1) == 0);
	assert(wan_teardown_gateway_host_route_required(
		EIO, 0, 0, 1, 1, 1, -1, 1) == 0);
	assert(wan_teardown_gateway_host_route_required(
		0, EACCES, 0, 1, 1, 1, -1, 1) == 0);
	assert(wan_teardown_gateway_host_route_required(
		0, 0, EIO, 1, 1, 1, -1, 1) == 0);
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 0, 1, 1, -1, 1) == 0);
}

static void
test_gateway_host_route_rejects_invalid_address_and_netmask(void)
{
	/* A successful NVRAM read may still contain an unusable value. */
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 1, 0, 1, -1, 1) == 0);
	assert(wan_teardown_gateway_host_route_required(
		0, 0, 0, 1, 1, 0, -1, 1) == 0);
}

static void
test_failed_man_gateway_snapshot_invalidates_all_partial_fields(void)
{
	char gateway[16] = "192.0.2.1";
	char address[16] = "192.0.2.2";
	char netmask[16] = "255.255.255.0";
	char dns_servers[64] = "198.51.100.53 198.51.100.54";

	wan_teardown_invalidate_man_gateway_snapshot(
		gateway, address, netmask, dns_servers);
	assert(gateway[0] == '\0');
	assert(address[0] == '\0');
	assert(netmask[0] == '\0');
	assert(dns_servers[0] == '\0');

	/* Cleanup is safe for optional outputs too. */
	wan_teardown_invalidate_man_gateway_snapshot(NULL, address, NULL, NULL);
	assert(address[0] == '\0');
}

static void
test_ras_ppp_wan_uses_global_man_dns_snapshot(void)
{
	/* Wired and NDIS IPoE each own an indexed lease DNS snapshot. */
	assert(wan_teardown_force_clear_dns_snapshot(0, 0, 0, 1, 0));
	assert(wan_teardown_force_clear_dns_snapshot(0, 0, 0, 0, 1));
	assert(wan_teardown_force_clear_dns_snapshot(0, 2, 0, 1, 0));
	assert(wan_teardown_force_clear_dns_snapshot(0, 2, 0, 0, 1));

	/* RAS is PPP: preserve its snapshot unless checked MAN DNS remains. */
	assert(!wan_teardown_force_clear_dns_snapshot(0, 1, 0, 1, 0));
	assert(!wan_teardown_force_clear_dns_snapshot(0, 1, 0, 0, 1));
	assert(!wan_teardown_force_clear_dns_snapshot(EIO, 2, 0, 0, 1));
	assert(!wan_teardown_force_clear_dns_snapshot(0, 2, EIO, 0, 1));
	assert(!wan_teardown_force_clear_dns_snapshot(0, 2, 0, 0, 0));
}

static void
test_ipoe_dns_snapshot_is_always_cleared(void)
{
	int clear_dns = 0;

	assert(wan_teardown_should_clear_dns_snapshot(1, EIO, NULL,
						       &clear_dns) == 0);
	assert(clear_dns == 1);
}

static void
test_ppp_dns_snapshot_is_cleared_only_when_man_dns_is_present(void)
{
	int clear_dns = -1;

	assert(wan_teardown_should_clear_dns_snapshot(0, 0, "1.1.1.1",
						       &clear_dns) == 0);
	assert(clear_dns == 1);
	assert(wan_teardown_should_clear_dns_snapshot(0, 0, "123456",
						       &clear_dns) == 0);
	assert(clear_dns == 0);
	assert(wan_teardown_should_clear_dns_snapshot(0, 0, "",
						       &clear_dns) == 0);
	assert(clear_dns == 0);
}

static void
test_ppp_dns_snapshot_survives_global_read_failure(void)
{
	int clear_dns = 1;

	assert(wan_teardown_should_clear_dns_snapshot(0, EACCES, NULL,
						       &clear_dns) == EACCES);
	assert(clear_dns == 0);
	assert(wan_teardown_should_clear_dns_snapshot(0, EIO, "1.1.1.1",
						       &clear_dns) == EIO);
	assert(clear_dns == 0);
}

static void
test_dns_snapshot_clear_policy_rejects_invalid_arguments(void)
{
	int clear_dns = 1;

	assert(wan_teardown_should_clear_dns_snapshot(0, 0, NULL,
						       &clear_dns) == EINVAL);
	assert(clear_dns == 0);
	assert(wan_teardown_should_clear_dns_snapshot(1, 0, NULL, NULL) == EINVAL);
}


static void
test_eval_child_exit_status_is_normalized_before_teardown_errno_mapping(void)
{
	int status;
	int failure_errno;

	/* eval() child exits are not positive errno values. */
	status = rc_service_eval_failure_errno(17, 0);
	assert(status == EIO);
	failure_errno = wan_teardown_first_error_errno(0, status, 0);
	assert(failure_errno == EIO);

	/* Captured launcher errno remains intact after normalization. */
	status = rc_service_eval_failure_errno(-1, ENOENT);
	assert(status == ENOENT);
	failure_errno = wan_teardown_first_error_errno(0, status, 0);
	assert(failure_errno == ENOENT);

	/* Preserve an earlier independent teardown failure. */
	assert(wan_teardown_first_error_errno(EBUSY, status, EACCES) == EBUSY);
}

static void
test_udhcpc_deconfig_preserves_first_negative_errno(void)
{
	int status = 0, first_errno = 0;
	int interface_status, cleanup_status;

	/* ifconfig() still returns raw -1 on socket/interface-name failures. */
	errno = 0;
	interface_status = -1;
	errno = ENODEV;
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, interface_status, errno);
	status = rc_first_service_start_status(status, interface_status);
	assert(status == -1);
	assert(first_errno == ENODEV);

	/* Conntrack and route cleanup may run later and overwrite errno. */
	errno = EBUSY;
	cleanup_status = 0;
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, cleanup_status, errno);
	status = rc_first_service_start_status(status, cleanup_status);
	errno = EIO;
	if (status < 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(status == -1);
	assert(errno == ENODEV);

	/* With a successful address clear, a raw cleanup -1 becomes primary. */
	status = 0;
	first_errno = 0;
	errno = 0;
	interface_status = 0;
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, interface_status, errno);
	status = rc_first_service_start_status(status, interface_status);
	errno = EACCES;
	cleanup_status = -1;
	first_errno = rc_service_start_first_negative_errno(
		status, first_errno, cleanup_status, errno);
	status = rc_first_service_start_status(status, cleanup_status);
	errno = EBADF;
	if (status < 0 && first_errno > 0)
		rc_service_lifecycle_restore_errno(first_errno);
	assert(status == -1);
	assert(errno == EACCES);
}


int
main(void)
{
	test_wired_interfaces_both_succeed_without_usbnet();
	test_usbnet_interface_is_checked();
	test_first_failure_does_not_skip_remaining_interfaces();
	test_ifdown_preserves_first_errno_across_remaining_interfaces();
	test_second_or_third_failure_is_reported();
	test_duplicate_names_are_attempted_once();
	test_empty_management_interface_still_tears_down_wan_targets();
	test_authenticators_stop_only_after_all_wan_interfaces_are_down();
	test_wpacli_action_link_removal_requires_confirmed_eapol_stop();
	test_route_authenticator_stop_is_deferred_for_whole_wan_teardown();
	test_invalid_required_inputs_fail_without_side_effects();
	test_wan_bridge_lookup_distinguishes_absence_from_errors();
	test_status_update_handles_errno_and_ioctl_failures();
	test_bridge_cleanup_preserves_first_errno_across_operations();
	test_transport_interface_snapshot_fails_closed_and_selects_targets();
	test_pppoe_mwan_default_route_is_not_deleted_by_legacy_ioctl();
	test_gateway_host_route_requires_a_complete_checked_snapshot();
	test_gateway_host_route_rejects_invalid_address_and_netmask();
	test_man_dns_route_policy_fails_closed_on_unknown_protocol();
	test_man_dns_route_options_resolve_from_one_generation();
	test_man_dns_route_removal_options_allow_cleanup_with_unknown_selectors();
	test_full_wan_pause_failure_preserves_errno_across_logging();
	test_man_down_igmp_lock_errno_survives_diagnostic();
	test_wan_down_igmp_lock_errno_survives_auth_and_later_cleanup();
	test_wan_down_notification_errno_survives_ipv6_and_interface_cleanup();
	test_wan_down_ipv6_errno_survives_followup_and_public_diagnostic();
	test_udhcpc_deconfig_preserves_first_negative_errno();
	test_protocol_error_survives_successful_independent_wan_teardown();
	test_abort_status_preserves_primary_and_reports_resume_failures();
	test_teardown_abort_errno_preserves_primary_and_normalizes_failures();
	test_failed_man_gateway_snapshot_invalidates_all_partial_fields();
	test_ras_ppp_wan_uses_global_man_dns_snapshot();
	test_ipoe_dns_snapshot_is_always_cleared();
	test_ppp_dns_snapshot_is_cleared_only_when_man_dns_is_present();
	test_ppp_dns_snapshot_survives_global_read_failure();
	test_dns_snapshot_clear_policy_rejects_invalid_arguments();
	test_eval_child_exit_status_is_normalized_before_teardown_errno_mapping();
	return 0;
}
