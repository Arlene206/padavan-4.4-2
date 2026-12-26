#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "../mtk_mdio_clause45_policy.h"

#define TEST_PORT 3U
#define TEST_DEVAD 7U
#define TEST_REG 0x1234U
#define TEST_CONTROL_REG 13U
#define TEST_DATA_REG 14U
#define TEST_DATA_MODE 0x4000U
#define TEST_WRITE_DATA 0xabcdU
#define TEST_READ_DATA 0x1234U

struct fake_operation {
	int is_read;
	unsigned int port;
	unsigned int reg;
	unsigned int value;
};

struct fake_mdio {
	int statuses[4];
	struct fake_operation operations[4];
	unsigned int operation_count;
	unsigned int read_value;
};

static int
fake_write(void *context, unsigned int port, unsigned int reg,
	   unsigned int value)
{
	struct fake_mdio *fake = context;
	struct fake_operation *operation;

	assert(fake->operation_count < 4U);
	operation = &fake->operations[fake->operation_count];
	operation->is_read = 0;
	operation->port = port;
	operation->reg = reg;
	operation->value = value;
	return fake->statuses[fake->operation_count++];
}

static int
fake_read(void *context, unsigned int port, unsigned int reg,
	  unsigned int *value)
{
	struct fake_mdio *fake = context;
	struct fake_operation *operation;
	unsigned int index = fake->operation_count++;

	assert(index < 4U);
	operation = &fake->operations[index];
	operation->is_read = 1;
	operation->port = port;
	operation->reg = reg;
	operation->value = 0;
	if (fake->statuses[index] == 0)
		*value = fake->read_value;
	return fake->statuses[index];
}

static const struct mtk_mdio_clause45_ops fake_ops = {
	.read = fake_read,
	.write = fake_write,
};

static void
assert_operation(const struct fake_mdio *fake, unsigned int index,
		 int is_read, unsigned int reg, unsigned int value)
{
	assert(fake->operations[index].is_read == is_read);
	assert(fake->operations[index].port == TEST_PORT);
	assert(fake->operations[index].reg == reg);
	assert(fake->operations[index].value == value);
}

static void
test_read_runs_one_complete_clause45_transaction(void)
{
	struct fake_mdio fake = { { 0, 0, 0, 0 }, { { 0, 0, 0, 0 } }, 0,
				  TEST_READ_DATA };
	unsigned int value = 0;

	assert(mtk_mdio_clause45_indirect_read(
		TEST_PORT, TEST_DEVAD, TEST_REG, TEST_CONTROL_REG,
		TEST_DATA_REG, TEST_DATA_MODE, &fake_ops, &fake, &value) == 0);
	assert(value == TEST_READ_DATA);
	assert(fake.operation_count == 4U);
	assert_operation(&fake, 0U, 0, TEST_CONTROL_REG, TEST_DEVAD);
	assert_operation(&fake, 1U, 0, TEST_DATA_REG, TEST_REG);
	assert_operation(&fake, 2U, 0, TEST_CONTROL_REG,
			 TEST_DATA_MODE | TEST_DEVAD);
	assert_operation(&fake, 3U, 1, TEST_DATA_REG, 0U);
}

static void
test_read_stops_at_each_failed_phase_and_clears_output(void)
{
	unsigned int failure;

	for (failure = 0U; failure < 4U; ++failure) {
		struct fake_mdio fake = {
			{ 0, 0, 0, 0 }, { { 0, 0, 0, 0 } }, 0, TEST_READ_DATA
		};
		unsigned int value = 0xffffffffU;

		fake.statuses[failure] = -ETIMEDOUT;
		assert(mtk_mdio_clause45_indirect_read(
			TEST_PORT, TEST_DEVAD, TEST_REG, TEST_CONTROL_REG,
			TEST_DATA_REG, TEST_DATA_MODE, &fake_ops, &fake,
			&value) == -ETIMEDOUT);
		assert(value == 0U);
		assert(fake.operation_count == failure + 1U);
	}
}

static void
test_write_stops_at_each_failed_phase(void)
{
	unsigned int failure;

	for (failure = 0U; failure < 4U; ++failure) {
		struct fake_mdio fake = {
			{ 0, 0, 0, 0 }, { { 0, 0, 0, 0 } }, 0, 0
		};

		fake.statuses[failure] = -ETIMEDOUT;
		assert(mtk_mdio_clause45_indirect_write(
			TEST_PORT, TEST_DEVAD, TEST_REG, TEST_WRITE_DATA,
			TEST_CONTROL_REG, TEST_DATA_REG, TEST_DATA_MODE,
			&fake_ops, &fake) == -ETIMEDOUT);
		assert(fake.operation_count == failure + 1U);
	}
}

static void
test_write_runs_one_complete_clause45_transaction(void)
{
	struct fake_mdio fake = { { 0, 0, 0, 0 }, { { 0, 0, 0, 0 } }, 0, 0 };

	assert(mtk_mdio_clause45_indirect_write(
		TEST_PORT, TEST_DEVAD, TEST_REG, TEST_WRITE_DATA,
		TEST_CONTROL_REG, TEST_DATA_REG, TEST_DATA_MODE,
		&fake_ops, &fake) == 0);
	assert(fake.operation_count == 4U);
	assert_operation(&fake, 0U, 0, TEST_CONTROL_REG, TEST_DEVAD);
	assert_operation(&fake, 1U, 0, TEST_DATA_REG, TEST_REG);
	assert_operation(&fake, 2U, 0, TEST_CONTROL_REG,
			 TEST_DATA_MODE | TEST_DEVAD);
	assert_operation(&fake, 3U, 0, TEST_DATA_REG, TEST_WRITE_DATA);
}

static void
test_invalid_operations_are_rejected_without_side_effects(void)
{
	struct fake_mdio fake = { { 0, 0, 0, 0 }, { { 0, 0, 0, 0 } }, 0, 0 };
	unsigned int value = 123U;

	assert(mtk_mdio_clause45_indirect_read(
		TEST_PORT, TEST_DEVAD, TEST_REG, TEST_CONTROL_REG,
		TEST_DATA_REG, TEST_DATA_MODE, NULL, &fake, &value) == -EINVAL);
	assert(value == 123U);
	assert(mtk_mdio_clause45_indirect_read(
		TEST_PORT, TEST_DEVAD, TEST_REG, TEST_CONTROL_REG,
		TEST_DATA_REG, TEST_DATA_MODE, &fake_ops, &fake, NULL) == -EINVAL);
	assert(mtk_mdio_clause45_indirect_write(
		TEST_PORT, TEST_DEVAD, TEST_REG, TEST_WRITE_DATA,
		TEST_CONTROL_REG, TEST_DATA_REG, TEST_DATA_MODE,
		NULL, &fake) == -EINVAL);
	assert(fake.operation_count == 0U);
}

int
main(void)
{
	test_read_runs_one_complete_clause45_transaction();
	test_read_stops_at_each_failed_phase_and_clears_output();
	test_write_stops_at_each_failed_phase();
	test_write_runs_one_complete_clause45_transaction();
	test_invalid_operations_are_rejected_without_side_effects();
	return 0;
}
