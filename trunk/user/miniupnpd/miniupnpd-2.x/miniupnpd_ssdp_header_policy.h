#ifndef MINIUPNPD_SSDP_HEADER_POLICY_H
#define MINIUPNPD_SSDP_HEADER_POLICY_H

#include <limits.h>
#include <stddef.h>

/* Parse a bounded, non-NUL-terminated ASCII decimal field. */
static inline int
miniupnpd_ssdp_parse_decimal_field(const char *text, size_t length, int *value)
{
	size_t start = 0;
	size_t end = length;
	unsigned int result = 0;
	size_t i;

	if (text == NULL || value == NULL)
		return -1;

	while (start < end && (text[start] == ' ' || text[start] == '\t'))
		start++;
	while (end > start &&
	       (text[end - 1] == ' ' || text[end - 1] == '\t'))
		end--;
	if (start == end)
		return -1;

	for (i = start; i < end; i++) {
		unsigned int digit;

		if (text[i] < '0' || text[i] > '9')
			return -1;
		digit = (unsigned int)(text[i] - '0');
		if (result > ((unsigned int)INT_MAX - digit) / 10U)
			return -1;
		result = result * 10U + digit;
	}
	*value = (int)result;
	return 0;
}

/* MX is a positive integer; zero would make the delay denominator invalid. */
static inline int
miniupnpd_ssdp_parse_positive_decimal_field(const char *text, size_t length,
                                            int *value)
{
	int parsed;

	if (miniupnpd_ssdp_parse_decimal_field(text, length, &parsed) != 0 ||
	    parsed <= 0 || value == NULL)
		return -1;
	*value = parsed;
	return 0;
}

/*
 * Apply the UPnP MX policy after parsing. Strict builds require a positive
 * MX field; delay-only builds use the protocol-compatible one-second default.
 * Both modes cap the response window at five seconds.
 */
static inline int
miniupnpd_ssdp_normalize_mx_value(int value, int require_field)
{
	if (value <= 0)
		return require_field ? -1 : 1;
	return value > 5 ? 5 : value;
}

/*
 * Find one CRLF-terminated line without reading beyond the received packet.
 * A missing CRLF or a truncated CRLF pair is a malformed line.
 */
static inline int
miniupnpd_ssdp_find_crlf_line(const char *start, const char *end,
                              const char **line_end)
{
	const char *cursor;

	if (start == NULL || end == NULL || line_end == NULL || start > end)
		return -1;
	cursor = start;
	while (cursor < end && *cursor != '\r' && *cursor != '\n')
		cursor++;
	if (cursor >= end || *cursor != '\r' ||
	    (size_t)(end - cursor) < 2 || cursor[1] != '\n')
		return -1;
	*line_end = cursor;
	return 0;
}

/*
 * Match a bounded SSDP search target against one advertised UPnP type.
 * Root-device targets have no version suffix; device/service targets require
 * one exact positive integer suffix immediately after their known prefix.
 */
static inline int
miniupnpd_ssdp_type_version_matches(const char *value, size_t length,
                                    size_t type_length, int supported_version)
{
	int requested_version;

	if (value == NULL || type_length > length || supported_version < 0)
		return 0;
	if (supported_version == 0)
		return length == type_length;
	if (type_length == length ||
	    miniupnpd_ssdp_parse_positive_decimal_field(
		    value + type_length, length - type_length,
		    &requested_version) != 0)
		return 0;
	return requested_version <= supported_version;
}

/*
 * The strict M-SEARCH parser accepts only the exact HTTP/1.1 request line.
 */
static inline int
miniupnpd_ssdp_is_search_request_line(const char *line, size_t length)
{
	static const char expected[] = "M-SEARCH * HTTP/1.1";

	return line != NULL && length == sizeof(expected) - 1 &&
	       memcmp(line, expected, sizeof(expected) - 1) == 0;
}

/* Mark one required header; repeated instances are rejected. */
static inline int
miniupnpd_ssdp_header_seen_once(int *seen)
{
	if (seen == NULL || *seen)
		return 0;
	*seen = 1;
	return 1;
}

/*
 * HOST values are ASCII visible bytes after optional surrounding SP/HTAB.
 * Reject empty values, controls, NUL and non-ASCII octets in request headers.
 */
static inline int
miniupnpd_ssdp_header_value_is_visible(const char *value, size_t length)
{
	size_t start = 0;
	size_t end = length;
	size_t i;

	if (value == NULL)
		return 0;
	while (start < end && (value[start] == ' ' || value[start] == '\t'))
		start++;
	while (end > start &&
	       (value[end - 1] == ' ' || value[end - 1] == '\t'))
		end--;
	if (start == end)
		return 0;
	for (i = start; i < end; i++) {
		unsigned char byte = (unsigned char)value[i];

		if (byte <= 0x20 || byte >= 0x7f)
			return 0;
	}
	return 1;
}

/* M-SEARCH has no message body after the terminating empty line. */
static inline int
miniupnpd_ssdp_msearch_body_is_empty(size_t remaining)
{
	return remaining == 0;
}

#endif /* MINIUPNPD_SSDP_HEADER_POLICY_H */
