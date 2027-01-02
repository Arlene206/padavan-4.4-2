#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "ipv6_global_conf_policy.h"

static const char *names[4], *params[4];
static int values[4], statuses[4], errors[4], calls, mismatch;

static void
reset_writer(void)
{
	calls = 0;
	mismatch = 0;
	memset(errors, 0, sizeof(errors));
}

static void
expect(int i, const char *name, const char *param, int value,
       int status, int operation_errno)
{
	names[i] = name;
	params[i] = param;
	values[i] = value;
	statuses[i] = status;
	errors[i] = operation_errno;
}

static int
fake_write(void *ctx, const char *name, const char *param, int value)
{
	int i = calls++;

	(void)ctx;
	if (i >= 4 || !names[i] || !params[i] || !name || !param ||
	    strcmp(names[i], name) || strcmp(params[i], param) ||
	    values[i] != value) {
		mismatch = 1;
		return EINVAL;
	}
	errno = errors[i];
	return statuses[i];
}
static void
test_all_attempted_first_error(void)
{
	const struct rc_ipv6_conf_operation ops[] = {
		{ "all", "forwarding", 1 },
		{ "default", "disable_ipv6", 0 },
		{ "br0", "disable_ipv6", 0 },
		{ "all", "forwarding", 0 }
	};

	reset_writer();
	expect(0, "all", "forwarding", 1, 0, 0);
	expect(1, "default", "disable_ipv6", 0, EIO, 0);
	expect(2, "br0", "disable_ipv6", 0, EPERM, 0);
	expect(3, "all", "forwarding", 0, 0, 0);
	assert(rc_ipv6_conf_apply(ops, 4, fake_write, NULL) == EIO);
	assert(errno == EIO);
	assert(calls == 4 && !mismatch);
}

static void
test_errno_survives_later_writes(void)
{
	const struct rc_ipv6_conf_operation ops[] = {
		{ "all", "forwarding", 1 },
		{ "default", "disable_ipv6", 0 },
		{ "br0", "disable_ipv6", 0 },
		{ "all", "forwarding", 0 }
	};

	reset_writer();
	expect(0, "all", "forwarding", 1, 0, EBADF);
	expect(1, "default", "disable_ipv6", 0, -1, EACCES);
	expect(2, "br0", "disable_ipv6", 0, -EPERM, EBUSY);
	expect(3, "all", "forwarding", 0, 0, EINTR);
	assert(rc_ipv6_conf_apply(ops, 4, fake_write, NULL) == EACCES);
	assert(errno == EACCES);
	assert(calls == 4 && !mismatch);
}

static void
test_dad_configuration_keeps_first_sysctl_errno(void)
{
	const struct rc_ipv6_conf_operation ops[] = {
		{ "br0", "accept_dad", 1 },
		{ "br0", "dad_transmits", 2 }
	};

	reset_writer();
	expect(0, "br0", "accept_dad", 1, -1, EACCES);
	expect(1, "br0", "dad_transmits", 2, -1, EPERM);
	assert(rc_ipv6_conf_apply(ops, 2, fake_write, NULL) == EACCES);
	assert(errno == EACCES);
	assert(calls == 2 && !mismatch);
}

static void
test_errno_less_and_extreme_failures_are_normalized(void)
{
	assert(rc_ipv6_conf_operation_status(-1, 0) == EIO);
	assert(rc_ipv6_conf_operation_status(-1, ENOENT) == ENOENT);
	assert(rc_ipv6_conf_operation_status(-EACCES, 0) == EACCES);
	assert(rc_ipv6_conf_operation_status(INT_MIN, EBUSY) == EIO);
	assert(rc_ipv6_conf_operation_status(ENOSPC, EACCES) == ENOSPC);
	assert(rc_ipv6_conf_operation_status(0, EACCES) == 0);
}

static void
test_success(void)
{
	const struct rc_ipv6_conf_operation ops[] = {
		{ "default", "accept_ra", 0 },
		{ "lo", "accept_ra_pinfo", 0 }
	};

	reset_writer();
	expect(0, "default", "accept_ra", 0, 0, EBUSY);
	expect(1, "lo", "accept_ra_pinfo", 0, 0, EACCES);
	assert(rc_ipv6_conf_apply(ops, 2, fake_write, NULL) == 0);
	assert(errno == 0);
	assert(calls == 2 && !mismatch);
}

static void
test_zero_operations(void)
{
	reset_writer();
	errno = EBUSY;
	assert(rc_ipv6_conf_apply(NULL, 0, NULL, NULL) == 0);
	assert(errno == 0);
	assert(calls == 0);
}

static void
test_invalid_inputs(void)
{
	const struct rc_ipv6_conf_operation op = {
		"default", "disable_ipv6", 1
	};

	reset_writer();
	assert(rc_ipv6_conf_apply(NULL, 1, fake_write, NULL) == EINVAL);
	assert(errno == EINVAL);
	assert(rc_ipv6_conf_apply(&op, 1, NULL, NULL) == EINVAL);
	assert(errno == EINVAL);
	assert(calls == 0);
}

int
main(void)
{
	test_all_attempted_first_error();
	test_errno_survives_later_writes();
	test_dad_configuration_keeps_first_sysctl_errno();
	test_errno_less_and_extreme_failures_are_normalized();
	test_success();
	test_zero_operations();
	test_invalid_inputs();
	puts("IPv6 global interface configuration status/errno propagation: PASS");
	puts("IPv6 DAD first sysctl errno preservation: PASS");
	return 0;
}
