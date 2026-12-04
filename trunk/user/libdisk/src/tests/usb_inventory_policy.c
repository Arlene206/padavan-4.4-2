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
	assert(!usb_inventory_readlink_result_is_valid(7, 8, 0));
	assert(errno == ENAMETOOLONG);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(8, 8, 0));
	assert(errno == ENAMETOOLONG);

	errno = 0;
	assert(!usb_inventory_readlink_result_is_valid(1, 0, 0));
	assert(errno == EINVAL);
}

int
main(void)
{
	test_only_complete_inventory_snapshots_are_published();
	test_readlink_results_fail_closed();
	puts("USB inventory and sysfs readlink completeness policies: PASS");
	return 0;
}
