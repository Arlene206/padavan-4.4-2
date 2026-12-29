#ifndef DETECT_INTERNET_HOST_POLICY_H
#define DETECT_INTERNET_HOST_POLICY_H

#include <errno.h>
#include <stddef.h>

#include "ap_mode_read_policy.h"

#include "wan_nvram_status_policy.h"

typedef int (*detect_internet_nvram_get_fn)(void *context,
					     const char *param_name,
					     char **value);

/*
 * Preserve nvram_safe_get_int()'s missing/malformed/out-of-range fallback
 * while keeping a backend read error distinct from an ordinary default.
 */
static inline int
detect_internet_read_int_setting(detect_internet_nvram_get_fn get_value,
				 void *context, const char *param_name,
				 int minimum, int maximum, int fallback,
				 int *value)
{
	char *text = NULL;
	int read_result, saved_errno, status, parsed;

	if (!get_value || !param_name || !param_name[0] || !value)
		return EINVAL;
	*value = fallback;

	errno = 0;
	read_result = get_value(context, param_name, &text);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(read_result, saved_errno);
	if (status != 0)
		return status;
	if (read_result == 0)
		parsed = fallback;
	else {
		if (!text)
			return EIO;
		status = rc_wan_nvram_parse_int_value(text, &parsed);
		if (status != 0)
			parsed = fallback;
	}

	return rc_wan_nvram_int_range_status(
		0, parsed, minimum, maximum, fallback, value);
}

/*
 * Read a probe address and port as one caller-owned endpoint. The address is
 * copied before the port lookup can recycle the shared NVRAM cache. Callers
 * needing generation consistency must hold a transaction around the group.
 */

/*
 * Declared before the snapshot reader, which composes this endpoint helper.
 */
static inline int
detect_internet_read_endpoint(detect_internet_nvram_get_fn get_value,
			      void *context, const char *address_key,
			      const char *port_key, char *address,
			      size_t address_size, int *port);

/*
 * Read probe endpoints, polling mode and Router/AP mode under one NVRAM
 * transaction. A concurrent mode switch must not combine settings from
 * separate configuration generations.
 */
static inline int
detect_internet_read_probe_settings(
	detect_internet_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	const char *const *address_keys, const char *const *port_keys,
	unsigned int host_count, const char *poll_mode_key,
	const char *ap_mode_key,
	char addresses[][16], int ports[], int *poll_mode, int *ap_mode)
{
	char *ap_mode_text = NULL;
	unsigned int i;
	int ap_mode_read_result, ap_mode_read_errno;
	int api_result, saved_errno, status, end_status;

	if (!addresses || !ports || !poll_mode || !ap_mode)
		return EINVAL;
	*poll_mode = 0;
	*ap_mode = 0;
	if (host_count == 0 || host_count > 6U)
		return EINVAL;
	for (i = 0; i < host_count; ++i) {
		addresses[i][0] = '\0';
		ports[i] = 0;
	}
	if (!get_value || !begin_transaction || !end_transaction ||
	    !address_keys || !port_keys || !poll_mode_key || !poll_mode_key[0] ||
	    !ap_mode_key || !ap_mode_key[0])
		return EINVAL;
	for (i = 0; i < host_count; ++i) {
		if (!address_keys[i] || !address_keys[i][0] ||
		    !port_keys[i] || !port_keys[i][0])
			return EINVAL;
	}

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = 0;
	for (i = 0; i < host_count; ++i) {
		status = detect_internet_read_endpoint(
			get_value, context, address_keys[i], port_keys[i],
			addresses[i], 16U, &ports[i]);
		if (status != 0)
			break;
	}
	if (status == 0)
		status = detect_internet_read_int_setting(
			get_value, context, poll_mode_key, 0, 1, 0, poll_mode);
	if (status == 0) {
		errno = 0;
		ap_mode_read_result = get_value(context, ap_mode_key,
						&ap_mode_text);
		ap_mode_read_errno = errno;
		status = rc_ap_mode_read_status(
			ap_mode_read_result, ap_mode_read_errno,
			ap_mode_text, ap_mode);
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		for (i = 0; i < host_count; ++i) {
			addresses[i][0] = '\0';
			ports[i] = 0;
		}
		*poll_mode = 0;
		*ap_mode = 0;
	}
	return status;
}

static inline int
detect_internet_read_endpoint(detect_internet_nvram_get_fn get_value,
			      void *context, const char *address_key,
			      const char *port_key, char *address,
			      size_t address_size, int *port)
{
	int status;

	if (!get_value || !address_key || !address_key[0] ||
	    !port_key || !port_key[0] || !address || address_size == 0 ||
	    !port)
		return EINVAL;
	address[0] = '\0';
	*port = 0;

	status = rc_wan_nvram_copy_value(
		get_value, context, address_key, address, address_size);
	if (status != 0)
		return status;

	status = detect_internet_read_int_setting(
		get_value, context, port_key, 1, 65535, 53, port);
	if (status != 0) {
		address[0] = '\0';
		*port = 0;
	}
	return status;
}

/*
 * select() requires every descriptor passed to FD_SET() to be less than
 * FD_SETSIZE. Reject out-of-range descriptors before touching the fd_set.
 */
static inline int
detect_internet_select_fd_status(int fd, int fd_set_size)
{
	if (fd < 0 || fd_set_size <= 0)
		return EINVAL;
	if (fd >= fd_set_size)
		return EOVERFLOW;
	return 0;
}

/* Retry Linux select() after unrelated signals; pause/terminate must unwind. */
static inline int
detect_internet_select_should_retry(int select_status, int select_error,
				    int pause_received)
{
	return select_status < 0 && select_error == EINTR && !pause_received;
}

#define DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES 8U

/*
 * A handled signal can interrupt nonblocking connect() before select(). The
 * failed socket state is unspecified, so retry only with a fresh descriptor.
 * Pause/termination controls unwind instead of starting another connection.
 */
static inline int
detect_internet_connect_retry_fresh_socket(int connect_status,
					   int connect_errno,
					   int pause_received,
					   unsigned int interruptions)
{
	return connect_status < 0 && connect_errno == EINTR &&
	       !pause_received &&
	       interruptions < DETECT_INTERNET_CONNECT_MAX_EINTR_RETRIES;
}

/*
 * Socket cleanup must not replace the error from connect/select/getsockopt.
 * A missing operation errno is reported as EIO rather than leaking close().
 */
static inline int
detect_internet_connect_errno_after_close(int operation_status,
					  int operation_errno)
{
	if (operation_status == 0)
		return 0;
	return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Router/AP mode is part of the probe snapshot. Do not accept an unreadable
 * selector as the conservative AP fallback used by legacy boolean callers:
 * this monitor must defer its probe and retry the complete snapshot instead.
 */
static inline int
detect_internet_ap_mode_status(int read_status, int ap_mode_value,
			       int *ap_mode)
{
	if (!ap_mode)
		return EINVAL;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;
	if (ap_mode_value != 0 && ap_mode_value != 1)
		return EINVAL;
	*ap_mode = ap_mode_value;
	return 0;
}

#endif /* DETECT_INTERNET_HOST_POLICY_H */
