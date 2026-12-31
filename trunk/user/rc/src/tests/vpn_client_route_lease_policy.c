#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "vpn_client_route_lease_policy.h"

struct route_mock {
	int calls;
	int add;
	int status[3];
	char destinations[3][VPN_CLIENT_ROUTE_IPV4_SIZE];
	char gateways[3][VPN_CLIENT_ROUTE_IPV4_SIZE];
	char netmasks[3][VPN_CLIENT_ROUTE_IPV4_SIZE];
	char ifnames[3][VPN_CLIENT_ROUTE_IFNAME_SIZE];
};

static int
mock_route_operation(void *context, const char *ifname,
		     const char *destination, const char *gateway,
		     const char *netmask, int add)
{
	struct route_mock *mock = (struct route_mock *)context;
	int index = mock->calls;

	assert(index < 3);
	mock->add = add;
	snprintf(mock->ifnames[index], sizeof(mock->ifnames[index]), "%s", ifname);
	snprintf(mock->destinations[index], sizeof(mock->destinations[index]),
		 "%s", destination);
	snprintf(mock->gateways[index], sizeof(mock->gateways[index]), "%s", gateway);
	snprintf(mock->netmasks[index], sizeof(mock->netmasks[index]), "%s", netmask);
	++mock->calls;
	return mock->status[index];
}

static struct vpn_client_route_lease_record
valid_full_record(void)
{
	struct vpn_client_route_lease_record record;

	memset(&record, 0, sizeof(record));
	strcpy(record.ifname, "ppp10");
	strcpy(record.gateway, "192.0.2.1");
	record.default_route = 1;
	record.remote_route = 1;
	strcpy(record.remote_network, "10.20.0.0");
	strcpy(record.remote_netmask, "255.255.255.0");
	return record;
}

static void
test_route_lease_format_parse_round_trip(void)
{
	struct vpn_client_route_lease_record original, parsed;
	char line[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	int length;

	original = valid_full_record();
	assert(vpn_client_route_lease_record_valid(&original));
	length = vpn_client_route_lease_format(&original, line, sizeof(line));
	assert(length > 0);
	assert(vpn_client_route_lease_parse(line, (size_t)length, &parsed) == 0);
	assert(strcmp(parsed.ifname, original.ifname) == 0);
	assert(strcmp(parsed.gateway, original.gateway) == 0);
	assert(parsed.default_route == original.default_route);
	assert(parsed.remote_route == original.remote_route);
	assert(strcmp(parsed.remote_network, original.remote_network) == 0);
	assert(strcmp(parsed.remote_netmask, original.remote_netmask) == 0);
}

static void
test_route_lease_rejects_malformed_or_unsafe_records(void)
{
	struct vpn_client_route_lease_record record;
	static const char extra_field[] =
		"VCL1 ppp10 192.0.2.1 1 0 0.0.0.0 0.0.0.0 extra\n";
	static const char invalid_gateway[] =
		"VCL1 ppp10 192.0.2.999 1 0 0.0.0.0 0.0.0.0\n";
	static const char invalid_remote_netmask[] =
		"VCL1 ppp10 192.0.2.1 0 1 10.20.0.0 255.0.255.0\n";
	static const char invalid_interface[] =
		"VCL1 eth0 192.0.2.1 1 0 0.0.0.0 0.0.0.0\n";
	static const char invalid_flags[] =
		"VCL1 ppp10 192.0.2.1 2 0 0.0.0.0 0.0.0.0\n";

	assert(vpn_client_route_lease_parse(extra_field, sizeof(extra_field) - 1,
					    &record) == -1);
	assert(vpn_client_route_lease_parse(invalid_gateway, sizeof(invalid_gateway) - 1,
					    &record) == -1);
	assert(vpn_client_route_lease_parse(invalid_remote_netmask,
					    sizeof(invalid_remote_netmask) - 1,
					    &record) == -1);
	assert(vpn_client_route_lease_parse(invalid_interface, sizeof(invalid_interface) - 1,
					    &record) == -1);
	assert(vpn_client_route_lease_parse(invalid_flags, sizeof(invalid_flags) - 1,
					    &record) == -1);
	assert(!vpn_client_route_lease_ipv4_valid("192.0.2"));
	assert(!vpn_client_route_lease_ipv4_valid("192.0.2.01"));
	assert(!vpn_client_callback_interface_is_valid("ppp256"));
}

static void
test_default_route_configuration_requires_a_boolean_selector(void)
{
	int enabled = -1;

	assert(vpn_client_route_lease_default_route_config_status("", &enabled) == 0);
	assert(enabled == 0);
	assert(vpn_client_route_lease_default_route_config_status("0", &enabled) == 0);
	assert(enabled == 0);
	assert(vpn_client_route_lease_default_route_config_status("1", &enabled) == 0);
	assert(enabled == 1);
	assert(vpn_client_route_lease_default_route_config_status(" 01 \t", &enabled) == 0);
	assert(enabled == 1);

	assert(vpn_client_route_lease_default_route_config_status("2", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(vpn_client_route_lease_default_route_config_status("-1", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(vpn_client_route_lease_default_route_config_status("1x", &enabled) == EINVAL);
	assert(enabled == 0);
	assert(vpn_client_route_lease_default_route_config_status(NULL, &enabled) == EINVAL);
	assert(vpn_client_route_lease_default_route_config_status("1", NULL) == EINVAL);
}

static void
test_remote_route_configuration_requires_a_valid_pair(void)
{
	int configured = -1;

	/* Both omitted selectors retain the legacy optional-route behavior. */
	assert(vpn_client_route_lease_remote_config_status(
		"", "", &configured) == 0);
	assert(configured == 0);

	assert(vpn_client_route_lease_remote_config_status(
		"10.20.0.0", "255.255.255.0", &configured) == 0);
	assert(configured == 1);

	/* A half-configured pair must not silently disable the remote route. */
	errno = 0;
	assert(vpn_client_route_lease_remote_config_status(
		"", "255.255.255.0", &configured) == EINVAL);
	assert(configured == 0);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_remote_config_status(
		"10.20.0.0", "", &configured) == EINVAL);
	assert(configured == 0);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_remote_config_status(
		"10.20.0.999", "255.255.255.0", &configured) == EINVAL);
	assert(configured == 0);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_remote_config_status(
		"10.20.0.0", "255.0.255.0", &configured) == EINVAL);
	assert(configured == 0);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_remote_config_status(
		"10.20.0.0", "255.255.255.0", NULL) == EINVAL);
	assert(errno == EINVAL);
}

static void
test_lan_route_snapshot_requires_a_contiguous_local_netmask(void)
{
	assert(vpn_client_route_lease_lan_config_status(
		"192.168.1.1", "255.255.255.0") == 0);

	errno = 0;
	assert(vpn_client_route_lease_lan_config_status(
		"192.168.1.1", "255.0.255.0") == EINVAL);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_lan_config_status(
		"192.168.1.999", "255.255.255.0") == EINVAL);
	assert(errno == EINVAL);

	errno = 0;
	assert(vpn_client_route_lease_lan_config_status(
		"192.168.1.1", "255.255.0.255") == EINVAL);
	assert(errno == EINVAL);
}

static void
test_route_lease_has_routes_handles_empty_and_partial_intents(void)
{
	struct vpn_client_route_lease_record record;

	memset(&record, 0, sizeof(record));
	assert(!vpn_client_route_lease_has_routes(NULL));
	assert(!vpn_client_route_lease_has_routes(&record));

	record.default_route = 1U;
	assert(vpn_client_route_lease_has_routes(&record));

	record.default_route = 0U;
	record.remote_route = 1U;
	assert(vpn_client_route_lease_has_routes(&record));
}


static void
test_route_lease_supports_route_less_sessions(void)
{
	struct vpn_client_route_lease_record record, parsed;
	struct route_mock mock;
	char line[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	int length;

	memset(&record, 0, sizeof(record));
	strcpy(record.ifname, "ppp10");
	strcpy(record.gateway, "192.0.2.1");
	strcpy(record.remote_network, "0.0.0.0");
	strcpy(record.remote_netmask, "0.0.0.0");
	assert(vpn_client_route_lease_has_routes(&record) == 0);
	assert(vpn_client_route_lease_record_valid(&record));

	length = vpn_client_route_lease_format(&record, line, sizeof(line));
	assert(length > 0);
	assert(vpn_client_route_lease_parse(line, (size_t)length, &parsed) == 0);
	assert(parsed.default_route == 0U && parsed.remote_route == 0U);
	assert(vpn_client_route_lease_has_routes(&parsed) == 0);

	memset(&mock, 0, sizeof(mock));
	assert(vpn_client_route_lease_apply(&parsed, 0,
					    mock_route_operation, &mock) == 0);
	assert(mock.calls == 0);

	/*
	 * Empty route intents still require a valid callback identity. A no-route
	 * shortcut must not turn malformed journal records into success.
	 */
	parsed.gateway[0] = '\0';
	errno = 0;
	assert(vpn_client_route_lease_apply(&parsed, 0,
					    mock_route_operation, &mock) == EINVAL);
	assert(errno == EINVAL);
	assert(mock.calls == 0);
}


static void
test_route_lease_apply_replays_exact_route_intents(void)
{
	struct vpn_client_route_lease_record record;
	struct route_mock mock;

	record = valid_full_record();
	memset(&mock, 0, sizeof(mock));
	mock.status[0] = EEXIST;
	assert(vpn_client_route_lease_apply(&record, 1,
					    mock_route_operation, &mock) == 0);
	assert(mock.calls == 3);
	assert(mock.add == 1);
	assert(strcmp(mock.ifnames[0], "ppp10") == 0);
	assert(strcmp(mock.gateways[0], "192.0.2.1") == 0);
	assert(strcmp(mock.destinations[0], "0.0.0.0") == 0);
	assert(strcmp(mock.netmasks[0], "128.0.0.0") == 0);
	assert(strcmp(mock.destinations[1], "128.0.0.0") == 0);
	assert(strcmp(mock.destinations[2], "10.20.0.0") == 0);
	assert(strcmp(mock.netmasks[2], "255.255.255.0") == 0);

	memset(&mock, 0, sizeof(mock));
	mock.status[0] = ESRCH;
	mock.status[1] = ESRCH;
	mock.status[2] = ESRCH;
	assert(vpn_client_route_lease_apply(&record, 0,
					    mock_route_operation, &mock) == 0);
	assert(mock.calls == 3);
	assert(mock.add == 0);

	memset(&mock, 0, sizeof(mock));
	mock.status[1] = EIO;
	assert(vpn_client_route_lease_apply(&record, 0,
					    mock_route_operation, &mock) == EIO);
	assert(mock.calls == 3);
}

static void
test_route_lease_supports_default_only_sessions(void)
{
	struct vpn_client_route_lease_record record;
	struct route_mock mock;
	char line[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];

	memset(&record, 0, sizeof(record));
	strcpy(record.ifname, "ppp10");
	strcpy(record.gateway, "198.51.100.1");
	record.default_route = 1;
	strcpy(record.remote_network, "0.0.0.0");
	strcpy(record.remote_netmask, "0.0.0.0");
	memset(&mock, 0, sizeof(mock));
	assert(vpn_client_route_lease_format(&record, line, sizeof(line)) > 0);
	assert(vpn_client_route_lease_apply(&record, 0,
					    mock_route_operation, &mock) == 0);
	assert(mock.calls == 2);
}

int
main(void)
{
	test_route_lease_format_parse_round_trip();
	test_route_lease_rejects_malformed_or_unsafe_records();
	test_default_route_configuration_requires_a_boolean_selector();
	test_remote_route_configuration_requires_a_valid_pair();
	test_lan_route_snapshot_requires_a_contiguous_local_netmask();
	test_route_lease_has_routes_handles_empty_and_partial_intents();
	test_route_lease_supports_route_less_sessions();
	test_route_lease_apply_replays_exact_route_intents();
	test_route_lease_supports_default_only_sessions();
	puts("VPN client persistent route lease policy: PASS");
	return 0;
}
