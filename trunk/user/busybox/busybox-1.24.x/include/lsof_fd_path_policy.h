#ifndef BB_LSOF_FD_PATH_POLICY_H
#define BB_LSOF_FD_PATH_POLICY_H

#include <limits.h>
#include <stddef.h>
#include <string.h>

/*
 * Append a procfs fd directory entry without truncation or path traversal.
 * Linux file descriptor numbers are non-negative ints, so reject names that
 * are not canonical decimal integers in the target ABI's int range.
 * The path is left untouched on every validation or capacity failure.
 */
static inline int
lsof_fd_path_append(char *path, size_t path_size, size_t baseofs,
                    const char *fd_name)
{
	size_t length = 0;
	unsigned long value = 0;

	if (!path || !fd_name || baseofs >= path_size)
		return 0;

	if (fd_name[0] == '\0')
		return 0;

	while (fd_name[length] != '\0') {
		unsigned int digit;

		if (fd_name[length] < '0' || fd_name[length] > '9')
			return 0;
		digit = (unsigned int)(fd_name[length] - '0');
		if (value > ((unsigned long)INT_MAX - digit) / 10UL)
			return 0;
		value = value * 10UL + digit;
		length++;
	}

	/* procfs emits canonical names: no redundant leading zeroes. */
	if (length > 1 && fd_name[0] == '0')
		return 0;

	/* Reserve one byte for the terminating NUL, avoiding size_t overflow. */
	if (length >= path_size - baseofs)
		return 0;

	memcpy(path + baseofs, fd_name, length + 1);
	return 1;
}

#endif /* BB_LSOF_FD_PATH_POLICY_H */
