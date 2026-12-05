#include <stdio.h>

#include "eeprom_mtd_read_policy.h"

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #condition); \
		return 1; \
	} \
} while (0)

static int
test_factory_mac_rejects_multicast_and_zero_addresses(void)
{
	static const unsigned char valid_mac[6] =
		{ 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };
	static const unsigned char local_unicast[6] =
		{ 0x02, 0x00, 0x00, 0x00, 0x00, 0x00 };
	static const unsigned char zero_mac[6] =
		{ 0, 0, 0, 0, 0, 0 };
	static const unsigned char multicast_mac[6] =
		{ 0x01, 0x00, 0x5e, 0x00, 0x00, 0x01 };
	static const unsigned char broadcast_mac[6] =
		{ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

	CHECK(eeprom_factory_mac_valid(valid_mac));
	CHECK(eeprom_factory_mac_valid(local_unicast));
	CHECK(!eeprom_factory_mac_valid(zero_mac));
	CHECK(!eeprom_factory_mac_valid(multicast_mac));
	CHECK(!eeprom_factory_mac_valid(broadcast_mac));
	CHECK(!eeprom_factory_mac_valid(NULL));
	return 0;
}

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
test_country_code_default_requires_confirmed_absence_or_empty_value(void)
{
	int needs_default = 0;

	CHECK(eeprom_factory_country_code_needs_default(
		0, 0, NULL, &needs_default) == 0);
	CHECK(needs_default == 1);
	CHECK(eeprom_factory_country_code_needs_default(
		1, 0, "US", &needs_default) == 0);
	CHECK(needs_default == 0);
	CHECK(eeprom_factory_country_code_needs_default(
		1, 0, "", &needs_default) == 0);
	CHECK(needs_default == 1);

	CHECK(eeprom_factory_country_code_needs_default(
		-1, EACCES, "US", &needs_default) == EACCES);
	CHECK(needs_default == 0);
	CHECK(eeprom_factory_country_code_needs_default(
		-1, 0, NULL, &needs_default) == EIO);
	CHECK(needs_default == 0);
	CHECK(eeprom_factory_country_code_needs_default(
		2, 0, "US", &needs_default) == EIO);
	CHECK(needs_default == 0);
	CHECK(eeprom_factory_country_code_needs_default(
		1, 0, NULL, &needs_default) == EIO);
	CHECK(needs_default == 0);
	CHECK(eeprom_factory_country_code_needs_default(
		0, 0, NULL, NULL) == EINVAL);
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

static int
test_factory_txbf_requires_complete_non_erased_calibration(void)
{
	static const unsigned char calibrated[4] = { 0xff, 0x00, 0xff, 0xff };
	static const unsigned char erased[4] = { 0xff, 0xff, 0xff, 0xff };

	CHECK(eeprom_factory_txbf_should_enable(0, calibrated,
					       sizeof(calibrated)) == 1);
	CHECK(eeprom_factory_txbf_should_enable(0, erased,
					       sizeof(erased)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(1, calibrated,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(-1, calibrated,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, NULL,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, calibrated, 0) == 0);
	return 0;
}

static int
test_factory_nvram_required_writes_fail_closed(void)
{
	int status = 0;

	/* A failed regulatory write must survive a later successful WPS write. */
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(-1, EACCES));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(0, 0));
	CHECK(status == EACCES);

	/* A successful regulatory write must not hide a failed WPS publication. */
	status = eeprom_record_first_status(
		0, eeprom_nvram_set_temp_status(0, 0));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(-1, ENOSPC));
	CHECK(status == ENOSPC);

	/* The same status adapter is used for each required factory NVRAM write. */
	CHECK(eeprom_nvram_set_temp_status(-1, EACCES) == EACCES);
	/* Preserve explicit positive status returns and normalize errno-less failure. */
	CHECK(eeprom_nvram_set_temp_status(17, EACCES) == 17);
	CHECK(eeprom_nvram_set_temp_status(-1, 0) == EIO);
	CHECK(eeprom_nvram_set_temp_status(0, EACCES) == 0);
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

	CHECK(eeprom_mtd_write_complete(0));
	CHECK(!eeprom_mtd_write_complete(1));
	CHECK(!eeprom_mtd_write_complete(-1));

	CHECK(eeprom_record_first_status(0, 0) == 0);
	CHECK(eeprom_record_first_status(0, -1) == -1);
	CHECK(eeprom_record_first_status(0, 17) == 17);
	CHECK(eeprom_record_first_status(-5, -1) == -5);
	CHECK(eeprom_record_first_status(23, -1) == 23);
	CHECK(test_factory_mac_rejects_multicast_and_zero_addresses() == 0);
	CHECK(test_factory_country_code_requires_two_ascii_letters() == 0);
	CHECK(test_country_code_default_requires_confirmed_absence_or_empty_value() == 0);
	CHECK(test_factory_wps_pin_rejects_any_invalid_digit() == 0);
	CHECK(test_factory_txbf_requires_complete_non_erased_calibration() == 0);
	CHECK(test_factory_nvram_required_writes_fail_closed() == 0);
	puts("EEPROM full-read and factory value validation policies: PASS");
	return 0;
}
