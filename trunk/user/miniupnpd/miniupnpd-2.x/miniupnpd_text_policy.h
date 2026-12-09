#ifndef MINIUPNPD_TEXT_POLICY_H
#define MINIUPNPD_TEXT_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>

/* ctype arguments must be EOF or representable as unsigned char. */
static inline int
miniupnpd_safe_isspace(char value)
{
	return isspace((unsigned char)value);
}

/*
 * Trim a delimited field stored in a fixed-size input buffer. offset is the
 * first field byte. Reject unterminated fields without reading past capacity.
 */
static inline char *
miniupnpd_trim_delimited_text(char *buffer, size_t capacity, size_t offset)
{
	size_t start = offset;
	size_t end = offset;

	if (buffer == NULL || offset >= capacity)
		return NULL;

	while (end < capacity && buffer[end] != '\0')
		end++;
	if (end == capacity)
		return NULL;

	while (end > start && miniupnpd_safe_isspace(buffer[end - 1]))
		buffer[--end] = '\0';
	while (start < end && miniupnpd_safe_isspace(buffer[start]))
		start++;

	return buffer + start;
}

#define MINIUPNPD_TEXT_LINE_ERROR   -2
#define MINIUPNPD_TEXT_LINE_INVALID -1
#define MINIUPNPD_TEXT_LINE_EOF     0
#define MINIUPNPD_TEXT_LINE_OK      1

/*
 * Read one physical line without allowing fgets() fragments or embedded NUL
 * bytes to masquerade as complete C strings. Invalid/overlong records are
 * consumed through their newline before the next call.
 */
static inline int
miniupnpd_text_read_bounded_line(FILE *stream, char *buffer, size_t capacity,
                                 size_t *length)
{
	size_t used = 0;
	int ch;
	int invalid = 0;

	if (buffer != NULL && capacity > 0)
		buffer[0] = '\0';
	if (length != NULL)
		*length = 0;
	if (stream == NULL || buffer == NULL || length == NULL || capacity < 2) {
		errno = EINVAL;
		return MINIUPNPD_TEXT_LINE_ERROR;
	}

	errno = 0;
	while ((ch = fgetc(stream)) != EOF) {
		if (ch == '\n') {
			if (invalid) {
				buffer[0] = '\0';
				return MINIUPNPD_TEXT_LINE_INVALID;
			}
			buffer[used] = '\0';
			*length = used;
			return MINIUPNPD_TEXT_LINE_OK;
		}
		if (ch == '\0')
			invalid = 1;
		if (!invalid && used < capacity - 1)
			buffer[used++] = (char)ch;
		else
			invalid = 1;
	}

	if (ferror(stream)) {
		buffer[0] = '\0';
		if (errno == 0)
			errno = EIO;
		return MINIUPNPD_TEXT_LINE_ERROR;
	}
	if (invalid) {
		buffer[0] = '\0';
		return MINIUPNPD_TEXT_LINE_INVALID;
	}
	if (used == 0)
		return MINIUPNPD_TEXT_LINE_EOF;

	buffer[used] = '\0';
	*length = used;
	return MINIUPNPD_TEXT_LINE_OK;
}

/*
 * Parse an exact decimal unsigned integer without signs, whitespace,
 * trailing junk or overflow beyond the caller's maximum.
 */
static inline int
miniupnpd_text_parse_uint_field(const char *text, size_t length,
                                unsigned int maximum, unsigned int *value)
{
	unsigned int parsed = 0;
	size_t i;

	if (text == NULL || value == NULL || length == 0)
		return -1;
	for (i = 0; i < length; i++) {
		unsigned int digit;

		if (text[i] < '0' || text[i] > '9')
			return -1;
		digit = (unsigned int)(text[i] - '0');
		if (digit > maximum || parsed > (maximum - digit) / 10U)
			return -1;
		parsed = parsed * 10U + digit;
	}
	*value = parsed;
	return 0;
}

static inline int
miniupnpd_text_parse_positive_uint_field(const char *text, size_t length,
                                         unsigned int maximum,
                                         unsigned int *value)
{
	unsigned int parsed;

	if (miniupnpd_text_parse_uint_field(text, length, maximum, &parsed) != 0 ||
	    parsed == 0)
		return -1;
	*value = parsed;
	return 0;
}

/*
 * Parse one complete Tomato mapping record without scanf's out-of-range
 * integer conversion rules. Numeric fields are exact decimal tokens bounded
 * to the backend types; all trailing non-whitespace bytes are rejected.
 *
 * On success, description points into line (the closing bracket is replaced
 * by NUL), so the caller must keep the line buffer alive until it is consumed.
 */
static inline int
miniupnpd_tomato_lease_record_parse(char *line, size_t line_length,
                                    char *protocol, size_t protocol_capacity,
                                    unsigned short *external_port,
                                    char *internal_address,
                                    size_t address_capacity,
                                    unsigned short *internal_port,
                                    char **description,
                                    unsigned int *timestamp)
{
	char *protocol_field, *address_field, *description_field;
	size_t field_length, protocol_length, address_length, description_length;
	size_t offset, field_start;
	unsigned int external_value, internal_value, timestamp_value;

	if (protocol != NULL && protocol_capacity > 0)
		protocol[0] = '\0';
	if (internal_address != NULL && address_capacity > 0)
		internal_address[0] = '\0';
	if (description != NULL)
		*description = NULL;
	if (line == NULL || protocol == NULL || protocol_capacity < 2 ||
	    external_port == NULL || internal_address == NULL ||
	    address_capacity < 2 || internal_port == NULL ||
	    description == NULL || timestamp == NULL || line[line_length] != '\0')
		return -1;

	offset = 0;
	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_start = offset;
	while (offset < line_length && !miniupnpd_safe_isspace(line[offset]))
		offset++;
	protocol_field = line + field_start;
	protocol_length = offset - field_start;
	if (protocol_length == 0 || protocol_length >= protocol_capacity)
		return -1;

	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_start = offset;
	while (offset < line_length && !miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_length = offset - field_start;
	if (miniupnpd_text_parse_uint_field(
	        line + field_start, field_length, USHRT_MAX, &external_value) != 0)
		return -1;

	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_start = offset;
	while (offset < line_length && !miniupnpd_safe_isspace(line[offset]))
		offset++;
	address_field = line + field_start;
	address_length = offset - field_start;
	if (address_length == 0 || address_length >= address_capacity)
		return -1;

	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_start = offset;
	while (offset < line_length && !miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_length = offset - field_start;
	if (miniupnpd_text_parse_uint_field(
	        line + field_start, field_length, USHRT_MAX, &internal_value) != 0)
		return -1;

	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	if (offset >= line_length || line[offset] != '[')
		return -1;
	description_field = line + ++offset;
	while (offset < line_length && line[offset] != ']')
		offset++;
	if (offset >= line_length)
		return -1;
	description_length = offset - (size_t)(description_field - line);
	line[offset] = '\0';
	offset++;

	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_start = offset;
	while (offset < line_length && !miniupnpd_safe_isspace(line[offset]))
		offset++;
	field_length = offset - field_start;
	if (miniupnpd_text_parse_uint_field(
	        line + field_start, field_length, UINT_MAX, &timestamp_value) != 0)
		return -1;
	while (offset < line_length && miniupnpd_safe_isspace(line[offset]))
		offset++;
	if (offset != line_length)
		return -1;

	/* Commit parsed values only after the entire physical record is valid. */
	{
		size_t i;
		for (i = 0; i < protocol_length; i++)
			protocol[i] = protocol_field[i];
		protocol[protocol_length] = '\0';
		for (i = 0; i < address_length; i++)
			internal_address[i] = address_field[i];
		internal_address[address_length] = '\0';
	}
	*external_port = (unsigned short)external_value;
	*internal_port = (unsigned short)internal_value;
	*description = description_field;
	*timestamp = timestamp_value;
	return 0;
}

/*
 * Tomato's legacy lease file has no escaping for the closing bracket or line
 * terminators inside a description. Require a terminated bounded field and
 * reject those bytes before publishing a snapshot; empty descriptions are OK.
 */
static inline int
miniupnpd_tomato_lease_description_is_serializable(const char *description,
                                                    size_t capacity)
{
	size_t i;

	if (description == NULL || capacity == 0)
		return 0;
	for (i = 0; i < capacity; i++) {
		unsigned char c = (unsigned char)description[i];

		if (c == '\0')
			return 1;
		if (c == ']' || c == '\r' || c == '\n')
			return 0;
	}
	return 0;
}

#endif /* MINIUPNPD_TEXT_POLICY_H */
