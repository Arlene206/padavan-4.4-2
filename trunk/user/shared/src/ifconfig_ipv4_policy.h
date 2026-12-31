#ifndef PADAVAN_IFCONFIG_IPV4_POLICY_H
#define PADAVAN_IFCONFIG_IPV4_POLICY_H

#include <arpa/inet.h>
#include <errno.h>

/*
 * Validate non-empty IPv4 input before ifconfig() mutates an interface.
 * Empty values intentionally retain legacy semantics: an empty address is
 * interpreted as INADDR_ANY by the caller, while an empty mask means no mask
 * update. inet_aton() is retained so previously accepted IPv4 spellings do
 * not become incompatible.
 */
static inline int
net_ifconfig_ipv4_input_validate(const char *text)
{
	struct in_addr parsed;

	if (!text || !text[0])
		return 0;
	return inet_aton(text, &parsed) ? 0 : EINVAL;
}

#endif /* PADAVAN_IFCONFIG_IPV4_POLICY_H */
