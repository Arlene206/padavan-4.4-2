/*
 * Resolve the LAN IPv6 service selector and its dependent reset settings
 * under one NVRAM transaction; never combine values from different UI commits.
 */
#ifndef LAN6_RESET_SNAPSHOT_POLICY_H
#define LAN6_RESET_SNAPSHOT_POLICY_H
#include <errno.h>
#include <arpa/inet.h>
#include <stddef.h>
#include <string.h>
#include "ipv6_service_type_policy.h"
#include "wan_nvram_status_policy.h"
#define LAN6_RESET_SERVICE_VALUE_SIZE 32

static inline int
lan6_reset_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	int native_static_type, int sixin4_type,
	int six2four_type, int sixrd_type,
	const char *service_key, const char *auto_key,
	const char *address_key, const char *size_key,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	int *ipv6_type,
	char *auto_value, size_t auto_size,
	char *address, size_t address_size,
	char *prefix_size, size_t prefix_size_size)
{
	char service_value[LAN6_RESET_SERVICE_VALUE_SIZE] = {0};
	int selected_type = disabled_type;
	int api_result, saved_errno, status, end_status;
	int needs_address;

	if (!ipv6_type || !auto_value || auto_size == 0 ||
	    !address || address_size == 0 ||
	    !prefix_size || prefix_size_size == 0)
		return EINVAL;

	*ipv6_type = disabled_type;
	auto_value[0] = '\0';
	address[0] = '\0';
	prefix_size[0] = '\0';

	if (!service_names || service_count == 0 ||
	    !service_key || !service_key[0] ||
	    !auto_key || !auto_key[0] ||
	    !address_key || !address_key[0] ||
	    !size_key || !size_key[0] ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = rc_wan_nvram_copy_value(
		get_value, context, service_key,
		service_value, sizeof(service_value));
	if (status == 0) {
		/* Missing/unknown selectors retain the legacy disabled fallback. */
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names, service_count,
			disabled_type, first_enabled_type, &selected_type);
	}

	needs_address = (selected_type != disabled_type &&
		selected_type != six2four_type && selected_type != sixrd_type);
	if (status == 0 && needs_address) {
		if (selected_type != native_static_type &&
		    selected_type != sixin4_type)
			status = rc_wan_nvram_copy_value(
				get_value, context, auto_key, auto_value, auto_size);
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, address_key, address, address_size);
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, size_key,
				prefix_size, prefix_size_size);
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		auto_value[0] = '\0';
		address[0] = '\0';
		prefix_size[0] = '\0';
		return status;
	}

	*ipv6_type = selected_type;
	return 0;
}

/*
 * Read a service selector and one dependent option from the same NVRAM
 * generation. Disabled IPv6 intentionally skips the option read.
 */
static inline int
lan6_service_option_snapshot_read_with(
	const char *const *service_names, unsigned int service_count,
	int disabled_type, int first_enabled_type,
	const char *service_key, const char *option_key,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	int *ipv6_type, char *option_value, size_t option_size)
{
	char service_value[LAN6_RESET_SERVICE_VALUE_SIZE] = {0};
	int selected_type = disabled_type;
	int api_result, saved_errno, status, end_status;

	if (!ipv6_type || !option_value || option_size == 0)
		return EINVAL;

	*ipv6_type = disabled_type;
	option_value[0] = '\0';

	if (!service_names || service_count == 0 ||
	    !service_key || !service_key[0] ||
	    !option_key || !option_key[0] ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = rc_wan_nvram_copy_value(
		get_value, context, service_key,
		service_value, sizeof(service_value));
	if (status == 0)
		status = ipv6_service_type_parse_status(
			1, 0, service_value, service_names, service_count,
			disabled_type, first_enabled_type, &selected_type);

	if (status == 0 && selected_type != disabled_type)
		status = rc_wan_nvram_copy_value(
			get_value, context, option_key, option_value, option_size);

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0) {
		option_value[0] = '\0';
		return status;
	}

	*ipv6_type = selected_type;
	return 0;
}

/*
 * LAN host records consume this value as a single /etc/hosts field. Validate
 * the literal and optional CIDR suffix before either persisting or publishing
 * it, so malformed NVRAM/kernel state cannot inject additional hosts entries.
 */
static inline int
lan6_host_address_text_status(const char *address)
{
	char address_text[INET6_ADDRSTRLEN];
	const char *slash, *prefix;
	struct in6_addr parsed_address;
	size_t address_length;
	unsigned int prefix_length = 0;
	int parse_status;

	if (!address)
		return EINVAL;
	if (!address[0])
		return 0;

	slash = strchr(address, '/');
	address_length = slash ? (size_t)(slash - address) : strlen(address);
	if (address_length == 0)
		return EINVAL;
	if (address_length >= sizeof(address_text))
		return ENAMETOOLONG;
	memcpy(address_text, address, address_length);
	address_text[address_length] = '\0';

	if (slash) {
		prefix = slash + 1;
		if (!prefix[0])
			return EINVAL;
		for (; *prefix; ++prefix) {
			if (*prefix < '0' || *prefix > '9')
				return EINVAL;
			prefix_length = prefix_length * 10U +
				(unsigned int)(*prefix - '0');
			if (prefix_length > 128U)
				return ERANGE;
		}
	}

	errno = 0;
	parse_status = inet_pton(AF_INET6, address_text, &parsed_address);
	if (parse_status != 1)
		return parse_status < 0 && errno > 0 ? errno : EINVAL;
	return 0;
}

/*
 * Publish the host address and service selector as one result. On any error,
 * leave the caller with the disabled/empty sentinel pair instead of exposing
 * an enabled service type whose address could not fit in the output buffer.
 */
static inline int
lan6_host_address_snapshot_publish_status(
	int read_status, int selected_type, int disabled_type,
	const char *address, char *host_address, size_t host_address_size,
	int *ipv6_type)
{
	const char *slash;
	size_t length;
	int status;

	if (!host_address || host_address_size == 0 || !ipv6_type)
		return EINVAL;

	host_address[0] = '\0';
	*ipv6_type = disabled_type;
	if (read_status != 0)
		return read_status;
	if (!address)
		return EINVAL;

	if (selected_type == disabled_type || !address[0]) {
		*ipv6_type = selected_type;
		return 0;
	}

	status = lan6_host_address_text_status(address);
	if (status != 0)
		return status;
	slash = strchr(address, '/');
	length = slash ? (size_t)(slash - address) : strlen(address);
	if (length >= host_address_size)
		return ENAMETOOLONG;

	if (length > 0)
		memcpy(host_address, address, length);
	host_address[length] = '\0';
	*ipv6_type = selected_type;
	return 0;
}

#endif /* LAN6_RESET_SNAPSHOT_POLICY_H */
