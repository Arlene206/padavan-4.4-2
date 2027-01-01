#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "auth_kabinet_start_config_policy.h"

struct fake_reader {
	int active;
	int calls;
	int fail_at;
	int failure_status;
	const char *route;
	const char *proto;
	const char *ifname;
	const char *mode;
	char names[4][32];
};

static void
fixture_init(struct fake_reader *fixture)
{
	memset(fixture, 0, sizeof(*fixture));
	fixture->active = 1;
	fixture->fail_at = -1;
	fixture->route = "IP_Routed";
	fixture->proto = "dhcp";
	fixture->ifname = "eth2";
	fixture->mode = "1";
}

static int
fake_read(void *context, const char *name, char *value, size_t value_size)
{
	struct fake_reader *fixture = (struct fake_reader *)context;
	const char *source = NULL;
	int index = fixture->calls++;

	assert(fixture->active);
	assert(index < 4);
	snprintf(fixture->names[index], sizeof(fixture->names[index]), "%s", name);
	if (index == fixture->fail_at)
		return fixture->failure_status ? fixture->failure_status : EIO;

	if (strcmp(name, "wan_route_x") == 0)
		source = fixture->route;
	else if (strcmp(name, "wan0_proto") == 0)
		source = fixture->proto;
	else if (strcmp(name, "wan0_ifname_t") == 0)
		source = fixture->ifname;
	else if (strcmp(name, "wan_auth_mode") == 0)
		source = fixture->mode;
	else
		return EINVAL;

	if (!source)
		source = "";
	if (strlen(source) >= value_size)
		return ENAMETOOLONG;
	memcpy(value, source, strlen(source) + 1);
	return 0;
}

static void
test_selectors_are_read_from_one_transaction_generation(void)
{
	struct fake_reader fixture;
	struct auth_kabinet_start_config config;

	fixture_init(&fixture);
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == 0);
	assert(fixture.calls == 4);
	assert(strcmp(fixture.names[0], "wan_route_x") == 0);
	assert(strcmp(fixture.names[1], "wan0_proto") == 0);
	assert(strcmp(fixture.names[2], "wan0_ifname_t") == 0);
	assert(strcmp(fixture.names[3], "wan_auth_mode") == 0);
	assert(config.is_ap_mode == 0 && config.auth_mode == 1);
	assert(config.is_configured == 1);
	assert(strcmp(config.ifname, "eth2") == 0);
}

static void
test_shared_mode_change_to_eap_skips_lanauth(void)
{
	struct fake_reader fixture;
	struct auth_kabinet_start_config config;

	fixture_init(&fixture);
	fixture.mode = "2";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == 0);
	assert(fixture.calls == 4);
	assert(config.is_configured == 0);
}

static void
test_ap_and_non_ipoe_modes_skip_lanauth(void)
{
	struct fake_reader fixture;
	struct auth_kabinet_start_config config;

	fixture_init(&fixture);
	fixture.route = "IP_Bridged";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == 0);
	assert(config.is_ap_mode == 1 && config.is_configured == 0);

	fixture_init(&fixture);
	fixture.proto = "pppoe";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == 0);
	assert(config.is_configured == 0);
}

static void
test_invalid_interface_and_mode_fail_closed(void)
{
	struct fake_reader fixture;
	struct auth_kabinet_start_config config;

	fixture_init(&fixture);
	fixture.ifname = "eth/2";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == EINVAL);
	assert(config.ifname[0] == '\0');

	fixture_init(&fixture);
	fixture.mode = "1oops";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == EINVAL);
	assert(config.auth_mode_text[0] == '\0');
}

static void
test_missing_interface_and_read_failure_fail_closed(void)
{
	struct fake_reader fixture;
	struct auth_kabinet_start_config config;

	fixture_init(&fixture);
	fixture.ifname = "";
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == EINVAL);

	fixture_init(&fixture);
	fixture.fail_at = 2;
	fixture.failure_status = EACCES;
	memset(&config, 0x5a, sizeof(config));
	assert(auth_kabinet_start_config_read_with(fake_read, &fixture, &config) == EACCES);
	assert(fixture.calls == 3);
	assert(config.route_mode[0] == '\0' && config.proto[0] == '\0');
	assert(config.ifname[0] == '\0' && config.auth_mode_text[0] == '\0');
}

int
main(void)
{
	test_selectors_are_read_from_one_transaction_generation();
	test_shared_mode_change_to_eap_skips_lanauth();
	test_ap_and_non_ipoe_modes_skip_lanauth();
	test_invalid_interface_and_mode_fail_closed();
	test_missing_interface_and_read_failure_fail_closed();
	puts("LAN authentication selector generation snapshot: PASS");
	return 0;
}
