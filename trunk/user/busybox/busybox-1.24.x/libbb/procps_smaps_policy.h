#ifndef BB_PROCPS_SMAPS_POLICY_H
#define BB_PROCPS_SMAPS_POLICY_H

#include <stddef.h>
#include <string.h>

/* fgets() may return a fragment when a procfs mapping name is very long. */
static inline int
procps_smaps_line_needs_drain(const char *line, size_t length)
{
	return line != NULL && length != 0 && line[length - 1U] != '\n';
}

/*
 * Skip a fixed number of space-delimited smaps header fields without
 * reading beyond the bytes actually returned by fgets().
 */
static inline char *
procps_smaps_skip_fields(char *text, size_t length, unsigned int count)
{
	if (!text)
		return NULL;

	while (count != 0U) {
		char *separator = (char *)memchr(text, ' ', length);
		size_t consumed;

		if (!separator)
			return NULL;
		consumed = (size_t)(separator - text) + 1U;
		length -= consumed;
		text = separator + 1;
		--count;
	}
	return text;
}

#endif /* BB_PROCPS_SMAPS_POLICY_H */
