#ifndef PADAVAN_USB_INVENTORY_POLICY_H
#define PADAVAN_USB_INVENTORY_POLICY_H

/*
 * The USB bus file is a single inventory snapshot. A partial read, truncated
 * record, allocation failure, or close error must never publish a prefix.
 */
static int
usb_inventory_snapshot_is_complete(int read_error, int truncated_line,
				    int allocation_error, int close_error)
{
	return read_error == 0 && truncated_line == 0 &&
	       allocation_error == 0 && close_error == 0;
}

#endif
