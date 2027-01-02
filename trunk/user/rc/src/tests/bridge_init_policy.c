#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "ap_mode_read_policy.h"
#include "bridge_init_policy.h"
#include "service_start_status.h"
#include "wan_nvram_status_policy.h"

struct fake_bridge_nvram_cache {
	char cache[32];
	unsigned int calls;
	int fail_at;
	int failure_status;
};

static int
fake_bridge_nvram_get(void *opaque, const char *param_name, char **value)
{
	struct fake_bridge_nvram_cache *fake =
		(struct fake_bridge_nvram_cache *)opaque;
	unsigned int index = fake->calls++;

	if ((int)index == fake->fail_at) {
		errno = fake->failure_status;
		*value = NULL;
		return -1;
	}

	if (strcmp(param_name, "lan_hwaddr") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s",
			 "02:11:22:33:44:55");
	else if (strcmp(param_name, "lan_ipaddr") == 0 ||
		 strcmp(param_name, "lan_ipaddr_t") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "192.0.2.10");
	else if (strcmp(param_name, "lan_netmask") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "255.255.255.0");
	else if (strcmp(param_name, "lan_gateway") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "192.0.2.1");
	else if (strcmp(param_name, "lan_gateway_t") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "192.0.2.1");
	else if (strcmp(param_name, "lan_dns1") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "8.8.8.8");
	else if (strcmp(param_name, "lan_dns2") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "1.1.1.1");
	else if (strcmp(param_name, "lan_domain") == 0 ||
		 strcmp(param_name, "lan_domain_t") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "router.example");
	else if (strcmp(param_name, "computer_name") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "invalid host");
	else if (strcmp(param_name, "productid") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "Padavan-Router");
	else if (strcmp(param_name, "udpxy_enable_x") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "4022");
	else if (strcmp(param_name, "udpxy_clients") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "100");
	else if (strcmp(param_name, "udpxy_renew_period") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "30");
	else if (strcmp(param_name, "xupnpd_udpxy") == 0)
		snprintf(fake->cache, sizeof(fake->cache), "%s", "1");
	else
		snprintf(fake->cache, sizeof(fake->cache), "%s",
			 "next-nvram-value");
	*value = fake->cache;
	return 1;
}

static void
test_stop_lan_ap_gateway_snapshot_survives_cache_reuse(void)
{
	struct fake_bridge_nvram_cache fake;
	char ap_gateway[16];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_gateway_t", ap_gateway,
				       sizeof(ap_gateway)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_ipaddr_t", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.cache, "192.0.2.10") == 0);
	assert(strcmp(ap_gateway, "192.0.2.1") == 0);
}

static void
test_stop_lan_router_address_read_failure_is_preserved(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_ip[16] = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = 0;
	fake.failure_status = EACCES;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_ipaddr_t", lan_ip,
				       sizeof(lan_ip)) == EACCES);
	assert(fake.calls == 1);
	assert(lan_ip[0] == '\0');
}


struct bridge_wireless_reader_fixture {
	const char *fail_key;
	int failure_status;
	int begin_status;
	int end_status;
	int calls;
	int values[4];
	const char *seen_keys[4];
	unsigned int begin_calls;
	unsigned int end_calls;
	int active;
};

static int
fake_bridge_wireless_snapshot_begin(void *opaque)
{
	struct bridge_wireless_reader_fixture *fixture =
		(struct bridge_wireless_reader_fixture *)opaque;

	if (!fixture)
		return EINVAL;
	fixture->begin_calls++;
	if (fixture->begin_status != 0)
		return fixture->begin_status;
	fixture->active = 1;
	return 0;
}

static int
fake_bridge_wireless_reader(void *opaque, const char *name, int *value)
{
	static const char * const keys[4] = {
		"rt_radio_x", "rt_mode_x", "wl_radio_x", "wl_mode_x"
	};
	struct bridge_wireless_reader_fixture *fixture =
		(struct bridge_wireless_reader_fixture *)opaque;
	int call_index, index;

	if (!fixture || !fixture->active || !name || !value)
		return EINVAL;
	call_index = fixture->calls++;
	if (call_index >= 4)
		return EOVERFLOW;
	fixture->seen_keys[call_index] = name;
	if (fixture->fail_key && strcmp(fixture->fail_key, name) == 0)
		return fixture->failure_status;
	for (index = 0; index < 4; ++index) {
		if (strcmp(keys[index], name) == 0) {
			*value = fixture->values[index];
			return 0;
		}
	}
	return EINVAL;
}

static int
fake_bridge_wireless_snapshot_end(void *opaque)
{
	struct bridge_wireless_reader_fixture *fixture =
		(struct bridge_wireless_reader_fixture *)opaque;

	if (!fixture || !fixture->active)
		return EINVAL;
	fixture->active = 0;
	fixture->end_calls++;
	return fixture->end_status;
}

static const rc_bridge_wireless_state_snapshot_ops_t
fake_bridge_wireless_snapshot_ops = {
	fake_bridge_wireless_snapshot_begin,
	fake_bridge_wireless_reader,
	fake_bridge_wireless_snapshot_end
};

static void
test_vlan_priority_snapshot_rejects_truncating_values(void)
{
	assert(rc_bridge_init_vlan_priority_status(0) == 0);
	assert(rc_bridge_init_vlan_priority_status(7) == 0);
	assert(rc_bridge_init_vlan_priority_status(-1) == EINVAL);
	assert(rc_bridge_init_vlan_priority_status(8) == EINVAL);
	assert(rc_bridge_init_vlan_priority_status(256) == EINVAL);
	assert(rc_bridge_init_vlan_priority_status(INT_MIN) == EINVAL);
	assert(rc_bridge_init_vlan_priority_status(INT_MAX) == EINVAL);
}

static void
test_switch_base_boolean_selectors_reject_nonbinary_values(void)
{
	assert(rc_bridge_init_boolean_selector_status(0) == 0);
	assert(rc_bridge_init_boolean_selector_status(1) == 0);
	assert(rc_bridge_init_boolean_selector_status(-1) == EINVAL);
	assert(rc_bridge_init_boolean_selector_status(2) == EINVAL);
	assert(rc_bridge_init_boolean_selector_status(256) == EINVAL);
	assert(rc_bridge_init_boolean_selector_status(INT_MIN) == EINVAL);
	assert(rc_bridge_init_boolean_selector_status(INT_MAX) == EINVAL);
}

static void
test_vlan_filter_selector_rejects_noncanonical_values(void)
{
	int enabled = -1;

	assert(rc_bridge_init_vlan_filter_value_status(0, "", &enabled) == 0);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "0", &enabled) == 0);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "1", &enabled) == 0);
	assert(enabled == 1);

	assert(rc_bridge_init_vlan_filter_value_status(0, "2", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "-1", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "01", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "true", &enabled) == EINVAL);
	assert(enabled == 0);

	assert(rc_bridge_init_vlan_filter_value_status(EACCES, NULL, &enabled) == EACCES);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, NULL, &enabled) == EIO);
	assert(enabled == 0);
	assert(rc_bridge_init_vlan_filter_value_status(0, "1", NULL) == EINVAL);
}

static void
test_bridge_wireless_selectors_are_snapshotted_before_startup(void)
{
	static const char * const expected_keys[4] = {
		"rt_radio_x", "rt_mode_x", "wl_radio_x", "wl_mode_x"
	};
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;
	int index;

	memset(&fixture, 0, sizeof(fixture));
	fixture.values[0] = 1;
	fixture.values[1] = 3;
	fixture.values[2] = 1;
	fixture.values[3] = 0;
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == 0);
	assert(fixture.begin_calls == 1 && fixture.end_calls == 1);
	assert(!fixture.active && fixture.calls == 4);
	for (index = 0; index < 4; ++index)
		assert(strcmp(fixture.seen_keys[index], expected_keys[index]) == 0);
	assert(state.rt_radio_on == 1 && state.rt_mode_x == 3);
	assert(state.wl_radio_on == 1 && state.wl_mode_x == 0);
}

static void
test_bridge_wireless_mode_selectors_reject_unknown_values(void)
{
	static const int invalid_modes[] = { -1, 5, INT_MIN, INT_MAX };
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;
	unsigned int i;

	for (i = 0; i < sizeof(invalid_modes) / sizeof(invalid_modes[0]); ++i) {
		memset(&fixture, 0, sizeof(fixture));
		fixture.values[0] = 1;
		fixture.values[1] = invalid_modes[i];
		fixture.values[2] = 1;
		fixture.values[3] = 3;
		memset(&state, 0x7f, sizeof(state));
		assert(rc_bridge_wireless_state_read(
			       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EINVAL);
		assert(fixture.calls == 2 && fixture.begin_calls == 1 &&
		       fixture.end_calls == 1 && !fixture.active);
		assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
		assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);

		memset(&fixture, 0, sizeof(fixture));
		fixture.values[0] = 1;
		fixture.values[1] = 3;
		fixture.values[2] = 1;
		fixture.values[3] = invalid_modes[i];
		memset(&state, 0x7f, sizeof(state));
		assert(rc_bridge_wireless_state_read(
			       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EINVAL);
		assert(fixture.calls == 4 && fixture.begin_calls == 1 &&
		       fixture.end_calls == 1 && !fixture.active);
		assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
		assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
	}
}


static void
test_bridge_wireless_radio_selectors_reject_nonbinary_values(void)
{
	static const int invalid_radios[] = { -1, 2, 256, INT_MIN, INT_MAX };
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;
	unsigned int i;

	for (i = 0; i < sizeof(invalid_radios) / sizeof(invalid_radios[0]); ++i) {
		/* Invalid 2.4GHz selector must stop before rt_mode_x is consumed. */
		memset(&fixture, 0, sizeof(fixture));
		fixture.values[0] = invalid_radios[i];
		fixture.values[1] = 3;
		fixture.values[2] = 1;
		fixture.values[3] = 3;
		fixture.end_status = EIO;
		memset(&state, 0x7f, sizeof(state));
		assert(rc_bridge_wireless_state_read(
			       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EINVAL);
		assert(fixture.calls == 1 && fixture.begin_calls == 1 &&
		       fixture.end_calls == 1 && !fixture.active);
		assert(strcmp(fixture.seen_keys[0], "rt_radio_x") == 0);
		assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
		assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);

		/* Invalid 5GHz selector must stop before wl_mode_x is consumed. */
		memset(&fixture, 0, sizeof(fixture));
		fixture.values[0] = 1;
		fixture.values[1] = 3;
		fixture.values[2] = invalid_radios[i];
		fixture.values[3] = 3;
		fixture.end_status = EIO;
		memset(&state, 0x7f, sizeof(state));
		assert(rc_bridge_wireless_state_read(
			       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EINVAL);
		assert(fixture.calls == 3 && fixture.begin_calls == 1 &&
		       fixture.end_calls == 1 && !fixture.active);
		assert(strcmp(fixture.seen_keys[2], "wl_radio_x") == 0);
		assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
		assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
	}

	/* The single-band MII path must validate rt_radio_x as well. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.values[0] = 2;
	memset(&state, 0x7f, sizeof(state));
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 0, 0, &state) == EINVAL);
	assert(fixture.calls == 1 && fixture.begin_calls == 1 &&
	       fixture.end_calls == 1 && !fixture.active);
	assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
}

static void
test_bridge_wireless_selector_failure_aborts_and_clears_snapshot(void)
{
	static const char * const failed_keys[4] = {
		"rt_radio_x", "rt_mode_x", "wl_radio_x", "wl_mode_x"
	};
	static const int failures[4] = { EACCES, EIO, ENODEV, EINVAL };
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;
	int index, status;

	for (index = 0; index < 4; ++index) {
		memset(&fixture, 0, sizeof(fixture));
		fixture.values[0] = 1;
		fixture.values[1] = 3;
		fixture.values[2] = 1;
		fixture.values[3] = 3;
		fixture.fail_key = failed_keys[index];
		fixture.failure_status = failures[index];
		memset(&state, 0x7f, sizeof(state));
		status = rc_bridge_wireless_state_read(
			&fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state);
		assert(status == failures[index]);
		assert(fixture.calls == index + 1);
		assert(fixture.begin_calls == 1 && fixture.end_calls == 1);
		assert(!fixture.active);
		assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
		assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
	}

	/* Missing/empty values map to zero through the checked reader. */
	memset(&fixture, 0, sizeof(fixture));
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == 0);
	assert(fixture.calls == 4 && fixture.begin_calls == 1 &&
	       fixture.end_calls == 1 && !fixture.active);
	assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);

	/* MII-only/single-band builds keep unused selectors out of the snapshot. */
	memset(&fixture, 0, sizeof(fixture));
	fixture.values[0] = 1;
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 0, 0, &state) == 0);
	assert(fixture.calls == 1 && fixture.begin_calls == 1 &&
	       fixture.end_calls == 1 && !fixture.active);
	assert(strcmp(fixture.seen_keys[0], "rt_radio_x") == 0);
	assert(state.rt_radio_on == 1 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 2, 0, &state) == EINVAL);
}

static void
test_bridge_wireless_snapshot_begin_failure_discards_state(void)
{
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;

	memset(&fixture, 0, sizeof(fixture));
	fixture.begin_status = EACCES;
	memset(&state, 0x7f, sizeof(state));
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EACCES);
	assert(fixture.begin_calls == 1 && fixture.calls == 0);
	assert(fixture.end_calls == 0 && !fixture.active);
	assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
}

static void
test_bridge_wireless_snapshot_close_failure_discards_state(void)
{
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;

	memset(&fixture, 0, sizeof(fixture));
	fixture.values[0] = 1;
	fixture.values[1] = 2;
	fixture.values[2] = 1;
	fixture.values[3] = 4;
	fixture.end_status = EIO;
	memset(&state, 0x7f, sizeof(state));
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EIO);
	assert(fixture.begin_calls == 1 && fixture.calls == 4);
	assert(fixture.end_calls == 1 && !fixture.active);
	assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
}

static void
test_bridge_wireless_snapshot_read_failure_preserves_error_over_close(void)
{
	struct bridge_wireless_reader_fixture fixture;
	rc_bridge_wireless_state_t state;

	memset(&fixture, 0, sizeof(fixture));
	fixture.fail_key = "rt_mode_x";
	fixture.failure_status = EACCES;
	fixture.end_status = EIO;
	assert(rc_bridge_wireless_state_read(
		       &fake_bridge_wireless_snapshot_ops, &fixture, 1, 1, &state) == EACCES);
	assert(fixture.begin_calls == 1 && fixture.calls == 2);
	assert(fixture.end_calls == 1 && !fixture.active);
	assert(state.rt_radio_on == 0 && state.rt_mode_x == 0);
	assert(state.wl_radio_on == 0 && state.wl_mode_x == 0);
}

static void
test_bridge_lan_hwaddr_cache_copy_is_stable(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_hwaddr[24];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_hwaddr", lan_hwaddr,
				       sizeof(lan_hwaddr)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "vlan_vid_cpu", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(fake.calls == 2);
	assert(strcmp(fake.cache, "next-nvram-value") == 0);
	assert(strcmp(lan_hwaddr, "02:11:22:33:44:55") == 0);
}

static void
test_bridge_lan_hwaddr_read_error_aborts_preflight(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_hwaddr[24] = "stale";

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = 0;
	fake.failure_status = EACCES;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_hwaddr", lan_hwaddr,
				       sizeof(lan_hwaddr)) == EACCES);
	assert(fake.calls == 1);
	assert(lan_hwaddr[0] == '\0');
}

static void
test_start_lan_nvram_snapshot_owns_all_values(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_ipaddr[16], lan_netmsk[16], lan_dname[256];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_ipaddr", lan_ipaddr,
				       sizeof(lan_ipaddr)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_netmask", lan_netmsk,
				       sizeof(lan_netmsk)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_domain", lan_dname,
				       sizeof(lan_dname)) == 0);
	assert(strcmp(lan_ipaddr, "192.0.2.10") == 0);
	assert(strcmp(lan_netmsk, "255.255.255.0") == 0);
	assert(strcmp(lan_dname, "router.example") == 0);
	assert(strcmp(fake.cache, "router.example") == 0);
	assert(fake.calls == 3);
}

static void
test_update_hosts_ap_nvram_snapshot_owns_all_values(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_ipaddr[16], lan_dname[256];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_ipaddr_t", lan_ipaddr,
				       sizeof(lan_ipaddr)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_domain_t", lan_dname,
				       sizeof(lan_dname)) == 0);
	assert(strcmp(lan_ipaddr, "192.0.2.10") == 0);
	assert(strcmp(lan_dname, "router.example") == 0);
	assert(fake.calls == 2);
}

static void
test_hostname_fallback_is_owned_across_cache_reuse(void)
{
	struct fake_bridge_nvram_cache fake;
	char host_name[256];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "computer_name", host_name,
				       sizeof(host_name)) == 0);
	assert(strchr(host_name, ' ') != NULL);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "productid", host_name,
				       sizeof(host_name)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "udpxy_enable_x", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(fake.calls == 3);
	assert(strcmp(fake.cache, "4022") == 0);
	assert(strcmp(host_name, "Padavan-Router") == 0);
}

static void
test_xupnpd_lan_address_is_owned_across_port_reads(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_addr[16];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_ipaddr_t", lan_addr,
				       sizeof(lan_addr)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "udpxy_enable_x", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "xupnpd_udpxy", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(fake.calls == 3);
	assert(strcmp(fake.cache, "1") == 0);
	assert(strcmp(lan_addr, "192.0.2.10") == 0);
}

static void
test_udpxy_launch_options_are_owned_across_reads(void)
{
	struct fake_bridge_nvram_cache fake;
	char udpxy_clients[16], udpxy_renew_period[16];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "udpxy_clients", udpxy_clients,
				       sizeof(udpxy_clients)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "udpxy_renew_period", udpxy_renew_period,
				       sizeof(udpxy_renew_period)) == 0);
	assert(strcmp(fake.cache, "30") == 0);
	assert(strcmp(udpxy_clients, "100") == 0);
	assert(strcmp(udpxy_renew_period, "30") == 0);
	assert(fake.calls == 2);
}

static void
test_manual_lan_gateway_snapshot_survives_dns_reads(void)
{
	struct fake_bridge_nvram_cache fake;
	char gateway_ip[16];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_gateway", gateway_ip,
				       sizeof(gateway_ip)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_dns1", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_dns2", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(strcmp(fake.cache, "1.1.1.1") == 0);
	assert(strcmp(gateway_ip, "192.0.2.1") == 0);
	assert(fake.calls == 3);
}

static void
test_router_hostname_domain_snapshot_survives_ipv6_reads(void)
{
	struct fake_bridge_nvram_cache fake;
	char lan_domain[256];

	memset(&fake, 0, sizeof(fake));
	fake.fail_at = -1;
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "lan_domain", lan_domain,
				       sizeof(lan_domain)) == 0);
	assert(rc_wan_nvram_copy_value(fake_bridge_nvram_get, &fake,
				       "ipv6_service", fake.cache,
				       sizeof(fake.cache)) == 0);
	assert(strcmp(fake.cache, "next-nvram-value") == 0);
	assert(strcmp(lan_domain, "router.example") == 0);
	assert(fake.calls == 2);
}

static void
test_empty_and_success_status(void)
{
	rc_bridge_init_status_t status;

	rc_bridge_init_status_reset(&status);
	assert(rc_bridge_init_result(&status) == 0);
	rc_bridge_init_record(&status, "base", 0);
	assert(status.failure_count == 0);
	assert(status.first_operation == NULL);
}

static void
test_first_failure_and_later_operations(void)
{
	rc_bridge_init_status_t status;

	rc_bridge_init_status_reset(&status);
	rc_bridge_init_record(&status, "VLAN rule", EIO);
	rc_bridge_init_record(&status, "VLAN rule", 0);
	rc_bridge_init_record(&status, "switch bridge mode", ENODEV);
	rc_bridge_init_record(&status, "bridge IFUP", -1);
	assert(rc_bridge_init_result(&status) == EIO);
	assert(status.failure_count == 3);
	assert(strcmp(status.first_operation, "VLAN rule") == 0);
}

static void
test_negative_first_status_is_preserved(void)
{
	rc_bridge_init_status_t status;

	rc_bridge_init_status_reset(&status);
	rc_bridge_init_record(&status, "MAC address", -1);
	rc_bridge_init_record(&status, "bridge", EIO);
	assert(rc_bridge_init_result(&status) == -1);
	assert(status.failure_count == 2);
}

static void
test_radio_setup_failures_are_recorded_without_stopping_later_operations(void)
{
	rc_bridge_init_status_t status;

	rc_bridge_init_status_reset(&status);
	rc_bridge_init_record(&status, "bring up 2.4GHz main interface", ENODEV);
	rc_bridge_init_record(&status, "bring up 5GHz main interface", EIO);
	rc_bridge_init_record(&status, "restore 5GHz main interface down", 0);
	assert(rc_bridge_init_result(&status) == ENODEV);
	assert(status.failure_count == 2);
	assert(strcmp(status.first_operation, "bring up 2.4GHz main interface") == 0);
}

static void
test_wireless_config_generation_failure_reaches_bridge_status(void)
{
	rc_bridge_init_status_t status;
	int operation_status;

	rc_bridge_init_status_reset(&status);
	operation_status = -1; /* gen_ralink_config_* failed to publish its file. */
	rc_bridge_init_record(&status,
		"prepare 2.4GHz wireless configuration", operation_status);

	/* init_bridge continues independent bridge setup after this failure. */
	operation_status = 0;
	rc_bridge_init_record(&status, "bring up LAN bridge", operation_status);
	assert(rc_bridge_init_result(&status) == -1);
	assert(status.failure_count == 1);
	assert(strcmp(status.first_operation,
		      "prepare 2.4GHz wireless configuration") == 0);
}

static void
test_reload_marker_write_failures_are_reported_and_aggregated(void)
{
	rc_bridge_init_status_t status;
	int operation_status;

	rc_bridge_init_status_reset(&status);
	/* nvram_set_int_temp() returns -1 with errno on open/ioctl/lock failure. */
	errno = ENOSPC;
	operation_status = rc_bridge_init_operation_status(-1, errno);
	rc_bridge_init_record(&status,
		"clear wireless service reload marker", operation_status);

	/* A later independent marker failure must not replace the first cause. */
	errno = EIO;
	operation_status = rc_bridge_init_operation_status(-1, errno);
	rc_bridge_init_record(&status,
		"clear router service reload marker", operation_status);

	assert(rc_bridge_init_result(&status) == ENOSPC);
	assert(status.first_status == ENOSPC);
	assert(status.failure_count == 2);
	assert(strcmp(status.first_operation,
		      "clear wireless service reload marker") == 0);
}

static void
test_wan_bridge_port_selection_fails_closed_on_mode_read_error(void)
{
	static const int enabled_modes[] = { 1, 2, 3, 4, 5, 6, 7 };
	unsigned int index;
	int uses_vlan = 1;

	assert(rc_bridge_init_wan_port_uses_vlan(EIO, 3, 0,
						 &uses_vlan) == EIO);
	assert(uses_vlan == 0);
	assert(rc_bridge_init_wan_port_uses_vlan(0, 0, 0,
						 &uses_vlan) == 0);
	assert(uses_vlan == 0);
	for (index = 0; index < sizeof(enabled_modes) / sizeof(enabled_modes[0]);
	     ++index) {
		assert(rc_bridge_init_wan_port_uses_vlan(
			       0, enabled_modes[index], 0, &uses_vlan) == 0);
		assert(uses_vlan == 1);
	}
	assert(rc_bridge_init_wan_port_uses_vlan(EIO, 3, 0, NULL) == EINVAL);
}

static void
test_startup_bridge_mode_snapshot_is_reused_once(void)
{
	rc_bridge_init_mode_snapshot_t snapshot;
	int bridge_mode = -1;
	int valid = -1;
	int uses_vlan = -1;

	rc_bridge_init_mode_snapshot_reset(&snapshot, 0);
	assert(rc_bridge_init_mode_snapshot_publish(&snapshot, 0, 3, 0) == 0);
	assert(rc_bridge_init_mode_snapshot_take(&snapshot, 0, 0,
						 &bridge_mode, &valid) == 0);
	assert(valid == 1 && bridge_mode == 3);
	assert(rc_bridge_init_wan_port_uses_vlan(0, bridge_mode, 0,
						 &uses_vlan) == 0);
	assert(uses_vlan == 1);

	/* The startup selector is consumed once; later calls must read afresh. */
	assert(rc_bridge_init_mode_snapshot_take(&snapshot, 0, 0,
						 &bridge_mode, &valid) == 0);
	assert(valid == 0 && bridge_mode == 0);

	assert(rc_bridge_init_mode_snapshot_publish(&snapshot, EACCES, 3, 0) == EACCES);
	assert(snapshot.valid == 0);
	assert(rc_bridge_init_mode_snapshot_take(&snapshot, 0, 0,
						 &bridge_mode, &valid) == 0);
	assert(valid == 0 && bridge_mode == 0);

	assert(rc_bridge_init_mode_snapshot_publish(&snapshot, 0, 8, 0) == EINVAL);
	assert(snapshot.valid == 0);
	assert(rc_bridge_init_mode_snapshot_publish(&snapshot, 0, 6, 0) == 0);
	assert(rc_bridge_init_mode_snapshot_take(&snapshot, 1, 0,
						 &bridge_mode, &valid) == 0);
	assert(valid == 0 && bridge_mode == 0);
	assert(rc_bridge_init_mode_snapshot_take(&snapshot, 2, 0,
						 &bridge_mode, &valid) == EINVAL);
	assert(snapshot.valid == 0);
}

static void
test_any_bridge_initialization_failure_requires_guest_ap_rollback(void)
{
	static const char * const failed_operations[] = {
		"switch VLAN setup",
		"create LAN bridge",
		"attach router LAN port",
		"bring up LAN bridge",
		"2.4GHz AP radio startup",
		"guest LAN isolation"
	};
	rc_bridge_init_status_t status;
	unsigned int index;

	for (index = 0; index < sizeof(failed_operations) / sizeof(failed_operations[0]);
	     ++index) {
		rc_bridge_init_status_reset(&status);
		assert(!rc_bridge_init_guest_ap_rollback_required(&status));
		rc_bridge_init_record(&status, failed_operations[index], EIO);
		assert(rc_bridge_init_guest_ap_rollback_required(&status));
	}
	assert(rc_bridge_init_guest_ap_rollback_required(NULL));
}

static void
test_bridge_add_idempotency_requires_confirmed_bridge(void)
{
	assert(rc_bridge_init_add_bridge_result(0, 0, -1) == 0);
	/* Existing bridge with no members or at least one member is valid. */
	assert(rc_bridge_init_add_bridge_result(-1, EEXIST, 1) == 0);
	assert(rc_bridge_init_add_bridge_result(-1, EEXIST, 0) == 0);
	/* A failed/unknown bridge inventory must not hide a failed add. */
	assert(rc_bridge_init_add_bridge_result(-1, EEXIST, -1) == -1);
	assert(rc_bridge_init_add_bridge_result(-1, EACCES, 1) == -1);
	assert(rc_bridge_init_add_bridge_result(EINVAL, EEXIST, 0) == EINVAL);
}

static int switch_action_count;
static int switch_action_types[16];
static int switch_action_values[16];
static int switch_action_results[16];
static int switch_rule_vids[16];
static int switch_rule_priorities[16];
static int switch_rule_tags[16];
static int switch_mode_isolation;

static void
reset_switch_actions(void)
{
	int index;

	switch_action_count = 0;
	switch_mode_isolation = -1;
	for (index = 0; index < 16; ++index) {
		switch_action_types[index] = -1;
		switch_action_values[index] = -1;
		switch_action_results[index] = 0;
		switch_rule_vids[index] = -1;
		switch_rule_priorities[index] = -1;
		switch_rule_tags[index] = -1;
	}
}

static int
record_switch_action(int action_type, int action_value)
{
	int index = switch_action_count++;

	assert(index < 16);
	switch_action_types[index] = action_type;
	switch_action_values[index] = action_value;
	return switch_action_results[index];
}

static int
fake_wan_phy_power(int power_on)
{
	return record_switch_action(1, power_on);
}

static int
fake_wan_phy_power_errno(int power_on)
{
	int status = record_switch_action(1, power_on);

	if (status == -1)
		errno = EACCES;
	return status;
}

static int
fake_all_phy_power(int power_on)
{
	return record_switch_action(4, power_on);
}

static int
fake_vlan_rule_set(unsigned int rule_id, int vid, int priority, int tagged)
{
	int status = record_switch_action(2, (int)rule_id);

	assert(rule_id < 16);
	switch_rule_vids[rule_id] = vid;
	switch_rule_priorities[rule_id] = priority;
	switch_rule_tags[rule_id] = tagged;
	return status;
}

static int
fake_bridge_mode_set(unsigned int bridge_mode, int isolated_mode)
{
	int status = record_switch_action(3, (int)bridge_mode);

	switch_mode_isolation = isolated_mode;
	return status;
}

static const rc_bridge_vlan_apply_ops_t fake_vlan_apply_ops = {
	fake_wan_phy_power, fake_vlan_rule_set, fake_bridge_mode_set
};

static const rc_bridge_vlan_apply_ops_t fake_vlan_errno_apply_ops = {
	fake_wan_phy_power_errno, fake_vlan_rule_set, fake_bridge_mode_set
};

static void
test_vlan_topology_rejects_invalid_rules_before_wan_quiesce(void)
{
	static const rc_bridge_vlan_rule_t invalid_rules[][2] = {
		{ { 10, 0, 1 }, { -1, 0, 1 } },
		{ { 10, 0, 1 }, { 4095, 0, 1 } },
		{ { 10, 0, 1 }, { 20, -1, 1 } },
		{ { 10, 0, 1 }, { 20, 8, 1 } },
		{ { 10, 0, 1 }, { 20, 0, -1 } },
		{ { 10, 0, 1 }, { 20, 0, 2 } }
	};
	unsigned int rule_case;

	for (rule_case = 0;
	     rule_case < sizeof(invalid_rules) / sizeof(invalid_rules[0]);
	     ++rule_case) {
		reset_switch_actions();
		assert(rc_bridge_vlan_topology_apply(
			       &fake_vlan_apply_ops, invalid_rules[rule_case],
			       2, 3, 1) == EINVAL);
		assert(switch_action_count == 0);
	}
}

static void
test_vlan_topology_quiesces_wan_before_ordered_rules_and_bridge_mode(void)
{
	const rc_bridge_vlan_rule_t rules[3] = {
		{ 10, 1, 1 }, { 20, 2, 0 }, { 30, 3, 1 }
	};
	int status;

	reset_switch_actions();
	status = rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, rules, 3, 4, 2);
	assert(status == 0);
	assert(switch_action_count == 5);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);
	assert(switch_action_types[1] == 2 && switch_action_values[1] == 0);
	assert(switch_action_types[2] == 2 && switch_action_values[2] == 1);
	assert(switch_action_types[3] == 2 && switch_action_values[3] == 2);
	assert(switch_action_types[4] == 3 && switch_action_values[4] == 4);
	assert(switch_rule_vids[1] == 20 && switch_rule_priorities[1] == 2 &&
	       switch_rule_tags[1] == 0);
	assert(switch_mode_isolation == 2);
}

static void
test_switch_callback_return_abis_are_normalized(void)
{
	const rc_bridge_vlan_rule_t rules[1] = { { 10, 0, 1 } };
	int quiesce_status;

	/* Legacy -1 results preserve errno captured at the callback boundary. */
	reset_switch_actions();
	switch_action_results[0] = -1;
	assert(rc_bridge_vlan_topology_apply(
		&fake_vlan_errno_apply_ops, rules, 1, 3, 1) == EACCES);
	assert(switch_action_count == 1);

	/* Linux-style negative errno is normalized with priority over errno. */
	reset_switch_actions();
	switch_action_results[1] = -EINVAL;
	errno = EACCES;
	assert(rc_bridge_vlan_topology_apply(
		&fake_vlan_apply_ops, rules, 1, 3, 1) == EINVAL);
	assert(switch_action_count == 2);

	/* PHY power callbacks share the same capture/normalization boundary. */
	reset_switch_actions();
	switch_action_results[0] = -EINVAL;
	quiesce_status = 0;
	assert(rc_bridge_init_switch_phy_reconcile(
		EIO, fake_wan_phy_power, fake_all_phy_power,
		&quiesce_status) == EINVAL);
	assert(quiesce_status == EINVAL);
	assert(switch_action_count == 1);

	reset_switch_actions();
	switch_action_results[0] = -EINVAL;
	assert(rc_bridge_vlan_topology_requiesce_wan(
		EIO, fake_wan_phy_power) == EINVAL);
	assert(switch_action_count == 1);

	reset_switch_actions();
	switch_action_results[0] = -EINVAL;
	assert(rc_bridge_vlan_topology_restore_wan(
		0, fake_wan_phy_power) == EINVAL);
	assert(switch_action_count == 1);
}

static void
test_vlan_topology_stops_when_wan_quiesce_fails(void)
{
	const rc_bridge_vlan_rule_t rules[2] = { { 10, 0, 1 }, { 20, 0, 1 } };

	reset_switch_actions();
	switch_action_results[0] = EACCES;
	assert(rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, rules, 2, 3, 1) == EACCES);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);
}

static void
test_vlan_topology_stops_at_first_failed_rule_without_bridge_transition(void)
{
	const rc_bridge_vlan_rule_t rules[3] = {
		{ 10, 0, 1 }, { 20, 1, 0 }, { 30, 2, 1 }
	};

	reset_switch_actions();
	switch_action_results[2] = EIO;
	assert(rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, rules, 3, 3, 1) == EIO);
	assert(switch_action_count == 3);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);
	assert(switch_action_types[1] == 2 && switch_action_values[1] == 0);
	assert(switch_action_types[2] == 2 && switch_action_values[2] == 1);
}

static void
test_vlan_topology_propagates_bridge_mode_failure(void)
{
	const rc_bridge_vlan_rule_t rules[1] = { { 10, 0, 1 } };

	reset_switch_actions();
	switch_action_results[2] = EBUSY;
	assert(rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, rules, 1, 5, 3) == EBUSY);
	assert(switch_action_count == 3);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);
	assert(switch_action_types[1] == 2 && switch_action_values[1] == 0);
	assert(switch_action_types[2] == 3 && switch_action_values[2] == 5);
	assert(switch_mode_isolation == 3);
}

static void
test_vlan_topology_rejects_incomplete_operations_before_side_effects(void)
{
	const rc_bridge_vlan_rule_t rules[1] = { { 10, 0, 1 } };
	rc_bridge_vlan_apply_ops_t incomplete = fake_vlan_apply_ops;

	reset_switch_actions();
	assert(rc_bridge_vlan_topology_apply(NULL, rules, 1, 1, 0) == EINVAL);
	assert(rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, NULL, 1, 1, 0) == EINVAL);
	assert(rc_bridge_vlan_topology_apply(&fake_vlan_apply_ops, rules, 0, 1, 0) == EINVAL);
	incomplete.power_wan = NULL;
	assert(rc_bridge_vlan_topology_apply(&incomplete, rules, 1, 1, 0) == EINVAL);
	incomplete = fake_vlan_apply_ops;
	incomplete.set_vlan_rule = NULL;
	assert(rc_bridge_vlan_topology_apply(&incomplete, rules, 1, 1, 0) == EINVAL);
	incomplete = fake_vlan_apply_ops;
	incomplete.set_bridge_mode = NULL;
	assert(rc_bridge_vlan_topology_apply(&incomplete, rules, 1, 1, 0) == EINVAL);
	assert(switch_action_count == 0);
}

static void
test_switch_phy_power_stays_quiesced_after_incomplete_setup(void)
{
	int quiesce_status;

	reset_switch_actions();
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(EIO, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == 0);
	assert(quiesce_status == 0);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);

	reset_switch_actions();
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(-1, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == 0);
	assert(quiesce_status == 0);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);

	reset_switch_actions();
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(0, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == 0);
	assert(quiesce_status == 0);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 4 && switch_action_values[0] == 1);

	/* A failed multi-port power-up must immediately re-quiesce WAN. */
	reset_switch_actions();
	switch_action_results[0] = EIO;
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(0, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == EIO);
	assert(quiesce_status == 0);
	assert(switch_action_count == 2);
	assert(switch_action_types[0] == 4 && switch_action_values[0] == 1);
	assert(switch_action_types[1] == 1 && switch_action_values[1] == 0);

	/* Keep the original power-up error and expose a failed cleanup separately. */
	reset_switch_actions();
	switch_action_results[0] = EIO;
	switch_action_results[1] = EPERM;
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(0, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == EIO);
	assert(quiesce_status == EPERM);
	assert(switch_action_count == 2);
	assert(switch_action_types[0] == 4 && switch_action_values[0] == 1);
	assert(switch_action_types[1] == 1 && switch_action_values[1] == 0);

	/* A failed initial quiesce is reported through both result channels. */
	reset_switch_actions();
	switch_action_results[0] = EACCES;
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(EIO, fake_wan_phy_power,
						   fake_all_phy_power,
						   &quiesce_status) == EACCES);
	assert(quiesce_status == EACCES);
	assert(switch_action_count == 1);

	/* Missing cleanup capability is observable after a failed power-up. */
	reset_switch_actions();
	switch_action_results[0] = EIO;
	quiesce_status = 0;
	assert(rc_bridge_init_switch_phy_reconcile(0, NULL, fake_all_phy_power,
						   &quiesce_status) == EIO);
	assert(quiesce_status == EINVAL);
	assert(switch_action_count == 1);

	reset_switch_actions();
	quiesce_status = -1;
	assert(rc_bridge_init_switch_phy_reconcile(0, fake_wan_phy_power, NULL,
						   &quiesce_status) == EINVAL);
	assert(quiesce_status == 0);
	assert(rc_bridge_init_switch_phy_reconcile(EIO, NULL, fake_all_phy_power,
						   &quiesce_status) == EINVAL);
	assert(quiesce_status == EINVAL);
	assert(switch_action_count == 0);
}

static void
test_wan_readiness_requires_confirmed_switch_isolation_and_phy(void)
{
	/* A failed or unverified VLAN configuration blocks WAN. */
	assert(rc_bridge_init_wan_readiness_status(EIO, 0) == EIO);
	assert(rc_bridge_init_wan_readiness_status(-1, 0) == -1);

	/*
	 * Base, storm-control or link setup can also fail after VLAN succeeds.
	 * Successful WAN-PHY quiesce must not turn that setup failure into READY.
	 */
	assert(rc_bridge_init_wan_readiness_status(ENXIO, 0) == ENXIO);

	/* PHY enable/quiesce failures independently block WAN. */
	assert(rc_bridge_init_wan_readiness_status(0, EIO) == EIO);
	assert(rc_bridge_init_wan_readiness_status(0, ETIMEDOUT) == ETIMEDOUT);

	/* The earliest switch-readiness error wins. */
	assert(rc_bridge_init_wan_readiness_status(EACCES, EIO) == EACCES);
	assert(rc_bridge_init_wan_readiness_status(-1, EIO) == -1);
	assert(rc_bridge_init_wan_readiness_status(0, 0) == 0);
}

static void
test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness(void)
{
	assert(rc_bridge_init_wan_readiness_accumulate(0, 0) == 0);
	assert(rc_bridge_init_wan_readiness_accumulate(0, EIO) == EIO);
	assert(rc_bridge_init_wan_readiness_accumulate(0, -1) == -1);
	assert(rc_bridge_init_wan_readiness_accumulate(EACCES, EIO) == EACCES);
	assert(rc_bridge_init_wan_readiness_accumulate(ETIMEDOUT, 0) == ETIMEDOUT);
}

static void
test_runtime_vlan_failure_retries_wan_quiesce(void)
{
	/* Successful setup needs no compensating power-off call. */
	reset_switch_actions();
	assert(rc_bridge_vlan_topology_requiesce_wan(0, fake_wan_phy_power) == 0);
	assert(switch_action_count == 0);

	/* A failed setup must retry power-off even if the first attempt failed. */
	reset_switch_actions();
	assert(rc_bridge_vlan_topology_requiesce_wan(EIO, fake_wan_phy_power) == 0);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);

	/* Preserve the retry error so the caller can report incomplete isolation. */
	reset_switch_actions();
	switch_action_results[0] = EBUSY;
	assert(rc_bridge_vlan_topology_requiesce_wan(EIO, fake_wan_phy_power) == EBUSY);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 0);

	reset_switch_actions();
	assert(rc_bridge_vlan_topology_requiesce_wan(EIO, NULL) == EINVAL);
	assert(switch_action_count == 0);
}

static void
test_runtime_vlan_restore_reenables_wan_only_after_success(void)
{
	reset_switch_actions();
	assert(rc_bridge_vlan_topology_restore_wan(0, fake_wan_phy_power) == 0);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 1);

	reset_switch_actions();
	assert(rc_bridge_vlan_topology_restore_wan(EIO, fake_wan_phy_power) == EIO);
	assert(switch_action_count == 0);

	reset_switch_actions();
	assert(rc_bridge_vlan_topology_restore_wan(0, NULL) == EINVAL);
	assert(switch_action_count == 0);

	reset_switch_actions();
	switch_action_results[0] = EIO;
	assert(rc_bridge_vlan_topology_restore_wan(0, fake_wan_phy_power) == EIO);
	assert(switch_action_count == 1);
	assert(switch_action_types[0] == 1 && switch_action_values[0] == 1);
}

static void
test_lan_interface_bound_services_require_confirmed_readiness(void)
{
	assert(rc_lan_interface_bound_services_start_allowed(0) == 1);
	assert(rc_lan_interface_bound_services_start_allowed(EIO) == 0);
	assert(rc_lan_interface_bound_services_start_allowed(EBUSY) == 0);
	assert(rc_lan_interface_bound_services_start_allowed(-1) == 0);
	assert(rc_lan_interface_bound_service_start_error(0) == 0);
	assert(rc_lan_interface_bound_service_start_error(EIO) == EIO);
	assert(rc_lan_interface_bound_service_start_error(EBUSY) == EBUSY);
	assert(rc_lan_interface_bound_service_start_error(-1) == EIO);
	assert(rc_lan_interface_bound_service_start_error(-EBUSY) == EIO);
}

static void
test_unconfirmed_wan_quiesce_blocks_lan_bridge(void)
{
	int bridge_setup_status;

	/*
	 * A switch-topology failure with successful WAN power-off still leaves
	 * the LAN bridge usable; only an unconfirmed power-off blocks it.
	 */
	bridge_setup_status = rc_bridge_init_setup_status_after_wan_quiesce(0, 0);
	assert(bridge_setup_status == 0);
	assert(rc_bridge_init_bridge_up_allowed(bridge_setup_status, 0));

	bridge_setup_status = rc_bridge_init_setup_status_after_wan_quiesce(0, EACCES);
	assert(bridge_setup_status == EACCES);
	assert(rc_bridge_init_bridge_up_block_status(bridge_setup_status, 0) == EACCES);
	assert(!rc_bridge_init_bridge_up_allowed(bridge_setup_status, 0));

	/* Preserve an earlier LAN setup failure, and normalize negative status at the gate. */
	assert(rc_bridge_init_setup_status_after_wan_quiesce(EBUSY, EACCES) == EBUSY);
	bridge_setup_status = rc_bridge_init_setup_status_after_wan_quiesce(0, -1);
	assert(bridge_setup_status == -1);
	assert(rc_bridge_init_bridge_up_block_status(bridge_setup_status, 0) == EIO);
}

static void
test_bridge_up_requires_core_setup_and_wait(void)
{
	assert(rc_bridge_init_bridge_up_allowed(0, 0) == 1);
	assert(rc_bridge_init_bridge_up_allowed(EIO, 0) == 0);
	assert(rc_bridge_init_bridge_up_allowed(EBUSY, 0) == 0);
	assert(rc_bridge_init_bridge_up_allowed(-1, 0) == 0);
	assert(rc_bridge_init_bridge_up_allowed(0, EINTR) == 0);
	assert(rc_bridge_init_bridge_up_allowed(0, EIO) == 0);
	assert(rc_bridge_init_bridge_up_allowed(EIO, EINTR) == 0);
	assert(rc_bridge_init_bridge_up_block_status(0, 0) == 0);
	assert(rc_bridge_init_bridge_up_block_status(EACCES, 0) == EACCES);
	assert(rc_bridge_init_bridge_up_block_status(0, ETIMEDOUT) == ETIMEDOUT);
	assert(rc_bridge_init_bridge_up_block_status(-1, 0) == EIO);
	assert(rc_bridge_init_bridge_up_block_status(0, -1) == EIO);
	assert(rc_lan_interface_failure_status(0, EIO) == 0);
	assert(rc_lan_interface_failure_status(EBUSY, 0) == EBUSY);
	assert(rc_lan_interface_failure_status(-1, EINTR) == EINTR);
	assert(rc_lan_interface_failure_status(-1, 0) == EIO);
	assert(rc_lan_interface_failure_status(-1, -1) == EIO);
	assert(rc_lan_interface_status_after_client_stop(0, 0) == EIO);
	assert(rc_lan_interface_status_after_client_stop(0, EBUSY) == 0);
	assert(rc_lan_interface_status_after_client_stop(EACCES, EBUSY) == EACCES);
}

static void
test_guest_rollback_failure_blocks_bridge_up(void)
{
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(0, 0, 0) == 0);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(0, 0, EBUSY) == EBUSY);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(0, 0, -EACCES) == EIO);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(ENODEV, EINTR, EBUSY) == ENODEV);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(0, ETIMEDOUT, EBUSY) == ETIMEDOUT);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(-1, 0, 0) == EIO);
}


static void
test_required_inic_module_failure_blocks_bridge_up(void)
{
	int bridge_setup_status = 0;
	int module_status = ENODEV;

	/* The iNIC MII module is explicitly required on USE_RT3352_MII boards. */
	bridge_setup_status = rc_first_service_start_status(
		bridge_setup_status, module_status);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(
		bridge_setup_status, 0, 0) == ENODEV);

	/* A successful module load must leave the ordinary bridge gate open. */
	bridge_setup_status = rc_first_service_start_status(0, 0);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(
		bridge_setup_status, 0, 0) == 0);
}

static void
test_inic_isolation_reset_requires_checked_mlme_state(void)
{
	static const int invalid_radio_states[] = { -1, 2, 256, INT_MIN, INT_MAX };
	int required = 1;
	unsigned int i;

	/* A successful flags query may report either up or down regardless of stale errno. */
	assert(rc_bridge_init_inic_interface_probe_status(0, EIO) == 0);
	assert(rc_bridge_init_inic_interface_probe_status(1, EACCES) == 0);

	/* ENODEV/ENXIO mean the optional iNIC is absent, not unknown. */
	assert(rc_bridge_init_inic_interface_probe_status(-1, ENODEV) == 0);
	assert(rc_bridge_init_inic_interface_probe_status(-1, ENXIO) == 0);

	/* Other probe failures must not be collapsed into an interface-down result. */
	assert(rc_bridge_init_inic_interface_probe_status(-1, EACCES) == EACCES);
	assert(rc_bridge_init_inic_interface_probe_status(-1, EPERM) == EPERM);
	assert(rc_bridge_init_inic_interface_probe_status(-1, EIO) == EIO);
	assert(rc_bridge_init_inic_interface_probe_status(-1, 0) == EIO);
	assert(rc_bridge_init_inic_interface_probe_status(-1, -1) == EIO);


	/* An absent/down iNIC interface needs no isolation reset or NVRAM read. */
	assert(rc_bridge_init_inic_isolation_reset_required(
		0, EIO, 0, &required) == 0);
	assert(required == 0);

	/* A confirmed active interface follows the checked MLME radio value. */
	assert(rc_bridge_init_inic_isolation_reset_required(
		1, 0, 1, &required) == 0);
	assert(required == 1);
	assert(rc_bridge_init_inic_isolation_reset_required(
		1, 0, 0, &required) == 0);
	assert(required == 0);

	/* Corrupt non-binary MLME values must not clear iNIC switch isolation. */
	for (i = 0; i < sizeof(invalid_radio_states) / sizeof(invalid_radio_states[0]); ++i) {
		required = 1;
		assert(rc_bridge_init_inic_isolation_reset_required(
			1, 0, invalid_radio_states[i], &required) == EINVAL);
		assert(required == 0);
	}

	/* Unknown MLME state never silently means radio-off. */
	assert(rc_bridge_init_inic_isolation_reset_required(
		1, EIO, 0, &required) == EIO);
	assert(required == 0);
	assert(rc_bridge_init_inic_isolation_reset_required(
		1, ENODEV, 1, &required) == ENODEV);
	assert(required == 0);

	assert(rc_bridge_init_inic_isolation_reset_required(
		2, 0, 1, &required) == EINVAL);
	assert(rc_bridge_init_inic_isolation_reset_required(
		1, 0, 1, NULL) == EINVAL);

	/* A required hardware reset cannot be converted into a successful VLAN restart. */
	assert(rc_bridge_init_inic_isolation_reset_status(0, EOPNOTSUPP) == 0);
	assert(rc_bridge_init_inic_isolation_reset_status(1, 0) == 0);
	assert(rc_bridge_init_inic_isolation_reset_status(1, EOPNOTSUPP) == EOPNOTSUPP);
	assert(rc_bridge_init_inic_isolation_reset_status(1, EIO) == EIO);
	assert(rc_bridge_init_inic_isolation_reset_status(1, -1) == EIO);
	assert(rc_bridge_init_inic_isolation_reset_status(2, EIO) == EINVAL);
}

static void
test_temporary_radio_shutdown_failure_blocks_bridge_up(void)
{
	int radio_quiesce_status;

	/* Successful shutdown ignores stale errno. */
	assert(rc_bridge_init_radio_quiesce_status(0, 0, EIO) == 0);
	assert(rc_bridge_init_radio_quiesce_status(0, ENODEV, 0) == ENODEV);
	assert(rc_bridge_init_radio_quiesce_status(0, -1, EINTR) == EINTR);
	assert(rc_bridge_init_radio_quiesce_status(0, -1, 0) == EIO);

	/* Keep the first earlier failure when another band also fails to quiesce. */
	assert(rc_bridge_init_radio_quiesce_status(EACCES, -1, EBUSY) == EACCES);

	radio_quiesce_status = rc_bridge_init_radio_quiesce_status(0, -1, EIO);
	assert(rc_bridge_init_bridge_up_block_status_after_guest_rollback(
		radio_quiesce_status, 0, 0) == EIO);
}

static void
test_radio_config_restore_requires_settle_and_interface_shutdown(void)
{
	assert(rc_bridge_init_radio_config_restore_allowed(0, 0) == 1);
	assert(rc_bridge_init_radio_config_restore_allowed(EINTR, 0) == 0);
	assert(rc_bridge_init_radio_config_restore_allowed(EIO, 0) == 0);
	assert(rc_bridge_init_radio_config_restore_allowed(-1, 0) == 0);
	assert(rc_bridge_init_radio_config_restore_allowed(0, EIO) == 0);
	assert(rc_bridge_init_radio_config_restore_allowed(0, -1) == 0);
	assert(rc_bridge_init_radio_config_restore_allowed(EINTR, EIO) == 0);
}

static void
test_bridge_settle_wait_status_is_fail_closed(void)
{
	rc_bridge_init_status_t status;

	/* A completed interval succeeds even when errno is stale. */
	errno = EINTR;
	assert(rc_bridge_init_wait_status(0, errno) == 0);
	assert(rc_bridge_init_wait_status(0, 0) == 0);

	/* Interrupted and errno-less failures become stable positive statuses. */
	assert(rc_bridge_init_wait_status(-1, EINTR) == EINTR);
	assert(rc_bridge_init_wait_status(-1, EACCES) == EACCES);
	assert(rc_bridge_init_wait_status(-1, 0) == EIO);
	assert(rc_bridge_init_wait_status(-1, -1) == EIO);

	/* The wait failure reaches the existing bridge startup failure result. */
	rc_bridge_init_status_reset(&status);
	rc_bridge_init_record(&status, "wait for wireless AP startup",
			      rc_bridge_init_wait_status(-1, EINTR));
	assert(status.first_status == EINTR);
	assert(status.failure_count == 1);
	assert(rc_bridge_init_result(&status) == EINTR);
}

static void
test_legacy_bridge_operation_errno_is_normalized_before_recording(void)
{
	rc_bridge_init_status_t status;
	int operation_status;

	assert(rc_bridge_init_operation_status(0, EACCES) == 0);
	assert(rc_bridge_init_operation_status(EBUSY, EACCES) == EBUSY);
	assert(rc_bridge_init_operation_status(-1, EACCES) == EACCES);
	assert(rc_bridge_init_operation_status(-1, 0) == EIO);
	assert(rc_bridge_init_operation_status(-EINVAL, EACCES) == EINVAL);
	/* Invalid negative status values must not overflow during normalization. */
	assert(rc_bridge_init_operation_status(INT_MIN, EACCES) == EIO);

	/* The normalized errno survives later diagnostics in the first-error record. */
	rc_bridge_init_status_reset(&status);
	operation_status = rc_bridge_init_operation_status(-1, ENETDOWN);
	rc_bridge_init_record(&status, "bring up bridge interface", operation_status);
	errno = EBADF;
	assert(status.first_status == ENETDOWN);
	assert(rc_bridge_init_result(&status) == ENETDOWN);
}

static void
test_guest_isolation_aggregate_errno_is_preserved(void)
{
	assert(rc_bridge_init_guest_isolation_status(0, EACCES) == 0);
	assert(rc_bridge_init_guest_isolation_status(-EIO, EACCES) == EACCES);
	assert(rc_bridge_init_guest_isolation_status(-EIO, 0) == EIO);
	assert(rc_bridge_init_guest_isolation_status(ENODEV, EACCES) == ENODEV);
	assert(rc_bridge_init_guest_isolation_status(-EINVAL, EACCES) == EINVAL);
	assert(rc_bridge_init_guest_isolation_status(INT_MIN, EACCES) == EIO);
}


static void
test_switch_vlan_snapshot_requires_router_mode(void)
{
	int snapshot_ap_mode = -1;

	assert(rc_ap_mode_read_status(1, 0, "IP_Bridged",
				      &snapshot_ap_mode) == 0);
	assert(snapshot_ap_mode == 1);
	assert(rc_ap_mode_snapshot_matches(0, snapshot_ap_mode) == EAGAIN);

	assert(rc_ap_mode_read_status(1, 0, "IP_Routed",
				      &snapshot_ap_mode) == 0);
	assert(snapshot_ap_mode == 0);
	assert(rc_ap_mode_snapshot_matches(0, snapshot_ap_mode) == 0);
}

static void
test_bridge_multicast_snapshot_rejects_stale_ap_router_mode(void)
{
	int snapshot_ap_mode = -1;

	assert(rc_ap_mode_read_status(1, 0, "IP_Bridged",
				      &snapshot_ap_mode) == 0);
	assert(snapshot_ap_mode == 1);
	assert(rc_ap_mode_snapshot_matches(0, snapshot_ap_mode) == EAGAIN);
	assert(rc_ap_mode_snapshot_matches(1, snapshot_ap_mode) == 0);

	assert(rc_ap_mode_read_status(1, 0, "IP_Routed",
				      &snapshot_ap_mode) == 0);
	assert(snapshot_ap_mode == 0);
	assert(rc_ap_mode_snapshot_matches(1, snapshot_ap_mode) == EAGAIN);
	assert(rc_ap_mode_snapshot_matches(0, snapshot_ap_mode) == 0);

	/* A missing route selector preserves the legacy router-mode default. */
	assert(rc_ap_mode_read_status(0, 0, NULL,
				      &snapshot_ap_mode) == 0);
	assert(snapshot_ap_mode == 0);
	assert(rc_ap_mode_read_status(-1, EACCES, NULL,
				      &snapshot_ap_mode) == EACCES);
	assert(snapshot_ap_mode == 0);
}

int
main(void)
{
	test_vlan_priority_snapshot_rejects_truncating_values();
	test_switch_base_boolean_selectors_reject_nonbinary_values();
	test_vlan_filter_selector_rejects_noncanonical_values();
	test_bridge_wireless_selectors_are_snapshotted_before_startup();
	test_bridge_wireless_mode_selectors_reject_unknown_values();
	test_bridge_wireless_radio_selectors_reject_nonbinary_values();
	test_bridge_wireless_selector_failure_aborts_and_clears_snapshot();
	test_bridge_wireless_snapshot_begin_failure_discards_state();
	test_bridge_wireless_snapshot_close_failure_discards_state();
	test_bridge_wireless_snapshot_read_failure_preserves_error_over_close();
	test_manual_lan_gateway_snapshot_survives_dns_reads();
	test_router_hostname_domain_snapshot_survives_ipv6_reads();
	test_udpxy_launch_options_are_owned_across_reads();
	test_hostname_fallback_is_owned_across_cache_reuse();
	test_xupnpd_lan_address_is_owned_across_port_reads();
	test_stop_lan_ap_gateway_snapshot_survives_cache_reuse();
	test_stop_lan_router_address_read_failure_is_preserved();
	test_bridge_lan_hwaddr_cache_copy_is_stable();
	test_start_lan_nvram_snapshot_owns_all_values();
	test_update_hosts_ap_nvram_snapshot_owns_all_values();
	test_bridge_lan_hwaddr_read_error_aborts_preflight();
	test_empty_and_success_status();
	test_first_failure_and_later_operations();
	test_negative_first_status_is_preserved();
	test_radio_setup_failures_are_recorded_without_stopping_later_operations();
	test_wireless_config_generation_failure_reaches_bridge_status();
	test_reload_marker_write_failures_are_reported_and_aggregated();
	test_wan_bridge_port_selection_fails_closed_on_mode_read_error();
	test_startup_bridge_mode_snapshot_is_reused_once();
	test_switch_vlan_snapshot_requires_router_mode();
	test_bridge_multicast_snapshot_rejects_stale_ap_router_mode();
	test_any_bridge_initialization_failure_requires_guest_ap_rollback();
	test_bridge_add_idempotency_requires_confirmed_bridge();
	test_vlan_topology_rejects_invalid_rules_before_wan_quiesce();
	test_vlan_topology_quiesces_wan_before_ordered_rules_and_bridge_mode();
	test_switch_callback_return_abis_are_normalized();
	test_vlan_topology_stops_when_wan_quiesce_fails();
	test_vlan_topology_stops_at_first_failed_rule_without_bridge_transition();
	test_vlan_topology_propagates_bridge_mode_failure();
	test_vlan_topology_rejects_incomplete_operations_before_side_effects();
	test_switch_phy_power_stays_quiesced_after_incomplete_setup();
	test_wan_readiness_requires_confirmed_switch_isolation_and_phy();
	test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness();
	test_runtime_vlan_failure_retries_wan_quiesce();
	test_runtime_vlan_restore_reenables_wan_only_after_success();
	test_temporary_radio_shutdown_failure_blocks_bridge_up();
	test_radio_config_restore_requires_settle_and_interface_shutdown();
	test_bridge_settle_wait_status_is_fail_closed();
	test_legacy_bridge_operation_errno_is_normalized_before_recording();
	test_guest_isolation_aggregate_errno_is_preserved();
	test_lan_interface_bound_services_require_confirmed_readiness();
	test_unconfirmed_wan_quiesce_blocks_lan_bridge();
	test_bridge_up_requires_core_setup_and_wait();
	test_guest_rollback_failure_blocks_bridge_up();
	test_required_inic_module_failure_blocks_bridge_up();
	test_inic_isolation_reset_requires_checked_mlme_state();
	puts("RC bridge/VLAN fail-closed topology policy: PASS");
	return 0;
}
