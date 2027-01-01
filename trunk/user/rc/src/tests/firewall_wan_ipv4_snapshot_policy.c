#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_wan_ipv4_snapshot_policy.h"

struct fake_generation {
	const char *ipaddr;
	const char *man_ipaddr;
	const char *proto;
	const char *man_ifname;
	const char *wan_ifname;
	const char *pppoe_man;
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
	char names[6][FIREWALL_WAN_IPV4_KEY_SIZE];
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
	char expected_names[6][FIREWALL_WAN_IPV4_KEY_SIZE];
	const char *stored = NULL;
	int index = fake->read_calls++;

	assert(fake->active);
	assert(index < 6);
	generation = &fake->generations[fake->active_generation];
	snprintf(expected_names[0], sizeof(expected_names[0]), "wan%d_ipaddr", fake->unit);
	snprintf(expected_names[1], sizeof(expected_names[1]), "wan%d_proto", fake->unit);
	snprintf(expected_names[2], sizeof(expected_names[2]), "wan%d_ifname", fake->unit);
	snprintf(expected_names[3], sizeof(expected_names[3]), "wan%d_ifname_t", fake->unit);
	snprintf(expected_names[4], sizeof(expected_names[4]), "wan%d_pppoe_man", fake->unit);
	snprintf(expected_names[5], sizeof(expected_names[5]), "wanx_ipaddr");
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);

	if (index == fake->fail_read_at) {
		*value = NULL;
		errno = fake->read_errno ? fake->read_errno : EIO;
		return -1;
	}

	if (strcmp(name, expected_names[0]) == 0)
		stored = generation->ipaddr;
	else if (strcmp(name, expected_names[1]) == 0)
		stored = generation->proto;
	else if (strcmp(name, expected_names[2]) == 0)
		stored = generation->man_ifname;
	else if (strcmp(name, expected_names[3]) == 0)
		stored = generation->wan_ifname;
	else if (strcmp(name, expected_names[4]) == 0)
		stored = generation->pppoe_man;
	else if (strcmp(name, expected_names[5]) == 0)
		stored = generation->man_ipaddr;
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
	fake->generations[0].man_ipaddr = "203.0.113.13";
	fake->generations[0].proto = "pppoe";
	fake->generations[0].man_ifname = "eth1";
	fake->generations[0].wan_ifname = "ppp0";
	fake->generations[0].pppoe_man = "1";
	fake->generations[1].ipaddr = "198.51.100.8";
	fake->generations[1].man_ipaddr = "198.51.100.14";
	fake->generations[1].proto = "static";
	fake->generations[1].man_ifname = "eth2";
	fake->generations[1].wan_ifname = "eth3";
	fake->generations[1].pppoe_man = "0";
}

static int
read_snapshot(int unit, struct fake_nvram *fake,
	      struct firewall_wan_ipv4_snapshot *snapshot)
{
	return firewall_wan_ipv4_snapshot_read(
		unit, fake_begin, fake_get, fake_end, fake, snapshot);
}

static void
test_wan_firewall_tuple_shares_one_generation(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 6 && !fake.active);
	assert(fake.current_generation == 1);
	assert(strcmp(fake.names[0], "wan0_ipaddr") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(strcmp(fake.names[2], "wan0_ifname") == 0);
	assert(strcmp(fake.names[3], "wan0_ifname_t") == 0);
	assert(strcmp(fake.names[4], "wan0_pppoe_man") == 0);
	assert(strcmp(fake.names[5], "wanx_ipaddr") == 0);
	assert(strcmp(snapshot.ipaddr, "203.0.113.7") == 0);
	assert(strcmp(snapshot.man_ipaddr, "203.0.113.13") == 0);
	assert(strcmp(snapshot.proto, "pppoe") == 0);
	assert(strcmp(snapshot.man_ifname, "eth1") == 0);
	assert(strcmp(snapshot.wan_ifname, "ppp0") == 0);
	assert(strcmp(snapshot.pppoe_man, "1") == 0);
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
	assert(strcmp(fake.names[2], "wan7_ifname") == 0);
	assert(strcmp(fake.names[3], "wan7_ifname_t") == 0);
	assert(strcmp(fake.names[4], "wan7_pppoe_man") == 0);
	assert(strcmp(fake.names[5], "wanx_ipaddr") == 0);
	assert(strcmp(snapshot.ipaddr, "203.0.113.7") == 0);
	assert(strcmp(snapshot.man_ipaddr, "203.0.113.13") == 0);
	assert(strcmp(snapshot.proto, "pppoe") == 0);
	assert(strcmp(snapshot.man_ifname, "eth1") == 0);
	assert(strcmp(snapshot.wan_ifname, "ppp0") == 0);
	assert(strcmp(snapshot.pppoe_man, "1") == 0);
}

static void
test_missing_values_keep_empty_legacy_defaults(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	fake.generations[0].ipaddr = NULL;
	fake.generations[0].man_ipaddr = NULL;
	fake.generations[0].proto = NULL;
	fake.generations[0].man_ifname = NULL;
	fake.generations[0].wan_ifname = NULL;
	fake.generations[0].pppoe_man = NULL;
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(fake.read_calls == 6 && fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.man_ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
	assert(snapshot.man_ifname[0] == '\0');
	assert(snapshot.wan_ifname[0] == '\0');
	assert(snapshot.pppoe_man[0] == '\0');
}

static void
test_each_read_failure_closes_and_discards_the_pair(void)
{
	int failure;

	for (failure = 0; failure < 6; ++failure) {
		struct fake_nvram fake;
		struct firewall_wan_ipv4_snapshot snapshot;

		fake_init(&fake, 0);
		fake.fail_read_at = failure;
		fake.read_errno = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(read_snapshot(0, &fake, &snapshot) == EACCES);
		assert(fake.end_calls == 1 && !fake.active);
		assert(snapshot.ipaddr[0] == '\0');
		assert(snapshot.man_ipaddr[0] == '\0');
		assert(snapshot.proto[0] == '\0');
		assert(snapshot.man_ifname[0] == '\0');
		assert(snapshot.wan_ifname[0] == '\0');
		assert(snapshot.pppoe_man[0] == '\0');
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
	assert(snapshot.man_ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
	assert(snapshot.man_ifname[0] == '\0');
	assert(snapshot.wan_ifname[0] == '\0');
	assert(snapshot.pppoe_man[0] == '\0');

	fake_init(&fake, 0);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == EIO);
	assert(fake.read_calls == 6 && fake.end_calls == 1);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.man_ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
	assert(snapshot.man_ifname[0] == '\0');
	assert(snapshot.wan_ifname[0] == '\0');
	assert(snapshot.pppoe_man[0] == '\0');
}

static void
assert_oversized_snapshot_field_rejected(int field)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;

	fake_init(&fake, 0);
	switch (field) {
	case 0: fake.generations[0].ipaddr = "203.0.113.123456"; break;
	case 1: fake.generations[0].proto = "this-protocol-name-is-far-too-long"; break;
	case 2: fake.generations[0].man_ifname = "interface-name-too-long"; break;
	case 3: fake.generations[0].wan_ifname = "transport-name-too-long"; break;
	case 4: fake.generations[0].pppoe_man = "1234567890123456"; break;
	case 5: fake.generations[0].man_ipaddr = "198.51.100.1234567"; break;
	default: assert(0 && "invalid field"); return;
	}
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == ENAMETOOLONG);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.ipaddr[0] == '\0');
	assert(snapshot.man_ipaddr[0] == '\0');
	assert(snapshot.proto[0] == '\0');
	assert(snapshot.man_ifname[0] == '\0');
	assert(snapshot.wan_ifname[0] == '\0');
	assert(snapshot.pppoe_man[0] == '\0');
}
static void
test_oversized_fields_fail_and_discard_the_tuple(void)
{
	int field;
	for (field = 0; field < 6; ++field)
		assert_oversized_snapshot_field_rejected(field);
}
static void
test_invalid_pppoe_man_selector_is_rejected_when_used(void)
{
	struct fake_nvram fake;
	struct firewall_wan_ipv4_snapshot snapshot;
	int configured = 0;
	fake_init(&fake, 0);
	fake.generations[0].pppoe_man = "1x";
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(rc_wan_nvram_parse_int_value(snapshot.pppoe_man, &configured) == EINVAL);
	assert(configured == 0);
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
	test_wan_firewall_tuple_shares_one_generation();
	test_nonzero_wan_unit_uses_matching_nvram_keys();
	test_missing_values_keep_empty_legacy_defaults();
	test_each_read_failure_closes_and_discards_the_pair();
	test_begin_and_end_failures_do_not_publish_partial_data();
	test_oversized_fields_fail_and_discard_the_tuple();
	test_invalid_pppoe_man_selector_is_rejected_when_used();
	test_invalid_arguments_are_rejected();
	puts("Firewall WAN IPv4 NVRAM snapshot: PASS");
	return 0;
}
