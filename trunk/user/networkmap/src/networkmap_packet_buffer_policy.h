#ifndef NETWORKMAP_PACKET_BUFFER_POLICY_H
#define NETWORKMAP_PACKET_BUFFER_POLICY_H

/*
 * These buffers hold untrusted wire bytes that are parsed through protocol
 * structs containing 16-bit or 32-bit fields. A plain char array only
 * guarantees byte alignment; the unions make the receive storage satisfy
 * each parser's alignment requirement on strict-alignment targets such as
 * MIPS, without changing the wire buffer capacity.
 *
 * Include this after <ibox.h> and "networkmap.h".
 */
#define NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE 512U
#define NETWORKMAP_ARP_PACKET_BUFFER_SIZE 64U

typedef union {
	IBOX_COMM_PKT_RES_EX alignment;
	unsigned char data[NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE];
} NETWORKMAP_IBOX_PACKET_BUFFER;

typedef union {
	NBNS_RESPONSE alignment;
	unsigned char data[NETWORKMAP_DISCOVERY_PACKET_BUFFER_SIZE];
} NETWORKMAP_NBNS_PACKET_BUFFER;

typedef union {
	ARP_HEADER alignment;
	unsigned char data[NETWORKMAP_ARP_PACKET_BUFFER_SIZE];
} NETWORKMAP_ARP_PACKET_BUFFER;

#endif /* NETWORKMAP_PACKET_BUFFER_POLICY_H */
