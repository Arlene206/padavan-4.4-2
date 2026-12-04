#ifndef PADAVAN_USB_INVENTORY_POLICY_H
#define PADAVAN_USB_INVENTORY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * The USB bus file is a single inventory snapshot. A partial read, truncated
 * record, allocation failure, or close error must never publish a prefix.
 */
static inline int
usb_inventory_snapshot_is_complete(int read_error, int truncated_line,
				    int allocation_error, int close_error)
{
	return read_error == 0 && truncated_line == 0 &&
	       allocation_error == 0 && close_error == 0;
}

/*
 * Validate readlink(2) output before treating a sysfs path as complete.
 * readlink does not append NUL and a full buffer may be a truncated target.
 */
static inline int
usb_inventory_readlink_result_is_valid(ssize_t length, size_t buffer_size,
                                        int read_error)
{
	if (buffer_size == 0) {
		errno = EINVAL;
		return 0;
	}
	if (length < 0) {
		errno = read_error > 0 ? read_error : EIO;
		return 0;
	}
	if (length == 0) {
		errno = EIO;
		return 0;
	}
	if ((size_t)length >= buffer_size) {
		errno = ENAMETOOLONG;
		return 0;
	}
	errno = 0;
	return 1;
}

#endif
