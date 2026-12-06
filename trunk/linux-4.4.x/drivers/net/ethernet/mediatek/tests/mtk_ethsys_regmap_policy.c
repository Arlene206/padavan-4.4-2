#include <assert.h>
#include <errno.h>

#include "../mtk_ethsys_regmap_policy.h"

#define TEST_REG 0x2028U
#define TEST_MASK 0x00ff0000U
#define TEST_VALUE 0x00120000U
#define TEST_INITIAL 0xa5a500f0U
#define TEST_EXPECTED 0xa51200f0U

struct fake_regmap {
	int read_status;
	int write_status;
	unsigned int value;
	unsigned int read_calls;
	unsigned int write_calls;
	unsigned int written_reg;
	unsigned int written_value;
};

static int
fake_read(void *context, unsigned int reg, unsigned int *value)
{
	struct fake_regmap *fake = context;

	assert(reg == TEST_REG);
	fake->read_calls++;
	if (fake->read_status == 0)
		*value = fake->value;
	return fake->read_status;
}

static int
fake_write(void *context, unsigned int reg, unsigned int value)
{
	struct fake_regmap *fake = context;

	fake->write_calls++;
	fake->written_reg = reg;
	fake->written_value = value;
	return fake->write_status;
}

static const struct mtk_ethsys_regmap_ops fake_ops = {
	.read = fake_read,
	.write = fake_write,
};

static void
test_checked_update_preserves_unrelated_fields(void)
{
	struct fake_regmap fake = {
		0, 0, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, &fake_ops, &fake) == 0);
	assert(fake.read_calls == 1U);
	assert(fake.write_calls == 1U);
	assert(fake.written_reg == TEST_REG);
	assert(fake.written_value == TEST_EXPECTED);
}

static void
test_read_failure_aborts_without_a_write(void)
{
	struct fake_regmap fake = {
		-EIO, 0, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, &fake_ops, &fake) == -EIO);
	assert(fake.read_calls == 1U);
	assert(fake.write_calls == 0U);
}

static void
test_write_failure_is_returned(void)
{
	struct fake_regmap fake = {
		0, -EACCES, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, &fake_ops, &fake) == -EACCES);
	assert(fake.read_calls == 1U);
	assert(fake.write_calls == 1U);
	assert(fake.written_value == TEST_EXPECTED);
}

static void
test_invalid_operations_are_rejected(void)
{
	struct fake_regmap fake = {
		0, 0, TEST_INITIAL, 0, 0, 0, 0
	};

	assert(mtk_ethsys_regmap_update_bits_checked(
		TEST_REG, TEST_MASK, TEST_VALUE, NULL, &fake) == -EINVAL);
	assert(fake.read_calls == 0U);
	assert(fake.write_calls == 0U);
}

int
main(void)
{
	test_checked_update_preserves_unrelated_fields();
	test_read_failure_aborts_without_a_write();
	test_write_failure_is_returned();
	test_invalid_operations_are_rejected();
	return 0;
}
