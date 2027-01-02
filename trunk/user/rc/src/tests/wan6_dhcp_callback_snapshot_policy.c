#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan6_dhcp_callback_snapshot_policy.h"

enum { V6_DISABLED = -1, V6_STATIC = 0, V6_DHCP6 = 1 };

struct entry {
	const char *name;
	const char *value;
};

static const char *const service_names[] = {
	"static", "dhcp6", "6in4", "6to4", "6rd"
};

static const struct entry dhcp_profile[] = {
	{"ip6_service", "dhcp6"},
	{"ip6_lan_auto", "1"},
	{"ip6_dns_auto", "0"}
};

static const struct entry static_profile[] = {
	{"ip6_service", "static"},
	{"ip6_lan_auto", "0"},
	{"ip6_dns_auto", "1"}
};

static const struct entry dhcp_missing_flags_profile[] = {
	{"ip6_service", "dhcp6"}
};

static const struct entry dhcp_invalid_flags_profile[] = {
	{"ip6_service", "dhcp6"},
	{"ip6_lan_auto", "2"},
	{"ip6_dns_auto", "1"}
};

static const struct entry disabled_profile[] = {
	{"ip6_service", "unknown"}
};

struct fake_nvram {
	int active;
	int locked;
	int open;
	int begin_count;
	int end_count;
	int get_count;
	int outside_reads;
	int flip_after_first_read;
	int next_active;
	int fail_begin;
	int begin_errno;
	int fail_end;
	const char *fail_key;
	int fail_errno;
};

static void
fake_profile(const struct fake_nvram *fake,
	     const struct entry **items, unsigned int *count)
{
	switch (fake->locked) {
	case 0:
		*items = dhcp_profile;
		*count = sizeof(dhcp_profile) / sizeof(dhcp_profile[0]);
		break;
	case 1:
		*items = static_profile;
		*count = sizeof(static_profile) / sizeof(static_profile[0]);
		break;
	case 2:
		*items = dhcp_missing_flags_profile;
		*count = sizeof(dhcp_missing_flags_profile) /
			sizeof(dhcp_missing_flags_profile[0]);
		break;
	case 3:
		*items = dhcp_invalid_flags_profile;
		*count = sizeof(dhcp_invalid_flags_profile) /
			sizeof(dhcp_invalid_flags_profile[0]);
		break;
	default:
		*items = disabled_profile;
		*count = sizeof(disabled_profile) / sizeof(disabled_profile[0]);
		break;
	}
}

static int
fake_begin(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	if (!fake || fake->open) {
		errno = EBUSY;
		return -1;
	}
	++fake->begin_count;
	if (fake->fail_begin) {
		errno = fake->begin_errno > 0 ? fake->begin_errno : EIO;
		return -1;
	}
	fake->open = 1;
	fake->locked = fake->active;
	return 0;
}

static int
fake_get(void *context, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;
	const struct entry *items;
	unsigned int count, i;

	if (!fake || !name || !value || !fake->open) {
		if (fake)
			++fake->outside_reads;
		errno = EBUSY;
		return -1;
	}
	++fake->get_count;
	if (fake->flip_after_first_read && fake->get_count == 1)
		fake->active = fake->next_active;
	if (fake->fail_key && strcmp(name, fake->fail_key) == 0) {
		errno = fake->fail_errno;
		return -1;
	}

	fake_profile(fake, &items, &count);
	for (i = 0; i < count; ++i) {
		if (strcmp(name, items[i].name) == 0) {
			*value = (char *)items[i].value;
			return 1;
		}
	}
	*value = NULL;
	return 0;
}

static int
fake_end(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	if (!fake || !fake->open) {
		errno = EINVAL;
		return -1;
	}
	fake->open = 0;
	++fake->end_count;
	if (fake->fail_end) {
		errno = EIO;
		return -1;
	}
	return 0;
}

static int
read_callback_snapshot_with_dns(struct fake_nvram *fake,
				struct wan6_dhcp_callback_snapshot *snapshot,
				int include_dns_settings)
{
	return wan6_dhcp_callback_snapshot_read_with(
		service_names, sizeof(service_names) / sizeof(service_names[0]),
		V6_DISABLED, V6_STATIC, V6_DHCP6, include_dns_settings,
		fake_begin, fake_get, fake_end, fake, snapshot);
}

static int
read_callback_snapshot(struct fake_nvram *fake,
		       struct wan6_dhcp_callback_snapshot *snapshot)
{
	return read_callback_snapshot_with_dns(fake, snapshot, 1);
}

static int
read_lan_pd_expiry_snapshot(struct fake_nvram *fake,
			    struct wan6_dhcp_callback_snapshot *snapshot)
{
	return read_callback_snapshot_with_dns(fake, snapshot, 0);
}

static void
test_callback_selector_and_flags_share_one_generation(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 0;
	fake.flip_after_first_read = 1;
	fake.next_active = 1;
	assert(read_callback_snapshot(&fake, &snapshot) == 0);
	assert(fake.active == 1 && fake.locked == 0);
	assert(fake.begin_count == 1 && fake.end_count == 1);
	assert(fake.get_count == 3 && fake.outside_reads == 0);
	assert(snapshot.ipv6_type == V6_DHCP6);
	assert(snapshot.lan6_auto == 1 && snapshot.dns6_auto == 0);
}

static void
test_non_dhcp_mode_does_not_read_callback_flags(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 1;
	assert(read_callback_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_count == 1 && fake.end_count == 1);
	assert(fake.get_count == 1);
	assert(snapshot.ipv6_type == V6_STATIC);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_missing_auto_flags_keep_the_legacy_disabled_default(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 2;
	assert(read_callback_snapshot(&fake, &snapshot) == 0);
	assert(fake.get_count == 3);
	assert(snapshot.ipv6_type == V6_DHCP6);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_lan_pd_expiry_snapshot_does_not_read_dns_selector(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 0;
	fake.fail_key = "ip6_dns_auto";
	fake.fail_errno = EACCES;
	assert(read_lan_pd_expiry_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_count == 1 && fake.end_count == 1);
	assert(fake.get_count == 2 && fake.outside_reads == 0);
	assert(fake.open == 0);
	assert(snapshot.ipv6_type == V6_DHCP6);
	assert(snapshot.lan6_auto == 1 && snapshot.dns6_auto == 0);
}

static void
test_callback_snapshot_rejects_invalid_dns_read_selector(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	assert(read_callback_snapshot_with_dns(&fake, &snapshot, 2) == EINVAL);
	assert(fake.begin_count == 0 && fake.get_count == 0 && fake.end_count == 0);
}

static void
test_read_error_invalidates_the_whole_callback_snapshot(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 0;
	fake.fail_key = "ip6_dns_auto";
	fake.fail_errno = EACCES;
	fake.fail_end = 1;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	/* A later unlock failure must not replace the primary read error. */
	assert(read_callback_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_count == 1 && fake.open == 0);
	assert(snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_non_boolean_auto_flag_is_rejected(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 3;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_callback_snapshot(&fake, &snapshot) == EINVAL);
	assert(fake.end_count == 1);
	assert(snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_begin_error_leaves_no_open_callback_transaction(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.fail_begin = 1;
	fake.begin_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_callback_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.begin_count == 1 && fake.end_count == 0);
	assert(fake.open == 0 && fake.get_count == 0);
	assert(snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_close_error_invalidates_the_whole_callback_snapshot(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 0;
	fake.fail_end = 1;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_callback_snapshot(&fake, &snapshot) == EIO);
	assert(fake.end_count == 1 && fake.open == 0);
	assert(snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_missing_service_selector_means_disabled_without_flag_reads(void)
{
	struct fake_nvram fake;
	struct wan6_dhcp_callback_snapshot snapshot;

	memset(&fake, 0, sizeof(fake));
	fake.active = 4;
	assert(read_callback_snapshot(&fake, &snapshot) == 0);
	assert(fake.get_count == 1 && fake.end_count == 1);
	assert(snapshot.ipv6_type == V6_DISABLED);
	assert(snapshot.lan6_auto == 0 && snapshot.dns6_auto == 0);
}

static void
test_dns_refresh_waits_until_callback_lock_is_released(void)
{
	assert(wan6_dhcp_callback_refresh_dns_after_unlock(1, 0) == 1);
	assert(wan6_dhcp_callback_refresh_dns_after_unlock(0, 0) == 0);
	assert(wan6_dhcp_callback_refresh_dns_after_unlock(1, EBUSY) == 0);
	assert(wan6_dhcp_callback_refresh_dns_after_unlock(1, -1) == 0);
}

int
main(void)
{
	test_callback_selector_and_flags_share_one_generation();
	test_non_dhcp_mode_does_not_read_callback_flags();
	test_missing_auto_flags_keep_the_legacy_disabled_default();
	test_lan_pd_expiry_snapshot_does_not_read_dns_selector();
	test_callback_snapshot_rejects_invalid_dns_read_selector();
	test_read_error_invalidates_the_whole_callback_snapshot();
	test_begin_error_leaves_no_open_callback_transaction();
	test_non_boolean_auto_flag_is_rejected();
	test_close_error_invalidates_the_whole_callback_snapshot();
	test_missing_service_selector_means_disabled_without_flag_reads();
	test_dns_refresh_waits_until_callback_lock_is_released();
	puts("WAN DHCPv6 callback configuration snapshot regression: PASS");
	return 0;
}
