#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../wan_vlan_vid_policy.h"

struct fake_vlan_generation {
	int filter_present;
	const char *filter;
	const char *cpu_vid;
	const char *iptv_vid;
	const char *cpu_priority;
	const char *iptv_priority;
	const char *bridge_mode;
	const char *bridge_isolation;
	const char *ether_igmp;
	const char *ether_m2u;
	const char *lan_hwaddr;
	const char *lan_vid[4];
	const char *lan_priority[4];
};

struct fake_vlan_nvram {
	struct fake_vlan_generation generations[2];
	int generation, captured_generation, mutate_after_first_read;
	int begin_status, end_status, fail_get_at, fail_get_status;
	int invalid_presence_at, unterminated_get_at;
	unsigned int begin_calls, end_calls, get_calls;
	int active;
	char names[16][32];
};

static int
fake_vlan_begin(void *opaque)
{
	struct fake_vlan_nvram *fake = (struct fake_vlan_nvram *)opaque;
	fake->begin_calls++;
	if (fake->begin_status != 0)
		return fake->begin_status;
	assert(!fake->active);
	fake->active = 1;
	fake->captured_generation = fake->generation;
	return 0;
}

static int
fake_vlan_get(void *opaque, const char *name, char *value, size_t value_size,
              int *present)
{
	struct fake_vlan_nvram *fake = (struct fake_vlan_nvram *)opaque;
	const struct fake_vlan_generation *generation;
	const char *stored = NULL;
	unsigned int index = fake->get_calls++;
	unsigned int port;
	int matched;
	char param_name[32];

	assert(fake->active);
	assert(index < sizeof(fake->names) / sizeof(fake->names[0]));
	assert(value && value_size > 0 && present);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
	value[0] = '\0';
	*present = 0;
	if ((int)index == fake->fail_get_at)
		return fake->fail_get_status ? fake->fail_get_status : EIO;
	if ((int)index == fake->invalid_presence_at) {
		*present = 2;
		return 0;
	}
	if ((int)index == fake->unterminated_get_at) {
		memset(value, '1', value_size);
		*present = 1;
		return 0;
	}
	generation = &fake->generations[fake->captured_generation];
	if (strcmp(name, "wan_stb_x") == 0)
		stored = generation->bridge_mode;
	else if (strcmp(name, "wan_stb_iso") == 0)
		stored = generation->bridge_isolation;
	else if (strcmp(name, "vlan_filter") == 0) {
		stored = generation->filter;
		*present = generation->filter_present;
	} else if (strcmp(name, "vlan_vid_cpu") == 0)
		stored = generation->cpu_vid;
	else if (strcmp(name, "vlan_vid_iptv") == 0)
		stored = generation->iptv_vid;
	else if (strcmp(name, "ether_igmp") == 0)
		stored = generation->ether_igmp;
	else if (strcmp(name, "ether_m2u") == 0)
		stored = generation->ether_m2u;
	else if (strcmp(name, "lan_hwaddr") == 0)
		stored = generation->lan_hwaddr;
	else if (strcmp(name, "vlan_pri_cpu") == 0)
		stored = generation->cpu_priority;
	else if (strcmp(name, "vlan_pri_iptv") == 0)
		stored = generation->iptv_priority;
	else {
		matched = 0;
		for (port = 0; port < 4; ++port) {
			snprintf(param_name, sizeof(param_name), "vlan_vid_lan%u",
				 port + 1);
			if (strcmp(name, param_name) == 0) {
				stored = generation->lan_vid[port];
				matched = 1;
				break;
			}
			snprintf(param_name, sizeof(param_name), "vlan_pri_lan%u",
				 port + 1);
			if (strcmp(name, param_name) == 0) {
				stored = generation->lan_priority[port];
				matched = 1;
				break;
			}
		}
		if (!matched)
			return ENOENT;
	}
	if (strcmp(name, "vlan_filter") != 0)
		*present = stored != NULL;
	if (*present && stored) {
		if (strlen(stored) >= value_size)
			return ENAMETOOLONG;
		snprintf(value, value_size, "%s", stored);
	}
	if (fake->mutate_after_first_read && index == 0)
		fake->generation = 1;
	return 0;
}

static int
fake_vlan_end(void *opaque)
{
	struct fake_vlan_nvram *fake = (struct fake_vlan_nvram *)opaque;
	assert(fake->active);
	fake->active = 0;
	fake->end_calls++;
	return fake->end_status;
}

static void
init_fake_vlan(struct fake_vlan_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_get_at = -1;
	fake->invalid_presence_at = -1;
	fake->unterminated_get_at = -1;
	fake->generations[0].filter_present = 1;
	fake->generations[0].filter = "1";
	fake->generations[0].cpu_vid = "101";
	fake->generations[0].iptv_vid = "201";
	fake->generations[0].cpu_priority = "5";
	fake->generations[0].iptv_priority = "6";
	fake->generations[0].bridge_mode = "3";
	fake->generations[0].bridge_isolation = "2";
	fake->generations[0].ether_igmp = "1";
	fake->generations[0].ether_m2u = "1";
	fake->generations[0].lan_hwaddr = "02:11:22:33:44:55";
	fake->generations[0].lan_vid[0] = "111";
	fake->generations[0].lan_vid[1] = "112";
	fake->generations[0].lan_vid[2] = "113";
	fake->generations[0].lan_vid[3] = "114";
	fake->generations[0].lan_priority[0] = "1";
	fake->generations[0].lan_priority[1] = "2";
	fake->generations[0].lan_priority[2] = "3";
	fake->generations[0].lan_priority[3] = "4";
	fake->generations[1].filter_present = 1;
	fake->generations[1].filter = "0";
	fake->generations[1].cpu_vid = "301";
	fake->generations[1].iptv_vid = "401";
	fake->generations[1].cpu_priority = "7";
	fake->generations[1].iptv_priority = "2";
	fake->generations[1].bridge_mode = "6";
	fake->generations[1].bridge_isolation = "1";
	fake->generations[1].ether_igmp = "0";
	fake->generations[1].ether_m2u = "0";
	fake->generations[1].lan_hwaddr = "02:aa:bb:cc:dd:ee";
	fake->generations[1].lan_vid[0] = "211";
	fake->generations[1].lan_vid[1] = "212";
	fake->generations[1].lan_vid[2] = "213";
	fake->generations[1].lan_vid[3] = "214";
	fake->generations[1].lan_priority[0] = "5";
	fake->generations[1].lan_priority[1] = "6";
	fake->generations[1].lan_priority[2] = "7";
	fake->generations[1].lan_priority[3] = "0";
}

static int
read_fake_vlan_snapshot(struct fake_vlan_nvram *fake, unsigned int flags,
                        struct wan_vlan_nvram_snapshot *snapshot)
{
	return wan_vlan_nvram_snapshot_read(fake_vlan_begin, fake_vlan_get,
					    fake_vlan_end, fake, flags, snapshot);
}

static void
test_wan_bridge_mode_must_match_switch_snapshot(void)
{
	assert(wan_vlan_bridge_mode_match_status(0, 0) == 0);
	assert(wan_vlan_bridge_mode_match_status(3, 3) == 0);
	assert(wan_vlan_bridge_mode_match_status(7, 7) == 0);
	assert(wan_vlan_bridge_mode_match_status(3, 6) == EAGAIN);
	assert(wan_vlan_bridge_mode_match_status(0, 7) == EAGAIN);
	assert(wan_vlan_bridge_mode_match_status(-1, 0) == EINVAL);
	assert(wan_vlan_bridge_mode_match_status(8, 0) == EINVAL);
	assert(wan_vlan_bridge_mode_match_status(0, -1) == EINVAL);
	assert(wan_vlan_bridge_mode_match_status(0, 8) == EINVAL);
}

static void
test_soft_bridge_configuration_shares_one_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	/* These VLAN-only values are deliberately invalid; soft bridge does not use them. */
	fake.generations[0].filter = "1";
	fake.generations[0].cpu_vid = "not-an-integer";
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.generation == 1 && fake.get_calls == 4);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "ether_igmp") == 0);
	assert(strcmp(fake.names[2], "ether_m2u") == 0);
	assert(strcmp(fake.names[3], "lan_hwaddr") == 0);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
	assert(snapshot.wan_bridge_mode == 3);
	assert(snapshot.ether_igmp == 1 && snapshot.ether_m2u == 1);
	assert(strcmp(snapshot.lan_hwaddr, "02:11:22:33:44:55") == 0);
}

static void
test_soft_bridge_disabled_mode_skips_mac_read(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].bridge_mode = "0";
	fake.generations[0].lan_hwaddr = NULL;
	fake.generations[0].filter = "1";
	fake.generations[0].cpu_vid = "not-an-integer";
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE, &snapshot) == 0);
	assert(fake.get_calls == 3 && fake.end_calls == 1 && !fake.active);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "ether_igmp") == 0);
	assert(strcmp(fake.names[2], "ether_m2u") == 0);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.ether_igmp == 1 && snapshot.ether_m2u == 1);
	assert(snapshot.lan_hwaddr[0] == '\0');
}

static void
test_soft_bridge_snapshot_failure_discards_all_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.fail_get_at = 3;
	fake.fail_get_status = EACCES;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_SOFT_BRIDGE, &snapshot) == EACCES);
	assert(fake.get_calls == 4 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.ether_igmp == 0 && snapshot.ether_m2u == 0);
	assert(snapshot.lan_hwaddr[0] == '\0');
}

static void
test_vlan_bridge_isolation_shares_one_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_vlan_snapshot(&fake, WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE,
				       &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.generation == 1 && fake.get_calls == 4);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(strcmp(fake.names[3], "vlan_vid_cpu") == 0);
	assert(snapshot.wan_bridge_mode == 3);
	assert(snapshot.wan_bridge_isolation == 2);
	assert(snapshot.vlan_vid_cpu == 101);
}

static void
test_vlan_bridge_disabled_skips_isolation_read(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].bridge_mode = "0";
	fake.generations[0].bridge_isolation = NULL;
	assert(read_fake_vlan_snapshot(&fake, WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE,
				       &snapshot) == 0);
	assert(fake.get_calls == 3);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "vlan_filter") == 0);
	assert(strcmp(fake.names[2], "vlan_vid_cpu") == 0);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.wan_bridge_isolation == 0);
}

static void
test_vlan_bridge_isolation_read_failure_discards_snapshot(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x5a, sizeof(snapshot));
	fake.fail_get_at = 1;
	assert(read_fake_vlan_snapshot(&fake, WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE,
				       &snapshot) == EIO);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 2);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.wan_bridge_isolation == 0);
	assert(snapshot.vlan_filter_enabled == 0);
}

static void
test_vlan_enabled_inputs_share_one_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;
	unsigned int flags = WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY |
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_vlan_snapshot(&fake, flags, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 6);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(strcmp(fake.names[3], "vlan_vid_cpu") == 0);
	assert(strcmp(fake.names[4], "vlan_vid_iptv") == 0);
	assert(strcmp(fake.names[5], "vlan_pri_cpu") == 0);
	assert(fake.generation == 1);
	assert(snapshot.vlan_filter_enabled == 1);
	assert(snapshot.vlan_vid_cpu == 101);
	assert(snapshot.vlan_vid_iptv == 201);
	assert(snapshot.vlan_pri_cpu == 5);
	assert(snapshot.wan_bridge_mode == 3);
	assert(snapshot.wan_bridge_isolation == 2);
}

static void
test_iptv_bridge_isolation_shares_vid_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;
	unsigned int flags = WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY |
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_vlan_snapshot(&fake, flags, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 6);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(strcmp(fake.names[3], "vlan_vid_cpu") == 0);
	assert(strcmp(fake.names[4], "vlan_vid_iptv") == 0);
	assert(strcmp(fake.names[5], "vlan_pri_iptv") == 0);
	assert(fake.generation == 1);
	assert(snapshot.wan_bridge_mode == 3 && snapshot.wan_bridge_isolation == 2);
	assert(snapshot.vlan_filter_enabled == 1);
	assert(snapshot.vlan_vid_cpu == 101 && snapshot.vlan_vid_iptv == 201);
	assert(snapshot.vlan_pri_iptv == 6);
}

static void
test_vlan_disabled_path_skips_unused_options(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].filter = "0";
	fake.generations[0].cpu_vid = NULL;
	fake.generations[0].iptv_vid = NULL;
	fake.generations[0].cpu_priority = NULL;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY |
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN2, &snapshot) == 0);
	assert(fake.get_calls == 3);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(snapshot.vlan_filter_enabled == 0);
	assert(snapshot.vlan_vid_cpu == 0 && snapshot.vlan_vid_iptv == 0);
	assert(snapshot.vlan_pri_cpu == 0 && snapshot.vlan_pri_iptv == 0 &&
	       snapshot.wan_bridge_mode == 3);
}

static void
test_vlan_missing_selector_preserves_disabled_default(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].filter_present = 0;
	fake.generations[0].filter = NULL;
	assert(read_fake_vlan_snapshot(&fake, 0, &snapshot) == 0);
	assert(fake.get_calls == 1);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
}

static void
test_vlan_cpu_only_snapshot_skips_other_fields(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	assert(read_fake_vlan_snapshot(&fake, 0, &snapshot) == 0);
	assert(fake.get_calls == 2);
	assert(strcmp(fake.names[0], "vlan_filter") == 0);
	assert(strcmp(fake.names[1], "vlan_vid_cpu") == 0);
	assert(snapshot.vlan_vid_cpu == 101);
	assert(snapshot.vlan_vid_iptv == 0 && snapshot.vlan_pri_cpu == 0);
	assert(snapshot.wan_bridge_mode == 0);
}

static void
test_iptv_vlan_priority_shares_vid_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 4);
	assert(strcmp(fake.names[0], "vlan_filter") == 0);
	assert(strcmp(fake.names[1], "vlan_vid_cpu") == 0);
	assert(strcmp(fake.names[2], "vlan_vid_iptv") == 0);
	assert(strcmp(fake.names[3], "vlan_pri_iptv") == 0);
	assert(snapshot.vlan_filter_enabled == 1);
	assert(snapshot.vlan_vid_cpu == 101 && snapshot.vlan_vid_iptv == 201);
	assert(snapshot.vlan_pri_iptv == 6);
	assert(fake.generation == 1);
}

static void
test_vlan_selected_bridge_ports_share_one_generation(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;
	unsigned int flags = WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY |
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN1 |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN3;

	init_fake_vlan(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_vlan_snapshot(&fake, flags, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 10);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(strcmp(fake.names[3], "vlan_vid_cpu") == 0);
	assert(strcmp(fake.names[4], "vlan_vid_iptv") == 0);
	assert(strcmp(fake.names[5], "vlan_pri_cpu") == 0);
	assert(strcmp(fake.names[6], "vlan_vid_lan1") == 0);
	assert(strcmp(fake.names[7], "vlan_pri_lan1") == 0);
	assert(strcmp(fake.names[8], "vlan_vid_lan3") == 0);
	assert(strcmp(fake.names[9], "vlan_pri_lan3") == 0);
	assert(fake.generation == 1);
	assert(snapshot.wan_bridge_mode == 3 && snapshot.wan_bridge_isolation == 2);
	assert(snapshot.vlan_vid_lan[0] == 111 && snapshot.vlan_pri_lan[0] == 1);
	assert(snapshot.vlan_vid_lan[2] == 113 && snapshot.vlan_pri_lan[2] == 3);
	assert(snapshot.vlan_vid_lan[1] == 0 && snapshot.vlan_vid_lan[3] == 0);
}

static void
test_vlan_disabled_skips_selected_bridge_port_settings(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].filter = "0";
	fake.generations[0].lan_vid[0] = NULL;
	fake.generations[0].lan_priority[0] = NULL;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN1, &snapshot) == 0);
	assert(fake.get_calls == 3 && fake.end_calls == 1 && !fake.active);
	assert(strcmp(fake.names[0], "wan_stb_x") == 0);
	assert(strcmp(fake.names[1], "wan_stb_iso") == 0);
	assert(strcmp(fake.names[2], "vlan_filter") == 0);
	assert(snapshot.vlan_filter_enabled == 0);
	assert(snapshot.vlan_vid_lan[0] == 0 && snapshot.vlan_pri_lan[0] == 0);
}

static void
test_vlan_selected_bridge_port_read_failure_closes_transaction(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.fail_get_at = 6;
	fake.fail_get_status = EACCES;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY |
		WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE |
		WAN_VLAN_SNAPSHOT_INCLUDE_LAN1, &snapshot) == EACCES);
	assert(fake.get_calls == 7 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.vlan_vid_lan[0] == 0 && snapshot.vlan_pri_lan[0] == 0);
}

static void
test_vlan_snapshot_get_failure_closes_transaction_and_discards_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.fail_get_at = 3;
	fake.fail_get_status = EACCES;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY, &snapshot) == EACCES);
	assert(fake.get_calls == 4 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
	assert(snapshot.vlan_vid_iptv == 0 && snapshot.vlan_pri_cpu == 0);
}

static void
test_iptv_priority_read_failure_closes_transaction(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.fail_get_at = 3;
	fake.fail_get_status = EACCES;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV_PRIORITY, &snapshot) == EACCES);
	assert(fake.get_calls == 4 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
	assert(snapshot.vlan_vid_iptv == 0 && snapshot.vlan_pri_iptv == 0);
}

static void
test_vlan_snapshot_end_failure_discards_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.end_status = EIO;
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV |
		WAN_VLAN_SNAPSHOT_INCLUDE_PRIORITY, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
	assert(snapshot.vlan_vid_iptv == 0 && snapshot.vlan_pri_cpu == 0);
}

static void
test_vlan_unterminated_filter_closes_transaction_without_partial_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.unterminated_get_at = 0;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_vlan_snapshot(&fake, 0, &snapshot) == ENAMETOOLONG);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 1);
	assert(snapshot.vlan_filter_enabled == 0);
	assert(snapshot.vlan_vid_cpu == 0);
}

static void
test_vlan_unterminated_integer_closes_transaction_without_partial_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.unterminated_get_at = 0;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_vlan_snapshot(&fake, WAN_VLAN_SNAPSHOT_INCLUDE_BRIDGE,
				       &snapshot) == ENAMETOOLONG);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 1);
	assert(snapshot.wan_bridge_mode == 0);
	assert(snapshot.wan_bridge_isolation == 0);
	assert(snapshot.vlan_filter_enabled == 0);
}

static void
test_vlan_malformed_integer_closes_transaction_without_partial_values(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.generations[0].iptv_vid = "201junk";
	assert(read_fake_vlan_snapshot(&fake,
		WAN_VLAN_SNAPSHOT_INCLUDE_IPTV, &snapshot) == EINVAL);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.vlan_filter_enabled == 0 && snapshot.vlan_vid_cpu == 0);
	assert(snapshot.vlan_vid_iptv == 0);
}

static void
test_vlan_invalid_presence_is_rejected(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.invalid_presence_at = 0;
	assert(read_fake_vlan_snapshot(&fake, 0, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
}

static void
test_vlan_transaction_begin_failure_skips_reads_and_end(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	fake.begin_status = EBUSY;
	assert(read_fake_vlan_snapshot(&fake, 0, &snapshot) == EBUSY);
	assert(fake.get_calls == 0 && fake.end_calls == 0);
}

static void
test_vlan_snapshot_invalid_arguments_fail_before_transaction(void)
{
	struct fake_vlan_nvram fake;
	struct wan_vlan_nvram_snapshot snapshot;

	init_fake_vlan(&fake);
	assert(wan_vlan_nvram_snapshot_read(NULL, fake_vlan_get, fake_vlan_end,
		&fake, 0, &snapshot) == EINVAL);
	assert(wan_vlan_nvram_snapshot_read(fake_vlan_begin, fake_vlan_get,
		fake_vlan_end, &fake, 512, &snapshot) == EINVAL);
	assert(wan_vlan_nvram_snapshot_read(fake_vlan_begin, fake_vlan_get,
		fake_vlan_end, &fake, 0, NULL) == EINVAL);
	assert(fake.begin_calls == 0 && fake.get_calls == 0 && fake.end_calls == 0);
}

int
main(void)
{
	/* The WAN VLAN lookup contract uses negative errno values for failures. */
	assert(wan_vlan_vid_policy_read_failure_result(0) == 0);
	assert(wan_vlan_vid_policy_read_failure_result(EIO) == -EIO);
	assert(wan_vlan_vid_policy_read_failure_result(ENODEV) == -ENODEV);
	assert(wan_vlan_vid_policy_read_failure_result(EACCES) == -EACCES);

	/* Already-negative failures stay negative and are not sign-flipped. */
	assert(wan_vlan_vid_policy_read_failure_result(-EIO) == -EIO);
	assert(wan_vlan_vid_policy_read_failure_result(-EINVAL) == -EINVAL);

	/* Startup callers must restore errno from negative status after logging. */
	assert(wan_vlan_vid_policy_failure_errno(-EIO) == EIO);
	assert(wan_vlan_vid_policy_failure_errno(-EINVAL) == EINVAL);
	assert(wan_vlan_vid_policy_failure_errno(ENODEV) == ENODEV);
	assert(wan_vlan_vid_policy_failure_errno(0) == EIO);
	test_wan_bridge_mode_must_match_switch_snapshot();
	test_soft_bridge_configuration_shares_one_generation();
	test_soft_bridge_disabled_mode_skips_mac_read();
	test_soft_bridge_snapshot_failure_discards_all_values();
	test_vlan_bridge_isolation_shares_one_generation();
	test_vlan_bridge_disabled_skips_isolation_read();
	test_vlan_bridge_isolation_read_failure_discards_snapshot();
	test_iptv_bridge_isolation_shares_vid_generation();
	test_vlan_enabled_inputs_share_one_generation();
	test_vlan_disabled_path_skips_unused_options();
	test_vlan_missing_selector_preserves_disabled_default();
	test_vlan_cpu_only_snapshot_skips_other_fields();
	test_iptv_vlan_priority_shares_vid_generation();
	test_vlan_selected_bridge_ports_share_one_generation();
	test_vlan_disabled_skips_selected_bridge_port_settings();
	test_vlan_selected_bridge_port_read_failure_closes_transaction();
	test_iptv_priority_read_failure_closes_transaction();
	test_vlan_snapshot_get_failure_closes_transaction_and_discards_values();
	test_vlan_snapshot_end_failure_discards_values();
	test_vlan_unterminated_filter_closes_transaction_without_partial_values();
	test_vlan_unterminated_integer_closes_transaction_without_partial_values();
	test_vlan_malformed_integer_closes_transaction_without_partial_values();
	test_vlan_invalid_presence_is_rejected();
	test_vlan_transaction_begin_failure_skips_reads_and_end();
	test_vlan_snapshot_invalid_arguments_fail_before_transaction();
	puts("Checked WAN VLAN configuration snapshot regression: PASS");
	return 0;
}
