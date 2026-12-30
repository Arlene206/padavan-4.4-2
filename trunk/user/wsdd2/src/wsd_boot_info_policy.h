#ifndef WSD_BOOT_INFO_POLICY_H
#define WSD_BOOT_INFO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/*
 * getopt() may provide an empty -b argument or a continuation pointer at its
 * terminating NUL. Use the pointed-to content, not pointer non-NULLness, as
 * the loop condition.
 */
static inline int
wsd_boot_info_has_input(const char *input)
{
	return input && *input != '\0';
}

/*
 * Boot-info delimiters are ASCII. Never pass a possibly signed char from
 * UTF-8 metadata to ctype isspace(), whose argument must be unsigned char
 * (or EOF).
 */
static inline int
wsd_boot_info_is_space(unsigned char value)
{
	return value == ' ' || (value >= '\t' && value <= '\r');
}


/*
 * Values are comma-delimited by the -b boot-info syntax. Colons are ordinary
 * value data (notably in URL schemes, IPv6 literals, and port numbers).
 */
static inline const char *
wsd_boot_info_value_end(const char *value)
{
	const char *delimiter;

	if (!value) {
		errno = EINVAL;
		return NULL;
	}
	delimiter = strchr(value, ',');
	return delimiter ? delimiter : value + strlen(value);
}

/*
 * The configured key includes its trailing colon; the input span excludes
 * it. Require an exact key length before the case-insensitive comparison so
 * empty or abbreviated names cannot alias the first matching boot-info key.
 */
static inline int
wsd_boot_info_key_matches(const char *configured, const char *input,
                          size_t input_length)
{
	size_t configured_length;

	if (!configured || !input || input_length == 0)
		return 0;
	configured_length = strlen(configured);
	if (configured_length < 2 || configured[configured_length - 1] != ':')
		return 0;
	return configured_length - 1 == input_length &&
	       strncasecmp(configured, input, input_length) == 0;
}

/*
 * Duplicate exactly the parsed value span. The end delimiter (usually a
 * comma) is not part of the stored metadata value.
 */
static inline char *
wsd_boot_info_duplicate_value(const char *value, size_t length)
{
	if (!value) {
		errno = EINVAL;
		return NULL;
	}
	return strndup(value, length);
}

/*
 * Blank boot-info lines are ignored. The continuation pointer is optional:
 * init_getresp() only wants the parser's key/value side effect.
 */
static inline int
wsd_boot_info_empty_line_result(const char *input, const char **next)
{
	if (next)
		*next = input;
	return 0;
}

#endif /* WSD_BOOT_INFO_POLICY_H */
