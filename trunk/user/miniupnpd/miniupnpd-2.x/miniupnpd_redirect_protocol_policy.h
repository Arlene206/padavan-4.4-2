#ifndef MINIUPNPD_REDIRECT_PROTOCOL_POLICY_H
#define MINIUPNPD_REDIRECT_PROTOCOL_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <netinet/in.h>

/* "UDPLITE" plus its terminator is the longest indexed protocol name. */
#define MINIUPNPD_REDIRECT_PROTOCOL_NAME_CAPACITY 8U

static inline int
miniupnpd_redirect_protocol_copy(int proto, char *buffer, size_t capacity)
{
	const char *name = "UDP";
	size_t length;

	if (buffer == NULL || capacity == 0) {
		errno = EINVAL;
		return -1;
	}
	buffer[0] = '\0';
	if (proto == IPPROTO_TCP)
		name = "TCP";
#ifdef IPPROTO_UDPLITE
	else if (proto == IPPROTO_UDPLITE)
		name = "UDPLITE";
#endif /* IPPROTO_UDPLITE */

	length = strlen(name);
	if (length >= capacity) {
		errno = ENOSPC;
		return -1;
	}
	memcpy(buffer, name, length + 1);
	return 0;
}

#endif /* MINIUPNPD_REDIRECT_PROTOCOL_POLICY_H */
