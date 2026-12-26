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

static void
test_semioctet_encoder_counts_odd_digit_octets(void)
{
	unsigned char encoded[3];
	int length;

	length = uqmi_wms_encode_semioctets(encoded, "1");
	assert(length == 1 && encoded[0] == 0xf1);
	length = uqmi_wms_encode_semioctets(encoded, "12");
	assert(length == 1 && encoded[0] == 0x21);
	length = uqmi_wms_encode_semioctets(encoded, "123");
	assert(length == 2 && encoded[0] == 0x21 && encoded[1] == 0xf3);
	length = uqmi_wms_encode_semioctets(encoded, "1234");
	assert(length == 2 && encoded[0] == 0x21 && encoded[1] == 0x43);
	length = uqmi_wms_encode_semioctets(encoded, "12345");
	assert(length == 3 && encoded[0] == 0x21 &&
	       encoded[1] == 0x43 && encoded[2] == 0xf5);
}

static void
test_semioctet_encoder_rejects_invalid_input_without_partial_write(void)
{
	unsigned char encoded[2];
	int length;

	encoded[0] = 0xaa;
	encoded[1] = 0xbb;
	length = uqmi_wms_encode_semioctets(encoded, "12x4");
	assert(length == -1);
	assert(encoded[0] == 0xaa && encoded[1] == 0xbb);
	assert(uqmi_wms_encode_semioctets(encoded, "") == -1);
	assert(uqmi_wms_encode_semioctets(encoded, NULL) == -1);
	assert(uqmi_wms_encode_semioctets(NULL, "12") == -1);
}

int
main(void)
{
	test_decimal_addresses_use_semi_octet_encoding();
	test_alphanumeric_addresses_use_gsm_7bit_encoding();
	test_address_must_contain_data_after_international_prefix();
	test_addresses_must_fit_seven_bit_encoder();
	test_semioctet_encoder_counts_odd_digit_octets();
	test_semioctet_encoder_rejects_invalid_input_without_partial_write();
	puts("uqmi WMS decimal/alphanumeric address encoding: PASS");
	return 0;
}
