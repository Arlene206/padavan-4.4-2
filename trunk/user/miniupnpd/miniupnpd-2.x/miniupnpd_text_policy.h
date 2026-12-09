#ifndef MINIUPNPD_TEXT_POLICY_H
#define MINIUPNPD_TEXT_POLICY_H

#include <ctype.h>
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

/*
 * A fgets() fragment is a complete record only when its newline was read,
 * the one-byte lookahead is the newline, or EOF ended the final record.
 * Read errors and continuation bytes must never be parsed as a new record.
 */
static inline int
miniupnpd_text_input_line_complete(int has_newline, int lookahead,
                                   int read_error)
{
	return !read_error &&
	       (has_newline || lookahead == EOF || lookahead == '\n');
}

#endif /* MINIUPNPD_TEXT_POLICY_H */
