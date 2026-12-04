#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "usb_inventory_policy.h"

static void
test_only_complete_inventory_snapshots_are_published(void)
{
	assert(usb_inventory_snapshot_is_complete(0, 0, 0, 0));

	assert(!usb_inventory_snapshot_is_complete(1, 0, 0, 0));
	assert(!usb_inventory_snapshot_is_complete(0, 1, 0, 0));
	assert(!usb_inventory_snapshot_is_complete(0, 0, 1, 0));
	assert(!usb_inventory_snapshot_is_complete(0, 0, 0, 1));

	assert(!usb_inventory_snapshot_is_complete(-1, 0, 0, 0));
	assert(!usb_inventory_snapshot_is_complete(0, -1, 0, 0));
	assert(!usb_inventory_snapshot_is_complete(0, 0, -1, 0));
	assert(!usb_inventory_snapshot_is_complete(0, 0, 0, -1));

	assert(!usb_inventory_snapshot_is_complete(1, 1, 1, 1));
}

static void
test_readlink_results_fail_closed(void)
{
	assert(usb_inventory_readlink_result_is_valid(3, 8, 0));
	assert(errno == 0);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(-1, 8, EACCES));
	assert(errno == EACCES);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(-1, 8, 0));
	assert(errno == EIO);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(0, 8, 0));
	assert(errno == EIO);

	errno = 0;
	assert(usb_inventory_readlink_result_is_valid(7, 8, 0));
	assert(errno == 0);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(8, 8, 0));
	assert(errno == ENAMETOOLONG);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(1, 0, 0));
	assert(errno == EINVAL);
}

static void
test_usb_bus_integer_fields_are_strict(void)
{
	const char row[] =
		"T: Bus=01 Lev=01 Prnt=01 Port=00 Cnt=01 Dev#=  7 Spd=480 MxCh=4\n";
	unsigned long value;

	assert(usb_inventory_parse_unsigned_field(
		row, "Prnt=", 10, 127, &value) == 0);
	assert(value == 1);
	assert(usb_inventory_parse_unsigned_field(
		row, "Port=", 10, 1, &value) == 0);
	assert(value == 0);
	assert(usb_inventory_parse_unsigned_field(
		row, "Dev#=", 10, 127, &value) == 0);
	assert(value == 7);

	assert(usb_inventory_parse_unsigned_field(
		"T: Port=01 ", "Port=", 10, 1, &value) == 0);
	assert(value == 1);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=02 ", "Port=", 10, 1, &value) == -1);
	assert(errno == ERANGE);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=x ", "Port=", 10, 1, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=1x ", "Port=", 10, 2, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: XPort=01 ", "Port=", 10, 1, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=01 Port=00 ", "Port=", 10, 1, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=999999999999999999999999 ", "Port=", 10,
		127, &value) == -1);
	assert(errno == ERANGE);
}

int
main(void)
{
	test_only_complete_inventory_snapshots_are_published();
	test_readlink_results_fail_closed();
	test_usb_bus_integer_fields_are_strict();
	puts("USB inventory, sysfs readlink and USB bus field policies: PASS");
	return 0;
}
