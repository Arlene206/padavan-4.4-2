#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "usb_printer_stop_rollback_policy.h"

static void
test_snapshot_records_only_verified_running_daemons(void)
{
	unsigned int mask = 0;

	assert(usb_printer_stop_rollback_snapshot_record(&mask, 1U, 0, 1) == 0);
	assert(mask == 1U);
	assert(usb_printer_stop_rollback_snapshot_record(&mask, 2U, 0, 0) == 0);
	assert(mask == 1U);
	assert(usb_printer_stop_rollback_snapshot_record(&mask, 4U, 0, 1) == 0);
	assert(mask == 5U);
}

static void
test_legacy_p910nd_alias_shares_port_zero_rollback_slot(void)
{
	unsigned int mask = 0;
	unsigned int p9100_bit = USB_PRINTER_STOP_ROLLBACK_P910_BIT(0);

	/* Legacy "p910nd" and current "p9100d" both serve TCP port 9100. */
	assert(p9100_bit == 1U);
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, p9100_bit, 0, 1) == 0);
	assert(mask == p9100_bit);
	/* Recording the current name is idempotent with the legacy alias. */
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, USB_PRINTER_STOP_ROLLBACK_P910_BIT(0), 0, 1) == 0);
	assert(mask == p9100_bit);
}

static void
test_unknown_inventory_aborts_snapshot_without_mutating_mask(void)
{
	unsigned int mask = 5U;

	errno = 0;
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, 8U, EACCES, 1) == EACCES);
	assert(errno == EACCES);
	assert(mask == 5U);

	errno = 0;
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, 8U, -1, 1) == EIO);
	assert(errno == EIO);
	assert(mask == 5U);
}

static void
test_invalid_snapshot_arguments_fail_closed(void)
{
	unsigned int mask = 0;

	assert(usb_printer_stop_rollback_snapshot_record(
		NULL, 1U, 0, 1) == EINVAL);
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, 0U, 0, 1) == EINVAL);
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, 3U, 0, 1) == EINVAL);
	assert(usb_printer_stop_rollback_snapshot_record(
		&mask, 1U, 0, 2) == EINVAL);
	assert(mask == 0U);
}

static void
test_failed_group_stop_requires_a_complete_snapshot_before_restore(void)
{
	assert(usb_printer_stop_rollback_required(0, EBUSY));
	assert(usb_printer_stop_rollback_required(0, -1));
	assert(!usb_printer_stop_rollback_required(EACCES, EBUSY));
	assert(!usb_printer_stop_rollback_required(0, 0));
}

static void
test_original_stop_errno_wins_over_rollback_failure(void)
{
	assert(usb_printer_stop_rollback_result_errno(
		-1, EBUSY, -1, EIO) == EBUSY);
	assert(usb_printer_stop_rollback_result_errno(
		EACCES, 0, EIO, EIO) == EACCES);
	assert(usb_printer_stop_rollback_result_errno(
		-1, 0, EIO, EIO) == EIO);
}

static void
test_rollback_errno_is_reported_when_no_stop_failed(void)
{
	assert(usb_printer_stop_rollback_result_errno(
		0, 0, -1, EACCES) == EACCES);
	assert(usb_printer_stop_rollback_result_errno(
		0, 0, EIO, 0) == EIO);
	assert(usb_printer_stop_rollback_result_errno(
		0, 0, 0, 0) == 0);
}

int
main(void)
{
	test_snapshot_records_only_verified_running_daemons();
	test_legacy_p910nd_alias_shares_port_zero_rollback_slot();
	test_unknown_inventory_aborts_snapshot_without_mutating_mask();
	test_invalid_snapshot_arguments_fail_closed();
	test_failed_group_stop_requires_a_complete_snapshot_before_restore();
	test_original_stop_errno_wins_over_rollback_failure();
	test_rollback_errno_is_reported_when_no_stop_failed();
	puts("USB printer firmware-stop rollback policy: PASS");
	return 0;
}
