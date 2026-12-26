#ifndef MINIUPNPD_PROCFS_PORT_POLICY_H
#define MINIUPNPD_PROCFS_PORT_POLICY_H

#include <errno.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* Linux procfs exposes only TCP and UDP tables; reject all other protocols
 * before selecting a table so an invalid protocol cannot be mistaken for UDP. */
static inline int
miniupnpd_procfs_protocol_is_supported(int protocol)
{
	return protocol == IPPROTO_TCP || protocol == IPPROTO_UDP;
}

/* Parse the local endpoint from one Linux /proc/net/{tcp,udp} row.
 * Return -1 for malformed/truncated rows so port ownership remains unknown. */
static inline int
miniupnpd_procfs_parse_socket_line(const char *line,
                                   struct in_addr *local_addr,
                                   unsigned int *local_port)
{
	char address_text[9];
	char port_text[5];
	char *end;
	unsigned long port;
	unsigned int octets[4];
	int consumed = 0;

	if (line == NULL || local_addr == NULL || local_port == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (sscanf(line, "%*d: %8[0-9A-Fa-f]:%4[0-9A-Fa-f]%n",
	           address_text, port_text, &consumed) != 2 ||
	    strlen(address_text) != 8 || strlen(port_text) != 4 ||
	    (line[consumed] != '\0' &&
	     !isspace((unsigned char)line[consumed]))) {
		errno = EIO;
		return -1;
	}

	errno = 0;
	port = strtoul(port_text, &end, 16);
	if (errno != 0 || end == port_text || *end != '\0' || port > 65535UL) {
		errno = EIO;
		return -1;
	}
	if (sscanf(address_text, "%2x%2x%2x%2x",
	           &octets[3], &octets[2], &octets[1], &octets[0]) != 4) {
		errno = EIO;
		return -1;
	}

	((unsigned char *)&local_addr->s_addr)[0] = (unsigned char)octets[0];
	((unsigned char *)&local_addr->s_addr)[1] = (unsigned char)octets[1];
	((unsigned char *)&local_addr->s_addr)[2] = (unsigned char)octets[2];
	((unsigned char *)&local_addr->s_addr)[3] = (unsigned char)octets[3];
	*local_port = (unsigned int)port;
	return 0;
}

#endif /* MINIUPNPD_PROCFS_PORT_POLICY_H */
