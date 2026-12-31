#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "iptv_proxy_udpxy_nvram_snapshot_policy.h"

enum fake_key {
	FAKE_ENABLE_PORT = 0,
	FAKE_CLIENTS,
	FAKE_REFRESH,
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
	if (strcmp(name, "udpxy_enable_x") == 0)
		return FAKE_ENABLE_PORT;
	if (strcmp(name, "udpxy_clients") == 0)
		return FAKE_CLIENTS;
	if (strcmp(name, "udpxy_renew_period") == 0)
		return FAKE_REFRESH;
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
	int key;
	const char *configured;

	assert(fake != NULL);
	assert(fake->in_transaction == 1);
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
	if (configured != NULL)
		*value = (char *)configured;

	if (fake->flip_generation_after_first_read && fake->total_reads == 1)
		fake->generation = 1U;

	return configured != NULL ? 1 : 0;
}

static int
fake_end(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	assert(fake != NULL);
	assert(fake->in_transaction == 1);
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
	      struct iptv_proxy_udpxy_nvram_snapshot *snapshot,
	      int read_launch_options)
{
	return iptv_proxy_udpxy_nvram_snapshot_read(
		snapshot, fake_begin, fake_get, fake_end, fake,
		read_launch_options);
}

static void
assert_snapshot_cleared(const struct iptv_proxy_udpxy_nvram_snapshot *snapshot)
{
	assert(snapshot->port == 0);
	assert(snapshot->port_enabled == 0);
	assert(snapshot->clients == 0U);
	assert(snapshot->mcast_refresh == 0U);
}

static void
set_valid_values(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_key = -1;
	fake->values[0][FAKE_ENABLE_PORT] = "8080";
	fake->values[0][FAKE_CLIENTS] = "3";
	fake->values[0][FAKE_REFRESH] = "30";
	fake->values[1][FAKE_ENABLE_PORT] = "8181";
	fake->values[1][FAKE_CLIENTS] = "9";
	fake->values[1][FAKE_REFRESH] = "60";
}

static void
test_full_snapshot_remains_one_generation(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.flip_generation_after_first_read = 1;
	assert(take_snapshot(&fake, &snapshot, 1) == 0);
	assert(snapshot.port == 8080);
	assert(snapshot.port_enabled == 1);
	assert(snapshot.clients == 3U);
	assert(snapshot.mcast_refresh == 30U);
	assert(fake.generation == 1U);
	assert(fake.transaction_generation == 0U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
	assert(fake.total_reads == 3U);
	assert(fake.read_count[FAKE_ENABLE_PORT] == 1U);
	assert(fake.read_count[FAKE_CLIENTS] == 1U);
	assert(fake.read_count[FAKE_REFRESH] == 1U);
	assert(fake.in_transaction == 0);
}

static void
test_disabled_snapshot_skips_optional_options(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.values[0][FAKE_ENABLE_PORT] = "1023";
	fake.fail_key = FAKE_CLIENTS;
	fake.failure_status = EACCES;
	assert(take_snapshot(&fake, &snapshot, 1) == 0);
	assert(snapshot.port == 1023);
	assert(snapshot.port_enabled == 0);
	assert(snapshot.clients == 0U && snapshot.mcast_refresh == 0U);
	assert(fake.total_reads == 1U);
	assert(fake.read_count[FAKE_CLIENTS] == 0U);
	assert(fake.read_count[FAKE_REFRESH] == 0U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

static void
test_msd_lite_snapshot_skips_udp_options(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.fail_key = FAKE_CLIENTS;
	fake.failure_status = EACCES;
	assert(take_snapshot(&fake, &snapshot, 0) == 0);
	assert(snapshot.port == 8080 && snapshot.port_enabled == 1);
	assert(snapshot.clients == 0U && snapshot.mcast_refresh == 0U);
	assert(fake.total_reads == 1U);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

static void
test_missing_optional_options_keep_legacy_defaults(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.values[0][FAKE_CLIENTS] = NULL;
	fake.values[0][FAKE_REFRESH] = NULL;
	assert(take_snapshot(&fake, &snapshot, 1) == 0);
	assert(snapshot.port == 8080 && snapshot.port_enabled == 1);
	assert(snapshot.clients == IPTV_PROXY_UDPXY_CLIENTS_DEFAULT);
	assert(snapshot.mcast_refresh == IPTV_PROXY_UDPXY_MCAST_REFRESH_DEFAULT);
}

static void
test_each_required_read_failure_invalidates_and_closes(void)
{
	int key;

	for (key = FAKE_ENABLE_PORT; key < FAKE_KEY_COUNT; ++key) {
		struct fake_nvram fake;
		struct iptv_proxy_udpxy_nvram_snapshot snapshot;

		set_valid_values(&fake);
		fake.fail_key = key;
		fake.failure_status = EACCES;
		memset(&snapshot, 0x5a, sizeof(snapshot));
		assert(take_snapshot(&fake, &snapshot, 1) == EACCES);
		assert_snapshot_cleared(&snapshot);
		assert(fake.begin_count == 1U && fake.end_count == 1U);
		assert(fake.in_transaction == 0);
	}
}

static void
test_invalid_input_fails_closed_before_optional_reads(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.values[0][FAKE_ENABLE_PORT] = "65536";
	assert(take_snapshot(&fake, &snapshot, 1) == ERANGE);
	assert_snapshot_cleared(&snapshot);
	assert(fake.total_reads == 1U);
	assert(fake.end_count == 1U);

	set_valid_values(&fake);
	fake.values[0][FAKE_CLIENTS] = "5001";
	assert(take_snapshot(&fake, &snapshot, 1) == ERANGE);
	assert_snapshot_cleared(&snapshot);
	assert(fake.total_reads == 2U);
	assert(fake.end_count == 1U);

	set_valid_values(&fake);
	fake.values[0][FAKE_REFRESH] = "29";
	assert(take_snapshot(&fake, &snapshot, 1) == ERANGE);
	assert_snapshot_cleared(&snapshot);
	assert(fake.total_reads == 3U);
	assert(fake.end_count == 1U);
}

static void
test_begin_and_end_errors_are_reported(void)
{
	struct fake_nvram fake;
	struct iptv_proxy_udpxy_nvram_snapshot snapshot;

	set_valid_values(&fake);
	fake.begin_status = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(take_snapshot(&fake, &snapshot, 1) == EACCES);
	assert_snapshot_cleared(&snapshot);
	assert(fake.begin_count == 1U && fake.end_count == 0U);
	assert(fake.total_reads == 0U);

	set_valid_values(&fake);
	fake.end_status = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(take_snapshot(&fake, &snapshot, 1) == EIO);
	assert_snapshot_cleared(&snapshot);
	assert(fake.begin_count == 1U && fake.end_count == 1U);
}

int
main(void)
{
	test_full_snapshot_remains_one_generation();
	test_disabled_snapshot_skips_optional_options();
	test_msd_lite_snapshot_skips_udp_options();
	test_missing_optional_options_keep_legacy_defaults();
	test_each_required_read_failure_invalidates_and_closes();
	test_invalid_input_fails_closed_before_optional_reads();
	test_begin_and_end_errors_are_reported();
	puts("UDPXY transactional launch NVRAM snapshot regression: PASS");
	return 0;
}
