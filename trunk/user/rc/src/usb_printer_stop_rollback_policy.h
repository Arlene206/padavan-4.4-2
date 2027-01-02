#ifndef __USB_PRINTER_STOP_ROLLBACK_POLICY_H__
#define __USB_PRINTER_STOP_ROLLBACK_POLICY_H__

#include <errno.h>

enum {
	USB_PRINTER_STOP_ROLLBACK_U2EC_BIT = (1U << 10),
	USB_PRINTER_STOP_ROLLBACK_LPD_BIT = (1U << 11)
};

#define USB_PRINTER_STOP_ROLLBACK_P910_BIT(port) (1U << (port))

/*
 * Record a daemon only after its executable-bound inventory scan completed.
 * A failed scan must abort the group stop before any member is modified.
 */
static inline int
usb_printer_stop_rollback_snapshot_record(unsigned int *running_mask,
					  unsigned int daemon_bit,
					  int presence_status,
					  int is_running)
{
	if (!running_mask || daemon_bit == 0 ||
	    (daemon_bit & (daemon_bit - 1U)) != 0 ||
	    (is_running != 0 && is_running != 1)) {
		errno = EINVAL;
		return EINVAL;
	}
	if (presence_status != 0) {
		int status = presence_status > 0 ? presence_status : EIO;

		errno = status;
		return status;
	}
	if (is_running)
		*running_mask |= daemon_bit;
	errno = 0;
	return 0;
}

/*
 * A partial group stop must restore its pre-stop members only when the
 * ownership snapshot completed. Never attempt rollback from UNKNOWN state.
 */
static inline int
usb_printer_stop_rollback_required(int snapshot_status, int stop_status)
{
	return snapshot_status == 0 && stop_status != 0;
}

/*
 * An aborted stop transaction must return its primary stop error even when
 * restoring a previously-running daemon also fails.
 */
static inline int
usb_printer_stop_rollback_result_errno(int stop_status, int stop_errno,
				       int rollback_status, int rollback_errno)
{
	if (stop_status != 0) {
		if (stop_errno > 0)
			return stop_errno;
		return stop_status > 0 ? stop_status : EIO;
	}
	if (rollback_status != 0) {
		if (rollback_errno > 0)
			return rollback_errno;
		return rollback_status > 0 ? rollback_status : EIO;
	}
	return 0;
}

#endif /* __USB_PRINTER_STOP_ROLLBACK_POLICY_H__ */
