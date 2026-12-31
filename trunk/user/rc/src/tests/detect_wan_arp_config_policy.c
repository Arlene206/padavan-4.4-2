#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "detect_wan_arp_config_policy.h"

struct fake_nvram_transaction {
	int active;
	int begin_calls;
	int end_calls;
	int get_calls;
	int fail_get_call;
	int begin_status;
	int end_status;
	int generation;
	char cache[64];
	char keys[3][32];
};

static int
fake_begin_transaction(void *opaque)
{
	struct fake_nvram_transaction *fake =
		(struct fake_nvram_transaction *)opaque;

	assert(fake != NULL);
	fake->begin_calls++;
	if (fake->begin_status != 0) {
		errno = fake->begin_status;
		return -1;
	}
	fake->active = 1;
	fake->generation++;
	return 0;
}

static int
fake_get_transaction_value(void *opaque, const char *param_name,
			   char **value)
{
	struct fake_nvram_transaction *fake =
		(struct fake_nvram_transaction *)opaque;
	unsigned int index;

	assert(fake != NULL);
	assert(param_name != NULL);
	assert(value != NULL);
	if (!fake->active) {
		errno = EPERM;
		return -1;
	}
	index = (unsigned int)fake->get_calls++;
	assert(index < 3);
	snprintf(fake->keys[index], sizeof(fake->keys[index]), "%s", param_name);
	if (fake->fail_get_call >= 0 && (int)index == fake->fail_get_call) {
		errno = EIO;
		return -1;
	}

	if (strcmp(param_name, "wan0_ifname") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "eth%d", fake->generation);
	else if (strcmp(param_name, "wan0_gateway") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "192.0.2.%d", fake->generation);
	else if (strcmp(param_name, "wan0_hwaddr") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "02:00:00:00:00:%02x",
			 fake->generation);
	else if (strcmp(param_name, "lan_gateway_t") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "198.51.100.%d",
			 fake->generation);
	else if (strcmp(param_name, "lan_hwaddr") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "02:11:22:33:44:%02x",
			 fake->generation);
	else {
		errno = ENOENT;
		return 0;
	}

	*value = fake->cache;
	return 1;
}

static int
fake_end_transaction(void *opaque)
{
	struct fake_nvram_transaction *fake =
		(struct fake_nvram_transaction *)opaque;

	assert(fake != NULL);
	fake->end_calls++;
	fake->active = 0;
	if (fake->end_status != 0) {
		errno = fake->end_status;
		return -1;
	}
	return 0;
}

static void
fake_reset(struct fake_nvram_transaction *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_get_call = -1;
}

static int
test_wan_arp_identity_uses_one_nvram_generation(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16], gateway[16], hardware_address[18];

	fake_reset(&fake);
	assert(detect_wan_arp_config_snapshot(
		0, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == 0);

	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 3);
	assert(!fake.active);
	assert(strcmp(ifname, "eth1") == 0);
	assert(strcmp(gateway, "192.0.2.1") == 0);
	assert(strcmp(hardware_address, "02:00:00:00:00:01") == 0);
	assert(strcmp(fake.keys[0], "wan0_ifname") == 0);
	assert(strcmp(fake.keys[1], "wan0_gateway") == 0);
	assert(strcmp(fake.keys[2], "wan0_hwaddr") == 0);
	return 0;
}

static int
test_ap_arp_identity_uses_one_nvram_generation_and_fixed_bridge(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16], gateway[16], hardware_address[18];

	fake_reset(&fake);
	assert(detect_wan_arp_config_snapshot(
		1, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == 0);

	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 2);
	assert(strcmp(ifname, "br0") == 0);
	assert(strcmp(gateway, "198.51.100.1") == 0);
	assert(strcmp(hardware_address, "02:11:22:33:44:01") == 0);
	assert(strcmp(fake.keys[0], "lan_gateway_t") == 0);
	assert(strcmp(fake.keys[1], "lan_hwaddr") == 0);
	return 0;
}

static int
test_failed_member_invalidates_the_entire_arp_identity(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16] = "old0";
	char gateway[16] = "192.0.2.9";
	char hardware_address[18] = "02:aa:bb:cc:dd:ee";

	fake_reset(&fake);
	fake.fail_get_call = 1;
	assert(detect_wan_arp_config_snapshot(
		0, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == EIO);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(fake.get_calls == 2);
	assert(ifname[0] == '\0');
	assert(gateway[0] == '\0');
	assert(hardware_address[0] == '\0');
	return 0;
}

static int
test_transaction_close_failure_invalidates_the_entire_arp_identity(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16] = "old0";
	char gateway[16] = "192.0.2.9";
	char hardware_address[18] = "02:aa:bb:cc:dd:ee";

	fake_reset(&fake);
	fake.end_status = EBUSY;
	assert(detect_wan_arp_config_snapshot(
		0, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == EBUSY);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 1);
	assert(ifname[0] == '\0');
	assert(gateway[0] == '\0');
	assert(hardware_address[0] == '\0');
	return 0;
}

static int
test_begin_failure_does_not_read_or_publish_partial_configuration(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16] = "old0";
	char gateway[16] = "192.0.2.9";
	char hardware_address[18] = "02:aa:bb:cc:dd:ee";

	fake_reset(&fake);
	fake.begin_status = EACCES;
	assert(detect_wan_arp_config_snapshot(
		0, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == EACCES);
	assert(fake.begin_calls == 1);
	assert(fake.end_calls == 0);
	assert(fake.get_calls == 0);
	assert(ifname[0] == '\0');
	assert(gateway[0] == '\0');
	assert(hardware_address[0] == '\0');
	return 0;
}

static int
test_invalid_arguments_fail_without_starting_a_transaction(void)
{
	struct fake_nvram_transaction fake;
	char ifname[16], gateway[16], hardware_address[18];

	fake_reset(&fake);
	assert(detect_wan_arp_config_snapshot(
		2, "br0", ifname, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == EINVAL);
	assert(detect_wan_arp_config_snapshot(
		0, "br0", NULL, sizeof(ifname), gateway, sizeof(gateway),
		hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == EINVAL);
	assert(detect_wan_arp_config_snapshot(
		1, "bridge-name-that-does-not-fit", ifname, sizeof(ifname),
		gateway, sizeof(gateway), hardware_address, sizeof(hardware_address),
		fake_begin_transaction, fake_get_transaction_value,
		fake_end_transaction, &fake) == ENAMETOOLONG);
	assert(fake.begin_calls == 0);
	assert(fake.get_calls == 0);
	return 0;
}

int
main(void)
{
	assert(test_wan_arp_identity_uses_one_nvram_generation() == 0);
	assert(test_ap_arp_identity_uses_one_nvram_generation_and_fixed_bridge() == 0);
	assert(test_failed_member_invalidates_the_entire_arp_identity() == 0);
	assert(test_transaction_close_failure_invalidates_the_entire_arp_identity() == 0);
	assert(test_begin_failure_does_not_read_or_publish_partial_configuration() == 0);
	assert(test_invalid_arguments_fail_without_starting_a_transaction() == 0);
	puts("WAN ARP identity NVRAM snapshot policy: PASS");
	return 0;
}
