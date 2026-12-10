#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "dhcp6c_pktinfo_policy.h"

struct fake_options {
	int primary_option;
	int compatibility_option;
	int primary_status;
	int primary_errno;
	int compatibility_status;
	int compatibility_errno;
	int calls;
	int options[3];
	int enabled[3];
};

static int fake_set_option(void *context, int option, int enabled)
{
	struct fake_options *fake = context;
	int call = fake->calls++;

	assert(call < 3);
	fake->options[call] = option;
	fake->enabled[call] = enabled;
	if (option == fake->primary_option) {
		errno = fake->primary_errno;
		return fake->primary_status;
	}
	assert(option == fake->compatibility_option);
	errno = fake->compatibility_errno;
	return fake->compatibility_status;
}

static void test_primary_option_success(void)
{
	struct fake_options fake = { 10, 11, 0, EIO, -1, ENOPROTOOPT, 0, {0}, {0} };
	errno = EBUSY;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, 10, 11) == 0);
	assert(fake.calls == 1 && fake.options[0] == 10 && fake.enabled[0] == 1);
	assert(errno == EBUSY);
}

static void test_legacy_fallback_success(void)
{
	struct fake_options fake = { 10, 11, -1, ENOPROTOOPT, 0, EIO, 0, {0}, {0} };
	errno = EBUSY;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, 10, 11) == 0);
	assert(fake.calls == 2);
	assert(fake.options[0] == 10 && fake.options[1] == 11);
	assert(fake.enabled[0] == 1 && fake.enabled[1] == 1);
	assert(errno == EBUSY);
}

static void test_failure_preserves_last_option_error(void)
{
	struct fake_options fake = { 10, 11, -1, ENOPROTOOPT, -1, EOPNOTSUPP, 0, {0}, {0} };
	errno = 0;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, 10, 11) == -1);
	assert(fake.calls == 2 && errno == EOPNOTSUPP);
}

static void test_unavailable_options_fail_closed(void)
{
	struct fake_options fake = { -1, -1, -1, EIO, -1, EIO, 0, {0}, {0} };
	errno = 0;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, -1, -1) == -1);
	assert(fake.calls == 0 && errno == ENOPROTOOPT);
}

static void test_duplicate_option_is_not_retried(void)
{
	struct fake_options fake = { 10, 10, -1, EACCES, -1, EACCES, 0, {0}, {0} };
	errno = 0;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, 10, 10) == -1);
	assert(fake.calls == 1 && errno == EACCES);
}

static void test_errno_less_failure_is_normalized(void)
{
	struct fake_options fake = { 10, -1, -1, 0, -1, 0, 0, {0}, {0} };
	errno = 0;
	assert(dhcp6c_pktinfo_enable(fake_set_option, &fake, 10, -1) == -1);
	assert(fake.calls == 1 && errno == ENOPROTOOPT);
}

static void test_missing_setter_is_rejected(void)
{
	errno = 0;
	assert(dhcp6c_pktinfo_enable(0, 0, 10, 11) == -1);
	assert(errno == EINVAL);
}

int main(void)
{
	test_primary_option_success();
	test_legacy_fallback_success();
	test_failure_preserves_last_option_error();
	test_unavailable_options_fail_closed();
	test_duplicate_option_is_not_retried();
	test_errno_less_failure_is_normalized();
	test_missing_setter_is_rejected();
	puts("DHCPv6 required packet-info socket policy: PASS");
	return 0;
}
