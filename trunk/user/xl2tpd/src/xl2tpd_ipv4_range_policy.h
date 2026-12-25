#ifndef XL2TPD_IPV4_RANGE_POLICY_H
#define XL2TPD_IPV4_RANGE_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <string.h>

/* Expand a shortened IPv4 range endpoint without pointer or buffer overruns. */
static inline int
xl2tpd_ipv4_range_expand_suffix(char *address, size_t address_size,
                                const char *suffix)
{
	char *terminator;
	char *replacement;
	size_t suffix_length, suffix_dots, dots_to_replace, remaining;

	if (!address || !suffix || address_size == 0 || suffix[0] == '\0') {
		errno = EINVAL;
		return -1;
	}
	terminator = (char *)memchr(address, '\0', address_size);
	if (!terminator || terminator == address) {
		errno = EINVAL;
		return -1;
	}
	suffix_length = strlen(suffix);
	suffix_dots = 0;
	for (replacement = (char *)suffix; *replacement; ++replacement) {
		if (*replacement == '.')
			suffix_dots++;
	}
	if (suffix_dots >= 3U) {
		errno = EINVAL;
		return -1;
	}
	dots_to_replace = suffix_dots + 1U;
	replacement = terminator;
	while (replacement > address) {
		--replacement;
		if (*replacement == '.') {
			--dots_to_replace;
			if (dots_to_replace == 0U) {
				++replacement;
				break;
			}
		}
	}
	if (dots_to_replace != 0U || replacement <= address) {
		errno = EINVAL;
		return -1;
	}
	remaining = address_size - (size_t)(replacement - address);
	if (suffix_length >= remaining) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(replacement, suffix, suffix_length + 1U);
	return 0;
}
#endif /* XL2TPD_IPV4_RANGE_POLICY_H */
