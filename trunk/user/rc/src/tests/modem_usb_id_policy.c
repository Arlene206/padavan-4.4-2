#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include "modem_node_identity_policy.h"

static void
test_valid_usb_ids(void)
{
	int value = -1;

	assert(modem_node_parse_usb_id("05c6", &value) == 0);
	assert(value == 0x05c6);
	assert(modem_node_parse_usb_id("0xf000", &value) == 0);
	assert(value == 0xf000);
	assert(modem_node_parse_usb_id("0XF000", &value) == 0);
	assert(value == 0xf000);
	assert(modem_node_parse_usb_id("0000", &value) == 0);
	assert(value == 0);
	assert(modem_node_parse_usb_id("FFFF", &value) == 0);
	assert(value == 0xffff);
}

static void
test_malformed_usb_ids_fail_without_changing_output(void)
{
	static const char * const invalid[] = {
		"", "0x", "g000", "05c6junk", " 05c6", "05c6 ",
		"-001", "+001", "0x-001", "12:34", "0x12g4"
	};
	int value;
	size_t index;

	for (index = 0; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
		value = 0x1234;
		assert(modem_node_parse_usb_id(invalid[index], &value) == EINVAL);
		assert(value == 0x1234);
	}
	value = 0x1234;
	assert(modem_node_parse_usb_id(NULL, &value) == EINVAL);
	assert(value == 0x1234);
	assert(modem_node_parse_usb_id("05c6", NULL) == EINVAL);
}

static void
test_usb_id_overflow_is_rejected(void)
{
	int value = 0x1234;

	assert(modem_node_parse_usb_id("10000", &value) == ERANGE);
	assert(value == 0x1234);
	assert(modem_node_parse_usb_id("0x10000", &value) == ERANGE);
	assert(value == 0x1234);
}

int
main(void)
{
	test_valid_usb_ids();
	test_malformed_usb_ids_fail_without_changing_output();
	test_usb_id_overflow_is_rejected();
	puts("USB modem strict hexadecimal VID/PID parser: PASS");
	return 0;
}
