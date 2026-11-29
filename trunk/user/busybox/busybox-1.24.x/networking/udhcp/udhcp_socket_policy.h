#ifndef UDHCP_SOCKET_POLICY_H
#define UDHCP_SOCKET_POLICY_H

#include <stddef.h>
#include <string.h>

/*
 * Linux SO_BINDTODEVICE does not accept Ethernet alias names such as eth0:1.
 * Match udhcp_listen_socket(): bind the socket to the base device while
 * leaving VLAN names (for example br0.100) intact. Never modify argv storage.
 */
static inline int
udhcp_socket_interface_name(const char *interface, char *device,
			    size_t device_size)
{
	const char *colon;
	size_t length;

	if (!device || device_size == 0U)
		return 0;
	device[0] = '\0';
	if (!interface || !interface[0])
		return 0;

	colon = strrchr(interface, ':');
	length = colon ? (size_t)(colon - interface) : strlen(interface);
	if (length == 0U || length >= device_size)
		return 0;

	memcpy(device, interface, length);
	device[length] = '\0';
	return 1;
}

#endif /* UDHCP_SOCKET_POLICY_H */
