#include <assert.h>
#include <errno.h>

#include "../raeth_schedule_policy.h"

static void
expect_rejected(const char *value, unsigned int length)
{
	int schedule = 77;

	assert(raeth_schedule_parse(value, length, &schedule) == -EINVAL);
	assert(schedule == 77);
}

int
main(void)
{
	int schedule = -1;
	static const char nul_input[] = { '1', '\0', '\n' };

	assert(raeth_schedule_parse("0", 1, &schedule) == 0);
	assert(schedule == 0);
	assert(raeth_schedule_parse("1", 1, &schedule) == 0);
	assert(schedule == 1);
	assert(raeth_schedule_parse("0\n", 2, &schedule) == 0);
	assert(schedule == 0);
	assert(raeth_schedule_parse("1\n", 2, &schedule) == 0);
	assert(schedule == 1);
	assert(raeth_schedule_parse("1\r\n", 3, &schedule) == 0);
	assert(schedule == 1);

	expect_rejected(NULL, 1);
	expect_rejected("1", 0);
	expect_rejected("", 1);
	expect_rejected("2", 1);
	expect_rejected("-1", 2);
	expect_rejected("+1", 2);
	expect_rejected("01", 2);
	expect_rejected(" 1", 2);
	expect_rejected("1 ", 2);
	expect_rejected("1\r", 2);
	expect_rejected("1\n\n", 3);
	expect_rejected("1x", 2);
	expect_rejected(nul_input, sizeof(nul_input));
	expect_rejected("100", 3);
	expect_rejected("1\n\n", 3);
	expect_rejected("1\r\n\n", 4);
	expect_rejected("1", 1);

	{
		int unchanged = 41;

		assert(raeth_schedule_parse("2", 1, &unchanged) == -EINVAL);
		assert(unchanged == 41);
		assert(raeth_schedule_parse("1", 1, NULL) == -EINVAL);
	}

	return 0;
}
