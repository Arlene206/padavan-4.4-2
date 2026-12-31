#include <stdio.h>
#include <string.h>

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
	static const unsigned char calibrated[EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00
	};
	static const unsigned char erased[EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};
	static const unsigned char adjacent_only[EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE + 1] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00
	};

	CHECK(eeprom_factory_txbf_should_enable(0, calibrated,
					       sizeof(calibrated)) == 1);
	CHECK(eeprom_factory_txbf_should_enable(0, erased,
					       sizeof(erased)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, adjacent_only,
					       EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, calibrated,
					       EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE - 1) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, calibrated,
					       EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE + 1) == 0);
	CHECK(eeprom_factory_txbf_should_enable(1, calibrated,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(-1, calibrated,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, NULL,
					       sizeof(calibrated)) == 0);
	CHECK(eeprom_factory_txbf_should_enable(0, calibrated, 0) == 0);
	return 0;
}

struct fake_country_nvram {
	const char *rt_value;
	const char *wl_value;
	int calls;
	int fail_call;
	int fail_status;
	int apply_before_fail;
	int rollback_fail_call;
	int rollback_fail_status;
	char operations[8];
};

static int
fake_country_nvram_set(void *context, const char *name, const char *value)
{
	struct fake_country_nvram *fake = context;
	int call = ++fake->calls;

	if (call > (int)sizeof(fake->operations))
		return EOVERFLOW;
	fake->operations[call - 1] =
		(strcmp(name, "rt_country_code") == 0) ? 'R' : 'W';

	if (call == fake->rollback_fail_call)
		return fake->rollback_fail_status;
	if (call == fake->fail_call && !fake->apply_before_fail)
		return fake->fail_status;

	if (strcmp(name, "rt_country_code") == 0)
		fake->rt_value = value;
	else if (strcmp(name, "wl_country_code") == 0)
		fake->wl_value = value;
	else
		return EINVAL;

	if (call == fake->fail_call)
		return fake->fail_status;
	return 0;
}

static int
test_country_code_default_pair_rolls_back_partial_writes(void)
{
	struct fake_country_nvram fake;
	int status, rollback_status;

	/* A failing second SET may have applied; restore both absent keys. */
	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 2;
	fake.fail_status = ENOSPC;
	fake.apply_before_fail = 1;
	status = eeprom_country_code_apply_defaults(
		fake_country_nvram_set, &fake, "US", 1, NULL, 1, NULL,
		&rollback_status);
	CHECK(status == ENOSPC);
	CHECK(rollback_status == 0);
	CHECK(fake.calls == 4);
	CHECK(memcmp(fake.operations, "RWWR", 4) == 0);
	CHECK(fake.rt_value == NULL);
	CHECK(fake.wl_value == NULL);

	/* Distinguish a pre-existing empty key from an absent key on rollback. */
	memset(&fake, 0, sizeof(fake));
	fake.rt_value = "";
	fake.fail_call = 2;
	fake.fail_status = EIO;
	fake.apply_before_fail = 1;
	status = eeprom_country_code_apply_defaults(
		fake_country_nvram_set, &fake, "GB", 1, "", 1, NULL,
		&rollback_status);
	CHECK(status == EIO);
	CHECK(rollback_status == 0);
	CHECK(fake.rt_value != NULL && fake.rt_value[0] == '\0');
	CHECK(fake.wl_value == NULL);
	CHECK(memcmp(fake.operations, "RWWR", 4) == 0);

	/* A failed first SET is also compensated, even when no later SET ran. */
	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 1;
	fake.fail_status = EACCES;
	fake.apply_before_fail = 1;
	status = eeprom_country_code_apply_defaults(
		fake_country_nvram_set, &fake, "CA", 1, NULL, 1, NULL,
		&rollback_status);
	CHECK(status == EACCES);
	CHECK(rollback_status == 0);
	CHECK(fake.calls == 2);
	CHECK(memcmp(fake.operations, "RR", 2) == 0);
	CHECK(fake.rt_value == NULL);
	CHECK(fake.wl_value == NULL);

	/* Report secondary rollback failure without replacing the primary error. */
	memset(&fake, 0, sizeof(fake));
	fake.fail_call = 2;
	fake.fail_status = ENOSPC;
	fake.apply_before_fail = 1;
	fake.rollback_fail_call = 3;
	fake.rollback_fail_status = EPERM;
	status = eeprom_country_code_apply_defaults(
		fake_country_nvram_set, &fake, "US", 1, NULL, 1, NULL,
		&rollback_status);
	CHECK(status == ENOSPC);
	CHECK(rollback_status == EPERM);
	CHECK(fake.calls == 4);
	CHECK(fake.rt_value == NULL);
	CHECK(fake.wl_value != NULL && strcmp(fake.wl_value, "US") == 0);

	/* Only confirmed absent/empty snapshots may be restored by this policy. */
	memset(&fake, 0, sizeof(fake));
	status = eeprom_country_code_apply_defaults(
		fake_country_nvram_set, &fake, "US", 1, "CA", 0, NULL,
		&rollback_status);
	CHECK(status == EINVAL);
	CHECK(rollback_status == 0);
	CHECK(fake.calls == 0);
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

	/* Firmware identity publication must preserve an earlier product-id failure. */
	status = eeprom_record_first_status(
		0, eeprom_nvram_set_temp_status(-1, EACCES));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(0, 0));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(0, 0));
	CHECK(status == EACCES);

	/* A final firmware-version publication failure must also abort startup. */
	status = eeprom_record_first_status(
		0, eeprom_nvram_set_temp_status(0, 0));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(0, 0));
	status = eeprom_record_first_status(
		status, eeprom_nvram_set_temp_status(-1, ENOSPC));
	CHECK(status == ENOSPC);

	/* The same status adapter is used for each required factory NVRAM write. */
	CHECK(eeprom_nvram_write_status(-1, EACCES) == EACCES);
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

	/* The CLI must report both factory-write and post-write readback failures. */
	CHECK(eeprom_mtd_write_verify_status(0, 0) == 0);
	CHECK(eeprom_mtd_write_verify_status(-1, 0) == -1);
	CHECK(eeprom_mtd_write_verify_status(1, 0) == 1);
	CHECK(eeprom_mtd_write_verify_status(0, -1) == -1);
	CHECK(eeprom_mtd_write_verify_status(0, 2) == 2);
	CHECK(eeprom_mtd_write_verify_status(-3, -1) == -3);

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
	CHECK(test_country_code_default_pair_rolls_back_partial_writes() == 0);
	CHECK(test_factory_nvram_required_writes_fail_closed() == 0);
	puts("EEPROM full-read and factory value validation policies: PASS");
	return 0;
}
