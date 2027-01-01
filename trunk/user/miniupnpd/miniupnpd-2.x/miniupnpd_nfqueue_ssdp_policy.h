#ifndef MINIUPNPD_NFQUEUE_SSDP_POLICY_H
#define MINIUPNPD_NFQUEUE_SSDP_POLICY_H
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
struct miniupnpd_nfqueue_ssdp_view {
	size_t udp_header_offset;
	size_t payload_offset;
	size_t payload_length;
};
static inline unsigned int
miniupnpd_nfqueue_read_be16(const unsigned char *value)
{
	return ((unsigned int)value[0] << 8) | (unsigned int)value[1];
}
/* Validate an IPv4 UDP packet before the optional NFQUEUE SSDP hook reads
 * fields from it. The destination address is in network byte order.
 * Returns 1 for a matching complete SSDP datagram, 0 for malformed or
 * unrelated packets, and -1 only for invalid helper arguments. */
static inline int
miniupnpd_nfqueue_ssdp_parse(const unsigned char *packet,
                             size_t packet_length,
                             uint32_t ssdp_destination,
                             struct miniupnpd_nfqueue_ssdp_view *view)
{
	size_t ip_header_length;
	size_t ip_payload_length;
	unsigned int ip_total_length;
	unsigned int fragment_field;
	unsigned int udp_length;
	size_t udp_offset;
	if (packet == NULL || view == NULL) {
		errno = EINVAL;
		return -1;
	}
	view->udp_header_offset = 0;
	view->payload_offset = 0;
	view->payload_length = 0;
	if (packet_length < 20 || (packet[0] >> 4) != 4)
		return 0;
	ip_header_length = (size_t)(packet[0] & 0x0fU) * 4U;
	if (ip_header_length < 20 || ip_header_length > packet_length)
		return 0;
	ip_total_length = miniupnpd_nfqueue_read_be16(packet + 2);
	if (ip_total_length < ip_header_length + 8U ||
	    (size_t)ip_total_length > packet_length)
		return 0;
	/* Reject reserved, MF and fragment-offset bits; DF is permitted. */
	fragment_field = miniupnpd_nfqueue_read_be16(packet + 6);
	if ((fragment_field & 0xbfffU) != 0)
		return 0;
	if (packet[9] != 17U)
		return 0;
	if (memcmp(packet + 16, &ssdp_destination, sizeof(ssdp_destination)) != 0)
		return 0;
	udp_offset = ip_header_length;
	ip_payload_length = (size_t)ip_total_length - ip_header_length;
	udp_length = miniupnpd_nfqueue_read_be16(packet + udp_offset + 4);
	if (miniupnpd_nfqueue_read_be16(packet + udp_offset + 2) != 1900U ||
	    udp_length < 8U || (size_t)udp_length != ip_payload_length)
		return 0;
	view->udp_header_offset = udp_offset;
	view->payload_offset = udp_offset + 8U;
	view->payload_length = (size_t)udp_length - 8U;
	return 1;
}
#endif /* MINIUPNPD_NFQUEUE_SSDP_POLICY_H */
