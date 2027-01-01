#ifndef PADAVAN_DDNS_FQDN_POLICY_H
#define PADAVAN_DDNS_FQDN_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Accept only a DNS hostname, not arbitrary configuration-line text. DDNS
 * hostnames are copied into an OpenVPN "remote" directive, so reject control
 * characters, whitespace, separators, invalid labels and overlong names.
 * A trailing root dot is accepted for fully-qualified DNS presentation.
 */
static inline int
ddns_fqdn_valid_hostname(const char *hostname)
{
	size_t length, i, label_length = 0;
	unsigned int labels = 0;
	unsigned char ch;

	if (!hostname)
		return 0;
	length = strlen(hostname);
	if (length == 0)
		return 0;
	/* DNS wire names allow 253 text octets, or 254 with the root dot. */
	if (hostname[length - 1] == '.') {
		if (length > 254)
			return 0;
	} else if (length > 253) {
		return 0;
	}

	for (i = 0; i < length; ++i) {
		ch = (unsigned char)hostname[i];
		if (ch == '.') {
			if (label_length == 0 || label_length > 63 ||
			    hostname[i - 1] == '-')
				return 0;
			++labels;
			label_length = 0;
			continue;
		}
		if (!((ch >= 'A' && ch <= 'Z') ||
		      (ch >= 'a' && ch <= 'z') ||
		      (ch >= '0' && ch <= '9') || ch == '-'))
			return 0;
		if (label_length == 0 && ch == '-')
			return 0;
		++label_length;
	}
	if (label_length != 0) {
		if (label_length > 63 || hostname[length - 1] == '-')
			return 0;
		++labels;
	} else if (hostname[length - 1] != '.') {
		return 0;
	}

	return labels >= 2;
}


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
/*
 * ASUS DDNS hostnames must be valid DNS names ending in the managed suffix.
 * A substring match alone accepts attacker-controlled suffixes and line
 * breaks, which can be copied into an OpenVPN remote directive.
 */
static inline int
ddns_fqdn_asus_hostname_valid(const char *hostname)
{
    static const char suffix[] = ".asuscomm.com";
    size_t length, suffix_length = sizeof(suffix) - 1U, i;
    unsigned char ch;

    if (!ddns_fqdn_valid_hostname(hostname))
        return 0;

    length = strlen(hostname);
    if (length > 0U && hostname[length - 1U] == '.')
        --length;
    if (length <= suffix_length)
        return 0;

    /* DNS labels are case-insensitive; compare the managed suffix likewise. */
    for (i = 0; i < suffix_length; ++i) {
        ch = (unsigned char)hostname[length - suffix_length + i];
        if (ch >= 'A' && ch <= 'Z')
            ch = (unsigned char)(ch - 'A' + 'a');
        if (ch != (unsigned char)suffix[i])
            return 0;
    }
    return 1;
}


static inline const char *
ddns_fqdn_primary_candidate(const char *provider, const char *hostname1,
			    const char *hostname2, const char *hostname3)
{
	if (!ddns_fqdn_provider_supported(provider))
		return NULL;
	if (strcmp(provider, "update@asus.com") == 0)
		return ddns_fqdn_asus_hostname_valid(hostname1) ? hostname1 : NULL;
	if (ddns_fqdn_valid_hostname(hostname1))
		return hostname1;
	if (ddns_fqdn_valid_hostname(hostname2))
		return hostname2;
	if (ddns_fqdn_valid_hostname(hostname3))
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
	    ddns_fqdn_valid_hostname(secondary_hostname))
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
