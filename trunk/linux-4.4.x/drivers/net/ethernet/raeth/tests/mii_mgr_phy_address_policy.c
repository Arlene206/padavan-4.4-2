#include <stdio.h>
#include <string.h>

#include "../mii_mgr_phy_address_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

struct phy_address_reader_fixture {
	const char *property;
	unsigned int value;
	int status;
};

static int
phy_address_fixture_read(void *context, const char *property,
			 unsigned int *value)
{
	struct phy_address_reader_fixture *fixture =
		(struct phy_address_reader_fixture *)context;

	if (!fixture || !property || !value)
		return -EINVAL;
	if (!fixture->property || strcmp(fixture->property, property) != 0)
		return -ENOENT;
	if (fixture->status != 0)
		return fixture->status;
	*value = fixture->value;
	return 0;
}

static int
test_phy_address_resolver_propagates_read_errors_and_rejects_aliases(void)
{
	struct phy_address_reader_fixture fixture;
	unsigned int resolved = 17U;

	fixture.property = "gmac1-phy-address";
	fixture.value = 0U;
	fixture.status = 0;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == 0);
	CHECK(resolved == 0U);

	fixture.value = 31U;
	resolved = 17U;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == 0);
	CHECK(resolved == 31U);

	fixture.status = -ENOENT;
	resolved = 17U;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == -ENOENT);
	CHECK(resolved == 17U);

	fixture.status = -EIO;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == -EIO);
	CHECK(resolved == 17U);

	fixture.status = 0;
	fixture.value = 32U;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == -EINVAL);
	CHECK(resolved == 17U);

	fixture.value = 0xffffffffU;
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		&resolved) == -EINVAL);
	CHECK(resolved == 17U);

	CHECK(mii_mgr_phy_address_resolve_status(
		NULL, &fixture, fixture.property, &resolved) == -EINVAL);
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, NULL, &resolved) == -EINVAL);
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, "", &resolved) == -EINVAL);
	CHECK(mii_mgr_phy_address_resolve_status(
		phy_address_fixture_read, &fixture, fixture.property,
		NULL) == -EINVAL);
	return 0;
}

static int
test_sixteen_bit_indirect_register_boundaries(void)
{
	CHECK(mii_mgr_indirect_register_status(0U) == 0);
	CHECK(mii_mgr_indirect_register_status(4U) == 0);
	CHECK(mii_mgr_indirect_register_status(0xfffcU) == 0);
	/* Low bits are discarded by the hardware selector and must never alias. */
	CHECK(mii_mgr_indirect_register_status(1U) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(31U) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0x1235U) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0xfffdU) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0xfffeU) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0xffffU) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0x10000U) == -EINVAL);
	CHECK(mii_mgr_indirect_register_status(0xffffffffU) == -EINVAL);
	return 0;
}

static int
test_five_bit_clause22_register_boundaries(void)
{
	CHECK(mii_mgr_phy_register_status(0U) == 0);
	CHECK(mii_mgr_phy_register_status(1U) == 0);
	CHECK(mii_mgr_phy_register_status(31U) == 0);
	CHECK(mii_mgr_phy_register_status(32U) == -EINVAL);
	CHECK(mii_mgr_phy_register_status(0xffffffffU) == -EINVAL);
	return 0;
}

static int
test_sixteen_bit_clause22_write_data_boundaries(void)
{
	CHECK(mii_mgr_phy_write_data_status(0U) == 0);
	CHECK(mii_mgr_phy_write_data_status(1U) == 0);
	CHECK(mii_mgr_phy_write_data_status(0xffffU) == 0);
	CHECK(mii_mgr_phy_write_data_status(0x10000U) == -EINVAL);
	CHECK(mii_mgr_phy_write_data_status(0xffffffffU) == -EINVAL);
	return 0;
}

static int
test_five_bit_phy_address_boundaries(void)
{
	CHECK(mii_mgr_phy_address_status(0U) == 0);
	CHECK(mii_mgr_phy_address_status(1U) == 0);
	CHECK(mii_mgr_phy_address_status(31U) == 0);
	CHECK(mii_mgr_phy_address_status(32U) == -EINVAL);
	CHECK(mii_mgr_phy_address_status(0xffffffffU) == -EINVAL);
	return 0;
}

int
main(void)
{
	CHECK(test_sixteen_bit_indirect_register_boundaries() == 0);
	CHECK(test_five_bit_clause22_register_boundaries() == 0);
	CHECK(test_sixteen_bit_clause22_write_data_boundaries() == 0);
	CHECK(test_five_bit_phy_address_boundaries() == 0);
	CHECK(test_phy_address_resolver_propagates_read_errors_and_rejects_aliases() == 0);
	puts("RAETH Clause 22 PHY address, register and write-data bounds: PASS");
	return 0;
}
