#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../lan_restart_policy.h"
#include "service_start_status.h"
static void test_successful_stops_allow_restart(void)
{
	assert(lan_restart_ancillary_stop_error(0, 0, 0, 0, 0, 0, 0, 0, 0) == 0);
	assert(lan_restart_stop_errno(0, EIO) == 0);
}
static void test_remote_logger_is_checked_only_when_stopped(void)
{
	assert(lan_restart_ancillary_stop_error(0, -1, EACCES, 0, 0, 0, 0, 0, 0) == 0);
	assert(lan_restart_ancillary_stop_error(1, -1, EACCES, 0, 0, 0, 0, 0, 0) == EACCES);
}
static void test_first_failed_stop_preserves_chronological_error(void)
{
	assert(lan_restart_ancillary_stop_error(1, -1, EACCES, -1, EBUSY, -1, ENOENT, -1, EIO) == EACCES);
	assert(lan_restart_ancillary_stop_error(0, -1, EACCES, -1, EBUSY, -1, ENOENT, -1, EIO) == EBUSY);
	assert(lan_restart_ancillary_stop_error(1, 0, 0, 0, 0, -1, ENOENT, -1, EIO) == ENOENT);
	assert(lan_restart_ancillary_stop_error(1, 0, 0, 0, 0, 0, 0, -1, EIO) == EIO);
}
static void test_missing_errno_falls_back_safely(void)
{
	assert(lan_restart_stop_errno(-1, 0) == EIO);
	assert(lan_restart_ancillary_stop_error(0, 0, 0, -1, 0, -1, ENOENT, 0, 0) == EIO);
	assert(lan_restart_ancillary_stop_error(1, 1, 0, -1, EBUSY, 0, 0, 0, 0) == EIO);
}

static int stop_failure_without_setting_errno(void)
{
	return -1;
}

static void test_stop_errno_capture_isolated_from_previous_stage(void)
{
	int stop_status;

	/* A previous stop may leave EBUSY; this stage must not inherit it. */
	errno = EBUSY;
	errno = 0;
	stop_status = stop_failure_without_setting_errno();
	assert(stop_status == -1);
	assert(lan_restart_stop_errno(stop_status, errno) == EIO);
}

static void test_router_teardown_preserves_earlier_address_read_error(void)
{
	int conntrack_status = EACCES;
	int ap_dhcp_stop_status = EBUSY;

	/* The LAN address snapshot happens before stopping the old AP client. */
	assert(rc_first_service_start_status(conntrack_status,
					     ap_dhcp_stop_status) == EACCES);

	/* When the earlier snapshot succeeded, the AP DHCP stop error is returned. */
	assert(rc_first_service_start_status(0, ap_dhcp_stop_status) == EBUSY);
	assert(rc_first_service_start_status(conntrack_status, 0) == EACCES);
}

static void test_ap_teardown_errno_survives_rollback_and_resume(void)
{
	assert(lan_restart_abort_errno(EACCES, EACCES, EBUSY, EBUSY) == EACCES);
	assert(lan_restart_abort_errno(-1, 0, EBUSY, EBUSY) == EIO);
	assert(lan_restart_abort_errno(0, 0, -1, EBUSY) == EBUSY);
	assert(lan_restart_abort_errno(0, 0, 0, 0) == EIO);
	errno = EBADF;
	errno = lan_restart_abort_errno(-1, EACCES, -1, EBUSY);
	assert(errno == EACCES);
}

static void test_router_dhcp_refusal_keeps_first_errno(void)
{
	assert(lan_restart_abort_errno(EACCES, EACCES, EBUSY, EBUSY) == EACCES);
	assert(lan_restart_abort_errno(0, 0, -1, ENOENT) == ENOENT);
	assert(lan_restart_abort_errno(-1, 0, EBUSY, EBUSY) == EIO);
}

static void test_recorded_status_preserves_first_errno(void)
{
	int first_status = 0;
	int failing_status = -1;
	int failing_errno = EBUSY;

	/* The recorder captures errno before logging and stores the errno-style status. */
	first_status = rc_first_service_start_status(
		first_status, lan_restart_stop_errno(failing_status, failing_errno));
	assert(first_status == EBUSY);

	/* A later successful operation cannot overwrite the earlier failure. */
	first_status = rc_first_service_start_status(
		first_status, lan_restart_stop_errno(0, 0));
	assert(first_status == EBUSY);

	/* A negative status with no errno is still fail-closed. */
	assert(lan_restart_stop_errno(-1, 0) == EIO);

	/* A positive errno-style status must override an unrelated stale errno. */
	assert(lan_restart_stop_errno(EACCES, EBUSY) == EACCES);
}
static void test_full_restart_preserves_vpn_stop_errno(void)
{
	int restart_status = 0;
	int vpn_status = -1;
	int vpn_errno = EBUSY;

	/* A failed VPN teardown returns -1 while its concrete cause lives in errno. */
	assert(lan_restart_stop_errno(vpn_status, vpn_errno) == EBUSY);
	restart_status = rc_first_service_start_status(restart_status, vpn_status);
	assert(restart_status == -1);
	errno = restart_status > 0 ? restart_status :
		lan_restart_stop_errno(vpn_status, vpn_errno);
	assert(errno == EBUSY);

	/* A previous positive status retains priority over the later VPN failure. */
	restart_status = EACCES;
	restart_status = rc_first_service_start_status(restart_status, vpn_status);
	assert(restart_status == EACCES);
	errno = restart_status > 0 ? restart_status :
		lan_restart_stop_errno(vpn_status, vpn_errno);
	assert(errno == EACCES);
}
static void test_full_restart_preserves_remote_setting_error(void)
{
	int restart_status = 0;

	/* A deferred remote-logger read error is recorded before WAN/STP/VPN checks. */
	restart_status = rc_first_service_start_status(restart_status, EACCES);
	restart_status = rc_first_service_start_status(restart_status, EBUSY);
	restart_status = rc_first_service_start_status(restart_status, EPERM);
	assert(restart_status == EACCES);

	/* A later lifecycle-lock failure must not replace that earlier error. */
	restart_status = rc_first_service_start_status(restart_status, ENOLCK);
	assert(restart_status == EACCES);

	/* Without an earlier error, each preflight failure remains authoritative. */
	restart_status = rc_first_service_start_status(0, EBUSY);
	restart_status = rc_first_service_start_status(restart_status, EPERM);
	assert(restart_status == EBUSY);
}

static void test_router_cleanup_keeps_first_errno(void)
{
	int first_errno;

	/* conntrack snapshot/flush must outrank later route, IPv6 and bridge errors. */
	first_errno = lan_restart_abort_errno(-1, EACCES, -1, ENOENT);
	first_errno = lan_restart_abort_errno(first_errno, first_errno, -1, EIO);
	first_errno = lan_restart_abort_errno(first_errno, first_errno, -1, EBUSY);
	assert(first_errno == EACCES);

	/* With no earlier error, the first failed cleanup step supplies errno. */
	first_errno = lan_restart_abort_errno(0, 0, -1, ENOENT);
	first_errno = lan_restart_abort_errno(first_errno, first_errno, -1, EIO);
	assert(first_errno == ENOENT);
}

static void test_router_rollback_requires_completed_ap_dhcp_stop(void)
{
	/* Failed old AP udhcpc stop: preserve the old bridge and keep DNSMasq down. */
	assert(lan_restart_router_interface_restore_required(0, 0) == 0);
	assert(lan_restart_dnsmasq_restore_allowed(0, 0) == 0);

	/* Once stop_lan passed the client-stop gate, partial teardown needs rollback. */
	assert(lan_restart_router_interface_restore_required(0, 1) == 1);
	assert(lan_restart_dnsmasq_restore_allowed(0, 1) == 1);

	/* AP-mode recovery remains inside stop_lan(), independent of this flag. */
	assert(lan_restart_router_interface_restore_required(1, 0) == 0);
	assert(lan_restart_router_interface_restore_required(1, 1) == 0);
	assert(lan_restart_dnsmasq_restore_allowed(1, 0) == 1);
	assert(lan_restart_dnsmasq_restore_allowed(1, 1) == 1);
}

int main(void)
{
	test_successful_stops_allow_restart();
	test_remote_logger_is_checked_only_when_stopped();
	test_first_failed_stop_preserves_chronological_error();
	test_missing_errno_falls_back_safely();
	test_stop_errno_capture_isolated_from_previous_stage();
	test_router_teardown_preserves_earlier_address_read_error();
	test_ap_teardown_errno_survives_rollback_and_resume();
	test_router_dhcp_refusal_keeps_first_errno();
	test_full_restart_preserves_remote_setting_error();
	test_router_cleanup_keeps_first_errno();
	test_full_restart_preserves_vpn_stop_errno();
	test_recorded_status_preserves_first_errno();
	test_router_rollback_requires_completed_ap_dhcp_stop();
	puts("LAN restart stop-stage rollback policy: PASS");
	return 0;
}
