#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "../mtk_rgmii_clock_policy.h"

#define TEST_RATE 250000000UL
#define TEST_SPEED 1000U

struct fake_rgmii {
	int prepare_status;
	int rate_status;
	int rollback_status;
	unsigned int calls;
	unsigned int order[4];
	unsigned long configured_rate;
	unsigned int published_speed;
};

static int
fake_prepare(void *context)
{
	struct fake_rgmii *fake = context;

	fake->order[fake->calls] = 1U;
	fake->calls++;
	return fake->prepare_status;
}

static int
fake_set_rate(void *context, unsigned long rate)
{
	struct fake_rgmii *fake = context;

	fake->order[fake->calls] = 2U;
	fake->calls++;
	fake->configured_rate = rate;
	return fake->rate_status;
}

static int
fake_rollback(void *context)
{
	struct fake_rgmii *fake = context;

	fake->order[fake->calls] = 3U;
	fake->calls++;
	return fake->rollback_status;
}

static void
fake_publish(void *context, unsigned int speed)
{
	struct fake_rgmii *fake = context;

	fake->order[fake->calls] = 4U;
	fake->calls++;
	fake->published_speed = speed;
}

static const struct mtk_rgmii_clock_ops fake_ops = {
	fake_prepare, fake_set_rate, fake_rollback, fake_publish
};

static void
test_failed_selector_update_rolls_back_without_programming_pll(void)
{
	struct fake_rgmii fake = { -EIO, 0, -EACCES, 0, { 0, 0, 0, 0 }, 0, 0 };
	int rollback_status = 0;

	assert(mtk_rgmii_clock_configure(
		TEST_RATE, TEST_SPEED, &fake_ops, &fake,
		&rollback_status) == -EIO);
	assert(rollback_status == -EACCES);
	assert(fake.calls == 2U);
	assert(fake.order[0] == 1U);
	assert(fake.order[1] == 3U);
	assert(fake.configured_rate == 0UL);
	assert(fake.published_speed == 0U);
}

static void
test_failed_pll_rate_rolls_back_before_skipping_register_publication(void)
{
	struct fake_rgmii fake = { 0, -ERANGE, -EACCES, 0, { 0, 0, 0, 0 }, 0, 0 };
	int rollback_status = 0;

	assert(mtk_rgmii_clock_configure(
		TEST_RATE, TEST_SPEED, &fake_ops, &fake,
		&rollback_status) == -ERANGE);
	assert(rollback_status == -EACCES);
	assert(fake.calls == 3U);
	assert(fake.order[0] == 1U);
	assert(fake.order[1] == 2U);
	assert(fake.order[2] == 3U);
	assert(fake.configured_rate == TEST_RATE);
	assert(fake.published_speed == 0U);
}

static void
test_success_publishes_only_after_pll_rate_is_accepted(void)
{
	struct fake_rgmii fake = { 0, 0, 0, 0, { 0, 0, 0, 0 }, 0, 0 };
	int rollback_status = -1;

	assert(mtk_rgmii_clock_configure(
		TEST_RATE, TEST_SPEED, &fake_ops, &fake,
		&rollback_status) == 0);
	assert(rollback_status == 0);
	assert(fake.calls == 3U);
	assert(fake.order[0] == 1U);
	assert(fake.order[1] == 2U);
	assert(fake.order[2] == 4U);
	assert(fake.configured_rate == TEST_RATE);
	assert(fake.published_speed == TEST_SPEED);
}

static void
test_invalid_operations_are_rejected(void)
{
	struct fake_rgmii fake = { 0, 0, 0, 0, { 0, 0, 0, 0 }, 0, 0 };
	int rollback_status = -1;

	assert(mtk_rgmii_clock_configure(
		TEST_RATE, TEST_SPEED, NULL, &fake, &rollback_status) == -EINVAL);
	assert(rollback_status == 0);
	assert(fake.calls == 0U);
}

int
main(void)
{
	test_failed_selector_update_rolls_back_without_programming_pll();
	test_failed_pll_rate_rolls_back_before_skipping_register_publication();
	test_success_publishes_only_after_pll_rate_is_accepted();
	test_invalid_operations_are_rejected();
	return 0;
}
