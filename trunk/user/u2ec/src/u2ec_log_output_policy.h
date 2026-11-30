#ifndef U2EC_LOG_OUTPUT_POLICY_H
#define U2EC_LOG_OUTPUT_POLICY_H

#include <errno.h>
#include <stdio.h>

/*
 * Log messages are data, not printf format strings. Product names and other
 * externally supplied text may legitimately contain '%' conversion tokens.
 */
static inline int
u2ec_log_write_message(FILE *stream, const char *message)
{
	if (!stream || !message) {
		errno = EINVAL;
		return -1;
	}

	return fputs(message, stream) == EOF ? -1 : 0;
}

#endif /* U2EC_LOG_OUTPUT_POLICY_H */
