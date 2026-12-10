#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "../firewall_rp_filter_policy.h"

static void
test_interface_presence_distinguishes_absence_from_probe_failure(void)
{
	int present = -1;

	assert(firewall_rp_filter_interface_presence_status(2, EIO, &present) == 0);
	assert(present == 1);
	present = 7;
	assert(firewall_rp_filter_interface_presence_status(0, 0, &present) == EIO);
	assert(present == 7);
	present = 7;
	assert(firewall_rp_filter_interface_presence_status(-1, ENODEV, &present) == 0);
	assert(present == 0);
	present = 7;
	assert(firewall_rp_filter_interface_presence_status(-1, ENXIO, &present) == 0);
	assert(present == 0);

	/* A transient/privilege/resource failure cannot masquerade as absence. */
	present = 7;
	assert(firewall_rp_filter_interface_presence_status(-1, EMFILE, &present) == EMFILE);
	assert(present == 7);
	assert(firewall_rp_filter_interface_presence_status(-1, EACCES, &present) == EACCES);
	assert(present == 7);
	assert(firewall_rp_filter_interface_presence_status(-1, EIO, &present) == EIO);
	assert(present == 7);
	assert(firewall_rp_filter_interface_presence_status(-1, 0, &present) == EIO);
	assert(present == 7);
	assert(firewall_rp_filter_interface_presence_status(-1, EIO, NULL) == EINVAL);
}

static void
test_successful_write_is_authoritative(void)
{
	assert(firewall_rp_filter_write_status(0, 0, 0, EIO) == 0);
	assert(firewall_rp_filter_write_status(1, 0, 0, 0) == 0);
}

static void
test_absent_interface_only_tolerates_restrictive_default(void)
{
	assert(firewall_rp_filter_write_status(0, 1, -1, ENOENT) == 0);
	assert(firewall_rp_filter_write_status(0, 1, -1, 0) == 0);
	assert(firewall_rp_filter_write_status(0, 0, -1, ENOENT) == ENODEV);
}

static void
test_present_interface_write_failures_propagate(void)
{
	assert(firewall_rp_filter_write_status(1, 0, EACCES, 0) == EACCES);
	assert(firewall_rp_filter_write_status(1, 1, -1, EIO) == EIO);
	assert(firewall_rp_filter_write_status(1, 0, -1, 0) == EIO);
}


static void
test_sysctl_snapshot_parser_accepts_only_complete_kernel_values(void)
{
	int value = -1;

	assert(firewall_rp_filter_parse_value("0\n", &value) == 0);
	assert(value == 0);
	assert(firewall_rp_filter_parse_value("1\n", &value) == 0);
	assert(value == 1);
	assert(firewall_rp_filter_parse_value("2\r\n", &value) == 0);
	assert(value == 2);
	assert(firewall_rp_filter_parse_value(" 1\t\n", &value) == 0);
	assert(value == 1);

	assert(firewall_rp_filter_parse_value(NULL, &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("0\n", NULL) == EINVAL);
	assert(firewall_rp_filter_parse_value("", &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("3\n", &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("-1\n", &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("10\n", &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("1x\n", &value) == EINVAL);
	assert(firewall_rp_filter_parse_value("1\n2", &value) == EINVAL);
}

static void
test_snapshot_restore_requires_a_successful_firewall_rollback(void)
{
	assert(firewall_rp_filter_should_restore_snapshot(1, 1, 1, 0) == 1);
	/* No interface snapshot or no write means there is nothing to restore. */
	assert(firewall_rp_filter_should_restore_snapshot(0, 1, 1, 0) == 0);
	assert(firewall_rp_filter_should_restore_snapshot(1, 0, 1, 0) == 0);
	/* A successful ruleset apply keeps its matching rp_filter value. */
	assert(firewall_rp_filter_should_restore_snapshot(1, 1, 0, 0) == 0);
	/* Incomplete iptables rollback leaves network state unknown: do not clobber. */
	assert(firewall_rp_filter_should_restore_snapshot(1, 1, 1, 1) == 0);
}


static void
test_restore_decision_does_not_overwrite_a_newer_writer(void)
{
	assert(firewall_rp_filter_restore_decision(1, 1, 1) == 0);
	assert(firewall_rp_filter_restore_decision(1, 1, 0) == 1);
	assert(firewall_rp_filter_restore_decision(0, 1, 1) == EAGAIN);
	assert(firewall_rp_filter_restore_decision(2, 1, 0) == EAGAIN);
}


static void
test_unresolved_rp_filter_restore_fails_closed(void)
{
	assert(firewall_rp_filter_recovery_requires_forwarding_disable(0) == 0);
	assert(firewall_rp_filter_recovery_requires_forwarding_disable(EAGAIN) == 1);
	assert(firewall_rp_filter_recovery_requires_forwarding_disable(EIO) == 1);
}

int
main(void)
{
	test_interface_presence_distinguishes_absence_from_probe_failure();
	test_successful_write_is_authoritative();
	test_absent_interface_only_tolerates_restrictive_default();
	test_present_interface_write_failures_propagate();
	test_sysctl_snapshot_parser_accepts_only_complete_kernel_values();
	test_snapshot_restore_requires_a_successful_firewall_rollback();
	test_restore_decision_does_not_overwrite_a_newer_writer();
	test_unresolved_rp_filter_restore_fails_closed();
	puts("Firewall rp_filter sysctl status, rollback and fail-closed policy: PASS");
	return 0;
}
