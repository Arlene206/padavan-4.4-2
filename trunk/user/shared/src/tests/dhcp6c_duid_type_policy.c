#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "../dhcp6c_duid_type_policy.h"

static void
test_duid_type_parse_accepts_only_ll_and_llt(void)
{
	int duid_type = 99;

	assert(dhcp6c_duid_type_parse("LL", &duid_type) == 0);
	assert(duid_type == 3);
	assert(dhcp6c_duid_type_parse("llt", &duid_type) == 0);
	assert(duid_type == 1);
	assert(dhcp6c_duid_type_parse("lL", &duid_type) == 0);
	assert(duid_type == 3);
}

static void
test_duid_type_parse_rejects_invalid_values(void)
{
	int duid_type = 77;

	errno = 0;
	assert(dhcp6c_duid_type_parse("LLT ", &duid_type) == -1);
	assert(errno == EINVAL);
	assert(duid_type == 77);

	errno = 0;
	assert(dhcp6c_duid_type_parse("DUID-LL", &duid_type) == -1);
	assert(errno == EINVAL);
	assert(duid_type == 77);

	errno = 0;
	assert(dhcp6c_duid_type_parse("", &duid_type) == -1);
	assert(errno == EINVAL);
	assert(duid_type == 77);

	errno = 0;
	assert(dhcp6c_duid_type_parse(NULL, &duid_type) == -1);
	assert(errno == EINVAL);
	assert(duid_type == 77);

	errno = 0;
	assert(dhcp6c_duid_type_parse("LL", NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_duid_type_parse_accepts_only_ll_and_llt();
	test_duid_type_parse_rejects_invalid_values();
	return 0;
}
