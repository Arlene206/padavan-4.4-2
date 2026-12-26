#ifndef XL2TPD_STRING_POLICY_H
#define XL2TPD_STRING_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Copy a parsed option into a fixed-size field. A successful result always
 * has a terminator and the same zero-padding as the historical strncpy path.
 */
static inline int
xl2tpd_string_copy(char *destination, size_t destination_size,
                   const char *source)
{
	size_t length;

	if (!destination || !source || destination_size == 0) {
		errno = EINVAL;
		return -1;
	}

	length = strlen(source);
	if (length >= destination_size) {
		errno = ENAMETOOLONG;
		return -1;
	}

	memset(destination, 0, destination_size);
	memcpy(destination, source, length);
	return 0;
}

#endif /* XL2TPD_STRING_POLICY_H */
