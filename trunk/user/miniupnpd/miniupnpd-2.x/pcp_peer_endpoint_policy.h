#ifndef MINIUPNPD_PCP_PEER_ENDPOINT_POLICY_H
#define MINIUPNPD_PCP_PEER_ENDPOINT_POLICY_H

#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>

/*
 * Copy the externally translated endpoint returned by conntrack into the
 * PCP response's IPv6-form address field and host-order port. IPv4 endpoints
 * are represented on the PCP wire as IPv4-mapped IPv6 addresses.
 */
static inline int
miniupnpd_pcp_peer_copy_external_endpoint(
	const struct sockaddr_storage *source,
	struct in6_addr *external_address,
	uint16_t *external_port)
{
	if (source == NULL || external_address == NULL || external_port == NULL) {
		errno = EINVAL;
		return -1;
	}

	if (source->ss_family == AF_INET) {
		const struct sockaddr_in *source4 =
			(const struct sockaddr_in *)source;
		uint16_t translated_port = ntohs(source4->sin_port);

		if (source4->sin_addr.s_addr == INADDR_ANY) {
			errno = EADDRNOTAVAIL;
			return -1;
		}
		if (translated_port == 0) {
			errno = EINVAL;
			return -1;
		}

		memset(external_address, 0, sizeof(*external_address));
		external_address->s6_addr[10] = 0xff;
		external_address->s6_addr[11] = 0xff;
		memcpy(&external_address->s6_addr[12], &source4->sin_addr,
		       sizeof(source4->sin_addr));
		*external_port = translated_port;
		return 0;
	}

	if (source->ss_family == AF_INET6) {
		const struct sockaddr_in6 *source6 =
			(const struct sockaddr_in6 *)source;
		uint16_t translated_port = ntohs(source6->sin6_port);

		if (IN6_IS_ADDR_UNSPECIFIED(&source6->sin6_addr)) {
			errno = EADDRNOTAVAIL;
			return -1;
		}
		if (translated_port == 0) {
			errno = EINVAL;
			return -1;
		}

		*external_address = source6->sin6_addr;
		*external_port = translated_port;
		return 0;
	}

	errno = EAFNOSUPPORT;
	return -1;
}

#endif /* MINIUPNPD_PCP_PEER_ENDPOINT_POLICY_H */
