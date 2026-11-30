#include <assert.h>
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

int
main(void)
{
	test_only_complete_inventory_snapshots_are_published();
	puts("USB inventory snapshot completeness policy: PASS");
	return 0;
}
