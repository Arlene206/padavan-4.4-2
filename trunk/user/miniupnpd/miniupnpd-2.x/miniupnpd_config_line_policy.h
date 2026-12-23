#ifndef MINIUPNPD_CONFIG_LINE_POLICY_H
#define MINIUPNPD_CONFIG_LINE_POLICY_H

#include <ctype.h>
#include <stdio.h>
#include <string.h>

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


/* Return 1 for a complete line, 0 for EOF, -1 for I/O/argument errors,
 * and -2 for an overlong line (after draining its remaining bytes). */
static inline int
miniupnpd_config_read_line(FILE *stream, char *buffer, int size)
{
	int next;

	if (stream == NULL || buffer == NULL || size < 2)
		return -1;
	if (fgets(buffer, size, stream) == NULL)
		return ferror(stream) ? -1 : 0;
	if (strchr(buffer, '\\n') != NULL)
		return 1;

	next = fgetc(stream);
	if (next == '\\n')
		return 1;
	if (next == EOF)
		return ferror(stream) ? -1 : 1;

	while (next != '\\n' && next != EOF)
		next = fgetc(stream);
	return ferror(stream) ? -1 : -2;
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
