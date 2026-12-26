#ifndef XL2TPD_CONFIG_LINE_POLICY_H
#define XL2TPD_CONFIG_LINE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>

/*
 * Read one complete physical configuration line. The buffer stores at most
 * capacity - 1 bytes and is always terminated. A comment marker within the
 * stored prefix discards the remainder of that physical line, so long trailing
 * comments remain harmless while oversized option text fails closed.
 *
 * Returns 1 for a line, 0 for clean EOF, and -1 for read/NUL/length errors.
 */
static inline int
xl2tpd_config_line_read(FILE *stream, char *buffer, size_t capacity)
{
	size_t length = 0;
	int character;
	int have_input = 0;
	int comment_started = 0;
	int embedded_nul = 0;
	int overlong = 0;

	if (!stream || !buffer || capacity == 0) {
		errno = EINVAL;
		return -1;
	}

	while ((character = fgetc(stream)) != EOF) {
		have_input = 1;
		if (character == '\n')
			break;
		if (character == '\0') {
			embedded_nul = 1;
			continue;
		}
		if (comment_started)
			continue;
		if (length < capacity - 1U) {
			buffer[length++] = (char)character;
			if (character == ';')
				comment_started = 1;
		} else if (character == ';') {
			/* The option filled the buffer exactly; the delimiter still fits
			 * logically because everything after it is discarded. */
			comment_started = 1;
		} else {
			overlong = 1;
		}
	}

	buffer[length] = '\0';
	if (ferror(stream)) {
		errno = EIO;
		return -1;
	}
	if (!have_input && character == EOF)
		return 0;
	if (embedded_nul) {
		errno = EILSEQ;
		return -1;
	}
	if (overlong) {
		errno = EOVERFLOW;
		return -1;
	}
	return 1;
}

#endif /* XL2TPD_CONFIG_LINE_POLICY_H */
