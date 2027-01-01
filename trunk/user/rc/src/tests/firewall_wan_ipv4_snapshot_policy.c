#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_wan_ipv4_snapshot_policy.h"

struct fake_generation {
	const char *ipaddr;
	const char *proto;
};

struct fake_nvram {
	struct fake_generation generations[2];
	int unit;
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
	char names[2][FIREWALL_WAN_IPV4_KEY_SIZE];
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
	char expected_ipaddr[FIREWALL_WAN_IPV4_KEY_SIZE];
	char expected_proto[FIREWALL_WAN_IPV4_KEY_SIZE];
	const char *stored = NULL;
	int index = fake->read_calls++;

	assert(fake->active);
	assert(index < 2);
	generation = &fake->generations[fake->active_generation];
	snprintf(expected_ipaddr, sizeof(expected_ipaddr),
		 "wan%d_ipaddr", fake->unit);
	snprintf(expected_proto, sizeof(expected_proto),
		 "wan%d_proto", fake->unit);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);

	if (index == fake->fail_read_at) {
		*value = NULL;
		errno = fake->read_errno ? fake->read_errno : EIO;
		return -1;
	}

	if (strcmp(name, expected_ipaddr) == 0)
		stored = generation->ipaddr;
	else if (strcmp(name, expected_proto) == 0)
		stored = generation->proto;
	else
		assert(0 && "unexpected WAN NVRAM key");

	/* The writer publishes a new pair while this read transaction is held. */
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
fake_init(struct fake_nvram *fake, int unit)
{
	memset(fake, 0, sizeof(*fake));
	fake->unit = unit;
	fake->fail_read_at = -1;
	fake->generations[0].ipaddr = "203.0.113.7";
	fake->generations[0].proto = "dhcp";
	fake->generations[1].ipaddr = "198.51.100.8";
	fake->generations[1].proto = "static";
}

static int
read_snapshot(int unit, struct fake_nvram *fake,
	      struct firewall_wan_ipv4_snapshot *snapshot)
{
	return firewall_wan_ipv4_snapshot_read(
		unit, fake_begin, fake_get, fake_end, fake, snapshot);
}

static void
test_wan_ip_and_protocol_share_one_generation(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 2 && !fake.active);
	assert(strcmp(fake.names[0], "wan0_ipaddr") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(strcmp(snapshot.ipaddr, "203.0.113.7") == 0);
	assert(strcmp(snapshot.proto, "dhcp") == 0);
}

static void
test_nonzero_wan_unit_uses_matching_nvram_keys(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 7);
	assert(read_snapshot(7, &fake, &snapshot) == 0);
	assert(strcmp(fake.names[0], "wan7_ipaddr") == 0);
	assert(strcmp(fake.names[1], "wan7_proto") == 0);
	assert(strcmp(snapshot.ipaddr, "203.0.113.7") == 0);
	assert(strcmp(snapshot.proto, "dhcp") == 0);
}

static void
test_missing_values_keep_empty_legacy_defaults(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	fake.generations[0].ipaddr = NULL;
	fake.generations[0].proto = NULL;
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(fake.read_calls == 2 && fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
}

static void
test_each_read_failure_closes_and_discards_the_pair(void)
{
	int failure;

	for (failure = 0; failure < 2; ++failure) {
		struct fake_nvram fake;
		struct firewall_wan_ipv4_snapshot snapshot;

		fake_init(&fake, 0);
		fake.fail_read_at = failure;
		fake.read_errno = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(read_snapshot(0, &fake, &snapshot) == EACCES);
		assert(fake.end_calls == 1 && !fake.active);
		assert(snapshot.ipaddr[0] == '\0');
		assert(snapshot.proto[0] == '\0');
	}
}

static void
test_begin_and_end_failures_do_not_publish_partial_data(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	fake.begin_errno = EBUSY;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == EBUSY);
	assert(fake.read_calls == 0 && fake.end_calls == 0);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');

	fake_init(&fake, 0);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == EIO);
	assert(fake.read_calls == 2 && fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
}

static void
test_oversized_fields_fail_and_discard_the_pair(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	fake.generations[0].ipaddr = "203.0.113.123456";
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == ENAMETOOLONG);
	assert(fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0' && snapshot.proto[0] == '\0');

	fake_init(&fake, 0);
	fake.generations[0].proto = "this-protocol-name-is-far-too-long";
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == ENAMETOOLONG);
	assert(fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0' && snapshot.proto[0] == '\0');
}

static void
test_invalid_arguments_are_rejected(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	assert(firewall_wan_ipv4_snapshot_read(
		-1, fake_begin, fake_get, fake_end, &fake, &snapshot) == EINVAL);
	assert(fake.begin_calls == 0);
	assert(firewall_wan_ipv4_snapshot_read(
		0, NULL, fake_get, fake_end, &fake, &snapshot) == EINVAL);
	assert(fake.begin_calls == 0);
	assert(firewall_wan_ipv4_snapshot_read(
		0, fake_begin, fake_get, fake_end, &fake, NULL) == EINVAL);
	assert(fake.begin_calls == 0);
}

int
main(void)
{
	test_wan_ip_and_protocol_share_one_generation();
	test_nonzero_wan_unit_uses_matching_nvram_keys();
	test_missing_values_keep_empty_legacy_defaults();
	test_each_read_failure_closes_and_discards_the_pair();
	test_begin_and_end_failures_do_not_publish_partial_data();
	test_oversized_fields_fail_and_discard_the_pair();
	test_invalid_arguments_are_rejected();
	puts("Firewall WAN IPv4 NVRAM snapshot: PASS");
	return 0;
}
