#include <assert.h>
#include <stdio.h>

#include "storage_hotplug_name_policy.h"

static void
test_fitting_names_are_accepted(void)
{
	assert(storage_hotplug_name_format_status(0, 32) == 0);
	assert(storage_hotplug_name_format_status(31, 32) == 0);
}

static void
test_truncation_is_rejected(void)
{
	assert(storage_hotplug_name_format_status(32, 32) == -1);
	assert(storage_hotplug_name_format_status(33, 32) == -1);
}

static void
test_snprintf_errors_are_rejected(void)
{
	assert(storage_hotplug_name_format_status(-1, 32) == -1);
}

static void
test_zero_capacity_is_rejected(void)
{
	assert(storage_hotplug_name_format_status(0, 0) == -1);
}

static void
test_decimal_tokens_require_complete_bounded_digits(void)
{
	unsigned int value = 77;

	assert(storage_hotplug_parse_decimal_token("0", 0, 2, &value) == 0);
	assert(value == 0);
	assert(storage_hotplug_parse_decimal_token("02", 0, 2, &value) == 0);
	assert(value == 2);
	assert(storage_hotplug_parse_decimal_token("1", 1, 2, &value) == 0);
	assert(value == 1);

	value = 77;
	assert(storage_hotplug_parse_decimal_token(NULL, 0, 2, &value) == -1);
	assert(value == 77);
	assert(storage_hotplug_parse_decimal_token("", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("3", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("-1", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("+1", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token(" 1", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("1 ", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("1x", 0, 2, &value) == -1);
	assert(storage_hotplug_parse_decimal_token("4294967296", 0, 4294967295U, &value) == -1);
	assert(value == 77);
}

static void
test_canonical_scsi_hotplug_device_names(void)
{
	assert(storage_hotplug_device_name_is_valid("sda", 0));
	assert(storage_hotplug_device_name_is_valid("sdaa", 0));
	assert(storage_hotplug_device_name_is_valid("sda1", 0));
	assert(storage_hotplug_device_name_is_valid("sdaa128", 0));

	assert(!storage_hotplug_device_name_is_valid(NULL, 0));
	assert(!storage_hotplug_device_name_is_valid("sd", 0));
	assert(!storage_hotplug_device_name_is_valid("sdA", 0));
	assert(!storage_hotplug_device_name_is_valid("sda0", 0));
	assert(!storage_hotplug_device_name_is_valid("sda01", 0));
	assert(!storage_hotplug_device_name_is_valid("sda0001", 0));
	assert(!storage_hotplug_device_name_is_valid("sda1x", 0));
	assert(!storage_hotplug_device_name_is_valid("sda/../x", 0));
	assert(!storage_hotplug_device_name_is_valid("/dev/sda", 0));
	assert(!storage_hotplug_device_name_is_valid("sda123456789012345678901234567890", 0));
}

static void
test_canonical_mmc_hotplug_device_names(void)
{
	assert(storage_hotplug_device_name_is_valid("mmcblk0", 1));
	assert(storage_hotplug_device_name_is_valid("mmcblk12", 1));
	assert(storage_hotplug_device_name_is_valid("mmcblk0p1", 1));
	assert(storage_hotplug_device_name_is_valid("mmcblk12p128", 1));

	assert(!storage_hotplug_device_name_is_valid(NULL, 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0boot0", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0rpmb", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0gp0", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0p0", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk00", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk01", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0p01", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0p1x", 1));
	assert(!storage_hotplug_device_name_is_valid("mmcblk0/../../etc", 1));
}

static void
test_canonical_storage_device_paths(void)
{
	assert(storage_hotplug_device_path_is_valid("/dev/sda", 0));
	assert(storage_hotplug_device_path_is_valid("/dev/sdaa128", 0));
	assert(storage_hotplug_device_path_is_valid("/dev/mmcblk0p2", 1));
	assert(!storage_hotplug_device_path_is_valid("/dev/mmcblk0p2", 0));

	assert(!storage_hotplug_device_path_is_valid(NULL, 1));
	assert(!storage_hotplug_device_path_is_valid("", 1));
	assert(!storage_hotplug_device_path_is_valid("sda1", 1));
	assert(!storage_hotplug_device_path_is_valid("/dev/sd", 0));
	assert(!storage_hotplug_device_path_is_valid("/dev/sda0", 0));
	assert(!storage_hotplug_device_path_is_valid("/dev/sda01", 0));
	assert(!storage_hotplug_device_path_is_valid("/dev/sda-backup", 0));
	assert(!storage_hotplug_device_path_is_valid("/dev/sda1-alias", 0));
	assert(!storage_hotplug_device_path_is_valid("/dev/disk/by-uuid/abc", 1));
	assert(!storage_hotplug_device_path_is_valid("/dev/mapper/vg-data", 1));
	assert(!storage_hotplug_device_path_is_valid("/dev/nvme0n1p1", 1));
}

int
main(void)
{
	test_fitting_names_are_accepted();
	test_truncation_is_rejected();
	test_snprintf_errors_are_rejected();
	test_zero_capacity_is_rejected();
	test_decimal_tokens_require_complete_bounded_digits();
	test_canonical_scsi_hotplug_device_names();
	test_canonical_mmc_hotplug_device_names();
	test_canonical_storage_device_paths();

	puts("storage hotplug share-name formatting policy: PASS");
	return 0;
}
