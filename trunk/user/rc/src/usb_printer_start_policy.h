#ifndef USB_PRINTER_START_POLICY_H
#define USB_PRINTER_START_POLICY_H

#include <errno.h>
#include <process_presence_start_policy.h>

/* The scan callback returns a tri-state inventory and a positive errno. */
typedef enum process_presence (*usb_printer_start_presence_fn)(
	void *context, int *scan_error);
/* The wait callback returns zero or a positive errno value. */
typedef int (*usb_printer_start_wait_fn)(unsigned int seconds,
					 void *context);

/*
 * Before stale PID-file removal or fork(), require a stable process
 * observation. Only UNKNOWN/EAGAIN is retried, within the bounded startup
 * probe budget. RUNNING suppresses a duplicate launch; ABSENT alone
 * authorizes a new launch. Other UNKNOWN states and invalid enum values
 * fail closed.
 */
static inline int
usb_printer_start_policy_preflight(
	usb_printer_start_presence_fn presence_fn,
	usb_printer_start_wait_fn wait_fn, void *context,
	enum process_presence *presence_out, int *scan_error_out,
	int *failure_status)
{
	unsigned int attempt;
	int scan_error, presence_errno, wait_status, wait_errno;
	enum process_presence presence;

	if (!failure_status || !presence_out) {
		if (failure_status)
			*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}
	*failure_status = 0;
	*presence_out = PROCESS_PRESENCE_UNKNOWN;
	if (scan_error_out)
		*scan_error_out = 0;
	if (!presence_fn || !wait_fn) {
		*failure_status = EINVAL;
		errno = EINVAL;
		return -1;
	}

	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS;
	     ++attempt) {
		scan_error = 0;
		errno = 0;
		presence = presence_fn(context, &scan_error);
		if (scan_error_out)
			*scan_error_out = scan_error;

		if (presence == PROCESS_PRESENCE_RUNNING ||
		    presence == PROCESS_PRESENCE_ABSENT) {
			*presence_out = presence;
			if (scan_error_out)
				*scan_error_out = 0;
			errno = 0;
			return 0;
		}

		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			presence_errno = scan_error > 0 ? scan_error : EIO;
			if (!process_presence_start_retryable_unknown(
				    presence, presence_errno)) {
				*failure_status = presence_errno;
				errno = presence_errno;
				return -1;
			}
		} else {
			*failure_status = EIO;
			errno = EIO;
			return -1;
		}

		if (attempt + 1U < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			errno = 0;
			wait_status = wait_fn(
				PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS, context);
			if (wait_status != 0) {
				wait_errno = wait_status > 0 ? wait_status :
					(errno > 0 ? errno : EIO);
				*failure_status = wait_errno;
				errno = wait_errno;
				return -1;
			}
		}
	}

	*failure_status = ETIMEDOUT;
	errno = ETIMEDOUT;
	return -1;
}

#endif /* USB_PRINTER_START_POLICY_H */
