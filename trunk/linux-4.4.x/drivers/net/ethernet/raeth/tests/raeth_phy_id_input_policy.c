#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "../raeth_phy_id_input_policy.h"

static void
expect_rejected(const char *input, unsigned int length,
		const char *ifname)
{
	unsigned int phy_id = 77;

	assert(raeth_phy_id_input_parse(input, length, ifname, &phy_id) == -EINVAL);
	assert(phy_id == 77);
}

int
main(void)
{
	unsigned int phy_id = 99;
	static const char nul_input[] = { '1', '\0', '\n' };

	assert(raeth_phy_id_input_parse("0", 1, "eth2", &phy_id) == 0);
	assert(phy_id == 0);
	assert(raeth_phy_id_input_parse("31\n", 3, "eth2", &phy_id) == 0);
	assert(phy_id == 31);
	assert(raeth_phy_id_input_parse("31\r\n", 4, "eth2", &phy_id) == 0);
	assert(phy_id == 31);
	assert(raeth_phy_id_input_parse("eth2 7", 6, "eth2", &phy_id) == 0);
	assert(phy_id == 7);
	assert(raeth_phy_id_input_parse("eth2\t31\n", 8, "eth2", &phy_id) == 0);
	assert(phy_id == 31);
	assert(raeth_phy_id_input_parse("eth3 12", 7, "eth3", &phy_id) == 0);
	assert(phy_id == 12);
	assert(raeth_phy_id_input_parse("05", 2, "eth2", &phy_id) == 0);
	assert(phy_id == 5);

	expect_rejected(NULL, 1, "eth2");
	expect_rejected("1", 0, "eth2");
	expect_rejected("", 1, "eth2");
	expect_rejected("32", 2, "eth2");
	expect_rejected("99", 2, "eth2");
	expect_rejected("-1", 2, "eth2");
	expect_rejected("+1", 2, "eth2");
	expect_rejected("1x", 2, "eth2");
	expect_rejected("1 ", 2, "eth2");
	expect_rejected(" 1", 2, "eth2");
	expect_rejected("1\r", 2, "eth2");
	expect_rejected("1\n\n", 3, "eth2");
	expect_rejected("eth2", 4, "eth2");
	expect_rejected("eth2 ", 5, "eth2");
	expect_rejected("eth2 1 extra", 12, "eth2");
	expect_rejected("eth3 1", 6, "eth2");
	expect_rejected("eth20 1", 7, "eth2");
	expect_rejected(nul_input, sizeof(nul_input), "eth2");
	expect_rejected("100", 3, "eth2");
	expect_rejected("eth2 123", 8, "eth2");
	expect_rejected("1", 1, NULL);

	return 0;
}
