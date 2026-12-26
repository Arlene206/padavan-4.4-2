#include <assert.h>
#include <limits.h>

#include "../mtk_eth_mac_id_policy.h"

static void
test_valid_mac_ids_are_within_the_device_array(void)
{
	assert(mtk_eth_mac_id_is_valid(0U, 2U));
	assert(mtk_eth_mac_id_is_valid(1U, 2U));
}

static void
test_out_of_range_and_unsigned_wrapped_ids_are_rejected(void)
{
	assert(!mtk_eth_mac_id_is_valid(2U, 2U));
	assert(!mtk_eth_mac_id_is_valid(UINT_MAX, 2U));
	assert(!mtk_eth_mac_id_is_valid(0U, 0U));
}

int
main(void)
{
	test_valid_mac_ids_are_within_the_device_array();
	test_out_of_range_and_unsigned_wrapped_ids_are_rejected();
	return 0;
}
