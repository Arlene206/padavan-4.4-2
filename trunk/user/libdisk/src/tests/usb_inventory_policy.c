#include <assert.h>
#include <errno.h>
#include <limits.h>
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
		row, "Prnt=", 10, 127, 0, &value) == 0);
	assert(value == 1);
	assert(usb_inventory_parse_unsigned_field(
		row, "Port=", 10, 1, 0, &value) == 0);
	assert(value == 0);
	assert(usb_inventory_parse_unsigned_field(
		row, "Dev#=", 10, 127, 0, &value) == 0);
	assert(value == 7);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Prnt=128 ", "Prnt=", 10, 127, 0, &value) == -1);
	assert(errno == ERANGE);
	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=128 ", "Port=", 10, 127, 0, &value) == -1);
	assert(errno == ERANGE);
	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Dev#=128 ", "Dev#=", 10, 127, 0, &value) == -1);
	assert(errno == ERANGE);

	assert(usb_inventory_parse_unsigned_field(
		"T: Port=01 ", "Port=", 10, 1, 0, &value) == 0);
	assert(value == 1);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=02 ", "Port=", 10, 1, 0, &value) == -1);
	assert(errno == ERANGE);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=x ", "Port=", 10, 1, 0, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=1x ", "Port=", 10, 2, 0, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: XPort=01 ", "Port=", 10, 1, 0, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=01 Port=00 ", "Port=", 10, 1, 0, &value) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"T: Port=999999999999999999999999 ", "Port=", 10,
		127, 0, &value) == -1);
	assert(errno == ERANGE);

	assert(usb_inventory_parse_unsigned_field(
		"D: Cls=09(hub) Sub=00 Prot=01 ", "Cls=", 16, 255, 1,
		&value) == 0);
	assert(value == 9);
	assert(usb_inventory_parse_unsigned_field(
		"P: Vendor=1d6b ProdID=0002 ", "Vendor=", 16, 65535, 0,
		&value) == 0);
	assert(value == 0x1d6b);
	errno = 0;
	assert(usb_inventory_parse_unsigned_field(
		"D: Cls=09(hub Sub=00 ", "Cls=", 16, 255, 1, &value) == -1);
	assert(errno == EPROTO);
}

static void
test_usb_sysfs_numeric_attributes_are_strict(void)
{
	unsigned long value = 99;

	assert(usb_inventory_parse_decimal_attribute("0", 255, &value) == 0);
	assert(value == 0);
	assert(usb_inventory_parse_decimal_attribute("127", 127, &value) == 0);
	assert(value == 127);
	assert(usb_inventory_parse_decimal_attribute("255", 255, &value) == 0);
	assert(value == 255);

	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("256", 255, &value) == -1);
	assert(errno == ERANGE);
	assert(value == 255);

	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("-1", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("+1", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("1x", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute(" 1", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("1 ", 255, &value) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute(
		"999999999999999999999999999999999999", ULONG_MAX, &value) == -1);
	assert(errno == ERANGE);

	errno = 0;
	assert(usb_inventory_parse_decimal_attribute("1", 255, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(usb_inventory_parse_decimal_attribute(NULL, 255, &value) == -1);
	assert(errno == EINVAL);
}

static void
test_usb_endpoint_directory_names_are_strict(void)
{
	assert(usb_inventory_endpoint_name_is_valid("ep_01"));
	assert(usb_inventory_endpoint_name_is_valid("ep_81"));
	assert(usb_inventory_endpoint_name_is_valid("ep_ff"));
	assert(usb_inventory_endpoint_name_is_valid("ep_A3"));

	assert(!usb_inventory_endpoint_name_is_valid(NULL));
	assert(!usb_inventory_endpoint_name_is_valid(""));
	assert(!usb_inventory_endpoint_name_is_valid("ep_"));
	assert(!usb_inventory_endpoint_name_is_valid("ep_1"));
	assert(!usb_inventory_endpoint_name_is_valid("ep_123"));
	assert(!usb_inventory_endpoint_name_is_valid("ep_x1"));
	assert(!usb_inventory_endpoint_name_is_valid("ep_81x"));
	assert(!usb_inventory_endpoint_name_is_valid("xep_81"));
	assert(!usb_inventory_endpoint_name_is_valid("ep_/1"));
}

static void
test_usb_endpoint_attributes_require_exact_hex_byte(void)
{
	unsigned long attributes = 99;

	assert(usb_inventory_parse_endpoint_attributes("03\n", &attributes) == 0);
	assert(attributes == 0x03);
	assert(usb_inventory_parse_endpoint_attributes("02\r\n", &attributes) == 0);
	assert(attributes == 0x02);
	assert(usb_inventory_parse_endpoint_attributes("aF", &attributes) == 0);
	assert(attributes == 0xaf);
	assert(usb_inventory_parse_endpoint_attributes("00\n", &attributes) == 0);
	assert(attributes == 0x00);

	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("03junk\n", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("03\njunk", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("03\r", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("03\rjunk", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("3\n", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("003\n", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("0g\n", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("", &attributes) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes(NULL, &attributes) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(usb_inventory_parse_endpoint_attributes("03", NULL) == -1);
	assert(errno == EINVAL);
}

static int
scan_usb_bus_text(const char *contents, int root_port_mask, int port_swap)
{
	FILE *stream = tmpfile();
	int result;

	assert(stream != NULL);
	assert(fputs(contents, stream) >= 0);
	rewind(stream);
	result = usb_inventory_scan_bus_presence(
		stream, root_port_mask, port_swap);
	assert(fclose(stream) == 0);
	return result;
}

static void
test_usb_bus_presence_scans_complete_topology(void)
{
	const char *root_hub =
		"T: Bus=01 Lev=01 Prnt=00 Port=00 Cnt=00 Dev#=  1 Spd=480 MxCh=2\n";
	const char *port_zero =
		"T: Bus=01 Lev=02 Prnt=01 Port=00 Cnt=01 Dev#=  2 Spd=480 MxCh=0\n";
	const char *port_one =
		"T: Bus=01 Lev=02 Prnt=01 Port=01 Cnt=01 Dev#=  3 Spd=480 MxCh=0\n";
	const char *hub_child =
		"T: Bus=01 Lev=03 Prnt=02 Port=00 Cnt=01 Dev#=  4 Spd=480 MxCh=0\n";
	char full[512];

	assert(usb_inventory_root_port_bit(0, 0) == 0x1);
	assert(usb_inventory_root_port_bit(1, 0) == 0x2);
	assert(usb_inventory_root_port_bit(0, 1) == 0x2);
	assert(usb_inventory_root_port_bit(1, 1) == 0x1);
	errno = 0;
	assert(usb_inventory_root_port_bit(2, 0) == -1);
	assert(errno == ERANGE);
	errno = 0;
	assert(usb_inventory_root_port_bit(0, 2) == -1);
	assert(errno == EINVAL);

	assert(scan_usb_bus_text(root_hub, 1, 0) == 0);
	assert(scan_usb_bus_text(port_zero, 1, 0) == 0x1);
	assert(scan_usb_bus_text(port_one, 1, 0) == 0x2);
	assert(scan_usb_bus_text(port_zero, 1, 1) == 0x2);
	assert(scan_usb_bus_text(port_one, 1, 1) == 0x1);
	assert(scan_usb_bus_text(hub_child, 1, 0) == 0);
	assert(scan_usb_bus_text(hub_child, 0, 0) == 1);

	snprintf(full, sizeof(full), "%s%s%s", root_hub, port_zero, port_one);
	assert(scan_usb_bus_text(full, 1, 0) == 0x3);
	/* A malformed row after both ports are seen still invalidates the scan. */
	{
		char late_bad[640];
		snprintf(late_bad, sizeof(late_bad), "%sT: Bus=01 Prnt=x Port=00\n", full);
		errno = 0;
		assert(scan_usb_bus_text(late_bad, 1, 0) == -1);
		assert(errno == EPROTO);
	}

	errno = 0;
	assert(scan_usb_bus_text("", 1, 0) == -1);
	assert(errno == EIO);
	errno = 0;
	assert(scan_usb_bus_text("H: Bus=01\n", 1, 0) == -1);
	assert(errno == EIO);
	errno = 0;
	assert(scan_usb_bus_text("T: Bus=01 Prnt=00 Port=00", 1, 0) == -1);
	assert(errno == EIO);
	errno = 0;
	assert(scan_usb_bus_text(
		"T: Bus=01 Prnt=01 Port=02 Cnt=01 Dev#= 2\n", 1, 0) == -1);
	assert(errno == ERANGE);
	errno = 0;
	assert(scan_usb_bus_text(
		"T: Bus=01 Prnt=01 Cnt=01 Dev#= 2\n", 1, 0) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(scan_usb_bus_text(
		"T: Bus=01 Prnt=x Port=00\n", 1, 0) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(scan_usb_bus_text(
		"T: Bus=01 Prnt=01 Port=00\n", 0, 1) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_only_complete_inventory_snapshots_are_published();
	test_readlink_results_fail_closed();
	test_usb_bus_integer_fields_are_strict();
	test_usb_sysfs_numeric_attributes_are_strict();
	test_usb_bus_presence_scans_complete_topology();
	test_usb_endpoint_directory_names_are_strict();
	test_usb_endpoint_attributes_require_exact_hex_byte();
	puts("USB inventory, bus presence and strict endpoint attribute policies: PASS");
	return 0;
}
