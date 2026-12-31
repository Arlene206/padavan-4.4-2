/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_RELAY_INTERFACE_LIST_POLICY_H
#define UDHCP_RELAY_INTERFACE_LIST_POLICY_H

#include <stddef.h>
#include <string.h>

/*
 * udhcp_listen_socket() removes the final ":alias" suffix before calling
 * SO_BINDTODEVICE. A token with no base name (for example ":1") therefore
 * becomes an empty device name, which Linux treats as a request to clear
 * socket device binding. Reject it, along with empty and overlong names.
 */
static inline int
udhcp_relay_interface_token_valid(const char *name, size_t length,
				  size_t max_name_length)
{
	if (!name || length == 0U || length >= max_name_length)
		return 0;
	if (name[0] == ':')
		return 0;
	return 1;
}

/*
 * Validate the client-interface CSV and server-interface argument before
 * allocating sockets. Empty CSV elements must never reach SO_BINDTODEVICE.
 */
static inline int
udhcp_relay_interface_list_valid(const char *client_interfaces,
				 const char *server_interface,
				 size_t max_name_length)
{
	const char *current, *separator;
	size_t length;

	if (!client_interfaces || !server_interface || max_name_length == 0U)
		return 0;

	length = strlen(server_interface);
	if (!udhcp_relay_interface_token_valid(server_interface, length,
					       max_name_length))
		return 0;

	if (!client_interfaces[0])
		return 0;

	current = client_interfaces;
	for (;;) {
		separator = strchr(current, ',');
		length = separator ? (size_t)(separator - current) : strlen(current);
		if (!udhcp_relay_interface_token_valid(current, length,
						       max_name_length))
			return 0;
		if (!separator)
			return 1;
		current = separator + 1;
	}
}

#endif /* UDHCP_RELAY_INTERFACE_LIST_POLICY_H */
