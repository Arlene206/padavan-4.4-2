#include <stdint.h>
#include <stdio.h>
#include <netinet/in.h>

#include <ibox.h>
#include "networkmap.h"
#include "networkmap_packet_buffer_policy.h"

static int
buffer_is_aligned(const void *buffer, size_t alignment)
{
	return buffer != NULL && alignment != 0U &&
	       ((uintptr_t)buffer % alignment) == 0U;
}

int
main(void)
{
	NETWORKMAP_IBOX_PACKET_BUFFER ibox_buffer = {0};
	NETWORKMAP_NBNS_PACKET_BUFFER nbns_buffer = {0};
	NETWORKMAP_ARP_PACKET_BUFFER arp_buffer = {0};

	if (!buffer_is_aligned(ibox_buffer.data, __alignof__(IBOX_COMM_PKT_RES_EX)) ||
	    sizeof(ibox_buffer.data) != NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE) {
		fprintf(stderr, "IBOX response storage alignment/capacity mismatch\n");
		return 1;
	}
	if (!buffer_is_aligned(nbns_buffer.data, __alignof__(NBNS_RESPONSE)) ||
	    sizeof(nbns_buffer.data) != NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE) {
		fprintf(stderr, "NBNS response storage alignment/capacity mismatch\n");
		return 1;
	}
	if (!buffer_is_aligned(arp_buffer.data, __alignof__(ARP_HEADER)) ||
	    sizeof(arp_buffer.data) != NETWORKMAP_ARP_PACKET_BUFFER_SIZE ||
	    NETWORKMAP_ARP_PACKET_SEND_SIZE != 46U ||
	    NETWORKMAP_ARP_PACKET_SEND_SIZE > sizeof(arp_buffer.data)) {
		fprintf(stderr, "ARP storage alignment/capacity mismatch\n");
		return 1;
	}

	puts("networkmap ARP/IBOX/NBNS receive and transmit buffers preserve parser alignment and wire capacity: PASS");
	return 0;
}
