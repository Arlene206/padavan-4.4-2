#ifndef P910ND_TIMEOUT_POLICY_H
#define P910ND_TIMEOUT_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

/*
 * Parse a complete, positive decimal timeout. scanf("%d") accepts a numeric
 * prefix such as "30junk" and has undefined behavior when the result is not
 * representable as int; strtol() lets us reject both cases explicitly.
 */
static inline int
p910nd_parse_timeout_seconds(const char *text, int *seconds)
{
	char *end;
	long value;

	if (text == NULL || seconds == NULL) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	value = strtol(text, &end, 10);
	if (end == text) {
		errno = EINVAL;
		return -1;
	}
	if (errno == ERANGE || value > (long)INT_MAX) {
		errno = ERANGE;
		return -1;
	}
	if (value <= 0) {
		errno = EINVAL;
		return -1;
	}
	while (*end != '\0' && isspace((unsigned char)*end))
		++end;
	if (*end != '\0') {
		errno = EINVAL;
		return -1;
	}

	*seconds = (int)value;
	return 0;
}

#endif
