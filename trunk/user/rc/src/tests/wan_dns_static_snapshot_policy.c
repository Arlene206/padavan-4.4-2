#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan_dns_static_snapshot_policy.h"

#define TEST_PPPOE 10
#define TEST_PPTP 11
#define TEST_L2TP 12
#define TEST_DHCP 13
#define TEST_STATIC 14

struct fake_generation {
	const char *modem_dev;
	const char *modem_dnsa;
	const char *proto;
	const char *dns_enabled;
};

struct fake_nvram {
	int active;
	int begin_calls;
	int end_calls;
	int read_calls;
	int fail_read_at;
	int read_errno;
	int begin_errno;
	int end_errno;
	int switch_after_first_read;
	struct fake_generation live;
	struct fake_generation transaction;
	char names[4][64];
};

static void
set_generation(struct fake_generation *generation,
	       const char *modem_dev, const char *modem_dnsa,
	       const char *proto, const char *dns_enabled)
{
	generation->modem_dev = modem_dev;
	generation->modem_dnsa = modem_dnsa;
	generation->proto = proto;
	generation->dns_enabled = dns_enabled;
}

static void
init_fake(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_read_at = -1;
	set_generation(&fake->live, "0", "1", "dhcp", "1");
}

static int
fake_begin(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	++fake->begin_calls;
	if (fake->begin_errno) {
		errno = fake->begin_errno;
		return -1;
	}
	if (fake->active) {
		errno = EBUSY;
		return -1;
	}
	fake->active = 1;
	fake->transaction = fake->live;
	return 0;
}

static int
fake_get(void *context, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;
	const char *stored = NULL;
	int index = fake->read_calls++;

	assert(fake->active);
	assert(index < 4);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
	if (index == fake->fail_read_at) {
		errno = fake->read_errno ? fake->read_errno : EIO;
		return -1;
	}
	if (strcmp(name, "wan0_modem_dev") == 0)
		stored = fake->transaction.modem_dev;
	else if (strcmp(name, "modem_dnsa") == 0)
		stored = fake->transaction.modem_dnsa;
	else if (strcmp(name, "wan0_proto") == 0)
		stored = fake->transaction.proto;
	else if (strcmp(name, "wan0_dnsenable_x") == 0)
		stored = fake->transaction.dns_enabled;
	else
		return 2;

	if (!stored)
		*value = NULL;
	else
		*value = (char *)stored;
	if (fake->switch_after_first_read && index == 0) {
		/* A writer publishes a new WAN tuple after our first member read. */
		set_generation(&fake->live, "17", "0", "static", "0");
	}
	return stored ? 1 : 0;
}

static int
fake_end(void *context)
{
	struct fake_nvram *fake = (struct fake_nvram *)context;

	++fake->end_calls;
	assert(fake->active);
	fake->active = 0;
	if (fake->end_errno) {
		errno = fake->end_errno;
		return -1;
	}
	return 0;
}

static int
read_fake(struct fake_nvram *fake, int *is_static)
{
	return wan_dns_static_snapshot_read_with(
		0, TEST_PPPOE, TEST_PPTP, TEST_L2TP, TEST_DHCP, TEST_STATIC,
		fake_begin, fake_get, fake_end, fake, is_static);
}

static void
test_wired_dhcp_mode_uses_one_generation(void)
{
	struct fake_nvram fake;
	int is_static = -1;

	init_fake(&fake);
	assert(read_fake(&fake, &is_static) == 0);
	assert(is_static == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
#if defined(USE_USB_SUPPORT)
	assert(fake.read_calls == 3);
	assert(strcmp(fake.names[0], "wan0_modem_dev") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(strcmp(fake.names[2], "wan0_dnsenable_x") == 0);
#else
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[0], "wan0_proto") == 0);
	assert(strcmp(fake.names[1], "wan0_dnsenable_x") == 0);
#endif
}

static void
test_static_proto_does_not_require_dns_enable(void)
{
	struct fake_nvram fake;
	int is_static = 0;

	init_fake(&fake);
	set_generation(&fake.live, "0", "1", "static", NULL);
	assert(read_fake(&fake, &is_static) == 0);
	assert(is_static == 1);
#if defined(USE_USB_SUPPORT)
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
#else
	assert(fake.read_calls == 1);
	assert(strcmp(fake.names[0], "wan0_proto") == 0);
#endif
}

#if defined(USE_USB_SUPPORT)
static void
test_modem_dns_mode_uses_same_transaction(void)
{
	struct fake_nvram fake;
	int is_static = 0;

	init_fake(&fake);
	set_generation(&fake.live, "17", "0", "dhcp", "1");
	assert(read_fake(&fake, &is_static) == 0);
	assert(is_static == 1);
	assert(fake.begin_calls == 1 && fake.end_calls == 1);
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[0], "wan0_modem_dev") == 0);
	assert(strcmp(fake.names[1], "modem_dnsa") == 0);

	set_generation(&fake.live, "17", "00", "dhcp", "1");
	assert(read_fake(&fake, &is_static) == 0);
	assert(is_static == 0);
}
#endif

static void
test_live_update_cannot_mix_modem_proto_and_dns_generation(void)
{
	struct fake_nvram fake;
	int is_static = -1;

	init_fake(&fake);
	fake.switch_after_first_read = 1;
	assert(read_fake(&fake, &is_static) == 0);
	/* The transaction continues to see the original wired/DHCP generation. */
	assert(is_static == 0);
	assert(strcmp(fake.live.modem_dev, "17") == 0);
	assert(strcmp(fake.transaction.modem_dev, "0") == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
}

static void
test_read_failure_closes_and_invalidates_result(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
#if defined(USE_USB_SUPPORT)
	fake.fail_read_at = 2;
#else
	fake.fail_read_at = 1;
#endif
	fake.read_errno = EACCES;
	assert(read_fake(&fake, &is_static) == EACCES);
	assert(is_static == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
}

static void
test_close_failure_invalidates_result(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
	fake.end_errno = EIO;
	assert(read_fake(&fake, &is_static) == EIO);
	assert(is_static == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
}

static void
test_unknown_protocol_fails_closed(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
	set_generation(&fake.live, "0", "1", "dhcp-extra", "1");
	assert(read_fake(&fake, &is_static) == EINVAL);
	assert(is_static == 0);
	assert(fake.end_calls == 1 && !fake.active);
}

static void
test_invalid_dns_integer_fails_closed(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
	set_generation(&fake.live, "0", "1", "dhcp", "1garbage");
	assert(read_fake(&fake, &is_static) == EINVAL);
	assert(is_static == 0);
	assert(fake.end_calls == 1 && !fake.active);
}

#if defined(USE_USB_SUPPORT)
static void
test_modem_device_overflow_fails_closed(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
	set_generation(&fake.live, "999999999999999999999999999999", "0", "dhcp", "1");
	assert(read_fake(&fake, &is_static) == ERANGE);
	assert(is_static == 0);
	assert(fake.end_calls == 1 && !fake.active);
}
#endif

static void
test_begin_failure_does_not_end_or_read(void)
{
	struct fake_nvram fake;
	int is_static = 1;

	init_fake(&fake);
	fake.begin_errno = EBUSY;
	assert(read_fake(&fake, &is_static) == EBUSY);
	assert(is_static == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 0);
	assert(fake.read_calls == 0 && !fake.active);
}

int
main(void)
{
	test_wired_dhcp_mode_uses_one_generation();
	test_static_proto_does_not_require_dns_enable();
	test_live_update_cannot_mix_modem_proto_and_dns_generation();
	test_read_failure_closes_and_invalidates_result();
	test_close_failure_invalidates_result();
	test_unknown_protocol_fails_closed();
	test_invalid_dns_integer_fails_closed();
#if defined(USE_USB_SUPPORT)
	test_modem_dns_mode_uses_same_transaction();
	test_modem_device_overflow_fails_closed();
#endif
	test_begin_failure_does_not_end_or_read();
	puts("WAN DNS static-mode snapshot policy: PASS");
	return 0;
}
