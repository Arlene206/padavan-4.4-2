#ifndef PADAVAN_DDNS_FQDN_POLICY_H
#define PADAVAN_DDNS_FQDN_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

static inline int
ddns_fqdn_provider_supported(const char *provider)
{
	if (!provider || !provider[0])
		return 0;
	return strncmp(provider, "ipv6tb@", 7) != 0 &&
	       strstr(provider, "tunnelbroker.net") == NULL;
}

/*
 * Return the same hostname candidates used by the legacy DDNS endpoint
 * selector. Provider-specific IPv6 tunnel services do not publish a usable
 * IPv4 hostname; ASUS requires its managed suffix.
 */
static inline const char *
ddns_fqdn_primary_candidate(const char *provider, const char *hostname1,
			    const char *hostname2, const char *hostname3)
{
	if (!ddns_fqdn_provider_supported(provider))
		return NULL;
	if (strcmp(provider, "update@asus.com") == 0)
		return strstr(hostname1, ".asuscomm.com") ? hostname1 : NULL;
	if (strchr(hostname1, '.'))
		return hostname1;
	if (strchr(hostname2, '.'))
		return hostname2;
	if (strchr(hostname3, '.'))
		return hostname3;
	return NULL;
}

/*
 * Resolve the public DDNS endpoint into owned storage. An empty destination
 * means that no usable hostname is configured; errors never publish a
 * truncated or partial endpoint.
 */
static inline int
ddns_fqdn_select_status(int enabled, const char *primary_provider,
			const char *primary_hostname1,
			const char *primary_hostname2,
			const char *primary_hostname3,
			const char *secondary_provider,
			const char *secondary_hostname,
			char *destination, size_t destination_size)
{
	const char *selected = NULL;
	size_t length;

	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';
	if (!primary_hostname1 || !primary_hostname2 || !primary_hostname3 ||
	    !secondary_hostname)
		return EINVAL;
	if (enabled != 1)
		return 0;

	selected = ddns_fqdn_primary_candidate(
		primary_provider, primary_hostname1,
		primary_hostname2, primary_hostname3);
	if (!selected && ddns_fqdn_provider_supported(secondary_provider) &&
	    strchr(secondary_hostname, '.'))
		selected = secondary_hostname;
	if (!selected)
		return 0;

	length = strlen(selected);
	if (length >= destination_size)
		return ENAMETOOLONG;
	memcpy(destination, selected, length + 1);
	return 0;
}

#endif
