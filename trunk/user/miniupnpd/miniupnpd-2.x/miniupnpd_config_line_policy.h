#ifndef MINIUPNPD_CONFIG_LINE_POLICY_H
#define MINIUPNPD_CONFIG_LINE_POLICY_H

#include <ctype.h>
#include <stdio.h>

/* A configuration stream is usable only if both the read and close succeed. */
static inline int
miniupnpd_config_finish_stream(FILE *stream)
{
	int status = 0;

	if (stream == NULL)
		return -1;
	if (ferror(stream))
		status = -1;
	if (fclose(stream) != 0)
		status = -1;
	return status;
}

/* Pass unsigned char values to the ctype API, even on signed-char targets. */
static inline char *
miniupnpd_config_skip_space(char *text)
{
	while (*text && isspace((unsigned char)*text))
		text++;
	return text;
}

/* Trim [begin, end) without ever forming a pointer before begin. */
static inline void
miniupnpd_config_trim_right(char *begin, char *end)
{
	while (end > begin && isspace((unsigned char)end[-1]))
		*--end = '\0';
}

#endif /* MINIUPNPD_CONFIG_LINE_POLICY_H */
