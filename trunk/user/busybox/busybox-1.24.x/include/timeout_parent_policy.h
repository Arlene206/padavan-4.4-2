#ifndef TIMEOUT_PARENT_POLICY_H
#define TIMEOUT_PARENT_POLICY_H

#include <errno.h>
#include <stdlib.h>

/*
 * The NOMMU timeout monitor carries the original parent's start_time through
 * an exec. Accept only the unsigned decimal form emitted by xasprintf("%llu").
 */
static inline int
timeout_parent_start_time_parse(const char *text, unsigned long long *start_time)
{
	char *end;
	unsigned long long parsed;

	if (!text || !start_time || text[0] < '0' || text[0] > '9') {
		errno = EINVAL;
		return -1;
	}
	errno = 0;
	parsed = strtoull(text, &end, 10);
	if (errno != 0)
		return -1;
	if (end == text || *end != '\0') {
		errno = EINVAL;
		return -1;
	}
	*start_time = parsed;
	errno = 0;
	return 0;
}

#endif /* TIMEOUT_PARENT_POLICY_H */
