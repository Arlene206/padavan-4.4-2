#ifndef P910ND_PORT_POLICY_H
#define P910ND_PORT_POLICY_H

#include <errno.h>

/*
 * The listener selector is exactly one of 0, 1, or 2. Do not silently map
 * malformed or additional positional arguments to the default printer.
 */
static inline int
p910nd_parse_port_argument(int argc, char **argv, int *lpnumber)
{
	if (lpnumber == NULL || argc < 0) {
		errno = EINVAL;
		return -1;
	}
	if (argc == 0) {
		*lpnumber = '0';
		return 0;
	}
	if (argc != 1 || argv == NULL || argv[0] == NULL ||
	    argv[0][0] < '0' || argv[0][0] > '2' || argv[0][1] != '\\0') {
		errno = EINVAL;
		return -1;
	}
	*lpnumber = argv[0][0];
	return 0;
}

#endif
