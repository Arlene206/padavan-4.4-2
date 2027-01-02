#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "ipv6_boot_policy.h"

enum {
	TEST_IPV6_DISABLED = 11,
	TEST_IPV6_NATIVE_STATIC = 20,
	TEST_IPV6_NATIVE_DHCP6 = 31
};

static void
test_ipv6_boot_snapshot_drives_both_sysctl_and_wan_policy(void)
{
	int enabled = -1;
	int disable_required;

	/* Disabled snapshot requires global disable before WAN can start. */
	assert(ipv6_boot_policy_enabled_status(
		0, TEST_IPV6_DISABLED, TEST_IPV6_DISABLED, &enabled) == 0);
	assert(enabled == 0);
	disable_required = !enabled;
	assert(disable_required == 1);

	/* Every non-disabled legacy mode remains enabled for compatibility. */
	assert(ipv6_boot_policy_enabled_status(
		0, TEST_IPV6_NATIVE_STATIC, TEST_IPV6_DISABLED, &enabled) == 0);
	assert(enabled == 1);
	disable_required = !enabled;
	assert(disable_required == 0);
	assert(ipv6_boot_policy_enabled_status(
		0, TEST_IPV6_NATIVE_DHCP6, TEST_IPV6_DISABLED, &enabled) == 0);
	assert(enabled == 1);

	/*
	 * A checked-read error is never collapsed into "IPv6 enabled".
	 * The caller's !enabled WAN prerequisite therefore remains fail-closed.
	 */
	assert(ipv6_boot_policy_enabled_status(
		EIO, TEST_IPV6_NATIVE_STATIC, TEST_IPV6_DISABLED, &enabled) == EIO);
	assert(enabled == 0);
	assert(!enabled);
	assert(ipv6_boot_policy_enabled_status(
		-1, TEST_IPV6_NATIVE_STATIC, TEST_IPV6_DISABLED, &enabled) == EIO);
	assert(enabled == 0);
	assert(ipv6_boot_policy_enabled_status(
		0, TEST_IPV6_NATIVE_STATIC, TEST_IPV6_DISABLED, NULL) == EINVAL);
}

static void
test_ap_mode_never_enables_ipv6_forwarding(void)
{
	int forwarding_enabled = 1;

	assert(ipv6_boot_policy_forwarding_enabled_status(
		1, 1, &forwarding_enabled) == 0);
	assert(forwarding_enabled == 0);

	assert(ipv6_boot_policy_forwarding_enabled_status(
		1, 0, &forwarding_enabled) == 0);
	assert(forwarding_enabled == 1);

	assert(ipv6_boot_policy_forwarding_enabled_status(
		0, 0, &forwarding_enabled) == 0);
	assert(forwarding_enabled == 0);

	assert(ipv6_boot_policy_forwarding_enabled_status(
		1, -1, &forwarding_enabled) == EINVAL);
	assert(forwarding_enabled == 0);
	assert(ipv6_boot_policy_forwarding_enabled_status(
		1, 0, NULL) == EINVAL);
}

static void
test_unverified_disabled_forwarding_blocks_wan_startup(void)
{
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		0, EIO) == EIO);
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		0, 0) == 0);
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		1, EIO) == 0);
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		1, 0) == 0);
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		-1, 0) == EINVAL);
	assert(ipv6_boot_policy_forwarding_initialization_failure_status(
		2, EIO) == EINVAL);
}

static void
test_unauthorized_forwarding_requires_early_containment(void)
{
	assert(ipv6_boot_policy_forwarding_containment_required(1) == 0);
	assert(ipv6_boot_policy_forwarding_containment_required(0) == 1);
	/* AP mode, disabled IPv6 and unreadable mode all resolve to forwarding=0. */
	assert(ipv6_boot_policy_forwarding_containment_required(-1) == 1);
	assert(ipv6_boot_policy_forwarding_containment_required(2) == 1);
}

int
main(void)
{
	test_ipv6_boot_snapshot_drives_both_sysctl_and_wan_policy();
	test_ap_mode_never_enables_ipv6_forwarding();
	test_unverified_disabled_forwarding_blocks_wan_startup();
	test_unauthorized_forwarding_requires_early_containment();
	puts("IPv6 boot snapshot policy: PASS");
	puts("Unauthorized forwarding early containment policy: PASS");
	return 0;
}
