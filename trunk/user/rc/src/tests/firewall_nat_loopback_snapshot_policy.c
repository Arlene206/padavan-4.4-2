#include <assert.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firewall_nat_loopback_snapshot_policy.h"

struct fake_generation {
	const char *lan_ipaddr;
	const char *lan_netmask;
	const char *nf_nat_loop;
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
	char names[3][32];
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
	assert(index < 3);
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
	else if (strcmp(name, "nf_nat_loop") == 0)
		stored = generation->nf_nat_loop;
	else
		assert(0 && "unexpected NVRAM key");

	/* A writer may publish a new generation while this transaction is held. */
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

static int
ipv4_address_is_safe(const char *value)
{
	struct in_addr address;

	return value && inet_pton(AF_INET, value, &address) == 1;
}

static void
fake_init(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_read_at = -1;
	fake->generations[0].lan_ipaddr = "192.0.2.1";
	fake->generations[0].lan_netmask = "255.255.255.0";
	fake->generations[0].nf_nat_loop = "1";
	fake->generations[1].lan_ipaddr = "203.0.113.10";
	fake->generations[1].lan_netmask = "255.255.0.0";
	fake->generations[1].nf_nat_loop = "0";
}

static int
read_snapshot(int nat_enabled, struct fake_nvram *fake,
	      struct firewall_nat_loopback_snapshot *snapshot)
{
	return firewall_nat_loopback_snapshot_read(
		nat_enabled, fake_begin, fake_get, fake_end,
		ipv4_address_is_safe, fake, snapshot);
}

static void
test_snapshot_keeps_lan_ip_mask_and_selector_in_one_generation(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	assert(read_snapshot(1, &fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 3 && !fake.active);
	assert(strcmp(fake.names[0], "lan_ipaddr") == 0);
	assert(strcmp(fake.names[1], "lan_netmask") == 0);
	assert(strcmp(fake.names[2], "nf_nat_loop") == 0);
	assert(strcmp(snapshot.lan_ipaddr, "192.0.2.1") == 0);
	assert(strcmp(snapshot.lan_netmask, "255.255.255.0") == 0);
	assert(snapshot.enabled == 1);
}

static void
test_disabled_nat_skips_unneeded_nvram_transaction(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	memset(&snapshot, 0xa5, sizeof(snapshot));
	assert(read_snapshot(0, &fake, &snapshot) == 0);
	assert(fake.begin_calls == 0 && fake.read_calls == 0 &&
	       fake.end_calls == 0);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0');
	assert(snapshot.enabled == 0);
}

static void
test_missing_or_invalid_lan_address_skips_dependent_reads(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	fake.generations[0].lan_ipaddr = NULL;
	assert(read_snapshot(1, &fake, &snapshot) == 0);
	assert(fake.read_calls == 1 && fake.end_calls == 1);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0' && snapshot.enabled == 0);

	fake_init(&fake);
	fake.generations[0].lan_ipaddr = "not-an-ip-address";
	assert(read_snapshot(1, &fake, &snapshot) == 0);
	assert(fake.read_calls == 1 && fake.end_calls == 1);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0' && snapshot.enabled == 0);
}

static void
test_each_snapshot_read_failure_closes_and_discards_partial_data(void)
{
	int failure;

	for (failure = 0; failure < 3; ++failure) {
		struct fake_nvram fake;
		struct firewall_nat_loopback_snapshot snapshot;

		fake_init(&fake);
		fake.fail_read_at = failure;
		fake.read_errno = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(read_snapshot(1, &fake, &snapshot) == EACCES);
		assert(fake.end_calls == 1 && !fake.active);
		assert(snapshot.lan_ipaddr[0] == '\0');
		assert(snapshot.lan_netmask[0] == '\0');
		assert(snapshot.enabled == 0);
	}
}

static void
test_begin_and_end_failures_are_reported_without_publishing(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	fake.begin_errno = EBUSY;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(1, &fake, &snapshot) == EBUSY);
	assert(fake.read_calls == 0 && fake.end_calls == 0);
	assert(snapshot.lan_ipaddr[0] == '\0');

	fake_init(&fake);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(1, &fake, &snapshot) == EIO);
	assert(fake.begin_calls == 1 && fake.read_calls == 3);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.lan_ipaddr[0] == '\0');
	assert(snapshot.lan_netmask[0] == '\0' && snapshot.enabled == 0);
}

static void
test_missing_or_nonmatching_loopback_selector_stays_disabled(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	fake.generations[0].nf_nat_loop = NULL;
	assert(read_snapshot(1, &fake, &snapshot) == 0);
	assert(fake.read_calls == 3 && snapshot.enabled == 0);

	fake_init(&fake);
	fake.generations[0].nf_nat_loop = "true";
	assert(read_snapshot(1, &fake, &snapshot) == 0);
	assert(fake.read_calls == 3 && snapshot.enabled == 0);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct fake_nvram fake;
	struct firewall_nat_loopback_snapshot snapshot;

	fake_init(&fake);
	assert(firewall_nat_loopback_snapshot_read(
		2, fake_begin, fake_get, fake_end, ipv4_address_is_safe,
		&fake, &snapshot) == EINVAL);
	assert(fake.begin_calls == 0);
	assert(firewall_nat_loopback_snapshot_read(
		1, NULL, fake_get, fake_end, ipv4_address_is_safe,
		&fake, &snapshot) == EINVAL);
}

int
main(void)
{
	test_snapshot_keeps_lan_ip_mask_and_selector_in_one_generation();
	test_disabled_nat_skips_unneeded_nvram_transaction();
	test_missing_or_invalid_lan_address_skips_dependent_reads();
	test_each_snapshot_read_failure_closes_and_discards_partial_data();
	test_begin_and_end_failures_are_reported_without_publishing();
	test_missing_or_nonmatching_loopback_selector_stays_disabled();
	test_invalid_arguments_fail_closed();
	puts("Firewall NAT loopback NVRAM snapshot: PASS");
	return 0;
}
