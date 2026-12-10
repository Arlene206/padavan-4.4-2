#include <assert.h>
#include <stddef.h>
#include <errno.h>

#include "../mtk_ethsys_regmap_policy.h"

#define TEST_REG 0x2028U
#define TEST_MASK 0x00ff0000U
#define TEST_VALUE 0x00120000U
#define TEST_INITIAL 0xa5a500f0U
#define TEST_EXPECTED 0xa51200f0U

struct fake_regmap {
	int update_status;
	unsigned int value;
	unsigned int calls;
	unsigned int updated_reg;
	unsigned int updated_mask;
	unsigned int updated_value;
};

static int
fake_update_bits(void *context, unsigned int reg, unsigned int mask,
		 unsigned int value)
{
	struct fake_regmap *fake = context;

	fake->calls++;
	fake->updated_reg = reg;
	fake->updated_mask = mask;
	fake->updated_value = value;
	if (fake->update_status == 0)
		fake->value = (fake->value & ~mask) | (value & mask);
	return fake->update_status;
}

static const struct mtk_ethsys_regmap_ops fake_ops = {
	.update_bits = fake_update_bits,
};

static void
test_checked_update_preserves_unrelated_fields(void)
{
	struct fake_regmap fake = {
		0, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, &fake_ops, &fake) == 0);
	assert(fake.calls == 1U);
	assert(fake.updated_reg == TEST_REG);
	assert(fake.updated_mask == TEST_MASK);
	assert(fake.updated_value == TEST_VALUE);
	assert(fake.value == TEST_EXPECTED);
}

static void
test_update_failure_is_returned_without_claiming_success(void)
{
	struct fake_regmap fake = {
		-EIO, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, &fake_ops, &fake) == -EIO);
	assert(fake.calls == 1U);
	assert(fake.value == TEST_INITIAL);
}

static void
test_invalid_operations_are_rejected(void)
{
	struct fake_regmap fake = {
		0, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, NULL, &fake) == -EINVAL);
	assert(fake.calls == 0U);
}

int
main(void)
{
	test_checked_update_preserves_unrelated_fields();
	test_update_failure_is_returned_without_claiming_success();
	test_invalid_operations_are_rejected();
	return 0;
}
