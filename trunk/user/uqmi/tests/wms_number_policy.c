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
	assert(uqmi_wms_address_has_payload_after_prefix("123+INFO"));
	assert(!uqmi_wms_address_has_payload_after_prefix("+INFO"));
	assert(!uqmi_wms_address_has_payload_after_prefix("++123"));
	assert(!uqmi_wms_address_has_payload_after_prefix("+123ABC"));
	assert(!uqmi_wms_address_has_payload_after_prefix(NULL));
	assert(!uqmi_wms_address_has_payload_after_prefix(""));
	assert(!uqmi_wms_address_has_payload_after_prefix("+"));
}

static void
test_addresses_must_fit_seven_bit_encoder(void)
{
	assert(uqmi_wms_address_is_gsm_7bit_identity("12345"));
	assert(uqmi_wms_address_is_gsm_7bit_identity("+INFO"));
	assert(uqmi_wms_address_is_gsm_7bit_identity("service-code"));
	assert(uqmi_wms_address_is_gsm_7bit_identity("ABC xyz!?"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("\xc3\xa9"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("\xff"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("@"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("$"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("["));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("\\"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity("_"));
	assert(!uqmi_wms_address_is_gsm_7bit_identity(NULL));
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
