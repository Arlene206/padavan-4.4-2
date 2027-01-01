#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_lan_ipv4_snapshot_policy.h"

struct fake_generation {
	const char *lan_ipaddr;
	const char *lan_netmask;
};

struct fake_nvram {
	struct fake_generation generations[2];
	int active;
	int active_generation;
	int current_generation;
	int begin_calls;
	int end_calls;
	int read_calls;
	int fail_read_at;
	int read_errno;
	int begin_errno;
	int end_errno;
	char names[2][32];
};

static int
fake_begin(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;

	++fake->begin_calls;
	if (fake->begin_errno) {
		errno = fake->begin_errno;
		return -1;
	}
	assert(!fake->active);
	fake->active = 1;
	fake->active_generation = fake->current_generation;
	return 0;
}

static int
fake_get(void *opaque, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	struct fake_generation *generation;
	const char *stored = NULL;
	int index = fake->read_calls++;

	assert(fake->active);
	assert(index < 2);
	generation = &fake->generations[fake->active_generation];
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
	if (index == fake->fail_read_at) {
		*value = NULL;
		errno = fake->read_errno ? fake->read_errno : EIO;
		return -1;
	}

	if (strcmp(name, "lan_ipaddr") == 0)
		stored = generation->lan_ipaddr;
	else if (strcmp(name, "lan_netmask") == 0)
		stored = generation->lan_netmask;
	else
		assert(0 && "unexpected NVRAM key");

	/* Simulate a writer publishing a new pair during this held transaction. */
	if (index == 0)
		fake->current_generation = 1;
	if (!stored) {
		*value = NULL;
		return 0;
	}
	*value = (char *)stored;
	return 1;
}

static int
fake_end(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;

	++fake->end_calls;
	assert(fake->active);
	fake->active = 0;
	if (fake->end_errno) {
		errno = fake->end_errno;
		return -1;
	}
	return 0;
}

static void
fake_init(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_read_at = -1;
	fake->generations[0].lan_ipaddr = "192.0.2.1";
	fake->generations[0].lan_netmask = "255.255.255.0";
	fake->generations[1].lan_ipaddr = "203.0.113.10";
	fake->generations[1].lan_netmask = "255.255.0.0";
}

static int
read_snapshot(struct fake_nvram *fake,
	      struct firewall_lan_ipv4_snapshot *snapshot)
{
	return firewall_lan_ipv4_snapshot_read(
		fake_begin, fake_get, fake_end, fake, snapshot);
}

static void
test_lan_address_and_netmask_share_one_generation(void)
{
	struct fake_nvram fake;
	struct firewall_lan_ipv4_snapshot snapshot;

	fake_init(&fake);
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 2 && !fake.active);
	assert(strcmp(fake.names[0], "lan_ipaddr") == 0);
	assert(strcmp(fake.names[1], "lan_netmask") == 0);
	assert(strcmp(snapshot.lan_ipaddr, "192.0.2.1") == 0);
	assert(strcmp(snapshot.lan_netmask, "255.255.255.0") == 0);
}

static void
test_missing_values_keep_empty_legacy_defaults(void)
{
	struct fake_nvram fake;
	struct firewall_lan_ipv4_snapshot snapshot;

	fake_init(&fake);
	fake.generations[0].lan_ipaddr = NULL;
	fake.generations[0].lan_netmask = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.read_calls == 2 && fake.end_calls == 1);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0');
}

static void
test_each_read_failure_closes_and_discards_pair(void)
{
	int failure;

	for (failure = 0; failure < 2; ++failure) {
		struct fake_nvram fake;
		struct firewall_lan_ipv4_snapshot snapshot;

		fake_init(&fake);
		fake.fail_read_at = failure;
		fake.read_errno = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(read_snapshot(&fake, &snapshot) == EACCES);
		assert(fake.end_calls == 1 && !fake.active);
		assert(snapshot.lan_ipaddr[0] == '\0');
		assert(snapshot.lan_netmask[0] == '\0');
	}
}

static void
test_begin_end_and_truncation_failures_do_not_publish(void)
{
	struct fake_nvram fake;
	struct firewall_lan_ipv4_snapshot snapshot;

	fake_init(&fake);
	fake.begin_errno = EBUSY;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EBUSY);
	assert(fake.read_calls == 0 && fake.end_calls == 0);
	assert(snapshot.lan_ipaddr[0] == '\0');

	fake_init(&fake);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EIO);
	assert(fake.read_calls == 2 && fake.end_calls == 1);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0');

	fake_init(&fake);
	fake.generations[0].lan_netmask = "255.255.255.255-extra";
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == ENAMETOOLONG);
	assert(fake.end_calls == 1);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0');
}

static void
test_invalid_arguments_are_rejected(void)
{
	struct fake_nvram fake;
	struct firewall_lan_ipv4_snapshot snapshot;

	fake_init(&fake);
	assert(firewall_lan_ipv4_snapshot_read(
		NULL, fake_get, fake_end, &fake, &snapshot) == EINVAL);
	assert(fake.begin_calls == 0);
	assert(firewall_lan_ipv4_snapshot_read(
		fake_begin, fake_get, fake_end, &fake, NULL) == EINVAL);
	assert(fake.begin_calls == 0);
}

int
main(void)
{
	test_lan_address_and_netmask_share_one_generation();
	test_missing_values_keep_empty_legacy_defaults();
	test_each_read_failure_closes_and_discards_pair();
	test_begin_end_and_truncation_failures_do_not_publish();
	test_invalid_arguments_are_rejected();
	puts("Firewall LAN IPv4 NVRAM snapshot: PASS");
	return 0;
}
