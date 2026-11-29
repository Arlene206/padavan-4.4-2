#include <stdio.h>

#include "eeprom_mtd_read_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_factory_country_code_requires_two_ascii_letters(void)
{
	CHECK(eeprom_factory_country_code_valid("US"));
	CHECK(eeprom_factory_country_code_valid("gb"));
	CHECK(!eeprom_factory_country_code_valid(NULL));
	CHECK(!eeprom_factory_country_code_valid(""));
	CHECK(!eeprom_factory_country_code_valid("U"));
	CHECK(!eeprom_factory_country_code_valid("U1"));
	CHECK(!eeprom_factory_country_code_valid("1S"));
	CHECK(!eeprom_factory_country_code_valid("U-"));
	CHECK(!eeprom_factory_country_code_valid("\xC3\xA9"));
	return 0;
}

static int
test_factory_wps_pin_rejects_any_invalid_digit(void)
{
	CHECK(eeprom_factory_wps_pin_valid("12345670"));
	CHECK(eeprom_factory_wps_pin_valid("00000000"));
	CHECK(!eeprom_factory_wps_pin_valid(NULL));
	CHECK(!eeprom_factory_wps_pin_valid("1234567"));
	CHECK(!eeprom_factory_wps_pin_valid("1234567x"));
	CHECK(!eeprom_factory_wps_pin_valid("123x5678"));
	CHECK(!eeprom_factory_wps_pin_valid("x2345678"));
	CHECK(!eeprom_factory_wps_pin_valid("1234 678"));
	CHECK(!eeprom_factory_wps_pin_valid("\xFF" "1234567"));
	return 0;
}

int
main(void)
{
	CHECK(eeprom_mtd_read_complete(0));
	CHECK(!eeprom_mtd_read_complete(1));  /* Short read. */
	CHECK(!eeprom_mtd_read_complete(3));  /* lseek failure is positive. */
	CHECK(!eeprom_mtd_read_complete(-1));
	CHECK(!eeprom_mtd_read_complete(-2));
	CHECK(!eeprom_mtd_read_complete(-4));

	CHECK(eeprom_record_first_status(0, 0) == 0);
	CHECK(eeprom_record_first_status(0, -1) == -1);
	CHECK(eeprom_record_first_status(0, 17) == 17);
	CHECK(eeprom_record_first_status(-5, -1) == -5);
	CHECK(eeprom_record_first_status(23, -1) == 23);
	CHECK(test_factory_country_code_requires_two_ascii_letters() == 0);
	CHECK(test_factory_wps_pin_rejects_any_invalid_digit() == 0);
	puts("EEPROM full-read and factory string validation policies: PASS");
	return 0;
}
