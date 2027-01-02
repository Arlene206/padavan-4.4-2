#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include "network_sysctl_policy.h"
#include "wan_ifname_policy.h"

static int mock_status[5];
static int mock_errno[5];
static unsigned int mock_calls;
static int mock_operation(void *context, unsigned int operation)
{
	unsigned int index = mock_calls;

	(void)context;
	assert(operation == index);
	assert(index < sizeof(mock_status) / sizeof(mock_status[0]));
	mock_calls++;
	errno = mock_errno[index];
	return mock_status[index];
}
static void reset_mock(void)
{
	unsigned int i;
	mock_calls = 0;
	for (i = 0; i < sizeof(mock_status) / sizeof(mock_status[0]); ++i) {
		mock_status[i] = 0;
		mock_errno[i] = 0;
	}
	errno = 0;
}
static void
test_multicast_interface_name_validation(void)
{
	char interface_name[16] = "stale";

	assert(wan_ifname_copy(interface_name, sizeof(interface_name), "eth0") == 0);
	assert(strcmp(interface_name, "eth0") == 0);

	assert(wan_ifname_copy(interface_name, sizeof(interface_name), "") == EINVAL);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_copy(interface_name, sizeof(interface_name), "eth0/../x") == EINVAL);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_copy(interface_name, sizeof(interface_name), "abcdefghijklmnop") == ENAMETOOLONG);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_copy(NULL, sizeof(interface_name), "eth0") == EINVAL);
	assert(wan_ifname_copy(interface_name, 0, "eth0") == EINVAL);
}

static void
test_checked_interface_snapshot_preserves_read_status(void)
{
	char interface_name[16] = "stale";

	assert(wan_ifname_snapshot_status(EACCES, "eth0", interface_name,
					 sizeof(interface_name)) == EACCES);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_snapshot_status(-1, "eth0", interface_name,
					 sizeof(interface_name)) == EIO);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "eth0", interface_name,
					 sizeof(interface_name)) == 0);
	assert(strcmp(interface_name, "eth0") == 0);
	assert(wan_ifname_snapshot_status(0, "eth0/../x", interface_name,
					 sizeof(interface_name)) == EINVAL);
	assert(interface_name[0] == '\0');
	assert(wan_ifname_snapshot_status(0, "abcdefghijklmnop", interface_name,
					 sizeof(interface_name)) == ENAMETOOLONG);
	assert(interface_name[0] == '\0');
}

static void test_all_attempted_first_error(void)
{
	reset_mock();
	mock_status[0] = EIO; mock_status[1] = EPERM; mock_status[3] = EACCES;
	mock_errno[1] = EPERM;
	assert(rc_network_sysctl_apply(4, mock_operation, NULL) == EIO);
	assert(mock_calls == 4);
	assert(errno == EIO);
}
static void test_later_failure(void)
{
	reset_mock(); mock_status[2] = EROFS;
	assert(rc_network_sysctl_apply(4, mock_operation, NULL) == EROFS);
	assert(mock_calls == 4);
}
static void test_negative_status_preserves_first_errno(void)
{
	reset_mock();
	mock_status[0] = -1;
	mock_errno[0] = ENOSPC;
	mock_status[1] = EACCES;
	mock_errno[1] = EPERM;
	assert(rc_network_sysctl_apply(2, mock_operation, NULL) == -1);
	assert(mock_calls == 2);
	assert(errno == ENOSPC);

	/* A missing errno on the first raw -1 is normalized, not borrowed later. */
	reset_mock();
	mock_status[0] = -1;
	mock_status[1] = -1;
	mock_errno[1] = EPERM;
	assert(rc_network_sysctl_apply(2, mock_operation, NULL) == -1);
	assert(mock_calls == 2);
	assert(errno == EIO);

	/* A successful later callback cannot overwrite the first failure cause. */
	reset_mock();
	mock_status[0] = -1;
	mock_errno[0] = ENOENT;
	mock_errno[1] = EBUSY;
	assert(rc_network_sysctl_apply(2, mock_operation, NULL) == -1);
	assert(errno == ENOENT);

	/* Encoded negative errno retains the first cause through later failures. */
	reset_mock();
	mock_status[0] = -ENOSPC;
	mock_status[1] = -1;
	mock_errno[1] = EPERM;
	assert(rc_network_sysctl_apply(2, mock_operation, NULL) == -ENOSPC);
	assert(errno == ENOSPC);

	/* INT_MIN must never overflow when converted to a positive errno. */
	reset_mock();
	mock_status[0] = INT_MIN;
	mock_status[1] = -1;
	mock_errno[1] = EPERM;
	assert(rc_network_sysctl_apply(2, mock_operation, NULL) == INT_MIN);
	assert(errno == EIO);
}
static void test_success_and_empty(void)
{
	reset_mock();
	assert(rc_network_sysctl_apply(3, mock_operation, NULL) == 0);
	assert(mock_calls == 3);
	reset_mock();
	assert(rc_network_sysctl_apply(0, NULL, NULL) == 0);
	assert(mock_calls == 0);
}
static void
test_multicast_values_preserve_legacy_ranges(void)
{
	int igmp = -1, mld = -1;

	assert(rc_network_sysctl_multicast_values_resolve(
		0, 0, 0, 0, &igmp, &mld) == 0);
	assert(igmp == 0 && mld == 0);
	assert(rc_network_sysctl_multicast_values_resolve(
		0, 2, 0, 1, &igmp, &mld) == 0);
	assert(igmp == 2 && mld == 1);

	/* Values outside their historic ranges use their legacy fallbacks. */
	assert(rc_network_sysctl_multicast_values_resolve(
		0, -1, 0, 2, &igmp, &mld) == 0);
	assert(igmp == 2 && mld == 0);
}

static void
test_multicast_snapshot_errors_fail_closed(void)
{
	int igmp = -1, mld = -1;

	assert(rc_network_sysctl_multicast_values_resolve(
		EACCES, 1, 0, 1, &igmp, &mld) == EACCES);
	assert(igmp == 0 && mld == 0);
	igmp = -1;
	mld = -1;
	assert(rc_network_sysctl_multicast_values_resolve(
		0, 1, EIO, 1, &igmp, &mld) == EIO);
	assert(igmp == 0 && mld == 0);
	assert(rc_network_sysctl_multicast_values_resolve(
		-1, 1, 0, 1, &igmp, &mld) == EIO);
	assert(rc_network_sysctl_multicast_values_resolve(
		0, 1, 0, 1, NULL, &mld) == EINVAL);
}

static void test_configured_syncookies_gate(void)
{
	assert(rc_network_sysctl_tcp_syncookies_allows_wan(0, EIO));
	assert(rc_network_sysctl_tcp_syncookies_allows_wan(0, -1));
	assert(rc_network_sysctl_tcp_syncookies_allows_wan(1, 0));
	assert(!rc_network_sysctl_tcp_syncookies_allows_wan(1, EIO));
	assert(!rc_network_sysctl_tcp_syncookies_allows_wan(1, -1));
}
static void test_invalid_callback(void)
{
	reset_mock();
	assert(rc_network_sysctl_apply(1, NULL, NULL) == EINVAL);
	assert(mock_calls == 0);
}

static void test_syncookies_checked_read_preserves_legacy_values(void)
{
	int enabled = 1;
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "1", &enabled) == 0);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(rc_network_sysctl_parse_syncookies_status(0, EACCES, NULL, &enabled) == 0);
	assert(enabled == 0);
}
static void test_syncookies_boolean_domain_and_overflow(void)
{
	int enabled = 1;

	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "1", &enabled) == 0);
	assert(enabled == 1);

	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "2", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "-1", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "+1", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "-0", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, " 0", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "\t1", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "\n0", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "1junk", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "not-a-number", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, "", &enabled) == EINVAL);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0,
		"999999999999999999999999999999999999", &enabled) == ERANGE);
	assert(enabled == 1);
	assert(!rc_network_sysctl_tcp_syncookies_allows_wan(enabled, EINVAL));
}

static void test_syncookies_checked_read_failure_does_not_disable_policy(void)
{
	int enabled = 1;
	assert(rc_network_sysctl_parse_syncookies_status(-1, EACCES, NULL, &enabled) == EACCES);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(-1, 0, NULL, &enabled) == EIO);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(2, 0, "1", &enabled) == EIO);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(1, 0, NULL, &enabled) == EIO);
	assert(enabled == 1);
	assert(rc_network_sysctl_parse_syncookies_status(0, 0, NULL, NULL) == EINVAL);
	assert(!rc_network_sysctl_tcp_syncookies_allows_wan(
		enabled, EACCES));
}

int main(void)
{
	test_all_attempted_first_error(); test_later_failure(); test_negative_status_preserves_first_errno();
	test_multicast_interface_name_validation();
	test_checked_interface_snapshot_preserves_read_status();
	test_multicast_values_preserve_legacy_ranges();
	test_multicast_snapshot_errors_fail_closed();
	test_success_and_empty(); test_configured_syncookies_gate(); test_invalid_callback();
	test_syncookies_checked_read_preserves_legacy_values();
	test_syncookies_checked_read_failure_does_not_disable_policy();
	test_syncookies_boolean_domain_and_overflow();
	puts("Network sysctl attempt-all/first-error policy: PASS");
	return 0;
}
