#ifndef MINIUPNPD_SSDP_HEADER_POLICY_H
#define MINIUPNPD_SSDP_HEADER_POLICY_H

#include <limits.h>
#include <stddef.h>

/* Parse a bounded, non-NUL-terminated ASCII decimal field. */
static inline int
miniupnpd_ssdp_parse_decimal_field(const char *text, size_t length, int *value)
{
	size_t start = 0;
	size_t end = length;
	unsigned int result = 0;
	size_t i;

	if (text == NULL || value == NULL)
		return -1;

	while (start < end && (text[start] == ' ' || text[start] == '\t'))
		start++;
	while (end > start &&
	       (text[end - 1] == ' ' || text[end - 1] == '\t'))
		end--;
	if (start == end)
		return -1;

	for (i = start; i < end; i++) {
		unsigned int digit;

		if (text[i] < '0' || text[i] > '9')
			return -1;
		digit = (unsigned int)(text[i] - '0');
		if (result > ((unsigned int)INT_MAX - digit) / 10U)
			return -1;
		result = result * 10U + digit;
	}
	*value = (int)result;
	return 0;
}

/* MX is a positive integer; zero would make the delay denominator invalid. */
static inline int
miniupnpd_ssdp_parse_positive_decimal_field(const char *text, size_t length,
                                            int *value)
{
	int parsed;

	if (miniupnpd_ssdp_parse_decimal_field(text, length, &parsed) != 0 ||
	    parsed <= 0 || value == NULL)
		return -1;
	*value = parsed;
	return 0;
}

#endif /* MINIUPNPD_SSDP_HEADER_POLICY_H */
