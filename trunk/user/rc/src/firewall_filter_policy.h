#ifndef PADAVAN_FIREWALL_FILTER_POLICY_H
#define PADAVAN_FIREWALL_FILTER_POLICY_H

#include <arpa/inet.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include "firewall_ppp_interface_policy.h"
#include "ipv4_netmask_policy.h"

/* IPv4 values are emitted as unquoted tokens in iptables-restore input. */
static int
firewall_ipv4_address_is_safe(const char *value)
{
	struct in_addr address;

	return value && inet_pton(AF_INET, value, &address) == 1;
}

/* Interface names become bare -i/-o tokens in iptables-restore files.
 * Linux IFNAMSIZ is 16 bytes including NUL; permit ordinary interface
 * characters and the conventional trailing '+' wildcard used by iptables. */
static int
firewall_interface_name_is_safe(const char *value)
{
	const unsigned char *p;
	size_t len;

	if (!value)
		return 0;

	len = strlen(value);
	if (len == 0 || len > 15)
		return 0;

	p = (const unsigned char *)value;
	if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
	      (*p >= '0' && *p <= '9')))
		return 0;

	for (; *p; ++p) {
		if ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
		    (*p >= '0' && *p <= '9') || *p == '_' || *p == '.' ||
		    *p == ':' || *p == '-')
			continue;
		if (*p == '+' && p[1] == '\0')
			return 1;
		return 0;
	}

	return 1;
}

/* URL patterns are embedded in a quoted iptables-restore rule. */
static int
firewall_url_filter_value_is_safe(const char *value)
{
	const unsigned char *p = (const unsigned char *)value;

	if (!p)
		return 0;

	for (; *p; ++p) {
		if (*p < 0x20 || *p == 0x7f || *p == '"' || *p == '\\')
			return 0;
	}

	return 1;
}

/*
 * Return an error for values that cannot be represented safely in the bounded
 * webstr rule buffer. Silently skipping such a row weakens the reject list.
 */
static int
firewall_url_filter_value_status(const char *value, size_t destination_size)
{
	if (!destination_size || !firewall_url_filter_value_is_safe(value))
		return EINVAL;
	if (strlen(value) >= destination_size)
		return E2BIG;
	return 0;
}

/*
 * A blank UI row remains a no-op, but a non-empty scheme-only value such as
 * "https://" must not be mistaken for a blank row after prefix normalization.
 */
static int
firewall_url_filter_normalized_value_status(const char *original_value,
					    const char *normalized_value,
					    size_t destination_size)
{
	if (!original_value || !normalized_value || !destination_size)
		return EINVAL;
	if (original_value[0] && !normalized_value[0])
		return EINVAL;
	return firewall_url_filter_value_status(normalized_value,
						destination_size);
}

/* ICMP type-list entries are numeric values in the range 0..255. */
static int
firewall_icmp_type_is_safe(const char *value)
{
	const unsigned char *p = (const unsigned char *)value;
	unsigned int type = 0;

	if (!p || !*p)
		return 0;

	for (; *p; ++p) {
		unsigned int digit;

		if (*p < '0' || *p > '9')
			return 0;

		digit = (unsigned int)(*p - '0');
		if (type > (255U - digit) / 10U)
			return 0;

		type = type * 10U + digit;
	}

	return 1;
}


/* Decimal protocol numbers from NVRAM must stay within the IP protocol field. */
static int
firewall_decimal_value_is_safe(const char *value, unsigned int minimum,
                               unsigned int maximum)
{
	const unsigned char *p = (const unsigned char *)value;
	unsigned int number = 0;

	if (!p || !*p)
		return 0;

	for (; *p; ++p) {
		unsigned int digit;

		if (*p < '0' || *p > '9')
			return 0;

		digit = (unsigned int)(*p - '0');
		if (number > (maximum - digit) / 10U)
			return 0;
		number = number * 10U + digit;
	}

	return number >= minimum;
}

static int
firewall_ip_protocol_number_is_safe(const char *value)
{
	return firewall_decimal_value_is_safe(value, 0U, 255U);
}

static int
firewall_port_number_is_safe(const char *value)
{
	return firewall_decimal_value_is_safe(value, 1U, 65535U);
}

/* UDPXY uses a listening TCP port above 1023 and within the 16-bit port range. */
static int
firewall_unprivileged_port_is_safe(int port)
{
	return port >= 1024 && port <= 65535;
}

/* The WebUI permits at most 64 virtual-server entries. */
static int
firewall_vts_entry_count_is_safe(int count)
{
	return count >= 0 && count <= 64;
}

/* The URL filter page allows at most 128 keyword entries. */
static int
firewall_url_entry_count_is_safe(int count)
{
	return count >= 0 && count <= 128;
}

/* The Lightweight Filter UI also caps the stored rules at 64 entries. */
static int
firewall_lw_entry_count_is_safe(int count)
{
	return count >= 0 && count <= 64;
}

/* The MAC filter WebUI exposes Disabled, whitelist and blacklist modes. */
static int
firewall_mac_filter_mode_is_safe(int mode)
{
	return mode >= 0 && mode <= 2;
}

/* The MAC filter page permits at most 64 stored client entries. */
static int
firewall_mac_filter_entry_count_is_safe(int count)
{
	return count >= 0 && count <= 64;
}

/*
 * Convert the WebUI's 12-hex-digit MAC representation into an iptables token.
 * Return 1 for a usable address, 0 for legacy empty/zero/broadcast sentinels,
 * and -1 for malformed nonempty input or an invalid output buffer.
 */
static int
firewall_mac_filter_address_format(const char *value, char *formatted,
				   size_t formatted_size)
{
	size_t len;
	int i, all_zero = 1, all_broadcast = 1;

	if (!value || !formatted || formatted_size < 18)
		return -1;

	formatted[0] = '\0';
	len = strlen(value);
	if (len == 0)
		return 0;
	if (len != 12)
		return -1;

	for (i = 0; i < 12; ++i) {
		unsigned char c = (unsigned char)value[i];

		if (!((c >= '0' && c <= '9') ||
		      (c >= 'a' && c <= 'f') ||
		      (c >= 'A' && c <= 'F')))
			return -1;
		if (c != '0')
			all_zero = 0;
		if (c != 'f' && c != 'F')
			all_broadcast = 0;
	}
	if (all_zero || all_broadcast)
		return 0;

	{
		size_t out = 0;

		for (i = 0; i < 12; ++i) {
			if (i != 0 && (i % 2) == 0)
				formatted[out++] = ':';
			formatted[out++] = value[i];
		}
		formatted[out] = '\0';
	}
	return 1;
}

/*
 * Preserve the legacy optional-MAC behavior only for a confirmed missing key,
 * empty value, zero address or broadcast sentinel. A failed checked read or
 * malformed configured value must not silently drop the URL filter qualifier.
 */
static int
firewall_url_mac_format_status(int read_status, int present, const char *value,
			       char *formatted, size_t formatted_size)
{
	if (!formatted || formatted_size < 18)
		return -1;
	formatted[0] = '\0';
	if (read_status != 0)
		return -1;
	if (!present)
		value = "";
	return firewall_mac_filter_address_format(value, formatted,
						  formatted_size);
}

static int
firewall_port_span_is_safe(const char *start, const char *end,
                           unsigned int *number)
{
	const unsigned char *p = (const unsigned char *)start;
	const unsigned char *limit = (const unsigned char *)end;
	unsigned int value = 0;

	if (!start || !end || start == end)
		return 0;

	for (; p < limit; ++p) {
		unsigned int digit;

		if (*p < '0' || *p > '9')
			return 0;
		digit = (unsigned int)(*p - '0');
		if (value > (65535U - digit) / 10U)
			return 0;
		value = value * 10U + digit;
	}

	if (value == 0)
		return 0;
	*number = value;
	return 1;
}

/* Firewall port fields accept one port or one inclusive low:high range. */
static int
firewall_port_range_is_safe(const char *value, int allow_empty)
{
	const char *separator;
	unsigned int first, last;

	if (!value)
		return 0;
	if (!*value)
		return allow_empty ? 1 : 0;

	separator = strchr(value, ':');
	if (!separator)
		return firewall_port_number_is_safe(value);
	if (strchr(separator + 1, ':'))
		return 0;
	if (!firewall_port_span_is_safe(value, separator, &first) ||
	    !firewall_port_span_is_safe(separator + 1, value + strlen(value), &last))
		return 0;

	return first <= last;
}

/*
 * Invalid allow-list rows may remain inactive because the terminal DROP keeps
 * the chain restrictive. In deny-list mode, skipping an invalid row silently
 * removes its configured DROP rule and can allow traffic that should be blocked.
 */
static inline int
firewall_lw_filter_invalid_value_status(int allowlist_mode, int value_is_safe)
{
	if (value_is_safe || allowlist_mode)
		return 0;
	return EINVAL;
}

/*
 * The lightweight-filter selector is a closed WebUI enum. Prefix matching
 * used to turn corrupted values such as "UDPjunk" into UDP, or "TCPX" into
 * plain TCP with no flags. Keep protocol and optional TCP flags as one exact
 * token decision so malformed values can never widen a rule.
 */
static inline int
firewall_lw_protocol_selection_parse(const char *value,
                                     const char **protocol,
                                     const char **tcp_flags)
{
	if (!value || !protocol || !tcp_flags)
		return EINVAL;

	if (!value[0] || !strcasecmp(value, "TCP")) {
		*protocol = "tcp";
		*tcp_flags = "";
	} else if (!strcasecmp(value, "TCP ALL")) {
		*protocol = "tcp";
		*tcp_flags = "ALL";
	} else if (!strcasecmp(value, "TCP SYN")) {
		*protocol = "tcp";
		*tcp_flags = "SYN";
	} else if (!strcasecmp(value, "TCP ACK")) {
		*protocol = "tcp";
		*tcp_flags = "ACK";
	} else if (!strcasecmp(value, "TCP FIN")) {
		*protocol = "tcp";
		*tcp_flags = "FIN";
	} else if (!strcasecmp(value, "TCP RST")) {
		*protocol = "tcp";
		*tcp_flags = "RST";
	} else if (!strcasecmp(value, "TCP URG")) {
		*protocol = "tcp";
		*tcp_flags = "URG";
	} else if (!strcasecmp(value, "TCP PSH")) {
		*protocol = "tcp";
		*tcp_flags = "PSH";
	} else if (!strcasecmp(value, "UDP")) {
		*protocol = "udp";
		*tcp_flags = "";
	} else if (!strcasecmp(value, "OTHER")) {
		*protocol = "other";
		*tcp_flags = "";
	} else {
		return EINVAL;
	}

	return 0;
}

/* TCP flag suffixes are selected from this fixed set by the shipped UI. */

static int
firewall_tcp_flags_are_safe(const char *value)
{
	if (!value)
		return 0;
	return (!*value || !strcmp(value, "ALL") || !strcmp(value, "SYN") ||
	        !strcmp(value, "ACK") || !strcmp(value, "FIN") ||
	        !strcmp(value, "RST") || !strcmp(value, "URG") ||
	        !strcmp(value, "PSH"));
}

static int
firewall_schedule_date_is_safe(const char *value)
{
	int i;

	if (!value || strlen(value) != 7)
		return 0;
	for (i = 0; i < 7; ++i) {
		if (value[i] != '0' && value[i] != '1')
			return 0;
	}
	return 1;
}

/* HHMMHHMM is consumed byte-for-byte by iptables' time match options. */
static int
firewall_schedule_time_is_safe(const char *value)
{
	unsigned int start_hour, start_minute, end_hour, end_minute;
	int i;

	if (!value || strlen(value) != 8)
		return 0;
	for (i = 0; i < 8; ++i) {
		if (value[i] < '0' || value[i] > '9')
			return 0;
	}

	start_hour = (unsigned int)(value[0] - '0') * 10U +
	             (unsigned int)(value[1] - '0');
	start_minute = (unsigned int)(value[2] - '0') * 10U +
	               (unsigned int)(value[3] - '0');
	end_hour = (unsigned int)(value[4] - '0') * 10U +
	           (unsigned int)(value[5] - '0');
	end_minute = (unsigned int)(value[6] - '0') * 10U +
	             (unsigned int)(value[7] - '0');

	return start_hour <= 23U && end_hour <= 23U &&
	       start_minute <= 59U && end_minute <= 59U;
}

/* Missing schedule keys retain historical defaults; present-empty keys stay empty. */
static const char *
firewall_schedule_value_or_default(int present, const char *value,
				   const char *legacy_default)
{
	if (!present)
		return legacy_default;
	return value ? value : "";
}

/*
 * Invalid or explicitly disabled schedules are inactive, not unqualified
 * (all-time) rules. A valid all-days/all-day schedule remains active.
 */
static int
firewall_schedule_is_active(const char *date, const char *time)
{
	return firewall_schedule_date_is_safe(date) &&
	       firewall_schedule_time_is_safe(time) &&
	       strcmp(date, "0000000") != 0;
}

/*
 * Copy a checked schedule value before the next shared NVRAM read invalidates
 * its pointer. Missing keys retain the legacy default; present-empty values
 * stay inactive. Oversized values are rejected so a truncated schedule cannot
 * silently remove a configured firewall-filter rule.
 */
static inline int
firewall_schedule_copy_checked_value(int read_status, int present,
				     const char *value,
				     const char *legacy_default,
				     char *destination, size_t destination_size)
{
	const char *resolved_value;
	size_t value_length;

	if (!destination || destination_size == 0 || !legacy_default)
		return EINVAL;
	destination[0] = '\0';
	if (read_status != 0)
		return read_status;

	resolved_value = firewall_schedule_value_or_default(
		present, value, legacy_default);
	if (!resolved_value)
		return EINVAL;
	value_length = strlen(resolved_value);
	if (value_length >= destination_size)
		return E2BIG;

	memcpy(destination, resolved_value, value_length + 1);
	return 0;
}

#endif /* PADAVAN_FIREWALL_FILTER_POLICY_H */
