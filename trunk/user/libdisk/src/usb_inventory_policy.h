#ifndef PADAVAN_USB_INVENTORY_POLICY_H
#define PADAVAN_USB_INVENTORY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

/*
 * The USB bus file is a single inventory snapshot. A partial read, truncated
 * record, allocation failure, or close error must never publish a prefix.
 */
static inline int
usb_inventory_snapshot_is_complete(int read_error, int truncated_line,
				    int allocation_error, int close_error)
{
	return read_error == 0 && truncated_line == 0 &&
	       allocation_error == 0 && close_error == 0;
}

/*
 * Validate readlink(2) output before treating a sysfs path as complete.
 * readlink does not append NUL and a full buffer may be a truncated target.
 */
static inline int
usb_inventory_readlink_result_is_valid(ssize_t length, size_t buffer_size,
                                        int read_error)
{
	if (buffer_size == 0) {
		errno = EINVAL;
		return 0;
	}
	if (length < 0) {
		errno = read_error > 0 ? read_error : EIO;
		return 0;
	}
	if (length == 0) {
		errno = EIO;
		return 0;
	}
	if ((size_t)length >= buffer_size) {
		errno = ENAMETOOLONG;
		return 0;
	}
	errno = 0;
	return 1;
}

/*
 * Parse one USB bus integer field without accepting absent, duplicated,
 * partially numeric or overflowing values. Values are decimal or hexadecimal
 * and terminate at whitespace.
 */
static inline int
usb_inventory_parse_unsigned_field(const char *line, const char *field,
                                    unsigned int base, unsigned long maximum,
                                    int allow_parenthetical_suffix,
                                    unsigned long *value)
{
	const char *p, *match = NULL;
	size_t field_length;
	unsigned long parsed = 0;
	unsigned int digits = 0;

	if (!line || !field || !*field || !value ||
	    (base != 10 && base != 16) ||
	    (allow_parenthetical_suffix != 0 && allow_parenthetical_suffix != 1)) {
		errno = EINVAL;
		return -1;
	}
	field_length = strlen(field);
	for (p = line; *p; ++p) {
		if ((p == line || p[-1] == ' ' || p[-1] == '\t') &&
		    strncmp(p, field, field_length) == 0) {
			if (match) {
				errno = EPROTO;
				return -1;
			}
			match = p;
		}
	}
	if (!match) {
		errno = EPROTO;
		return -1;
	}

	p = match + field_length;
	while (*p == ' ' || *p == '\t')
		++p;
	for (; *p; ++p) {
		unsigned int digit;

		if (*p >= '0' && *p <= '9')
			digit = (unsigned int)(*p - '0');
		else if (base == 16 && *p >= 'a' && *p <= 'f')
			digit = (unsigned int)(*p - 'a') + 10;
		else if (base == 16 && *p >= 'A' && *p <= 'F')
			digit = (unsigned int)(*p - 'A') + 10;
		else
			break;
		if (digit >= base) {
			errno = EPROTO;
			return -1;
		}
		if ((unsigned long)digit > maximum ||
		    parsed > (maximum - (unsigned long)digit) / base) {
			errno = ERANGE;
			return -1;
		}
		parsed = parsed * base + digit;
		++digits;
	}
	if (allow_parenthetical_suffix && *p == '(') {
		++p;
		while (*p && *p != ')')
			++p;
		if (*p != ')') {
			errno = EPROTO;
			return -1;
		}
		++p;
	}
	if (digits == 0 || (*p && *p != ' ' && *p != '\t')) {
		errno = EPROTO;
		return -1;
	}
	*value = parsed;
	errno = 0;
	return 0;
}

/*
 * Parse a decimal sysfs scalar without atoi's silent prefix acceptance or
 * undefined overflow behavior. Sysfs integer attributes are unsigned digits.
 */
static inline int
usb_inventory_parse_decimal_attribute(const char *text, unsigned long maximum,
                                      unsigned long *value)
{
	const unsigned char *p;
	unsigned long parsed = 0;
	unsigned int digits = 0;

	if (!text || !value) {
		errno = EINVAL;
		return -1;
	}
	p = (const unsigned char *)text;
	while (*p) {
		unsigned int digit;

		if (*p < '0' || *p > '9') {
			errno = EPROTO;
			return -1;
		}
		digit = (unsigned int)(*p - '0');
		if ((unsigned long)digit > maximum ||
		    parsed > (maximum - (unsigned long)digit) / 10) {
			errno = ERANGE;
			return -1;
		}
		parsed = parsed * 10 + digit;
		++digits;
		++p;
	}
	if (digits == 0) {
		errno = EPROTO;
		return -1;
	}
	*value = parsed;
	errno = 0;
	return 0;
}

#endif
