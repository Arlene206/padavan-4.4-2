#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../mii_mgr_page_policy.h"

struct fake_mdio {
	unsigned int calls;
	unsigned int port[8];
	unsigned int reg[8];
	unsigned int value[8];
	char operation[8];
	int fail_at;
	unsigned int read_value;
};

static unsigned int fake_read(void *context, unsigned int port,
			      unsigned int reg, unsigned int *value)
{
	struct fake_mdio *fake = context;
	unsigned int index = fake->calls++;

	assert(index < 8U);
	fake->port[index] = port;
	fake->reg[index] = reg;
	fake->operation[index] = 'R';
	*value = fake->read_value;
	if ((int)index == fake->fail_at)
		return 0U;
	return 1U;
}

static unsigned int fake_write(void *context, unsigned int port,
			       unsigned int reg, unsigned int value)
{
	struct fake_mdio *fake = context;
	unsigned int index = fake->calls++;

	assert(index < 8U);
	fake->port[index] = port;
	fake->reg[index] = reg;
	fake->value[index] = value;
	fake->operation[index] = 'W';
	return (int)index == fake->fail_at ? 0U : 1U;
}

static void fake_init(struct fake_mdio *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_at = -1;
	fake->read_value = 0x5aa5U;
}

static void test_global_read_uses_atomic_selector_then_data(void)
{
	struct fake_mdio fake;
	unsigned int value = 0U;

	fake_init(&fake);
	assert(mii_mgr_page_read_locked(3U, 5U, 17U, 0U,
					fake_read, fake_write, &fake,
					&value) == 0);
	assert(fake.calls == 2U && value == 0x5aa5U);
	assert(fake.operation[0] == 'W' && fake.port[0] == 3U);
	assert(fake.reg[0] == 31U && fake.value[0] == 0x5000U);
	assert(fake.operation[1] == 'R' && fake.port[1] == 3U);
	assert(fake.reg[1] == 17U);
}

static void test_local_read_sets_local_page_bit(void)
{
	struct fake_mdio fake;
	unsigned int value = 0U;

	fake_init(&fake);
	assert(mii_mgr_page_read_locked(4U, 6U, 9U, 1U,
					fake_read, fake_write, &fake,
					&value) == 0);
	assert(fake.calls == 2U && value == 0x5aa5U);
	assert(fake.reg[0] == 31U && fake.value[0] == 0xe000U);
	assert(fake.reg[1] == 9U && fake.operation[1] == 'R');
}

static void test_failed_page_select_stops_read_and_clears_output(void)
{
	struct fake_mdio fake;
	unsigned int value = 0xfeedU;

	fake_init(&fake);
	fake.fail_at = 0;
	assert(mii_mgr_page_read_locked(1U, 2U, 3U, 0U,
					fake_read, fake_write, &fake,
					&value) == -EIO);
	assert(fake.calls == 1U && value == 0U);
}

static void test_failed_data_read_never_publishes_partial_value(void)
{
	struct fake_mdio fake;
	unsigned int value = 0xfeedU;

	fake_init(&fake);
	fake.fail_at = 1;
	assert(mii_mgr_page_read_locked(1U, 2U, 3U, 1U,
					fake_read, fake_write, &fake,
					&value) == -EIO);
	assert(fake.calls == 2U && value == 0U);
}

static void test_write_selects_page_before_data(void)
{
	struct fake_mdio fake;

	fake_init(&fake);
	assert(mii_mgr_page_write_locked(2U, 3U, 22U, 0U, 0x1234U,
					 fake_write, &fake) == 0);
	assert(fake.calls == 2U);
	assert(fake.operation[0] == 'W' && fake.reg[0] == 31U);
	assert(fake.port[0] == 2U && fake.value[0] == 0x3000U);
	assert(fake.operation[1] == 'W' && fake.reg[1] == 22U);
	assert(fake.port[1] == 2U && fake.value[1] == 0x1234U);
}

static void test_write_failures_stop_later_transactions(void)
{
	struct fake_mdio fake;

	fake_init(&fake);
	fake.fail_at = 0;
	assert(mii_mgr_page_write_locked(2U, 3U, 22U, 1U, 0x1234U,
					 fake_write, &fake) == -EIO);
	assert(fake.calls == 1U && fake.reg[0] == 31U);

	fake_init(&fake);
	fake.fail_at = 1;
	assert(mii_mgr_page_write_locked(2U, 3U, 22U, 1U, 0x1234U,
					 fake_write, &fake) == -EIO);
	assert(fake.calls == 2U && fake.reg[1] == 22U);
}

static void test_phy_31_is_preserved_for_legacy_indirect_dispatch(void)
{
	struct fake_mdio fake;
	unsigned int value = 0U;

	fake_init(&fake);
	assert(mii_mgr_page_read_locked(31U, 5U, 17U, 0U,
					fake_read, fake_write, &fake,
					&value) == 0);
	assert(value == 0x5aa5U && fake.calls == 2U);
	assert(fake.port[0] == 31U && fake.port[1] == 31U);
	assert(fake.reg[0] == 31U && fake.value[0] == 0x5000U);
	assert(fake.reg[1] == 17U && fake.operation[1] == 'R');
}

static void test_invalid_arguments_do_not_touch_hardware(void)
{
	struct fake_mdio fake;
	unsigned int value = 0xfeedU;

	fake_init(&fake);
	assert(mii_mgr_page_read_locked(32U, 0U, 1U, 0U,
					fake_read, fake_write, &fake,
					&value) == -EINVAL);
	assert(value == 0U && fake.calls == 0U);
	assert(mii_mgr_page_read_locked(1U, 8U, 1U, 0U,
					fake_read, fake_write, &fake,
					&value) == -EINVAL);
	assert(mii_mgr_page_read_locked(1U, 0U, 32U, 0U,
					fake_read, fake_write, &fake,
					&value) == -EINVAL);
	assert(mii_mgr_page_read_locked(1U, 0U, 1U, 2U,
					fake_read, fake_write, &fake,
					&value) == -EINVAL);
	assert(mii_mgr_page_read_locked(1U, 0U, 1U, 0U,
					NULL, fake_write, &fake, &value) == -EINVAL);
	assert(mii_mgr_page_read_locked(1U, 0U, 1U, 0U,
					fake_read, fake_write, &fake, NULL) == -EINVAL);
	assert(mii_mgr_page_write_locked(1U, 8U, 1U, 0U, 2U,
					 fake_write, &fake) == -EINVAL);
	assert(mii_mgr_page_write_locked(1U, 0U, 32U, 0U, 2U,
					 fake_write, &fake) == -EINVAL);
	assert(mii_mgr_page_write_locked(1U, 0U, 1U, 0U, 0x10000U,
					 fake_write, &fake) == -EINVAL);
	assert(fake.calls == 0U);
}

int main(void)
{
	test_global_read_uses_atomic_selector_then_data();
	test_local_read_sets_local_page_bit();
	test_failed_page_select_stops_read_and_clears_output();
	test_failed_data_read_never_publishes_partial_value();
	test_write_selects_page_before_data();
	test_write_failures_stop_later_transactions();
	test_phy_31_is_preserved_for_legacy_indirect_dispatch();
	test_invalid_arguments_do_not_touch_hardware();
	puts("RAETH atomic Clause 22 PHY page transaction policy: PASS");
	return 0;
}
