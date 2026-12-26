#include <assert.h>
#include <stddef.h>
#include <errno.h>

#include "../mtk_eth_path_regmap_policy.h"

#define TEST_REG 0x34U
#define TEST_MASK 0x0f00U
#define TEST_VALUE 0x0500U
#define TEST_INITIAL 0xa5a500f0U

struct fake_regmap {
	int read_status;
	int write_status;
	int update_status;
	unsigned int value;
	unsigned int reads;
	unsigned int writes;
	unsigned int updates;
	unsigned int last_reg;
	unsigned int last_mask;
	unsigned int last_value;
};

static int
fake_read(void *context, unsigned int reg, unsigned int *value)
{
	struct fake_regmap *fake = context;

	fake->reads++;
	fake->last_reg = reg;
	if (fake->read_status == 0)
		*value = fake->value;
	return fake->read_status;
}

static int
fake_write(void *context, unsigned int reg, unsigned int value)
{
	struct fake_regmap *fake = context;

	fake->writes++;
	fake->last_reg = reg;
	fake->last_value = value;
	if (fake->write_status == 0)
		fake->value = value;
	return fake->write_status;
}

static int
fake_update_bits(void *context, unsigned int reg, unsigned int mask,
		 unsigned int value)
{
	struct fake_regmap *fake = context;

	fake->updates++;
	fake->last_reg = reg;
	fake->last_mask = mask;
	fake->last_value = value;
	if (fake->update_status == 0)
		fake->value = (fake->value & ~mask) | (value & mask);
	return fake->update_status;
}

static const struct mtk_eth_path_regmap_ops fake_ops = {
	.read = fake_read,
	.write = fake_write,
	.update_bits = fake_update_bits,
};

static void
test_failed_read_status_is_preserved_without_publishing_value(void)
{
	struct fake_regmap fake = { 0 };
	unsigned int value = 0xdeadbeefU;

	fake.read_status = -EIO;
	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_read_checked(
		&fake_ops, &fake, TEST_REG, &value) == -EIO);
	assert(value == 0xdeadbeefU);
	assert(fake.reads == 1U);
	assert(fake.writes == 0U);
	assert(fake.updates == 0U);
}

static void
test_successful_read_publishes_snapshot(void)
{
	struct fake_regmap fake = { 0 };
	unsigned int value = 0;

	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_read_checked(
		&fake_ops, &fake, TEST_REG, &value) == 0);
	assert(value == TEST_INITIAL);
	assert(fake.reads == 1U);
}

static void
test_failed_write_status_is_preserved(void)
{
	struct fake_regmap fake = { 0 };

	fake.write_status = -EACCES;
	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_write_checked(
		&fake_ops, &fake, TEST_REG, TEST_VALUE) == -EACCES);
	assert(fake.writes == 1U);
	assert(fake.value == TEST_INITIAL);
}

static void
test_successful_write_publishes_value(void)
{
	struct fake_regmap fake = { 0 };

	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_write_checked(
		&fake_ops, &fake, TEST_REG, TEST_VALUE) == 0);
	assert(fake.writes == 1U);
	assert(fake.value == TEST_VALUE);
}

static void
test_failed_update_status_is_preserved(void)
{
	struct fake_regmap fake = { 0 };

	fake.update_status = -EACCES;
	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_update_bits_checked(
		&fake_ops, &fake, TEST_REG, TEST_MASK, TEST_VALUE) == -EACCES);
	assert(fake.updates == 1U);
	assert(fake.value == TEST_INITIAL);
}

static void
test_successful_update_preserves_unrelated_bits(void)
{
	struct fake_regmap fake = { 0 };

	fake.value = TEST_INITIAL;
	assert(mtk_eth_path_regmap_update_bits_checked(
		&fake_ops, &fake, TEST_REG, TEST_MASK, TEST_VALUE) == 0);
	assert(fake.value == ((TEST_INITIAL & ~TEST_MASK) |
			      (TEST_VALUE & TEST_MASK)));
	assert(fake.last_reg == TEST_REG);
	assert(fake.last_mask == TEST_MASK);
	assert(fake.last_value == TEST_VALUE);
}

static void
test_invalid_callbacks_are_rejected(void)
{
	struct fake_regmap fake = { 0 };
	unsigned int value = 1U;

	assert(mtk_eth_path_regmap_read_checked(
		NULL, &fake, TEST_REG, &value) == -EINVAL);
	assert(mtk_eth_path_regmap_read_checked(
		&fake_ops, &fake, TEST_REG, NULL) == -EINVAL);
	assert(mtk_eth_path_regmap_write_checked(
		NULL, &fake, TEST_REG, TEST_VALUE) == -EINVAL);
	assert(mtk_eth_path_regmap_update_bits_checked(
		NULL, &fake, TEST_REG, TEST_MASK, TEST_VALUE) == -EINVAL);
	assert(fake.reads == 0U);
	assert(fake.writes == 0U);
	assert(fake.updates == 0U);
}

int
main(void)
{
	test_failed_read_status_is_preserved_without_publishing_value();
	test_successful_read_publishes_snapshot();
	test_failed_write_status_is_preserved();
	test_successful_write_publishes_value();
	test_failed_update_status_is_preserved();
	test_successful_update_preserves_unrelated_bits();
	test_invalid_callbacks_are_rejected();
	return 0;
}
