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
 * -2 for an overlong line, and -3 for embedded NUL bytes. All rejected
 * lines are consumed through their newline so parsing cannot resume mid-line. */
static inline int
miniupnpd_config_read_line(FILE *stream, char *buffer, int size)
{
	int next;
	int length = 0;
	int overlong = 0;
	int embedded_nul = 0;

	if (stream == NULL || buffer == NULL || size < 2)
		return -1;
	for (;;)
	{
		next = fgetc(stream);
		if (next == '\n' || next == EOF)
			break;
		if (next == '\0')
		{
			embedded_nul = 1;
			continue;
		}
		if (length < size - 1)
			buffer[length++] = (char)next;
		else
			overlong = 1;
	}
	if (next == EOF && ferror(stream))
		return -1;
	if (next == EOF && length == 0 && !overlong && !embedded_nul)
		return 0;
	buffer[length] = '\0';
	if (embedded_nul)
		return -3;
	if (overlong)
		return -2;
	return 1;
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
