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

static void
test_valid_acquisition_preferences(void)
{
	uint32_t preference = 99U;

	assert(uqmi_parse_nas_acquisition_preference("auto", &preference) == 0);
	assert(preference == 0U);
	assert(uqmi_parse_nas_acquisition_preference("gsm", &preference) == 0);
	assert(preference == 1U);
	assert(uqmi_parse_nas_acquisition_preference("wcdma", &preference) == 0);
	assert(preference == 2U);
}

static void
test_invalid_acquisition_preferences_fail_closed(void)
{
	uint32_t preference = 99U;

	assert(uqmi_parse_nas_acquisition_preference(NULL, &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("automatic", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("gsm-wcdma", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("GSM", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("wcdma ", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("lte", &preference) == EINVAL);
	assert(uqmi_parse_nas_acquisition_preference("auto", NULL) == EINVAL);
	assert(preference == 99U);
}

int
main(void)
{
	test_valid_mode_lists();
	test_empty_and_malformed_mode_lists_fail_closed();
	test_valid_acquisition_preferences();
	test_invalid_acquisition_preferences_fail_closed();
	puts("uqmi strict NAS mode-list and acquisition preference parsers: PASS");
	return 0;
}
