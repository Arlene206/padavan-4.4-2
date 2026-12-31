#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan_viptv_static_policy.h"
#include "service_start_status.h"

struct fake_start {
	int address_status;
	int address_errno;
	int publish_status;
	int publish_errno;
	int clear_address_status;
	int clear_address_errno;
	int route_status;
	int route_errno;
	int multicast_status;
	int multicast_errno;
	char events[16];
	int snapshot_published;
	int address_cleared;
	int multicast_started;
};

static void
record_event(struct fake_start *fake, char event)
{
	size_t length = strlen(fake->events);

	assert(length + 1 < sizeof(fake->events));
	fake->events[length] = event;
	fake->events[length + 1] = '\0';
}

static void
init_fake(struct fake_start *fake)
{
	memset(fake, 0, sizeof(*fake));
}

static int
fake_configure_address(void *opaque)
{
	struct fake_start *fake = (struct fake_start *)opaque;

	record_event(fake, 'A');
	errno = fake->address_errno;
	return fake->address_status;
}

static int
fake_publish_snapshot(void *opaque)
{
	struct fake_start *fake = (struct fake_start *)opaque;

	record_event(fake, 'P');
	errno = fake->publish_errno;
	if (fake->publish_status == 0)
		fake->snapshot_published = 1;
	return fake->publish_status;
}

static int
fake_clear_address(void *opaque)
{
	struct fake_start *fake = (struct fake_start *)opaque;

	fake->address_cleared = 1;
	record_event(fake, 'C');
	errno = fake->clear_address_errno;
	return fake->clear_address_status;
}

static int
fake_add_default_route(void *opaque)
{
	struct fake_start *fake = (struct fake_start *)opaque;

	record_event(fake, 'R');
	errno = fake->route_errno;
	return fake->route_status;
}

static int
fake_start_multicast(void *opaque)
{
	struct fake_start *fake = (struct fake_start *)opaque;

	fake->multicast_started = 1;
	record_event(fake, 'M');
	errno = fake->multicast_errno;
	return fake->multicast_status;
}

static const struct wan_viptv_static_ops fake_ops = {
	fake_configure_address,
	fake_publish_snapshot,
	fake_clear_address,
	fake_add_default_route,
	fake_start_multicast
};

struct fake_viptv_config_generation {
	const char *mode, *address, *netmask, *gateway, *hardware_address;
};
struct fake_viptv_config_nvram {
	struct fake_viptv_config_generation generations[2];
	int generation, captured_generation, mutate_after_first_read;
	int begin_status, end_status, fail_get_at, fail_get_status;
	int invalid_presence_at;
	unsigned int begin_calls, end_calls, get_calls;
	int active;
	char names[8][32];
};
static int fake_viptv_config_begin(void *opaque)
{
	struct fake_viptv_config_nvram *fake = opaque;
	fake->begin_calls++;
	if (fake->begin_status) return fake->begin_status;
	assert(!fake->active);
	fake->active = 1;
	fake->captured_generation = fake->generation;
	return 0;
}
static int fake_viptv_config_get(void *opaque, const char *name, char *value,
				 size_t value_size, int *present)
{
	struct fake_viptv_config_nvram *fake = opaque;
	const struct fake_viptv_config_generation *g;
	const char *stored = NULL;
	unsigned int index = fake->get_calls++;
	assert(fake->active && index < 8 && value && value_size && present);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
	value[0] = '\0';
	*present = 0;
	if ((int)index == fake->fail_get_at)
		return fake->fail_get_status ? fake->fail_get_status : EIO;
	if ((int)index == fake->invalid_presence_at) {
		*present = 2;
		return 0;
	}
	g = &fake->generations[fake->captured_generation];
	if (!strcmp(name, "viptv_mode")) stored = g->mode;
	else if (!strcmp(name, "viptv_ipaddr")) stored = g->address;
	else if (!strcmp(name, "viptv_netmask")) stored = g->netmask;
	else if (!strcmp(name, "viptv_gateway")) stored = g->gateway;
	else if (!strcmp(name, "wan_hwaddr")) stored = g->hardware_address;
	else return ENOENT;
	*present = stored != NULL;
	if (stored) {
		if (strlen(stored) >= value_size) return ENAMETOOLONG;
		snprintf(value, value_size, "%s", stored);
	}
	if (fake->mutate_after_first_read && index == 0) fake->generation = 1;
	return 0;
}
static int fake_viptv_config_end(void *opaque)
{
	struct fake_viptv_config_nvram *fake = opaque;
	assert(fake->active);
	fake->active = 0;
	fake->end_calls++;
	return fake->end_status;
}
static void init_fake_viptv_config(struct fake_viptv_config_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_get_at = -1;
	fake->invalid_presence_at = -1;
	fake->generations[0].mode = "2";
	fake->generations[0].address = "192.168.10.2";
	fake->generations[0].netmask = "255.255.255.0";
	fake->generations[0].gateway = "192.168.10.1";
	fake->generations[0].hardware_address = "00:11:22:33:44:55";
	fake->generations[1].mode = "1";
	fake->generations[1].address = "10.0.0.2";
	fake->generations[1].netmask = "255.0.0.0";
	fake->generations[1].gateway = "10.0.0.1";
	fake->generations[1].hardware_address = "66:77:88:99:aa:bb";
}
static int read_fake_viptv_config(struct fake_viptv_config_nvram *fake,
				  struct wan_viptv_config_snapshot *snapshot)
{
	return wan_viptv_config_snapshot_read(fake_viptv_config_begin,
		fake_viptv_config_get, fake_viptv_config_end, fake, snapshot);
}
static void test_viptv_static_tuple_and_mac_share_one_generation(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	fake.mutate_after_first_read = 1;
	assert(read_fake_viptv_config(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.get_calls == 5);
	assert(!strcmp(fake.names[0], "viptv_mode"));
	assert(!strcmp(fake.names[1], "viptv_ipaddr"));
	assert(!strcmp(fake.names[2], "viptv_netmask"));
	assert(!strcmp(fake.names[3], "viptv_gateway"));
	assert(!strcmp(fake.names[4], "wan_hwaddr"));
	assert(fake.generation == 1 && snapshot.mode == 2);
	assert(!strcmp(snapshot.address, "192.168.10.2"));
	assert(!strcmp(snapshot.netmask, "255.255.255.0"));
	assert(!strcmp(snapshot.gateway, "192.168.10.1"));
	assert(!strcmp(snapshot.hardware_address, "00:11:22:33:44:55"));
}
static void test_viptv_dynamic_mode_skips_unused_static_address_values(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	fake.generations[0].mode = "1";
	fake.generations[0].address = NULL;
	fake.generations[0].netmask = NULL;
	fake.generations[0].gateway = NULL;
	assert(read_fake_viptv_config(&fake, &snapshot) == 0);
	assert(fake.get_calls == 2 && fake.end_calls == 1 && !fake.active);
	assert(!strcmp(fake.names[0], "viptv_mode"));
	assert(!strcmp(fake.names[1], "wan_hwaddr"));
	assert(snapshot.mode == 1 && snapshot.address[0] == '\0' &&
	       snapshot.netmask[0] == '\0' && snapshot.gateway[0] == '\0');
	assert(!strcmp(snapshot.hardware_address, "00:11:22:33:44:55"));
}
static void
test_viptv_config_snapshot_rejects_out_of_range_modes(void)
{
	static const char *const invalid_modes[] = { "-1", "3" };
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	unsigned int i;

	for (i = 0; i < sizeof(invalid_modes) / sizeof(invalid_modes[0]); ++i) {
		init_fake_viptv_config(&fake);
		fake.generations[0].mode = invalid_modes[i];
		memset(&snapshot, 0x7f, sizeof(snapshot));
		assert(read_fake_viptv_config(&fake, &snapshot) == EINVAL);
		assert(fake.get_calls == 1 && fake.end_calls == 1 && !fake.active);
		assert(snapshot.mode == 0 && snapshot.address[0] == '\0' &&
		       snapshot.netmask[0] == '\0' && snapshot.gateway[0] == '\0' &&
		       snapshot.hardware_address[0] == '\0');
	}
}
static void test_viptv_gateway_read_failure_closes_transaction_and_discards_snapshot(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.fail_get_at = 3;
	fake.fail_get_status = EACCES;
	assert(read_fake_viptv_config(&fake, &snapshot) == EACCES);
	assert(fake.get_calls == 4 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.mode == 0 && snapshot.address[0] == '\0' &&
	       snapshot.netmask[0] == '\0' && snapshot.gateway[0] == '\0' &&
	       snapshot.hardware_address[0] == '\0');
}
static void test_viptv_snapshot_end_failure_discards_values(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	memset(&snapshot, 0x7f, sizeof(snapshot));
	fake.end_status = EIO;
	assert(read_fake_viptv_config(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.mode == 0 && snapshot.address[0] == '\0' &&
	       snapshot.netmask[0] == '\0' && snapshot.gateway[0] == '\0' &&
	       snapshot.hardware_address[0] == '\0');
}
static void test_viptv_transaction_begin_failure_skips_reads_and_end(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	fake.begin_status = EBUSY;
	assert(read_fake_viptv_config(&fake, &snapshot) == EBUSY);
	assert(fake.get_calls == 0 && fake.end_calls == 0 && !fake.active);
}
static void test_viptv_snapshot_rejects_invalid_presence_and_arguments(void)
{
	struct fake_viptv_config_nvram fake;
	struct wan_viptv_config_snapshot snapshot;
	init_fake_viptv_config(&fake);
	fake.invalid_presence_at = 0;
	assert(read_fake_viptv_config(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(wan_viptv_config_snapshot_read(NULL, fake_viptv_config_get,
		fake_viptv_config_end, &fake, &snapshot) == EINVAL);
	assert(wan_viptv_config_snapshot_read(fake_viptv_config_begin,
		fake_viptv_config_get, fake_viptv_config_end, &fake, NULL) == EINVAL);
	assert(fake.begin_calls == 1 && fake.get_calls == 1);
}

static void
test_viptv_static_ipv4_inputs_are_canonical_and_gateway_optional(void)
{
	assert(wan_viptv_static_address_is_valid("192.168.1.2", "255.255.255.0"));
	assert(wan_viptv_static_address_is_valid("10.0.0.2", "255.255.255.0"));
	assert(wan_viptv_static_address_is_valid("169.254.1.2", "255.255.0.0"));
	assert(!wan_viptv_static_address_is_valid("192.168.1", "255.255.255.0"));
	assert(!wan_viptv_static_address_is_valid("0x7f000001", "255.255.255.0"));
	assert(!wan_viptv_static_address_is_valid("127.0.0.1", "255.255.255.0"));
	assert(!wan_viptv_static_address_is_valid("224.0.0.1", "255.255.255.0"));
	assert(!wan_viptv_static_address_is_valid("192.168.1.2", "255.255.255"));

	assert(wan_viptv_static_gateway_is_valid_or_empty(NULL));
	assert(wan_viptv_static_gateway_is_valid_or_empty(""));
	assert(wan_viptv_static_gateway_is_valid_or_empty("0.0.0.0"));
	assert(wan_viptv_static_gateway_is_valid_or_empty("192.168.1.1"));
	assert(wan_viptv_static_gateway_is_valid_or_empty("169.254.1.1"));
	assert(!wan_viptv_static_gateway_is_valid_or_empty("127.1"));
	assert(!wan_viptv_static_gateway_is_valid_or_empty("0x7f000001"));
	assert(!wan_viptv_static_gateway_is_valid_or_empty("010.0.0.1"));
	assert(!wan_viptv_static_gateway_is_valid_or_empty("224.0.0.1"));
	assert(!wan_viptv_static_gateway_is_valid_or_empty("240.0.0.1"));

	assert(!wan_viptv_static_gateway_is_present(NULL));
	assert(!wan_viptv_static_gateway_is_present(""));
	assert(!wan_viptv_static_gateway_is_present("0.0.0.0"));
	assert(wan_viptv_static_gateway_is_present("192.168.1.1"));
	assert(!wan_viptv_static_gateway_is_present("127.1"));
}

static void
test_address_failure_does_not_publish_or_start_services(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.address_status = EIO;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == EIO);
	assert(strcmp(fake.events, "A") == 0);
	assert(!fake.snapshot_published);
	assert(!fake.address_cleared);
	assert(!fake.multicast_started);
}

static void
test_snapshot_failure_clears_address_and_skips_routes_and_multicast(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.publish_status = ENOSPC;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == ENOSPC);
	assert(strcmp(fake.events, "APC") == 0);
	assert(fake.address_cleared);
	assert(!fake.snapshot_published);
	assert(!fake.multicast_started);
}

static void
test_snapshot_failure_preserves_primary_error_when_address_clear_fails(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.publish_status = ENOSPC;
	fake.clear_address_status = EIO;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == ENOSPC);
	assert(strcmp(fake.events, "APC") == 0);
	assert(fake.address_cleared);
	assert(!fake.multicast_started);
}

static void
test_successful_start_orders_snapshot_before_route_and_multicast(void)
{
	struct fake_start fake;

	init_fake(&fake);
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == 0);
	assert(strcmp(fake.events, "APRM") == 0);
	assert(fake.snapshot_published);
	assert(!fake.address_cleared);
	assert(fake.multicast_started);
}

static void
test_route_failure_is_reported_after_recovery_state_publication(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.route_status = EIO;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == EIO);
	assert(strcmp(fake.events, "APRM") == 0);
	assert(fake.snapshot_published);
	assert(fake.multicast_started);
}

static void
test_multicast_failure_is_returned_without_gateway(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.multicast_status = EBUSY;
	assert(wan_viptv_static_start(0, &fake_ops, &fake) == EBUSY);
	assert(strcmp(fake.events, "APM") == 0);
	assert(fake.multicast_started);
}

static void
test_first_route_error_is_preserved_when_multicast_also_fails(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.route_status = EIO;
	fake.multicast_status = EPERM;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == EIO);
	assert(strcmp(fake.events, "APRM") == 0);
	assert(fake.multicast_started);
}

static void
test_first_route_errno_survives_multicast_failure(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.route_status = -1;
	fake.route_errno = ENETUNREACH;
	fake.multicast_status = -1;
	fake.multicast_errno = EIO;
	errno = 0;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == -1);
	assert(strcmp(fake.events, "APRM") == 0);
	assert(fake.multicast_started);
	assert(errno == ENETUNREACH);
}

static void
test_multicast_errno_is_returned_without_gateway(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.multicast_status = -1;
	fake.multicast_errno = EACCES;
	errno = 0;
	assert(wan_viptv_static_start(0, &fake_ops, &fake) == -1);
	assert(strcmp(fake.events, "APM") == 0);
	assert(errno == EACCES);
}

static void
test_snapshot_errno_survives_address_clear_failure(void)
{
	struct fake_start fake;

	init_fake(&fake);
	fake.publish_status = -1;
	fake.publish_errno = ENOSPC;
	fake.clear_address_status = -1;
	fake.clear_address_errno = EBUSY;
	errno = 0;
	assert(wan_viptv_static_start(1, &fake_ops, &fake) == -1);
	assert(strcmp(fake.events, "APC") == 0);
	assert(errno == ENOSPC);
}

static void
test_errno_less_raw_status_uses_eio_fallback(void)
{
	errno = 0;
	assert(wan_viptv_start_restore_failure_errno(-1, 0) == -1);
	assert(errno == EIO);
}

static void
test_missing_gateway_skips_default_route(void)
{
	struct fake_start fake;

	init_fake(&fake);
	assert(wan_viptv_static_start(0, &fake_ops, &fake) == 0);
	assert(strcmp(fake.events, "APM") == 0);
	assert(fake.snapshot_published);
	assert(fake.multicast_started);
}

static void
test_invalid_arguments_fail_before_side_effects(void)
{
	struct fake_start fake;
	struct wan_viptv_static_ops missing_route_ops = {
		fake_configure_address,
		fake_publish_snapshot,
		fake_clear_address,
		NULL,
		fake_start_multicast
	};
	struct wan_viptv_static_ops missing_clear_ops = {
		fake_configure_address,
		fake_publish_snapshot,
		NULL,
		fake_add_default_route,
		fake_start_multicast
	};

	init_fake(&fake);
	assert(wan_viptv_static_start(2, &fake_ops, &fake) == EINVAL);
	assert(fake.events[0] == '\0');
	assert(wan_viptv_static_start(1, &missing_route_ops, &fake) == EINVAL);
	assert(fake.events[0] == '\0');
	assert(wan_viptv_static_start(0, &missing_clear_ops, &fake) == EINVAL);
	assert(fake.events[0] == '\0');
}

struct fake_ifname_publish {
	int publish_status;
	int publish_errno;
	int rollback_status;
	int rollback_errno;
	char events[8];
};

static void
record_ifname_event(struct fake_ifname_publish *fake, char event)
{
	size_t length = strlen(fake->events);

	assert(length + 1 < sizeof(fake->events));
	fake->events[length] = event;
	fake->events[length + 1] = '\0';
}

static int
fake_ifname_publish(void *opaque)
{
	struct fake_ifname_publish *fake =
		(struct fake_ifname_publish *)opaque;

	record_ifname_event(fake, 'P');
	errno = fake->publish_errno;
	return fake->publish_status;
}

static int
fake_ifname_rollback(void *opaque)
{
	struct fake_ifname_publish *fake =
		(struct fake_ifname_publish *)opaque;

	record_ifname_event(fake, 'R');
	errno = fake->rollback_errno;
	return fake->rollback_status;
}

static const struct wan_viptv_ifname_ops fake_ifname_ops = {
	fake_ifname_publish,
	fake_ifname_rollback
};

static void
test_ifname_publish_success_keeps_vlan_and_skips_rollback(void)
{
	struct fake_ifname_publish fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan_viptv_ifname_publish_or_rollback(&fake_ifname_ops, &fake) == 0);
	assert(strcmp(fake.events, "P") == 0);
}

static void
test_ifname_publish_failure_rolls_back_vlan_and_preserves_primary_error(void)
{
	struct fake_ifname_publish fake;

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = ENOSPC;
	assert(wan_viptv_ifname_publish_or_rollback(&fake_ifname_ops, &fake) == ENOSPC);
	assert(strcmp(fake.events, "PR") == 0);
}

static void
test_ifname_rollback_failure_does_not_mask_publish_error(void)
{
	struct fake_ifname_publish fake;

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = ENOSPC;
	fake.rollback_status = EIO;
	assert(wan_viptv_ifname_publish_or_rollback(&fake_ifname_ops, &fake) == ENOSPC);
	assert(strcmp(fake.events, "PR") == 0);
}

static void
test_ifname_publish_errno_survives_vlan_rollback(void)
{
	struct fake_ifname_publish fake;

	memset(&fake, 0, sizeof(fake));
	fake.publish_status = -1;
	fake.publish_errno = ENOSPC;
	fake.rollback_status = -1;
	fake.rollback_errno = EBUSY;
	errno = 0;
	assert(wan_viptv_ifname_publish_or_rollback(&fake_ifname_ops, &fake) == -1);
	assert(strcmp(fake.events, "PR") == 0);
	assert(errno == ENOSPC);
}

static void
test_ifname_publish_policy_rejects_incomplete_callbacks(void)
{
	struct fake_ifname_publish fake;
	struct wan_viptv_ifname_ops missing_rollback = {
		fake_ifname_publish, NULL
	};

	memset(&fake, 0, sizeof(fake));
	assert(wan_viptv_ifname_publish_or_rollback(NULL, &fake) == EINVAL);
	assert(wan_viptv_ifname_publish_or_rollback(&missing_rollback, &fake) == EINVAL);
	assert(fake.events[0] == '\0');
}


struct fake_old_vlan_replace {
	int clear_status;
	int clear_errno;
	int remove_status;
	int remove_errno;
	int restore_status;
	int restore_errno;
	char events[8];
};

static void
record_old_vlan_event(struct fake_old_vlan_replace *fake, char event)
{
	size_t length = strlen(fake->events);

	assert(length + 1 < sizeof(fake->events));
	fake->events[length] = event;
	fake->events[length + 1] = '\0';
}

static int
fake_old_vlan_clear(void *opaque)
{
	struct fake_old_vlan_replace *fake =
		(struct fake_old_vlan_replace *)opaque;

	record_old_vlan_event(fake, 'C');
	errno = fake->clear_errno;
	return fake->clear_status;
}

static int
fake_old_vlan_remove(void *opaque)
{
	struct fake_old_vlan_replace *fake =
		(struct fake_old_vlan_replace *)opaque;

	record_old_vlan_event(fake, 'R');
	errno = fake->remove_errno;
	return fake->remove_status;
}

static int
fake_old_vlan_restore(void *opaque)
{
	struct fake_old_vlan_replace *fake =
		(struct fake_old_vlan_replace *)opaque;

	record_old_vlan_event(fake, 'S');
	errno = fake->restore_errno;
	return fake->restore_status;
}

static const struct wan_viptv_old_vlan_ops fake_old_vlan_ops = {
	fake_old_vlan_clear,
	fake_old_vlan_remove,
	fake_old_vlan_restore
};

static void
test_old_vlan_metadata_is_cleared_before_vlan_removal(void)
{
	struct fake_old_vlan_replace fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan_viptv_ifname_remove_old_vlan(&fake_old_vlan_ops, &fake) == 0);
	assert(strcmp(fake.events, "CR") == 0);
}

static void
test_old_vlan_clear_failure_preserves_vlan_and_skips_removal(void)
{
	struct fake_old_vlan_replace fake;

	memset(&fake, 0, sizeof(fake));
	fake.clear_status = ENOSPC;
	assert(wan_viptv_ifname_remove_old_vlan(&fake_old_vlan_ops, &fake) == ENOSPC);
	assert(strcmp(fake.events, "C") == 0);
}

static void
test_old_vlan_remove_failure_restores_recovery_identity(void)
{
	struct fake_old_vlan_replace fake;

	memset(&fake, 0, sizeof(fake));
	fake.remove_status = EBUSY;
	assert(wan_viptv_ifname_remove_old_vlan(&fake_old_vlan_ops, &fake) == EBUSY);
	assert(strcmp(fake.events, "CRS") == 0);
}

static void
test_old_vlan_restore_failure_preserves_remove_error(void)
{
	struct fake_old_vlan_replace fake;

	memset(&fake, 0, sizeof(fake));
	fake.remove_status = EBUSY;
	fake.restore_status = ENOSPC;
	assert(wan_viptv_ifname_remove_old_vlan(&fake_old_vlan_ops, &fake) == EBUSY);
	assert(strcmp(fake.events, "CRS") == 0);
}

static void
test_old_vlan_remove_errno_survives_identity_restore(void)
{
	struct fake_old_vlan_replace fake;

	memset(&fake, 0, sizeof(fake));
	fake.remove_status = -1;
	fake.remove_errno = ENODEV;
	fake.restore_status = -1;
	fake.restore_errno = EBUSY;
	errno = 0;
	assert(wan_viptv_ifname_remove_old_vlan(&fake_old_vlan_ops, &fake) == -1);
	assert(strcmp(fake.events, "CRS") == 0);
	assert(errno == ENODEV);
}

static void
test_old_vlan_transition_rejects_incomplete_callbacks(void)
{
	struct fake_old_vlan_replace fake;
	struct wan_viptv_old_vlan_ops missing_restore = {
		fake_old_vlan_clear, fake_old_vlan_remove, NULL
	};

	memset(&fake, 0, sizeof(fake));
	assert(wan_viptv_ifname_remove_old_vlan(NULL, &fake) == EINVAL);
	assert(wan_viptv_ifname_remove_old_vlan(&missing_restore, &fake) == EINVAL);
	assert(fake.events[0] == '\0');
}



struct fake_dynamic_start {
	int start_status, start_errno, stop_status, stop_errno;
	int rollback_status, rollback_errno;
	char events[8];
};

static void
record_dynamic_event(struct fake_dynamic_start *fake, char event)
{
	size_t n = strlen(fake->events);
	assert(n + 1 < sizeof(fake->events));
	fake->events[n] = event;
	fake->events[n + 1] = '\0';
}

static int
fake_dynamic_start_client(void *opaque)
{
	struct fake_dynamic_start *f = (struct fake_dynamic_start *)opaque;
	record_dynamic_event(f, 'S');
	errno = f->start_errno;
	return f->start_status;
}

static int
fake_dynamic_stop_client(void *opaque)
{
	struct fake_dynamic_start *f = (struct fake_dynamic_start *)opaque;
	record_dynamic_event(f, 'T');
	errno = f->stop_errno;
	return f->stop_status;
}

static int
fake_dynamic_rollback_vlan(void *opaque)
{
	struct fake_dynamic_start *f = (struct fake_dynamic_start *)opaque;
	record_dynamic_event(f, 'R');
	errno = f->rollback_errno;
	return f->rollback_status;
}

static const struct wan_viptv_dynamic_start_ops fake_dynamic_ops = {
	fake_dynamic_start_client, fake_dynamic_stop_client,
	fake_dynamic_rollback_vlan
};

static void
test_dynamic_start_success_does_not_stop_or_rollback(void)
{
	struct fake_dynamic_start f;
	struct wan_viptv_dynamic_start_result result;
	memset(&f, 0, sizeof(f));
	memset(&result, 0xff, sizeof(result));
	assert(wan_viptv_dynamic_start_with_rollback(&fake_dynamic_ops, &f,
						     &result) == 0);
	assert(strcmp(f.events, "S") == 0);
	assert(result.stop_status == 0 && result.rollback_status == 0);
}

static void
test_dynamic_start_failure_stops_before_vlan_rollback(void)
{
	struct fake_dynamic_start f;
	struct wan_viptv_dynamic_start_result result;
	memset(&f, 0, sizeof(f));
	f.start_status = -1;
	f.start_errno = ETIMEDOUT;
	assert(wan_viptv_dynamic_start_with_rollback(&fake_dynamic_ops, &f,
						     &result) == -1);
	assert(errno == ETIMEDOUT);
	assert(strcmp(f.events, "STR") == 0);
	assert(result.stop_status == 0 && result.rollback_status == 0);
}

static void
test_dynamic_stop_failure_preserves_vlan_recovery_handle(void)
{
	struct fake_dynamic_start f;
	struct wan_viptv_dynamic_start_result result;
	memset(&f, 0, sizeof(f));
	f.start_status = -1;
	f.start_errno = EIO;
	f.stop_status = EBUSY;
	f.stop_errno = EBUSY;
	assert(wan_viptv_dynamic_start_with_rollback(&fake_dynamic_ops, &f,
						     &result) == -1);
	assert(errno == EIO);
	assert(strcmp(f.events, "ST") == 0);
	assert(result.stop_status == EBUSY && result.stop_errno == EBUSY);
	assert(result.rollback_status == 0);
}

static void
test_dynamic_rollback_failure_preserves_start_error(void)
{
	struct fake_dynamic_start f;
	struct wan_viptv_dynamic_start_result result;
	memset(&f, 0, sizeof(f));
	f.start_status = ENOSPC;
	f.start_errno = ENOSPC;
	f.rollback_status = EBUSY;
	f.rollback_errno = EBUSY;
	assert(wan_viptv_dynamic_start_with_rollback(&fake_dynamic_ops, &f,
						     &result) == ENOSPC);
	assert(errno == ENOSPC);
	assert(strcmp(f.events, "STR") == 0);
	assert(result.rollback_status == EBUSY && result.rollback_errno == EBUSY);
}

static void
test_deconfig_multicast_lock_errno_survives_diagnostic(void)
{
	int status = 0, first_failure_errno = 0, multicast_status;

	/* A failed proxy-lock release reports raw -1 and leaves its errno. */
	errno = 0;
	multicast_status = -1;
	errno = EDEADLK;
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, multicast_status, errno);
	status = route_status_accumulate(status, multicast_status);
	assert(status == -1);
	assert(first_failure_errno == EDEADLK);

	/* The callback diagnostic must not replace the lock-release cause. */
	errno = EBUSY;
	if (status < 0 && first_failure_errno > 0)
		rc_service_lifecycle_restore_errno(first_failure_errno);
	assert(errno == EDEADLK);

	/* An earlier positive deconfig failure remains primary. */
	status = EACCES;
	first_failure_errno = 0;
	errno = EDEADLK;
	first_failure_errno = rc_service_start_first_negative_errno(
		status, first_failure_errno, -1, errno);
	status = route_status_accumulate(status, -1);
	assert(status == EACCES);
	assert(first_failure_errno == 0);
}


static void
test_dynamic_start_rejects_incomplete_callbacks(void)
{
	struct fake_dynamic_start f;
	struct wan_viptv_dynamic_start_result result;
	struct wan_viptv_dynamic_start_ops missing_stop = {
		fake_dynamic_start_client, NULL, fake_dynamic_rollback_vlan
	};
	memset(&f, 0, sizeof(f));
	assert(wan_viptv_dynamic_start_with_rollback(NULL, &f, &result) == EINVAL);
	assert(wan_viptv_dynamic_start_with_rollback(&missing_stop, &f,
						     &result) == EINVAL);
	assert(f.events[0] == '\0');
}

int
main(void)
{
	test_viptv_static_tuple_and_mac_share_one_generation();
	test_viptv_dynamic_mode_skips_unused_static_address_values();
	test_viptv_config_snapshot_rejects_out_of_range_modes();
	test_viptv_gateway_read_failure_closes_transaction_and_discards_snapshot();
	test_viptv_snapshot_end_failure_discards_values();
	test_viptv_transaction_begin_failure_skips_reads_and_end();
	test_viptv_snapshot_rejects_invalid_presence_and_arguments();
	test_viptv_static_ipv4_inputs_are_canonical_and_gateway_optional();
	test_address_failure_does_not_publish_or_start_services();
	test_snapshot_failure_clears_address_and_skips_routes_and_multicast();
	test_snapshot_failure_preserves_primary_error_when_address_clear_fails();
	test_successful_start_orders_snapshot_before_route_and_multicast();
	test_route_failure_is_reported_after_recovery_state_publication();
	test_multicast_failure_is_returned_without_gateway();
	test_first_route_error_is_preserved_when_multicast_also_fails();
	test_first_route_errno_survives_multicast_failure();
	test_multicast_errno_is_returned_without_gateway();
	test_snapshot_errno_survives_address_clear_failure();
	test_errno_less_raw_status_uses_eio_fallback();
	test_missing_gateway_skips_default_route();
	test_invalid_arguments_fail_before_side_effects();
	test_ifname_publish_success_keeps_vlan_and_skips_rollback();
	test_ifname_publish_failure_rolls_back_vlan_and_preserves_primary_error();
	test_ifname_rollback_failure_does_not_mask_publish_error();
	test_ifname_publish_errno_survives_vlan_rollback();
	test_ifname_publish_policy_rejects_incomplete_callbacks();
	test_old_vlan_metadata_is_cleared_before_vlan_removal();
	test_old_vlan_clear_failure_preserves_vlan_and_skips_removal();
	test_old_vlan_remove_failure_restores_recovery_identity();
	test_old_vlan_restore_failure_preserves_remove_error();
	test_old_vlan_remove_errno_survives_identity_restore();
	test_old_vlan_transition_rejects_incomplete_callbacks();
	test_dynamic_start_success_does_not_stop_or_rollback();
	test_dynamic_start_failure_stops_before_vlan_rollback();
	test_dynamic_stop_failure_preserves_vlan_recovery_handle();
	test_dynamic_rollback_failure_preserves_start_error();
	test_deconfig_multicast_lock_errno_survives_diagnostic();
	test_dynamic_start_rejects_incomplete_callbacks();
	puts("Static and dynamic IPTV startup/rollback regression: PASS");
	return 0;
}
