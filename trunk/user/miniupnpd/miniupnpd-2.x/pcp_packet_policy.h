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
 * PCP option payload lengths are 16-bit, but the total also includes the
 * fixed header. Keep that addition wide so values above USHRT_MAX do not
 * wrap back into the received datagram.
 */
static inline int
miniupnpd_pcp_option_total_length(uint16_t payload_length,
                                  unsigned int header_length,
                                  unsigned int *total_length)
{
	if (!total_length) {
		errno = EINVAL;
		return -1;
	}
	if (header_length > UINT_MAX - (unsigned int)payload_length) {
		errno = EOVERFLOW;
		return -1;
	}
	*total_length = (unsigned int)payload_length + header_length;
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
