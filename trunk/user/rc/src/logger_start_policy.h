#ifndef RC_LOGGER_START_POLICY_H
#define RC_LOGGER_START_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "service_start_status.h"

/* Preserve the first failure while attempting both logger daemons. */
static inline int
rc_logger_start_status(int syslog_status, int klog_status)
{
	return syslog_status != 0 ? syslog_status : klog_status;
}

/* Preserve the first syslog configuration failure: remote NVRAM, then TZ. */
static inline int
rc_logger_syslog_config_status(int remote_config_status, int timezone_status)
{
	/*
	 * setenv_tz() follows the legacy -1/errno convention on some failures.
	 * Convert negative results before the caller publishes errno; preserve
	 * positive errno-style results and the chronological first failure.
	 */
	if (remote_config_status != 0)
		return remote_config_status > 0 ? remote_config_status : EIO;
	if (timezone_status > 0)
		return timezone_status;
	return timezone_status < 0 ? EIO : 0;
}

/*
 * The optional logger-settling interval occurs between syslogd and klogd.
 * Keep that error in the same first-failure order without skipping klogd.
 */
static inline int
rc_logger_start_status_with_wait(int syslog_status, int wait_status,
				 int klog_status)
{
	if (syslog_status != 0)
		return syslog_status;
	if (wait_status != 0)
		return wait_status;
	return klog_status;
}

/*
 * Retain the errno belonging to the first failed logger phase. Starting klogd
 * and reporting diagnostics must not replace an earlier syslogd or wait error.
 */
static inline int
rc_logger_start_status_with_errno(int syslog_status, int syslog_errno,
				  int wait_status, int wait_errno,
				  int klog_status, int klog_errno,
				  int *failure_errno)
{
	int status;

	if (!failure_errno)
		return EINVAL;

	status = rc_logger_start_status_with_wait(
		syslog_status, wait_status, klog_status);
	if (syslog_status != 0)
		*failure_errno = rc_service_start_failure_errno(
			syslog_status, syslog_errno);
	else if (wait_status != 0)
		*failure_errno = rc_service_start_failure_errno(
			wait_status, wait_errno);
	else if (klog_status != 0)
		*failure_errno = rc_service_start_failure_errno(
			klog_status, klog_errno);
	else
		*failure_errno = 0;

	return status;
}

/* Checked NVRAM reads use 1=present, 0=missing, -1=backend/close error. */
static inline int
rc_logger_nvram_read_status(int api_result, int saved_errno)
{
	if (api_result == 0 || api_result == 1)
		return 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return EIO;
}

/* Copy an optional address before the next transaction read invalidates cache. */
static inline int
rc_logger_nvram_address_status(int api_result, int saved_errno,
			       const char *value, char *destination,
			       size_t destination_size)
{
	size_t length;
	int status;

	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';
	status = rc_logger_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		return value ? EIO : 0;
	if (!value)
		return EIO;

	length = strlen(value);
	/* Oversized/invalid legacy values simply disable remote logging. */
	if (length >= destination_size)
		return 0;
	memcpy(destination, value, length + 1);
	return 0;
}

/*
 * Match nvram_safe_get_int("log_port", 514, 1, 65535) for readable values,
 * but keep a backend fault distinct so remote logging is reported degraded.
 * atoi() accepted a decimal prefix; strtol() preserves that compatibility
 * while safely mapping overflow and out-of-range values to the 514 default.
 */
static inline int
rc_logger_nvram_port_status(int api_result, int saved_errno,
			    const char *value, int default_port,
			    int minimum, int maximum, int *port)
{
	char *end;
	long parsed;
	int status;

	if (!port || minimum > maximum || default_port < minimum ||
	    default_port > maximum)
		return EINVAL;
	*port = default_port;
	status = rc_logger_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		return value ? EIO : 0;
	if (!value)
		return EIO;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (end == value || errno == ERANGE || parsed < minimum || parsed > maximum)
		return 0;
	if (errno != 0)
		return errno;

	*port = (int)parsed;
	return 0;
}

/* Defer remote logging until LAN is ready when the destination is unknown. */
static inline int
rc_logger_remote_start_deferred(int read_status, const char *value,
				int *defer_until_lan)
{
	if (!defer_until_lan)
		return EINVAL;
	*defer_until_lan = 1;
	if (read_status != 0)
		return read_status;
	if (!value)
		return EIO;
	*defer_until_lan = value[0] != '\0';
	return 0;
}

#endif
