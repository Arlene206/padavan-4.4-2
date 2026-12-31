#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "samba_wins_config_snapshot_policy.h"

struct mock_nvram_entry {
	const char *name;
	const char *value;
};

struct mock_nvram {
	const struct mock_nvram_entry *entries;
	unsigned int count;
	const char *fail_key;
	int begin_error;
	int end_error;
	unsigned int begin_count;
	unsigned int end_count;
	unsigned int get_count;
	int active;
};

static int
mock_begin(void *context)
{
	struct mock_nvram *mock = (struct mock_nvram *)context;

	++mock->begin_count;
	if (mock->begin_error != 0) {
		errno = mock->begin_error;
		return -1;
	}
	if (mock->active) {
		errno = EBUSY;
		return -1;
	}
	mock->active = 1;
	return 0;
}

static int
mock_get(void *context, const char *name, char **value)
{
	struct mock_nvram *mock = (struct mock_nvram *)context;
	unsigned int i;

	++mock->get_count;
	if (!mock->active) {
		errno = EPERM;
		return -1;
	}
	if (mock->fail_key && strcmp(mock->fail_key, name) == 0) {
		errno = EACCES;
		return -1;
	}
	for (i = 0; i < mock->count; ++i) {
		if (strcmp(mock->entries[i].name, name) == 0) {
			*value = (char *)mock->entries[i].value;
			return 1;
		}
	}
	*value = NULL;
	return 0;
}

static int
mock_end(void *context)
{
	struct mock_nvram *mock = (struct mock_nvram *)context;

	++mock->end_count;
	if (!mock->active) {
		errno = EPERM;
		return -1;
	}
	mock->active = 0;
	if (mock->end_error != 0) {
		errno = mock->end_error;
		return -1;
	}
	return 0;
}

static int
mock_hostname_valid(const char *hostname)
{
	const unsigned char *cursor = (const unsigned char *)hostname;

	if (!hostname || !hostname[0] || strlen(hostname) > 63)
		return 0;
	if (hostname[0] == '-' || hostname[strlen(hostname) - 1] == '-')
		return 0;
	for (; *cursor; ++cursor) {
		if (!( (*cursor >= 'a' && *cursor <= 'z') ||
		       (*cursor >= 'A' && *cursor <= 'Z') ||
		       (*cursor >= '0' && *cursor <= '9') ||
		       *cursor == '-' ))
			return 0;
	}
	return 1;
}

static void
assert_released(const struct mock_nvram *mock)
{
	assert(mock->begin_count == 1);
	assert(mock->end_count == 1);
	assert(mock->active == 0);
}

static void
test_wins_enabled_uses_one_snapshot_and_skips_dhcp_inputs(void)
{
	static const struct mock_nvram_entry entries[] = {
		{ "st_samba_lmb", "2" },
		{ "st_samba_workgroup", "WORKGROUP" },
		{ "computer_name", "router" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);

	assert(samba_wins_config_snapshot_read(
		&snapshot, -1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == 0);
	assert(snapshot.wins_enabled == 1);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.dhcp_enabled == 0);
	assert(snapshot.local_master == 2);
	assert(strcmp(snapshot.workgroup, "WORKGROUP") == 0);
	assert(strcmp(snapshot.hostname, "router") == 0);
	assert(snapshot.dhcp_wins[0] == '\0');
	assert_released(&mock);
	assert(mock.get_count == 4);
}

static void
test_router_dhcp_wins_server_is_copied(void)
{
	static const struct mock_nvram_entry entries[] = {
		{ "wins_enable", "0" },
		{ "wan_route_x", "IP_Routed" },
		{ "dhcp_enable_x", "1" },
		{ "st_samba_lmb", "1" },
		{ "st_samba_workgroup", "LAN" },
		{ "computer_name", "gateway" },
		{ "dhcp_wins_x", "192.0.2.10" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);

	assert(samba_wins_config_snapshot_read(
		&snapshot, 0, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == 0);
	assert(snapshot.wins_enabled == 0);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.dhcp_enabled == 1);
	assert(snapshot.local_master == 1);
	assert(strcmp(snapshot.dhcp_wins, "192.0.2.10") == 0);
	assert_released(&mock);
}

static void
test_ap_dhcp_semantics_match_dnsmasq(void)
{
	static const struct mock_nvram_entry enabled_entries[] = {
		{ "wins_enable", "0" },
		{ "wan_route_x", "IP_Bridged" },
		{ "lan_dhcpd_x", "1" },
		{ "lan_proto_x", "0" },
		{ "st_samba_lmb", "0" },
		{ "computer_name", "ap" },
		{ "dhcp_wins_x", "192.0.2.20" }
	};
	static const struct mock_nvram_entry automatic_entries[] = {
		{ "wins_enable", "0" },
		{ "wan_route_x", "IP_Bridged" },
		{ "lan_dhcpd_x", "1" },
		{ "lan_proto_x", "1" },
		{ "st_samba_lmb", "0" },
		{ "computer_name", "ap" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = enabled_entries;
	mock.count = sizeof(enabled_entries) / sizeof(enabled_entries[0]);
	assert(samba_wins_config_snapshot_read(
		&snapshot, 0, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == 0);
	assert(snapshot.is_ap_mode == 1);
	assert(snapshot.dhcp_enabled == 1);
	assert(strcmp(snapshot.dhcp_wins, "192.0.2.20") == 0);
	assert_released(&mock);

	memset(&mock, 0, sizeof(mock));
	mock.entries = automatic_entries;
	mock.count = sizeof(automatic_entries) / sizeof(automatic_entries[0]);
	assert(samba_wins_config_snapshot_read(
		&snapshot, 0, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == 0);
	assert(snapshot.is_ap_mode == 1);
	assert(snapshot.dhcp_enabled == 0);
	assert(snapshot.dhcp_wins[0] == '\0');
	assert_released(&mock);
}

static void
test_hostname_fallback_is_copied_under_same_transaction(void)
{
	static const struct mock_nvram_entry entries[] = {
		{ "wins_enable", "1" },
		{ "st_samba_lmb", "0" },
		{ "st_samba_workgroup", "LAN" },
		{ "computer_name", "bad name" },
		{ "productid", "Padavan-Router" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);

	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == 0);
	assert(strcmp(snapshot.hostname, "Padavan-Router") == 0);
	assert_released(&mock);
}

static void
test_expected_wins_decision_must_match_snapshot(void)
{
	static const struct mock_nvram_entry entries[] = {
		{ "wins_enable", "0" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);

	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EAGAIN);
	assert_released(&mock);
	assert(snapshot.hostname[0] == '\0');
	assert(snapshot.wins_enabled == 0);
}

static void
test_checked_reads_and_transaction_end_fail_closed(void)
{
	static const struct mock_nvram_entry entries[] = {
		{ "wins_enable", "1" },
		{ "st_samba_lmb", "0" },
		{ "st_samba_workgroup", "LAN" },
		{ "computer_name", "router" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);
	mock.fail_key = "st_samba_lmb";
	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EACCES);
	assert_released(&mock);
	assert(snapshot.wins_enabled == 0);
	assert(snapshot.hostname[0] == '\0');

	memset(&mock, 0, sizeof(mock));
	mock.entries = entries;
	mock.count = sizeof(entries) / sizeof(entries[0]);
	mock.end_error = EIO;
	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EIO);
	assert_released(&mock);
	assert(snapshot.workgroup[0] == '\0');
}

static void
test_invalid_values_do_not_publish_partial_snapshot(void)
{
	static const struct mock_nvram_entry invalid_wins[] = {
		{ "wins_enable", "2" }
	};
	static const struct mock_nvram_entry invalid_local_master[] = {
		{ "wins_enable", "1" },
		{ "st_samba_lmb", "3" }
	};
	static const struct mock_nvram_entry invalid_hostname[] = {
		{ "wins_enable", "1" },
		{ "st_samba_lmb", "0" },
		{ "computer_name", "" },
		{ "productid", "bad product id" }
	};
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.entries = invalid_wins;
	mock.count = sizeof(invalid_wins) / sizeof(invalid_wins[0]);
	assert(samba_wins_config_snapshot_read(
		&snapshot, -1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EINVAL);
	assert_released(&mock);
	assert(snapshot.wins_enabled == 0);

	memset(&mock, 0, sizeof(mock));
	mock.entries = invalid_local_master;
	mock.count = sizeof(invalid_local_master) / sizeof(invalid_local_master[0]);
	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EINVAL);
	assert_released(&mock);
	assert(snapshot.local_master == 0);

	memset(&mock, 0, sizeof(mock));
	mock.entries = invalid_hostname;
	mock.count = sizeof(invalid_hostname) / sizeof(invalid_hostname[0]);
	assert(samba_wins_config_snapshot_read(
		&snapshot, 1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EINVAL);
	assert_released(&mock);
	assert(snapshot.hostname[0] == '\0');
}

static void
test_begin_failure_does_not_call_end(void)
{
	struct mock_nvram mock;
	struct samba_wins_config_snapshot snapshot;

	memset(&mock, 0, sizeof(mock));
	mock.begin_error = EBUSY;
	assert(samba_wins_config_snapshot_read(
		&snapshot, -1, mock_begin, mock_get, mock_end, &mock,
		mock_hostname_valid) == EBUSY);
	assert(mock.begin_count == 1);
	assert(mock.end_count == 0);
	assert(snapshot.hostname[0] == '\0');
}

int
main(void)
{
	test_wins_enabled_uses_one_snapshot_and_skips_dhcp_inputs();
	test_router_dhcp_wins_server_is_copied();
	test_ap_dhcp_semantics_match_dnsmasq();
	test_hostname_fallback_is_copied_under_same_transaction();
	test_expected_wins_decision_must_match_snapshot();
	test_checked_reads_and_transaction_end_fail_closed();
	test_invalid_values_do_not_publish_partial_snapshot();
	test_begin_failure_does_not_call_end();

	puts("Samba WINS coherent NVRAM snapshot regression: PASS");
	return 0;
}
