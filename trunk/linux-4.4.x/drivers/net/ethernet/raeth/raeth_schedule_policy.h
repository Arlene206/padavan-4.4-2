#ifndef RAETH_SCHEDULE_POLICY_H
#define RAETH_SCHEDULE_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#else
#include <errno.h>
#endif

/*
 * The procfs switch accepts only 0 (tasklet) or 1 (workqueue). Inputs may be
 * written with printf, echo or CRLF shell tooling; do not pass an unterminated
 * user buffer to kstrtol or mutate the global mode until parsing succeeds.
 */
static inline int
raeth_schedule_parse(const char *value, unsigned int length, int *schedule)
{
	if (!value || !schedule)
		return -EINVAL;

	if (length == 2 && value[1] == '\n')
		length = 1;
	else if (length == 3 && value[1] == '\r' && value[2] == '\n')
		length = 1;
	else if (length != 1)
		return -EINVAL;

	if (value[0] != '0' && value[0] != '1')
		return -EINVAL;

	*schedule = value[0] - '0';
	return 0;
}

#endif /* RAETH_SCHEDULE_POLICY_H */
