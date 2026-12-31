#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan6_dns_policy.h"

static void
test_resolver_refresh_retries_after_unchanged_dhcpv6_dns_lease(void)
{
	/* A changed lease and an unchanged, successfully stored lease both
	 * require resolver reconciliation; a rejected lease must not publish. */
	assert(wan6_dns_refresh_required(1) == 1);
	assert(wan6_dns_refresh_required(0) == 1);
	assert(wan6_dns_refresh_required(-1) == 0);
	assert(wan6_dns_refresh_required(-EINVAL) == 0);
}


static void
test_dhcp_dns_publication_requires_active_automatic_mode(void)
{
	assert(wan6_dns_dhcp_update_allowed(2, 2, 1) == 1);
	assert(wan6_dns_dhcp_update_allowed(2, 2, 0) == 0);
	assert(wan6_dns_dhcp_update_allowed(1, 2, 1) == 0);
	assert(wan6_dns_dhcp_update_allowed(0, 2, 1) == 0);
	assert(wan6_dns_dhcp_update_allowed(2, 2, 2) == 0);
}

static void
test_withdrawn_dns_option_clears_previous_lease(void)
{
	assert(wan6_dns_update_required("2001:db8::53", NULL));
	assert(wan6_dns_update_required("2001:db8::53", ""));
}

static void
test_absent_dns_option_is_noop_when_already_empty(void)
{
	assert(!wan6_dns_update_required(NULL, NULL));
	assert(!wan6_dns_update_required("", NULL));
}

static void
test_changed_dns_list_is_published(void)
{
	assert(wan6_dns_update_required("2001:db8::53", "2001:db8::54"));
}

static void
test_unchanged_dns_list_is_not_republished(void)
{
	assert(!wan6_dns_update_required("2001:db8::53", "2001:db8::53"));
}


struct fake_dns_writer {
	int status;
	int calls;
	char value[256];
};

static int
fake_dns_set_value(void *opaque, const char *value)
{
	struct fake_dns_writer *fake = (struct fake_dns_writer *)opaque;

	++fake->calls;
	snprintf(fake->value, sizeof(fake->value), "%s", value);
	return fake->status;
}

static void
test_dns_store_publishes_changed_value(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_dns_store_if_changed("2001:db8::1", "2001:db8::2",
		fake_dns_set_value, &fake) == 1);
	assert(fake.calls == 1);
	assert(strcmp(fake.value, "2001:db8::2") == 0);
}

static void
test_dns_store_skips_unchanged_value(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_dns_store_if_changed("2001:db8::1", "2001:db8::1",
		fake_dns_set_value, &fake) == 0);
	assert(fake.calls == 0);
}

static void
test_dns_store_publishes_withdrawal(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_dns_store_if_changed("2001:db8::1", "",
		fake_dns_set_value, &fake) == 1);
	assert(fake.calls == 1);
	assert(strcmp(fake.value, "") == 0);
}

static void
test_dns_store_fails_closed_when_current_value_read_fails(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_dns_store_after_checked_read(EACCES, "", "",
		fake_dns_set_value, &fake) == -EACCES);
	assert(fake.calls == 0);
}

static void
test_dns_store_treats_missing_current_value_as_empty(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	assert(wan6_dns_store_after_checked_read(0, "", "2001:db8::53",
		fake_dns_set_value, &fake) == 1);
	assert(fake.calls == 1);
	assert(strcmp(fake.value, "2001:db8::53") == 0);
}

static void
test_dns_store_propagates_nvram_failure(void)
{
	struct fake_dns_writer fake;

	memset(&fake, 0, sizeof(fake));
	fake.status = EIO;
	assert(wan6_dns_store_if_changed("2001:db8::1", "2001:db8::2",
		fake_dns_set_value, &fake) == -EIO);
	assert(fake.calls == 1);
}

static void
test_dns_store_rejects_missing_writer(void)
{
	assert(wan6_dns_store_if_changed("2001:db8::1", "2001:db8::2",
		NULL, NULL) == -EINVAL);
}


struct fake_dns_nvram {
	const char *names[WAN6_DNS_CONFIG_VALUE_COUNT];
	const char *values[WAN6_DNS_CONFIG_VALUE_COUNT];
	int read_fail_at;
	int missing_at;
	int begin_error;
	int end_error;
	int begin_calls;
	int read_calls;
	int end_calls;
	char cache_slot[64];
};

static int
fake_dns_snapshot_begin(void *opaque)
{
	struct fake_dns_nvram *fake = (struct fake_dns_nvram *)opaque;

	++fake->begin_calls;
	if (fake->begin_error) {
		errno = fake->begin_error;
		return -1;
	}
	return 0;
}

static int
fake_dns_snapshot_get(void *opaque, const char *name, char **value)
{
	struct fake_dns_nvram *fake = (struct fake_dns_nvram *)opaque;
	int index = fake->read_calls++;

	assert(index < WAN6_DNS_CONFIG_VALUE_COUNT);
	assert(strcmp(name, fake->names[index]) == 0);
	if (index == fake->read_fail_at) {
		*value = NULL;
		errno = EACCES;
		return -1;
	}
	if (index == fake->missing_at) {
		*value = NULL;
		return 0;
	}
	snprintf(fake->cache_slot, sizeof(fake->cache_slot), "%s",
		 fake->values[index]);
	*value = fake->cache_slot;
	return 1;
}

static int
fake_dns_snapshot_end(void *opaque)
{
	struct fake_dns_nvram *fake = (struct fake_dns_nvram *)opaque;

	++fake->end_calls;
	if (fake->end_error) {
		errno = fake->end_error;
		return -1;
	}
	return 0;
}

static void
init_fake_dns_snapshot(struct fake_dns_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->names[0] = "ip6_dns1";
	fake->names[1] = "ip6_dns2";
	fake->names[2] = "ip6_dns3";
	fake->values[0] = "2001:db8::53";
	fake->values[1] = "2001:db8::54";
	fake->values[2] = "2001:db8::55";
	fake->read_fail_at = -1;
	fake->missing_at = -1;
}

static int
read_fake_dns_snapshot(struct fake_dns_nvram *fake, char values[3][64])
{
	static const char *const names[WAN6_DNS_CONFIG_VALUE_COUNT] = {
		"ip6_dns1", "ip6_dns2", "ip6_dns3"
	};
	char *destinations[WAN6_DNS_CONFIG_VALUE_COUNT];
	size_t sizes[WAN6_DNS_CONFIG_VALUE_COUNT];
	unsigned int i;

	for (i = 0; i < WAN6_DNS_CONFIG_VALUE_COUNT; ++i) {
		destinations[i] = values[i];
		sizes[i] = sizeof(values[i]);
	}
	return wan6_dns_copy_config_snapshot(
		names, destinations, sizes, fake_dns_snapshot_begin,
		fake_dns_snapshot_get, fake_dns_snapshot_end, fake);
}

static void
test_dns_config_snapshot_copies_one_coherent_cache_backed_tuple(void)
{
	struct fake_dns_nvram fake;
	char values[3][64] = {{0}};

	init_fake_dns_snapshot(&fake);
	assert(read_fake_dns_snapshot(&fake, values) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 3);
	assert(fake.end_calls == 1);
	assert(strcmp(values[0], "2001:db8::53") == 0);
	assert(strcmp(values[1], "2001:db8::54") == 0);
	assert(strcmp(values[2], "2001:db8::55") == 0);
}

static void
test_dns_config_snapshot_keeps_missing_values_empty(void)
{
	struct fake_dns_nvram fake;
	char values[3][64] = {{0}};

	init_fake_dns_snapshot(&fake);
	fake.missing_at = 1;
	assert(read_fake_dns_snapshot(&fake, values) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 3);
	assert(fake.end_calls == 1);
	assert(strcmp(values[0], "2001:db8::53") == 0);
	assert(values[1][0] == '\0');
	assert(strcmp(values[2], "2001:db8::55") == 0);
}

static void
test_dns_config_snapshot_discards_partial_values_on_read_failure(void)
{
	struct fake_dns_nvram fake;
	char values[3][64];
	unsigned int i;

	init_fake_dns_snapshot(&fake);
	fake.read_fail_at = 1;
	for (i = 0; i < 3; ++i)
		strcpy(values[i], "stale");
	assert(read_fake_dns_snapshot(&fake, values) == EACCES);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 2);
	assert(fake.end_calls == 1);
	for (i = 0; i < 3; ++i)
		assert(values[i][0] == '\0');
}

static void
test_dns_config_snapshot_discards_values_on_transaction_close_failure(void)
{
	struct fake_dns_nvram fake;
	char values[3][64];
	unsigned int i;

	init_fake_dns_snapshot(&fake);
	fake.end_error = EIO;
	for (i = 0; i < 3; ++i)
		strcpy(values[i], "stale");
	assert(read_fake_dns_snapshot(&fake, values) == EIO);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 3);
	assert(fake.end_calls == 1);
	for (i = 0; i < 3; ++i)
		assert(values[i][0] == '\0');
}

static void
test_dns_config_snapshot_begin_failure_does_not_read_or_close(void)
{
	struct fake_dns_nvram fake;
	char values[3][64] = {{"stale"}, {"stale"}, {"stale"}};
	unsigned int i;

	init_fake_dns_snapshot(&fake);
	fake.begin_error = EBUSY;
	assert(read_fake_dns_snapshot(&fake, values) == EBUSY);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 0);
	assert(fake.end_calls == 0);
	for (i = 0; i < 3; ++i)
		assert(values[i][0] == '\0');
}

static void
test_static_dns_server_validation_accepts_ipv6_and_empty_slots(void)
{
	assert(wan6_dns_validate_static_server("2001:db8::53") == 0);
	assert(wan6_dns_validate_static_server("::1") == 0);
	assert(wan6_dns_validate_static_server("64:ff9b::c000:201") == 0);
	assert(wan6_dns_validate_static_server("fe80::1") == 0);
	assert(wan6_dns_validate_static_server("") == 0);
}

static void
test_static_dns_server_validation_rejects_non_literals_and_injection(void)
{
	assert(wan6_dns_validate_static_server(NULL) == EINVAL);
	assert(wan6_dns_validate_static_server("dns.example") == EINVAL);
	assert(wan6_dns_validate_static_server("192.0.2.53") == EINVAL);
	assert(wan6_dns_validate_static_server("2001:db8::53/64") == EINVAL);
	assert(wan6_dns_validate_static_server("2001:db8::53\nnameserver 192.0.2.1") == EINVAL);
	assert(wan6_dns_validate_static_server("2001:db8::xyz") == EINVAL);
	assert(wan6_dns_validate_static_server("::") == EINVAL);
	assert(wan6_dns_validate_static_server("ff02::fb") == EINVAL);
	assert(wan6_dns_validate_static_server("::192.0.2.53") == EINVAL);
	assert(wan6_dns_validate_static_server("::ffff:192.0.2.53") == EINVAL);
}

static void
test_dhcp_dns_server_list_accepts_valid_literals_and_withdrawal(void)
{
	assert(wan6_dns_validate_server_list("") == 0);
	assert(wan6_dns_validate_server_list("2001:db8::53") == 0);
	assert(wan6_dns_validate_server_list(
		"2001:db8::53  2001:db8::54\tfd00::1") == 0);
	assert(wan6_dns_validate_server_list("64:ff9b::c000:201") == 0);
}

static void
test_dhcp_dns_server_list_rejects_malformed_tokens_and_controls(void)
{
	assert(wan6_dns_validate_server_list(NULL) == EINVAL);
	assert(wan6_dns_validate_server_list("dns.example") == EINVAL);
	assert(wan6_dns_validate_server_list("2001:db8::53 192.0.2.53") == EINVAL);
	assert(wan6_dns_validate_server_list("2001:db8::53/64") == EINVAL);
	assert(wan6_dns_validate_server_list(
		"2001:db8::53\nnameserver 192.0.2.1") == EINVAL);
	assert(wan6_dns_validate_server_list(
		"2001:db8::53\r2001:db8::54") == EINVAL);
	assert(wan6_dns_validate_server_list(
		"2001:db8::53 2001:db8::xyz") == EINVAL);
	assert(wan6_dns_validate_server_list("::") == EINVAL);
	assert(wan6_dns_validate_server_list("ff02::fb") == EINVAL);
	assert(wan6_dns_validate_server_list(
		"2001:db8::53 ff02::1") == EINVAL);
	assert(wan6_dns_validate_server_list("::192.0.2.53") == EINVAL);
	assert(wan6_dns_validate_server_list("::ffff:192.0.2.53") == EINVAL);
}


#define FAKE_DNS_MODE_READS 10

struct fake_dns_mode_nvram {
	const char *names[FAKE_DNS_MODE_READS];
	const char *values[FAKE_DNS_MODE_READS];
	const char *next_names[FAKE_DNS_MODE_READS];
	const char *next_values[FAKE_DNS_MODE_READS];
	const char *fail_key;
	int fail_errno;
	int fail_end;
	int active;
	int locked;
	int flip;
	int next;
	int read_fail_at;
	int begin_error;
	int end_error;
	int begin_calls;
	int read_calls;
	int end_calls;
	char cache_slot[WAN6_STARTUP_VALUE_SIZE];
};

static int
fake_dns_mode_begin(void *opaque)
{
	struct fake_dns_mode_nvram *fake =
		(struct fake_dns_mode_nvram *)opaque;

	++fake->begin_calls;
	fake->locked = fake->active;
	if (fake->begin_error) {
		errno = fake->begin_error;
		return -1;
	}
	return 0;
}

static int
fake_dns_mode_get(void *opaque, const char *name, char **value)
{
	struct fake_dns_mode_nvram *fake =
		(struct fake_dns_mode_nvram *)opaque;
	const char *const *names;
	const char *const *values;
	int index = fake->read_calls++;
	int profile = fake->locked;

	assert(index < FAKE_DNS_MODE_READS);
	if (fake->flip && index == 0)
		fake->active = fake->next;
	names = profile ? fake->next_names : fake->names;
	values = profile ? fake->next_values : fake->values;
	assert(names[index] != NULL);
	assert(strcmp(name, names[index]) == 0);
	if ((fake->fail_key && strcmp(name, fake->fail_key) == 0) ||
	    index == fake->read_fail_at) {
		*value = NULL;
		errno = fake->fail_errno > 0 ? fake->fail_errno : EACCES;
		return -1;
	}
	snprintf(fake->cache_slot, sizeof(fake->cache_slot), "%s",
		 values[index] ? values[index] : "");
	*value = fake->cache_slot;
	return 1;
}

static int
fake_dns_mode_end(void *opaque)
{
	struct fake_dns_mode_nvram *fake =
		(struct fake_dns_mode_nvram *)opaque;

	++fake->end_calls;
	if (fake->end_error || fake->fail_end) {
		errno = fake->end_error > 0 ? fake->end_error : EIO;
		return -1;
	}
	return 0;
}

static void
init_fake_dns_mode(struct fake_dns_mode_nvram *fake,
		   const char *service, const char *dns_auto)
{
	unsigned int i;

	memset(fake, 0, sizeof(*fake));
	fake->names[0] = "ip6_service";
	fake->values[0] = service;
	if (strcmp(service, "dhcp6") == 0) {
		fake->names[1] = "ip6_dns_auto";
		fake->values[1] = dns_auto;
		i = 2;
	} else {
		i = 1;
	}
	fake->names[i] = "ip6_dns1";
	fake->names[i + 1] = "ip6_dns2";
	fake->names[i + 2] = "ip6_dns3";
	fake->values[i] = "2001:db8::53";
	fake->values[i + 1] = "2001:db8::54";
	fake->values[i + 2] = "2001:db8::55";
	fake->read_fail_at = -1;
}

static int
read_fake_dns_mode(struct fake_dns_mode_nvram *fake,
		   struct wan6_dns_config_snapshot *snapshot)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};

	return wan6_dns_config_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		0, 1, 1, 2, 3, 4, 5,
		fake_dns_mode_begin, fake_dns_mode_get, fake_dns_mode_end,
		fake, snapshot);
}

static void
init_fake_runtime_reset_6rd_manual(struct fake_dns_mode_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->names[0] = "ip6_service";
	fake->values[0] = "6rd";
	fake->names[1] = "ip6_6rd_dhcp";
	fake->values[1] = "0";
	fake->names[2] = "ip6_wan_addr";
	fake->values[2] = "2001:db8:64::1";
	fake->names[3] = "ip6_wan_size";
	fake->values[3] = "64";
	fake->names[4] = "ip6_wan_gate";
	fake->values[4] = "2001:db8:64::fe";
	fake->names[5] = "ip6_6rd_relay";
	fake->values[5] = "192.0.2.64";
	fake->names[6] = "ip6_6rd_size";
	fake->values[6] = "24";
	fake->names[7] = "ip6_dns1";
	fake->values[7] = "2001:db8::53";
	fake->names[8] = "ip6_dns2";
	fake->values[8] = "2001:db8::54";
	fake->names[9] = "ip6_dns3";
	fake->values[9] = "2001:db8::55";
	fake->read_fail_at = -1;
	fake->next_names[0] = "ip6_service";
	fake->next_values[0] = "dhcp6";
	fake->next_names[1] = "ip6_dns_auto";
	fake->next_values[1] = "1";
	fake->next_names[2] = "ip6_6rd_relay";
	fake->next_values[2] = "192.0.2.99";
	fake->next_names[3] = "ip6_6rd_size";
	fake->next_values[3] = "24";
}

static void
init_fake_runtime_reset_dhcp6_manual_dns(struct fake_dns_mode_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->names[0] = "ip6_service";
	fake->values[0] = "dhcp6";
	fake->names[1] = "ip6_dns_auto";
	fake->values[1] = "0";
	fake->names[2] = "ip6_6rd_relay";
	fake->values[2] = "192.0.2.66";
	fake->names[3] = "ip6_6rd_size";
	fake->values[3] = "24";
	fake->names[4] = "ip6_dns1";
	fake->values[4] = "2001:db8::61";
	fake->names[5] = "ip6_dns2";
	fake->values[5] = "2001:db8::62";
	fake->names[6] = "ip6_dns3";
	fake->values[6] = "2001:db8::63";
	fake->read_fail_at = -1;
}

static void
init_fake_runtime_reset_6rd_dynamic(struct fake_dns_mode_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->names[0] = "ip6_service";
	fake->values[0] = "6rd";
	fake->names[1] = "ip6_6rd_dhcp";
	fake->values[1] = "1";
	fake->names[2] = "ip6_6rd_relay";
	fake->values[2] = "192.0.2.65";
	fake->names[3] = "ip6_6rd_size";
	fake->values[3] = "24";
	fake->names[4] = "ip6_dns1";
	fake->values[4] = "2001:db8::56";
	fake->names[5] = "ip6_dns2";
	fake->values[5] = "2001:db8::57";
	fake->names[6] = "ip6_dns3";
	fake->values[6] = "2001:db8::58";
	fake->read_fail_at = -1;
}

static int
read_fake_runtime_reset(struct fake_dns_mode_nvram *fake,
			struct wan6_runtime_reset_snapshot *snapshot)
{
	static const char *const service_names[] = {
		"static", "dhcp6", "6in4", "6to4", "6rd"
	};

	return wan6_runtime_reset_snapshot_read_with(
		service_names,
		(unsigned int)(sizeof(service_names) / sizeof(service_names[0])),
		0, 1, 1, 2, 3, 4, 5,
		fake_dns_mode_begin, fake_dns_mode_get, fake_dns_mode_end,
		fake, snapshot);
}

static void
test_runtime_reset_snapshot_keeps_address_dns_and_mode_coherent(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_runtime_reset_snapshot snapshot;

	init_fake_runtime_reset_6rd_manual(&fake);
	fake.flip = 1;
	fake.next = 1;
	assert(read_fake_runtime_reset(&fake, &snapshot) == 0);
	assert(fake.active == 1 && fake.locked == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 10);
	assert(snapshot.ipv6_type == 5);
	assert(snapshot.address_static == 1 && snapshot.dns_static == 1);
	assert(snapshot.wan_size6 == 64);
	assert(strcmp(snapshot.wan_addr6, "2001:db8:64::1") == 0);
	assert(strcmp(snapshot.wan_gate6, "2001:db8:64::fe") == 0);
	assert(strcmp(snapshot.relay6, "192.0.2.64") == 0);
	assert(strcmp(snapshot.size6, "24") == 0);
	assert(strcmp(snapshot.dns_servers[0], "2001:db8::53") == 0);
	assert(strcmp(snapshot.dns_servers[2], "2001:db8::55") == 0);
}

static void
test_runtime_reset_snapshot_keeps_manual_dhcp6_dns(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_runtime_reset_snapshot snapshot;

	init_fake_runtime_reset_dhcp6_manual_dns(&fake);
	assert(read_fake_runtime_reset(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 7);
	assert(snapshot.address_static == 0);
	assert(snapshot.dns_static == 1);
	assert(snapshot.wan_addr6[0] == 0);
	assert(strcmp(snapshot.dns_servers[0], "2001:db8::61") == 0);
	assert(strcmp(snapshot.dns_servers[2], "2001:db8::63") == 0);
}

static void
test_runtime_reset_snapshot_skips_dynamic_address_fields(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_runtime_reset_snapshot snapshot;

	init_fake_runtime_reset_6rd_dynamic(&fake);
	assert(read_fake_runtime_reset(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 7);
	assert(snapshot.address_static == 0 && snapshot.dns_static == 1);
	assert(snapshot.wan_addr6[0] == '\0');
	assert(strcmp(snapshot.relay6, "192.0.2.65") == 0);
	assert(strcmp(snapshot.dns_servers[2], "2001:db8::58") == 0);
}

static void
test_runtime_reset_snapshot_discards_begin_read_and_close_failures(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_runtime_reset_snapshot snapshot;

	init_fake_runtime_reset_6rd_manual(&fake);
	fake.begin_error = EBUSY;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_runtime_reset(&fake, &snapshot) == EBUSY);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 0);
	assert(fake.end_calls == 0);
	assert(snapshot.ipv6_type == 0);
	assert(snapshot.address_static == 0);
	assert(snapshot.dns_static == 0);
	assert(snapshot.wan_addr6[0] == '\0');
	assert(snapshot.dns_servers[0][0] == '\0');

	init_fake_runtime_reset_6rd_manual(&fake);
	fake.begin_error = EPERM;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_runtime_reset(&fake, &snapshot) == EPERM);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 0);
	assert(fake.end_calls == 0);
	assert(snapshot.ipv6_type == 0);
	assert(snapshot.address_static == 0);
	assert(snapshot.dns_static == 0);
	assert(snapshot.wan_addr6[0] == '\0');

	init_fake_runtime_reset_6rd_manual(&fake);
	fake.fail_key = "ip6_wan_gate";
	fake.fail_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_runtime_reset(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1);
	assert(snapshot.ipv6_type == 0);
	assert(snapshot.address_static == 0);
	assert(snapshot.wan_addr6[0] == '\0');

	init_fake_runtime_reset_6rd_manual(&fake);
	fake.fail_end = 1;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_runtime_reset(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1);
	assert(snapshot.ipv6_type == 0);
	assert(snapshot.dns_servers[0][0] == '\0');
}

static void
test_dns_mode_and_servers_share_one_nvram_generation(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_dns_config_snapshot snapshot;

	init_fake_dns_mode(&fake, "dhcp6", "0");
	assert(read_fake_dns_mode(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 5);
	assert(fake.end_calls == 1);
	assert(snapshot.is_static == 1);
	assert(strcmp(snapshot.servers[0], "2001:db8::53") == 0);
	assert(strcmp(snapshot.servers[1], "2001:db8::54") == 0);
	assert(strcmp(snapshot.servers[2], "2001:db8::55") == 0);
}

static void
test_automatic_dns_mode_does_not_read_static_servers(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_dns_config_snapshot snapshot;

	init_fake_dns_mode(&fake, "dhcp6", "1");
	assert(read_fake_dns_mode(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 2);
	assert(fake.end_calls == 1);
	assert(snapshot.is_static == 0);
	assert(snapshot.servers[0][0] == '\0');
}

static void
test_non_dhcp_static_mode_reads_servers_without_auto_flag(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_dns_config_snapshot snapshot;

	init_fake_dns_mode(&fake, "static", "1");
	assert(read_fake_dns_mode(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 4);
	assert(fake.end_calls == 1);
	assert(snapshot.is_static == 1);
	assert(strcmp(snapshot.servers[2], "2001:db8::55") == 0);
}

static void
test_dns_mode_snapshot_fails_closed_on_partial_read(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_dns_config_snapshot snapshot;

	init_fake_dns_mode(&fake, "dhcp6", "0");
	fake.read_fail_at = 3;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_dns_mode(&fake, &snapshot) == EACCES);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 4);
	assert(fake.end_calls == 1);
	assert(snapshot.is_static == 0);
	assert(snapshot.servers[0][0] == '\0');
	assert(snapshot.servers[1][0] == '\0');
}

static void
test_dns_mode_snapshot_fails_closed_when_transaction_close_fails(void)
{
	struct fake_dns_mode_nvram fake;
	struct wan6_dns_config_snapshot snapshot;

	init_fake_dns_mode(&fake, "static", "1");
	fake.end_error = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_fake_dns_mode(&fake, &snapshot) == EIO);
	assert(fake.begin_calls == 1);
	assert(fake.read_calls == 4);
	assert(fake.end_calls == 1);
	assert(snapshot.is_static == 0);
	assert(snapshot.servers[0][0] == '\0');
}

int
main(void)
{
	test_runtime_reset_snapshot_keeps_address_dns_and_mode_coherent();
	test_runtime_reset_snapshot_keeps_manual_dhcp6_dns();
	test_runtime_reset_snapshot_skips_dynamic_address_fields();
	test_runtime_reset_snapshot_discards_begin_read_and_close_failures();
	test_static_dns_server_validation_accepts_ipv6_and_empty_slots();
	test_static_dns_server_validation_rejects_non_literals_and_injection();
	test_dhcp_dns_server_list_accepts_valid_literals_and_withdrawal();
	test_dhcp_dns_server_list_rejects_malformed_tokens_and_controls();
	test_resolver_refresh_retries_after_unchanged_dhcpv6_dns_lease();
	test_dhcp_dns_publication_requires_active_automatic_mode();
	test_withdrawn_dns_option_clears_previous_lease();
	test_absent_dns_option_is_noop_when_already_empty();
	test_changed_dns_list_is_published();
	test_unchanged_dns_list_is_not_republished();
	test_dns_store_publishes_changed_value();
	test_dns_store_skips_unchanged_value();
	test_dns_store_publishes_withdrawal();
	test_dns_store_fails_closed_when_current_value_read_fails();
	test_dns_store_treats_missing_current_value_as_empty();
	test_dns_store_propagates_nvram_failure();
	test_dns_store_rejects_missing_writer();
	test_dns_config_snapshot_copies_one_coherent_cache_backed_tuple();
	test_dns_config_snapshot_keeps_missing_values_empty();
	test_dns_config_snapshot_discards_partial_values_on_read_failure();
	test_dns_config_snapshot_discards_values_on_transaction_close_failure();
	test_dns_config_snapshot_begin_failure_does_not_read_or_close();
	test_dns_mode_and_servers_share_one_nvram_generation();
	test_automatic_dns_mode_does_not_read_static_servers();
	test_non_dhcp_static_mode_reads_servers_without_auto_flag();
	test_dns_mode_snapshot_fails_closed_on_partial_read();
	test_dns_mode_snapshot_fails_closed_when_transaction_close_fails();
	puts("WAN DHCPv6 DNS withdrawal policy regression: PASS");
	return 0;
}
