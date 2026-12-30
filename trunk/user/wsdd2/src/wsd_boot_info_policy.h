#ifndef WSD_BOOT_INFO_POLICY_H
#define WSD_BOOT_INFO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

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
