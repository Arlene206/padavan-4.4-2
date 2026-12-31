#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lan_subnet_default_policy.h"

struct lan_nvram_fixture {
	char address[16];
	char netmask[16];
	const char *fail_name;
	char order[8];
	unsigned int writes;
};

static int
fixture_set_value(void *opaque, const char *name, const char *value)
{
	struct lan_nvram_fixture *fixture =
		(struct lan_nvram_fixture *)opaque;
	char *destination;
	char event;

	if (!fixture || !name || !value)
		return EINVAL;

	if (strcmp(name, "lan_netmask") == 0) {
		destination = fixture->netmask;
		event = 'M';
	} else if (strcmp(name, "lan_ipaddr") == 0) {
		destination = fixture->address;
		event = 'A';
	} else {
		return EINVAL;
	}

	if (fixture->writes + 1 < sizeof(fixture->order)) {
		fixture->order[fixture->writes] = event;
		fixture->order[fixture->writes + 1] = '\0';
	}
	++fixture->writes;

	if (fixture->fail_name && strcmp(name, fixture->fail_name) == 0) {
		errno = ENOSPC;
		return ENOSPC;
	}
	if (strlen(value) >= 16) {
		errno = ENOSPC;
		return ENOSPC;
	}
	strcpy(destination, value);
	return 0;
}

static void
test_failed_address_write_keeps_address_retry_sentinel(void)
{
	struct lan_nvram_fixture fixture = {
		"", "255.255.0.0", "lan_ipaddr", "", 0
	};
	int status;

	errno = 0;
	status = lan_default_subnet_publish_with(
		"192.168.1.1", "255.255.255.0",
		fixture_set_value, &fixture);

	assert(status == ENOSPC);
	assert(errno == ENOSPC);
	assert(strcmp(fixture.order, "MA") == 0);
	assert(fixture.address[0] == '\0');
	assert(strcmp(fixture.netmask, "255.255.255.0") == 0);

	/* A later boot still sees the absent address and retries the complete pair. */
	fixture.fail_name = NULL;
	errno = 0;
	status = lan_default_subnet_publish_with(
		"192.168.1.1", "255.255.255.0",
		fixture_set_value, &fixture);

	assert(status == 0);
	assert(strcmp(fixture.order, "MAMA") == 0);
	assert(strcmp(fixture.address, "192.168.1.1") == 0);
	assert(strcmp(fixture.netmask, "255.255.255.0") == 0);
}

static void
test_failed_mask_write_does_not_publish_address(void)
{
	struct lan_nvram_fixture fixture = {
		"", "255.255.0.0", "lan_netmask", "", 0
	};
	int status;

	errno = 0;
	status = lan_default_subnet_publish_with(
		"192.168.1.1", "255.255.255.0",
		fixture_set_value, &fixture);

	assert(status == ENOSPC);
	assert(errno == ENOSPC);
	assert(strcmp(fixture.order, "M") == 0);
	assert(fixture.address[0] == '\0');
	assert(strcmp(fixture.netmask, "255.255.0.0") == 0);
}

static void
test_invalid_pair_is_rejected_before_writes(void)
{
	struct lan_nvram_fixture fixture = {
		"", "", NULL, "", 0
	};

	assert(lan_default_subnet_publish_with(
		"", "255.255.255.0", fixture_set_value, &fixture) == EINVAL);
	assert(lan_default_subnet_publish_with(
		"192.168.1.1", "", fixture_set_value, &fixture) == EINVAL);
	assert(fixture.writes == 0);
	assert(fixture.order[0] == '\0');
}

int
main(void)
{
	test_failed_address_write_keeps_address_retry_sentinel();
	test_failed_mask_write_does_not_publish_address();
	test_invalid_pair_is_rejected_before_writes();
	puts("LAN default subnet retry ordering regression: PASS");
	return 0;
}
