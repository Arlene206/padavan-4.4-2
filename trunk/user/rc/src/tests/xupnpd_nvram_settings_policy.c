#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "xupnpd_nvram_settings_policy.h"

enum fake_key {
	FAKE_HTTP_PORT = 0,
	FAKE_LAN_ADDRESS,
	FAKE_UDPXY_PORT,
	FAKE_INTEGRATION,
	FAKE_KEY_COUNT
};

struct fake_nvram {
	const char *values[2][FAKE_KEY_COUNT];
	unsigned int generation;
	unsigned int transaction_generation;
	unsigned int begin_count;
	unsigned int end_count;
	unsigned int read_count[FAKE_KEY_COUNT];
	unsigned int total_reads;
	int in_transaction;
	int flip_generation_after_first_read;
	int fail_key;
	int failure_status;
	int begin_status;
	int end_status;
};

static int
fake_key_index(const char *name)
{
	if (strcmp(name, "xupnpd_enable_x") == 0)
		return FAKE_HTTP_PORT;
	if (strcmp(name, "lan_ipaddr_t") == 0)
		return FAKE_LAN_ADDRESS;
	if (strcmp(name, "udpxy_enable_x") == 0)
		return FAKE_UDPXY_PORT;
	if (strcmp(name, "xupnpd_udpxy") == 0)
		return FAKE_INTEGRATION;
	return -1;
}

static int
fake_begin(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	assert(fake != NULL);
	++fake->begin_count;
	if (fake->begin_status != 0) {
		errno = fake->begin_status;
		return -1;
	}
	assert(fake->in_transaction == 0);
	fake->in_transaction = 1;
	fake->transaction_generation = fake->generation;
	return 0;
}

static int
fake_get(void *context, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;
	const char *configured;
	int key;

	assert(fake != NULL && fake->in_transaction == 1);
	assert(name != NULL && value != NULL);
	*value = NULL;
	key = fake_key_index(name);
	assert(key >= 0 && key < FAKE_KEY_COUNT);
	++fake->read_count[key];
	++fake->total_reads;
	if (fake->fail_key == key) {
		errno = fake->failure_status > 0 ? fake->failure_status : EIO;
		return -1;
	}
	configured = fake->values[fake->transaction_generation][key];
	if (configured)
		*value = (char *)configured;
	if (fake->flip_generation_after_first_read && fake->total_reads == 1)
		fake->generation = 1U;
	return configured ? 1 : 0;
}

static int
fake_end(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	assert(fake != NULL && fake->in_transaction == 1);
	++fake->end_count;
	fake->in_transaction = 0;
	if (fake->end_status != 0) {
		errno = fake->end_status;
		return -1;
	}
	return 0;
}

static int
take_snapshot(struct fake_nvram *fake,
	      struct xupnpd_nvram_settings *settings, int read_launch_config)
{
	return xupnpd_nvram_settings_snapshot_read(
		settings, fake_begin, fake_get, fake_end, fake,
		read_launch_config);
}

static void
set_valid_values(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_key = -1;
	fake->values[0][FAKE_HTTP_PORT] = "8200";
	fake->values[0][FAKE_LAN_ADDRESS] = "192.168.1.1";
	fake->values[0][FAKE_UDPXY_PORT] = "8080";
	fake->values[0][FAKE_INTEGRATION] = "1";
	fake->values[1][FAKE_HTTP_PORT] = "8300";
	fake->values[1][FAKE_LAN_ADDRESS] = "192.168.2.1";
	fake->values[1][FAKE_UDPXY_PORT] = "8181";
	fake->values[1][FAKE_INTEGRATION] = "0";
}

static void
assert_settings_cleared(const struct xupnpd_nvram_settings *settings)
{
	assert(settings->http_port == 0);
	assert(settings->http_enabled == 0);
	assert(settings->lan_addr[0] == '\0');
	assert(settings->udpxy_port == 0);
	assert(settings->udpxy_enabled == 0);
}

static void
test_all_launch_values_use_one_generation(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.flip_generation_after_first_read = 1;
	assert(take_snapshot(&fake, &settings, 1) == 0);
	assert(settings.http_port == 8200 && settings.http_enabled == 1);
	assert(strcmp(settings.lan_addr, "192.168.1.1") == 0);
	assert(settings.udpxy_port == 8080 && settings.udpxy_enabled == 1);
	assert(fake.generation == 1U && fake.transaction_generation == 0U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
	assert(fake.total_reads == 4U);
	assert(fake.in_transaction == 0);
}

static void
test_disabled_service_skips_unrelated_settings(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.values[0][FAKE_HTTP_PORT] = "1023";
	fake.fail_key = FAKE_LAN_ADDRESS;
	fake.failure_status = EACCES;
	assert(take_snapshot(&fake, &settings, 1) == 0);
	assert(settings.http_port == 1023 && settings.http_enabled == 0);
	assert(fake.total_reads == 1U);
	assert(fake.read_count[FAKE_LAN_ADDRESS] == 0U);
	assert(fake.read_count[FAKE_UDPXY_PORT] == 0U);
	assert(fake.read_count[FAKE_INTEGRATION] == 0U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

static void
test_port_only_preflight_skips_launch_configuration(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.fail_key = FAKE_LAN_ADDRESS;
	fake.failure_status = EACCES;
	assert(take_snapshot(&fake, &settings, 0) == 0);
	assert(settings.http_port == 8200 && settings.http_enabled == 1);
	assert(settings.lan_addr[0] == '\0');
	assert(settings.udpxy_port == 0 && settings.udpxy_enabled == 0);
	assert(fake.total_reads == 1U);
	assert(fake.read_count[FAKE_LAN_ADDRESS] == 0U);
	assert(fake.read_count[FAKE_UDPXY_PORT] == 0U);
	assert(fake.read_count[FAKE_INTEGRATION] == 0U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

static void
test_second_snapshot_pins_generation_after_preflight(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	assert(take_snapshot(&fake, &settings, 0) == 0);
	assert(settings.http_port == 8200 && settings.http_enabled == 1);
	assert(fake.total_reads == 1U);
	/* Simulate a UI save while the listener/interface/process checks run. */
	fake.generation = 1U;
	assert(take_snapshot(&fake, &settings, 1) == 0);
	assert(settings.http_port == 8300 && settings.http_enabled == 1);
	assert(strcmp(settings.lan_addr, "192.168.2.1") == 0);
	assert(settings.udpxy_port == 8181 && settings.udpxy_enabled == 0);
	assert(fake.transaction_generation == 1U);
	assert(fake.begin_count == 2U && fake.end_count == 2U);
	assert(fake.total_reads == 5U);
}

static void
test_missing_udp_settings_preserve_legacy_defaults(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.values[0][FAKE_UDPXY_PORT] = NULL;
	fake.values[0][FAKE_INTEGRATION] = NULL;
	assert(take_snapshot(&fake, &settings, 1) == 0);
	assert(settings.udpxy_port == 0 && settings.udpxy_enabled == 0);
	assert(strcmp(settings.lan_addr, "192.168.1.1") == 0);
}

static void
test_each_required_read_failure_closes_and_invalidates(void)
{
	int key;

	for (key = FAKE_HTTP_PORT; key < FAKE_KEY_COUNT; ++key) {
		struct fake_nvram fake;
		struct xupnpd_nvram_settings settings;

		set_valid_values(&fake);
		fake.fail_key = key;
		fake.failure_status = EACCES;
		memset(&settings, 0x5a, sizeof(settings));
		assert(take_snapshot(&fake, &settings, 1) == EACCES);
		assert_settings_cleared(&settings);
		assert(fake.begin_count == 1U && fake.end_count == 1U);
		assert(fake.in_transaction == 0);
	}
}

static void
test_invalid_address_ports_and_boolean_fail_closed(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.values[0][FAKE_LAN_ADDRESS] = "192.168.1";
	assert(take_snapshot(&fake, &settings, 1) == EINVAL);
	assert_settings_cleared(&settings);

	set_valid_values(&fake);
	fake.values[0][FAKE_UDPXY_PORT] = "65536";
	assert(take_snapshot(&fake, &settings, 1) == ERANGE);
	assert_settings_cleared(&settings);

	set_valid_values(&fake);
	fake.values[0][FAKE_UDPXY_PORT] = "8200";
	assert(take_snapshot(&fake, &settings, 1) == EADDRINUSE);
	assert_settings_cleared(&settings);

	set_valid_values(&fake);
	fake.values[0][FAKE_INTEGRATION] = "2";
	assert(take_snapshot(&fake, &settings, 1) == EINVAL);
	assert_settings_cleared(&settings);
}

static void
test_begin_and_end_failures_are_reported(void)
{
	struct fake_nvram fake;
	struct xupnpd_nvram_settings settings;

	set_valid_values(&fake);
	fake.begin_status = EACCES;
	memset(&settings, 0x5a, sizeof(settings));
	assert(take_snapshot(&fake, &settings, 1) == EACCES);
	assert_settings_cleared(&settings);
	assert(fake.begin_count == 1U && fake.end_count == 0U);
	assert(fake.total_reads == 0U);

	set_valid_values(&fake);
	fake.end_status = EIO;
	memset(&settings, 0x5a, sizeof(settings));
	assert(take_snapshot(&fake, &settings, 1) == EIO);
	assert_settings_cleared(&settings);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

int
main(void)
{
	test_all_launch_values_use_one_generation();
	test_disabled_service_skips_unrelated_settings();
	test_port_only_preflight_skips_launch_configuration();
	test_second_snapshot_pins_generation_after_preflight();
	test_missing_udp_settings_preserve_legacy_defaults();
	test_each_required_read_failure_closes_and_invalidates();
	test_invalid_address_ports_and_boolean_fail_closed();
	test_begin_and_end_failures_are_reported();
	puts("XUPnPD launch NVRAM snapshot regression: PASS");
	return 0;
}
