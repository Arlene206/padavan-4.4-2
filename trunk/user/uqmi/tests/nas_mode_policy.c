#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "../uqmi-nas-mode-policy.h"

static const struct uqmi_nas_mode_entry modes[] = {
	{ "cdma", 0x01U },
	{ "umts", 0x02U },
	{ "lte", 0x04U },
};

static void
test_valid_mode_lists(void)
{
	uint32_t mask = 0;

	assert(uqmi_parse_nas_mode_mask("lte", modes, 3, &mask) == 0);
	assert(mask == 0x04U);
	assert(uqmi_parse_nas_mode_mask("lte,umts", modes, 3, &mask) == 0);
	assert(mask == 0x06U);
	assert(uqmi_parse_nas_mode_mask("all", modes, 3, &mask) == 0);
	assert(mask == 0x07U);
	assert(uqmi_parse_nas_mode_mask("lte,lte", modes, 3, &mask) == 0);
	assert(mask == 0x04U);
	assert(uqmi_parse_nas_mode_mask("lte,all", modes, 3, &mask) == 0);
	assert(mask == 0x07U);
}

static void
test_empty_and_malformed_mode_lists_fail_closed(void)
{
	uint32_t mask = 0x12345678U;

	assert(uqmi_parse_nas_mode_mask(NULL, modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask(",", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask(",lte", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte,", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte,,umts", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("unknown", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("LTE", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask(" lte", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte ", modes, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte", NULL, 3, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte", modes, 0, &mask) == EINVAL);
	assert(uqmi_parse_nas_mode_mask("lte", modes, 3, NULL) == EINVAL);
	assert(mask == 0x12345678U);
}

int
main(void)
{
	test_valid_mode_lists();
	test_empty_and_malformed_mode_lists_fail_closed();
	puts("uqmi strict NAS mode-list parser: PASS");
	return 0;
}
