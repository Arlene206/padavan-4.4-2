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
 * The ioctl copies a fixed-width user buffer. Require a non-empty,
 * NUL-terminated address before treating it as a C string.
 */
static inline int
raeth_lan_ip_ioctl_status(const char *value, unsigned int length)
{
	unsigned int i;

	if (!value || length == 0 || value[0] == '\0')
		return -EINVAL;

	for (i = 0; i < length; ++i) {
		if (value[i] == '\0')
			return 0;
	}

	return -EINVAL;
}

/*
 * Copy a bounded procfs LAN address input into its fixed-width destination.
 * procfs writes commonly include LF/CRLF; remove that terminator, reject
 * embedded NUL/newline/control framing, and only publish after all bounds
 * checks succeed. Allow one extra byte beyond the destination for CRLF.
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

	memcpy(destination, source, length);
	destination[length] = '\0';
	return 0;
}

#endif /* RAETH_LAN_IP_IOCTL_POLICY_H */
