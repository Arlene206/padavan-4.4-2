#ifndef HTTPD_COMMAND_STREAM_POLICY_H
#define HTTPD_COMMAND_STREAM_POLICY_H

#include <errno.h>
#include <stdio.h>

/*
 * Capture output without a predictable /tmp redirection target. Callers must
 * supply a fixed command string, never request-derived data.
 */
static FILE *
httpd_command_stream_open(const char *command)
{
	if (!command || !command[0]) {
		errno = EINVAL;
		return NULL;
	}

	return popen(command, "r");
}

/* pclose() returns the shell child's wait status, or -1 on wait/close error. */
static int
httpd_command_stream_close(FILE *stream)
{
	if (!stream) {
		errno = EINVAL;
		return -1;
	}

	return pclose(stream);
}

#endif /* HTTPD_COMMAND_STREAM_POLICY_H */
