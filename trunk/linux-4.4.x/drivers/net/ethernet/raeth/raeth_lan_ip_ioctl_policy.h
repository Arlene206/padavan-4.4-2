#ifndef RAETH_LAN_IP_IOCTL_POLICY_H
#define RAETH_LAN_IP_IOCTL_POLICY_H

#ifdef __KERNEL__
#include <linux/errno.h>
#include <linux/string.h>
#else
#include <errno.h>
#include <string.h>
#endif

/*
 * Parse exactly four decimal IPv4 octets. Keep the output untouched until
 * the complete address has passed framing, width and range validation.
 */
static inline int
raeth_lan_ip_parse(const char *value, size_t length, unsigned int *address)
{
	size_t i = 0;
	unsigned int octets[4];
	int octet;

	if (!value || length == 0 || length > 15)
		return -EINVAL;

	for (octet = 0; octet < 4; ++octet) {
		unsigned int digits = 0;
		unsigned int part = 0;

		while (i < length && value[i] >= '0' && value[i] <= '9') {
			if (digits >= 3)
				return -EINVAL;
			part = part * 10U + (unsigned int)(value[i] - '0');
			if (part > 255U)
				return -EINVAL;
			++digits;
			++i;
		}
		if (digits == 0)
			return -EINVAL;
		octets[octet] = part;

		if (octet < 3) {
			if (i >= length || value[i] != '.')
				return -EINVAL;
			++i;
		} else if (i != length) {
			return -EINVAL;
		}
	}

	if (address)
		*address = (octets[0] << 24) | (octets[1] << 16) |
			   (octets[2] << 8) | octets[3];
	return 0;
}

/* The ioctl copies a fixed-width user buffer; require a NUL-terminated quad. */
static inline int
raeth_lan_ip_ioctl_status(const char *value, unsigned int length)
{
	const char *terminator;

	if (!value || length == 0 || value[0] == '\0')
		return -EINVAL;

	terminator = memchr(value, '\0', length);
	if (!terminator)
		return -EINVAL;

	return raeth_lan_ip_parse(value, (size_t)(terminator - value), NULL);
}

/*
 * Copy a bounded procfs LAN address input into its fixed-width destination.
 * procfs writes commonly include LF/CRLF; remove that terminator, reject
 * embedded NUL/newline/control framing, and only publish after all bounds
 * and IPv4 checks succeed. Allow one extra byte beyond the destination for
 * CRLF.
 */
static inline int
raeth_lan_ip_input_copy(char *destination, size_t destination_size,
		const char *source, size_t source_length)
{
	size_t length = source_length;
	size_t i;

	if (!destination || !source || destination_size == 0 || source_length == 0)
		return -EINVAL;
	if (source_length > destination_size &&
	    source_length - destination_size > 1)
		return -EINVAL;

	if (length > 0 && source[length - 1] == '\n')
		--length;
	if (length > 0 && source[length - 1] == '\r')
		--length;
	if (length == 0 || length >= destination_size ||
	    memchr(source, '\0', length) ||
	    memchr(source, '\r', length) ||
	    memchr(source, '\n', length))
		return -EINVAL;
	for (i = 0; i < length; ++i) {
		unsigned char ch = (unsigned char)source[i];

		if (ch <= 0x20 || ch == 0x7f)
			return -EINVAL;
	}
	if (raeth_lan_ip_parse(source, length, NULL) != 0)
		return -EINVAL;

	memcpy(destination, source, length);
	destination[length] = '\0';
	return 0;
}

#endif /* RAETH_LAN_IP_IOCTL_POLICY_H */
