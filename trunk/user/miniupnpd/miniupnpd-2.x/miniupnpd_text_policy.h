#ifndef MINIUPNPD_TEXT_POLICY_H
#define MINIUPNPD_TEXT_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <time.h>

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
 * time() returns (time_t)-1 when the wall clock cannot be read. Lease replay
 * must not treat that sentinel as a valid epoch and expire every stored rule.
 */
static inline int
miniupnpd_text_time_value_is_valid(time_t value)
{
	return value != (time_t)-1;
}

#endif /* MINIUPNPD_TEXT_POLICY_H */
