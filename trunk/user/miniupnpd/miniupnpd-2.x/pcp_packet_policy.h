#ifndef MINIUPNPD_PCP_PACKET_POLICY_H
#define MINIUPNPD_PCP_PACKET_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>

/* Never inspect a PCP response bit unless the byte was actually received. */
static inline int
miniupnpd_pcp_response_flag(const unsigned char *packet, int packet_length)
{
	if (!packet || packet_length < 2) {
		errno = EMSGSIZE;
		return -1;
	}
	return (packet[1] & 0x80U) != 0;
}

/*
 * PCP option lengths describe semantic data, excluding the zero padding
 * needed to align the effective option size to four octets. Keep every
 * addition wide so large lengths cannot wrap back into the received packet.
 */
static inline int
miniupnpd_pcp_option_total_length(uint16_t payload_length,
                                  unsigned int header_length,
                                  unsigned int *total_length)
{
	unsigned int unpadded_length;
	unsigned int padding_length;

	if (!total_length) {
		errno = EINVAL;
		return -1;
	}
	if (header_length > UINT_MAX - (unsigned int)payload_length) {
		errno = EOVERFLOW;
		return -1;
	}
	unpadded_length = header_length + (unsigned int)payload_length;
	padding_length = (4U - (unpadded_length & 3U)) & 3U;
	if (padding_length > UINT_MAX - unpadded_length) {
		errno = EOVERFLOW;
		return -1;
	}
	*total_length = unpadded_length + padding_length;
	return 0;
}

/*
 * RFC 6887 section 13.2: PREFER_FAILURE cannot accompany a zero-lifetime
 * MAP request, and the suggested external port must be nonzero.
 */
static inline int
miniupnpd_pcp_prefer_failure_invalid(uint32_t lifetime,
                                     uint16_t suggested_external_port)
{
	return lifetime == 0 || suggested_external_port == 0;
}

#endif /* MINIUPNPD_PCP_PACKET_POLICY_H */
