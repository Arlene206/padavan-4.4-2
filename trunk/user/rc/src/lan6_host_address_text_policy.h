#ifndef LAN6_HOST_ADDRESS_TEXT_POLICY_H
#define LAN6_HOST_ADDRESS_TEXT_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * LAN host records consume this value as a single /etc/hosts field. Validate
 * the literal and optional CIDR suffix before either persisting or publishing
 * it, so malformed NVRAM/kernel state cannot inject additional hosts entries.
 */
static inline int
lan6_host_address_text_status(const char *address)
{
	char address_text[INET6_ADDRSTRLEN];
	const char *slash, *prefix;
	struct in6_addr parsed_address;
	size_t address_length;
	unsigned int prefix_length = 0;
	int parse_status;

	if (!address)
		return EINVAL;
	if (!address[0])
		return 0;

	slash = strchr(address, '/');
	address_length = slash ? (size_t)(slash - address) : strlen(address);
	if (address_length == 0)
		return EINVAL;
	if (address_length >= sizeof(address_text))
		return ENAMETOOLONG;
	memcpy(address_text, address, address_length);
	address_text[address_length] = '\0';

	if (slash) {
		prefix = slash + 1;
		if (!prefix[0])
			return EINVAL;
		for (; *prefix; ++prefix) {
			if (*prefix < '0' || *prefix > '9')
				return EINVAL;
			{
				unsigned int digit = (unsigned int)(*prefix - '0');

				/* Check before multiplication so long CIDR text cannot wrap. */
				if (prefix_length > (128U - digit) / 10U)
					return ERANGE;
				prefix_length = prefix_length * 10U + digit;
			}
		}
	}

	errno = 0;
	parse_status = inet_pton(AF_INET6, address_text, &parsed_address);
	if (parse_status != 1)
		return parse_status < 0 && errno > 0 ? errno : EINVAL;
	return 0;
}

#endif
