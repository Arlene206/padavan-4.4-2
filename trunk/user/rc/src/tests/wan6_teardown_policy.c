#include "wan6_teardown_policy.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

enum {
	TEST_IPV6_DISABLED = -1,
	TEST_IPV6_STATIC = 0,
	TEST_IPV6_DHCP6 = 1,
	TEST_IPV6_6IN4 = 2,
	TEST_IPV6_6TO4 = 3,
	TEST_IPV6_6RD = 4
};

struct teardown_nvram_profile {
	const char *service;
	const char *ifname;
};

struct teardown_nvram_fake {
	struct teardown_nvram_profile profiles[2];
	unsigned int active_profile;
	unsigned int locked_profile;
	unsigned int begins;
	unsigned int gets;
	unsigned int ends;
	unsigned int outside;
	int flip_after_first_read;
	int fail_at;
	int fail_errno;
	int fail_end;
	int fail_begin;
	int missing_service;
	int missing_ifname;
};

static int
teardown_nvram_begin(void *context)
{
	struct teardown_nvram_fake *fake = (struct teardown_nvram_fake *)context;

	if (!fake || fake->begins) {
		errno = EBUSY;
		return -1;
	}
	if (fake->fail_begin) {
		errno = fake->fail_begin;
		return -1;
	}
	fake->locked_profile = fake->active_profile;
	++fake->begins;
	return 0;
}

static int
teardown_nvram_get(void *context, const char *name, char **value)
{
	struct teardown_nvram_fake *fake = (struct teardown_nvram_fake *)context;
	const struct teardown_nvram_profile *profile;

	if (!fake || !name || !value || fake->begins != 1 || fake->ends) {
		if (fake)
			++fake->outside;
		errno = EBUSY;
		return -1;
	}
	++fake->gets;
	if (fake->flip_after_first_read && fake->gets == 1)
		fake->active_profile = fake->active_profile == 0 ? 1 : 0;
	if (fake->fail_at > 0 && fake->gets == (unsigned int)fake->fail_at) {
		errno = fake->fail_errno > 0 ? fake->fail_errno : EIO;
		return -1;
	}
	profile = &fake->profiles[fake->locked_profile];
	if (strcmp(name, "ip6_service") == 0) {
		if (fake->missing_service) {
			*value = NULL;
			return 0;
		}
		*value = (char *)profile->service;
		return profile->service ? 1 : 0;
	}
	if (strcmp(name, "wan1_ifname6") == 0) {
		if (fake->missing_ifname) {
			*value = NULL;
			return 0;
		}
		*value = (char *)profile->ifname;
		return profile->ifname ? 1 : 0;
	}
	errno = ENOENT;
	return -1;
}

static int
teardown_nvram_end(void *context)
{
	struct teardown_nvram_fake *fake = (struct teardown_nvram_fake *)context;

	if (!fake || fake->begins != 1 || fake->ends) {
		errno = EINVAL;
		return -1;
	}
	++fake->ends;
	if (fake->fail_end) {
		errno = fake->fail_end;
		return -1;
	}
	return 0;
}

static void
test_teardown_selector_and_runtime_ifname_share_one_generation(void)
{
	struct teardown_nvram_fake fake;
	struct wan6_teardown_config_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = "static";
	fake.profiles[0].ifname = "eth2";
	fake.profiles[1].service = "6rd";
	fake.profiles[1].ifname = "sit0";
	fake.flip_after_first_read = 1;
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == 0);
	assert(fake.begins == 1 && fake.gets == 2 && fake.ends == 1);
	assert(fake.outside == 0);
	assert(fake.active_profile == 1 && fake.locked_profile == 0);
	assert(snapshot.ipv6_type == TEST_IPV6_STATIC);
	assert(strcmp(snapshot.previous_ifname, "eth2") == 0);
}

static void
test_teardown_snapshot_uses_unit_specific_runtime_ifname(void)
{
	struct teardown_nvram_fake fake;
	struct wan6_teardown_config_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = "dhcp6";
	fake.profiles[0].ifname = "ppp0";
	fake.profiles[1].service = "6rd";
	fake.profiles[1].ifname = "sit0";
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == 0);
	assert(fake.gets == 2);
	assert(snapshot.ipv6_type == TEST_IPV6_DHCP6);
	assert(strcmp(snapshot.previous_ifname, "ppp0") == 0);
}

static void
test_teardown_snapshot_missing_values_keep_legacy_defaults(void)
{
	struct teardown_nvram_fake fake;
	struct wan6_teardown_config_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = NULL;
	fake.profiles[0].ifname = NULL;
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == 0);
	assert(snapshot.ipv6_type == TEST_IPV6_DISABLED);
	assert(snapshot.previous_ifname[0] == '\0');

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = "unknown-legacy-value";
	fake.profiles[0].ifname = "";
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == 0);
	assert(snapshot.ipv6_type == TEST_IPV6_DISABLED);
	assert(snapshot.previous_ifname[0] == '\0');
}

static void
test_teardown_snapshot_read_failure_closes_and_discards(void)
{
	unsigned int fail_at;

	for (fail_at = 1; fail_at <= 2; ++fail_at) {
		struct teardown_nvram_fake fake;
		struct wan6_teardown_config_snapshot snapshot;

		memset(&fake, 0, sizeof(fake));
		fake.profiles[0].service = "6rd";
		fake.profiles[0].ifname = "sit0";
		fake.fail_at = (int)fail_at;
		fake.fail_errno = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(wan6_teardown_config_snapshot_read_with(
			1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
			teardown_nvram_begin, teardown_nvram_get,
			teardown_nvram_end, &fake) == EACCES);
		assert(fake.begins == 1 && fake.gets == fail_at && fake.ends == 1);
		assert(snapshot.ipv6_type == 0);
		assert(snapshot.previous_ifname[0] == '\0');
	}
}

static void
test_teardown_snapshot_close_and_begin_failures_are_visible(void)
{
	struct teardown_nvram_fake fake;
	struct wan6_teardown_config_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = "static";
	fake.profiles[0].ifname = "eth2";
	fake.fail_end = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == EIO);
	assert(fake.begins == 1 && fake.gets == 2 && fake.ends == 1);
	assert(snapshot.ipv6_type == 0 && snapshot.previous_ifname[0] == '\0');

	memset(&fake, 0, sizeof(fake));
	fake.fail_begin = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == EACCES);
	assert(fake.begins == 0 && fake.gets == 0 && fake.ends == 0);
	assert(snapshot.ipv6_type == 0 && snapshot.previous_ifname[0] == '\0');
}

static void
test_teardown_snapshot_rejects_invalid_arguments(void)
{
	struct teardown_nvram_fake fake;
	struct wan6_teardown_config_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.profiles[0].service = "static";
	fake.profiles[0].ifname = "eth2";
	assert(wan6_teardown_config_snapshot_read_with(
		-1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get,
		teardown_nvram_end, &fake) == EINVAL);
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		NULL, teardown_nvram_get, teardown_nvram_end, &fake) == EINVAL);
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, NULL, teardown_nvram_end, &fake) == EINVAL);
	assert(wan6_teardown_config_snapshot_read_with(
		1, TEST_IPV6_DISABLED, TEST_IPV6_STATIC, &snapshot,
		teardown_nvram_begin, teardown_nvram_get, NULL, &fake) == EINVAL);
}
static void
assert_ifname(char *actual, const char *expected)
{
	if (expected == NULL) {
		assert(actual == NULL);
		return;
	}

	assert(actual != NULL);
	assert(strcmp(actual, expected) == 0);
}

static void
test_disabled_mode_cleans_last_live_native_interface(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"eth2.2", 1, 1, 0, 0, "eth2", "sit0"), "eth2.2");
}

static void
test_disabled_mode_cleans_last_live_sit_interface(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"sit0", 1, 1, 0, 1, "eth2", "sit0"), "sit0");
}

static void
test_disabled_mode_falls_back_to_orphaned_sit_device(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"", 0, 1, 0, 1, "eth2", "sit0"), "sit0");
}

static void
test_disabled_mode_skips_absent_runtime_interface(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"ppp0", 0, 1, 0, 0, "eth2", "sit0"), NULL);
}

static void
test_reconfiguration_prefers_previous_live_interface(void)
{
	/* NVRAM now says SIT, but the old live state is still on eth2. */
	assert_ifname(wan6_teardown_select_ifname(
		"eth2", 1, 0, 1, 0, "eth2", "sit0"), "eth2");
}

static void
test_current_sit_without_saved_state_uses_sit_device(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"", 0, 0, 1, 0, "eth2", "sit0"), "sit0");
}

static void
test_current_native_without_saved_state_uses_wan_device(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"", 0, 0, 0, 0, "eth2", "sit0"), "eth2");
}

static void
test_empty_native_request_name_has_no_fallback_interface(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"", 0, 0, 0, 0, "", "sit0"), NULL);
	assert_ifname(wan6_teardown_select_ifname(
		"", 0, 0, 0, 0, NULL, "sit0"), NULL);
}

static void
test_empty_request_still_cleans_previous_live_interface(void)
{
	assert_ifname(wan6_teardown_select_ifname(
		"eth2.2", 1, 0, 0, 0, "", "sit0"), "eth2.2");
}


static void
test_previous_interface_cleanup_with_null_request(void)
{
	assert(wan6_teardown_needs_previous_interface_cleanup(
		"eth2.2", NULL, "sit0") == 1);
}

static void
test_previous_interface_cleanup_with_empty_request(void)
{
	assert(wan6_teardown_needs_previous_interface_cleanup(
		"eth2.2", "", "sit0") == 1);
}

static void
test_same_requested_interface_needs_no_second_cleanup(void)
{
	assert(wan6_teardown_needs_previous_interface_cleanup(
		"eth2.2", "eth2.2", "sit0") == 0);
}

static void
test_sit_interface_is_not_treated_as_previous_native_interface(void)
{
	assert(wan6_teardown_needs_previous_interface_cleanup(
		"sit0", NULL, "sit0") == 0);
}

static void
test_missing_selected_interface_needs_no_previous_cleanup(void)
{
	assert(wan6_teardown_needs_previous_interface_cleanup(
		NULL, NULL, "sit0") == 0);
}


static void
test_lltd_restart_configuration_is_fail_closed(void)
{
	int restart_enabled = 9;

	assert(wan6_lltd_restart_config_status(0, 1, &restart_enabled) == 0);
	assert(restart_enabled == 1);
	assert(wan6_lltd_restart_config_status(0, 0, &restart_enabled) == 0);
	assert(restart_enabled == 0);

	restart_enabled = 9;
	assert(wan6_lltd_restart_config_status(EACCES, 1,
		&restart_enabled) == EACCES);
	assert(restart_enabled == 0);
	assert(wan6_lltd_restart_config_status(EIO, 0,
		&restart_enabled) == EIO);
	assert(restart_enabled == 0);
	assert(wan6_lltd_restart_config_status(0, 2,
		&restart_enabled) == EINVAL);
	assert(restart_enabled == 0);
	assert(wan6_lltd_restart_config_status(0, 1, NULL) == EINVAL);
}

static void
test_lltd_restart_requires_successful_prior_stop(void)
{
	assert(wan6_lltd_restart_after_stop(1, 0) == 1);
	assert(wan6_lltd_restart_after_stop(0, 0) == 0);
	assert(wan6_lltd_restart_after_stop(1, EIO) == 0);
	assert(wan6_lltd_restart_after_stop(0, EIO) == 0);
	assert(wan6_lltd_restart_after_stop(2, 0) == 0);
}

static void
test_native_privacy_cleanup_excludes_empty_and_sit_interfaces(void)
{
	assert(wan6_teardown_needs_native_privacy_cleanup("eth2", "sit0") == 1);
	assert(wan6_teardown_needs_native_privacy_cleanup("ppp0", "sit0") == 1);
	assert(wan6_teardown_needs_native_privacy_cleanup("sit0", "sit0") == 0);
	assert(wan6_teardown_needs_native_privacy_cleanup("", "sit0") == 0);
	assert(wan6_teardown_needs_native_privacy_cleanup(NULL, "sit0") == 0);
	assert(wan6_teardown_needs_native_privacy_cleanup("eth2", NULL) == 0);
}

static void
test_interface_presence_probe_distinguishes_absence_from_errors(void)
{
	int present = 9;

	assert(wan6_interface_presence_status(27, EIO, &present) == 0);
	assert(present == 1);
	assert(wan6_interface_presence_status(1, ENODEV, &present) == 0);
	assert(present == 1);

	present = 9;
	assert(wan6_interface_presence_status(-1, ENODEV, &present) == 0);
	assert(present == 0);
	assert(wan6_interface_presence_status(-1, ENXIO, &present) == 0);
	assert(present == 0);

	present = 9;
	assert(wan6_interface_presence_status(-1, EACCES, &present) == EACCES);
	assert(present == 0);
	assert(wan6_interface_presence_status(-1, EPERM, &present) == EPERM);
	assert(present == 0);
	assert(wan6_interface_presence_status(-1, EIO, &present) == EIO);
	assert(present == 0);
	assert(wan6_interface_presence_status(-1, 0, &present) == EIO);
	assert(present == 0);
	assert(wan6_interface_presence_status(0, 0, &present) == EIO);
	assert(present == 0);
	assert(wan6_interface_presence_status(-1, 0, NULL) == EINVAL);
}

static void
test_ppp_callback_teardown_requires_saved_owner_match(void)
{
	assert(wan6_teardown_callback_owner_matches("ppp0", "ppp0"));
	assert(!wan6_teardown_callback_owner_matches("ppp0", "ppp1"));
	assert(!wan6_teardown_callback_owner_matches("ppp1", "ppp0"));
	assert(!wan6_teardown_callback_owner_matches("", "ppp0"));
	assert(!wan6_teardown_callback_owner_matches(NULL, "ppp0"));
	assert(!wan6_teardown_callback_owner_matches("ppp0", NULL));
	assert(!wan6_teardown_callback_owner_matches("ppp0", ""));
}

int
main(void)
{
	test_teardown_selector_and_runtime_ifname_share_one_generation();
	test_teardown_snapshot_uses_unit_specific_runtime_ifname();
	test_teardown_snapshot_missing_values_keep_legacy_defaults();
	test_teardown_snapshot_read_failure_closes_and_discards();
	test_teardown_snapshot_close_and_begin_failures_are_visible();
	test_teardown_snapshot_rejects_invalid_arguments();
	test_disabled_mode_cleans_last_live_native_interface();
	test_disabled_mode_cleans_last_live_sit_interface();
	test_disabled_mode_falls_back_to_orphaned_sit_device();
	test_disabled_mode_skips_absent_runtime_interface();
	test_reconfiguration_prefers_previous_live_interface();
	test_current_sit_without_saved_state_uses_sit_device();
	test_current_native_without_saved_state_uses_wan_device();
	test_empty_native_request_name_has_no_fallback_interface();
	test_empty_request_still_cleans_previous_live_interface();
	test_previous_interface_cleanup_with_null_request();
	test_previous_interface_cleanup_with_empty_request();
	test_same_requested_interface_needs_no_second_cleanup();
	test_sit_interface_is_not_treated_as_previous_native_interface();
	test_missing_selected_interface_needs_no_previous_cleanup();
	test_interface_presence_probe_distinguishes_absence_from_errors();
	test_ppp_callback_teardown_requires_saved_owner_match();
	test_native_privacy_cleanup_excludes_empty_and_sit_interfaces();
	test_lltd_restart_configuration_is_fail_closed();
	test_lltd_restart_requires_successful_prior_stop();
	puts("WAN IPv6 teardown and LLTD restore policy: PASS");
	return 0;
}
