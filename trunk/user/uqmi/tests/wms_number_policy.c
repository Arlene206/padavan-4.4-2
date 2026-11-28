#include <assert.h>
#include <stdio.h>

#include "../uqmi-wms-number-policy.h"

static void
test_decimal_addresses_use_semi_octet_encoding(void)
{
	assert(uqmi_wms_number_is_decimal("1234567890"));
	assert(uqmi_wms_number_is_decimal("001234"));
	assert(uqmi_wms_number_is_decimal("+12345"));
	assert(!uqmi_wms_number_is_decimal(""));
}

static void
test_alphanumeric_addresses_use_gsm_7bit_encoding(void)
{
	assert(!uqmi_wms_number_is_decimal("alice"));
	assert(!uqmi_wms_number_is_decimal("12INFO"));
	assert(!uqmi_wms_number_is_decimal("service-code"));
	assert(!uqmi_wms_number_is_decimal("+"));
	assert(!uqmi_wms_number_is_decimal("++12345"));
	assert(!uqmi_wms_number_is_decimal("12+345"));
	assert(!uqmi_wms_number_is_decimal(NULL));
}

static void
test_address_must_contain_data_after_international_prefix(void)
{
	assert(uqmi_wms_address_has_payload_after_prefix("12345"));
	assert(uqmi_wms_address_has_payload_after_prefix("+12345"));
	assert(uqmi_wms_address_has_payload_after_prefix("INFO"));
	assert(!uqmi_wms_address_has_payload_after_prefix(NULL));
	assert(!uqmi_wms_address_has_payload_after_prefix(""));
	assert(!uqmi_wms_address_has_payload_after_prefix("+"));
}

static void
test_addresses_must_fit_seven_bit_encoder(void)
{
	assert(uqmi_wms_address_is_7bit_ascii("12345"));
	assert(uqmi_wms_address_is_7bit_ascii("+INFO"));
	assert(uqmi_wms_address_is_7bit_ascii("service-code"));
	assert(!uqmi_wms_address_is_7bit_ascii("\xc3\xa9"));
	assert(!uqmi_wms_address_is_7bit_ascii("\xff"));
	assert(!uqmi_wms_address_is_7bit_ascii(NULL));
}

int
main(void)
{
	test_decimal_addresses_use_semi_octet_encoding();
	test_alphanumeric_addresses_use_gsm_7bit_encoding();
	test_address_must_contain_data_after_international_prefix();
	test_addresses_must_fit_seven_bit_encoder();
	puts("uqmi WMS decimal/alphanumeric address validation: PASS");
	return 0;
}
