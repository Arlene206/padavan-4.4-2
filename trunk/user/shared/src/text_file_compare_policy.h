#ifndef PADAVAN_TEXT_FILE_COMPARE_POLICY_H
#define PADAVAN_TEXT_FILE_COMPARE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/*
 * Compare two text streams. A failed read is not end-of-file: return -1 and
 * preserve its errno (or use EIO when stdio provides no useful errno).
 * Return 0 for equal content and 1 for a content mismatch.
 */
static inline int
text_file_compare_streams(FILE *left, FILE *right,
                          char *left_buffer, char *right_buffer,
                          size_t buffer_size)
{
	char *left_line, *right_line;
	int read_errno;

	if (!left || !right || !left_buffer || !right_buffer ||
	    buffer_size < 2U) {
		errno = EINVAL;
		return -1;
	}
	if (buffer_size > (size_t)INT_MAX) {
		errno = EOVERFLOW;
		return -1;
	}

	for (;;) {
		errno = 0;
		left_line = fgets(left_buffer, (int)buffer_size, left);
		read_errno = errno;
		if (ferror(left)) {
			errno = read_errno > 0 ? read_errno : EIO;
			return -1;
		}

		errno = 0;
		right_line = fgets(right_buffer, (int)buffer_size, right);
		read_errno = errno;
		if (ferror(right)) {
			errno = read_errno > 0 ? read_errno : EIO;
			return -1;
		}

		if (!left_line || !right_line)
			return left_line == right_line ? 0 : 1;

		if (strcmp(left_buffer, right_buffer) != 0)
			return 1;
	}
}

#endif /* PADAVAN_TEXT_FILE_COMPARE_POLICY_H */
