#ifndef MINIUPNPD_SOAP_INPUT_POLICY_H
#define MINIUPNPD_SOAP_INPUT_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <netinet/in.h>
#include <string.h>

/* Parse a non-empty unsigned decimal value with an explicit upper bound. */
static inline int
miniupnpd_soap_parse_unsigned(const char *text, unsigned long maximum,
                              unsigned long *value_out)
{
	const unsigned char *cursor;
	unsigned long value = 0;

	if (!text || text[0] == '\0' || !value_out) {
		errno = EINVAL;
		return -1;
	}

	cursor = (const unsigned char *)text;
	for (; *cursor != '\0'; ++cursor) {
		unsigned int digit;

		if (*cursor < '0' || *cursor > '9') {
			errno = EINVAL;
			return -1;
		}
		digit = (unsigned int)(*cursor - '0');
		if ((unsigned long)digit > maximum ||
		    value > (maximum - (unsigned long)digit) / 10UL) {
			errno = ERANGE;
			return -1;
		}
		value = value * 10UL + (unsigned long)digit;
	}

	*value_out = value;
	return 0;
}

static inline int
miniupnpd_soap_parse_port(const char *text, unsigned short *port_out)
{
	unsigned long value;

	if (!port_out) {
		errno = EINVAL;
		return -1;
	}
	if (miniupnpd_soap_parse_unsigned(text, 65535UL, &value) != 0)
		return -1;
	*port_out = (unsigned short)value;
	return 0;
}

static inline int
miniupnpd_soap_parse_int(const char *text, int *value_out)
{
	unsigned long value;

	if (!value_out) {
		errno = EINVAL;
		return -1;
	}
	if (miniupnpd_soap_parse_unsigned(text, (unsigned long)INT_MAX,
	                                  &value) != 0)
		return -1;
	*value_out = (int)value;
	return 0;
}


static inline int
miniupnpd_soap_parse_nonzero_port(const char *text, unsigned short *port_out)
{
	unsigned short value;

	if (!port_out) {
		errno = EINVAL;
		return -1;
	}
	if (miniupnpd_soap_parse_port(text, &value) != 0)
		return -1;
	if (value == 0) {
		errno = EINVAL;
		return -1;
	}
	*port_out = value;
	return 0;
}

/*
 * RemoteHost is a wildcard or a dotted-decimal IPv4 address in IGD v1.
 * IGD v2 additionally permits a DNS host name, validated separately before
 * the SOAP handler resolves it to an IPv4 address for the firewall backend.
 */
static inline int
miniupnpd_soap_remote_host_is_ipv4_or_wildcard(const char *text,
                                               int allow_star)
{
	struct in_addr address;

	if (!text || text[0] == '\0')
		return 1;
	if (allow_star && strcmp(text, "*") == 0)
		return 1;
	return inet_pton(AF_INET, text, &address) == 1;
}
static inline int
miniupnpd_soap_normalize_remote_host(const char *text, int allow_star,
                                     const char **normalized_out)
{
	if (!normalized_out)
		return -1;
	if (!text || text[0] == '\0' ||
	    (allow_star && strcmp(text, "*") == 0)) {
		*normalized_out = "";
		return 0;
	}
	if (!miniupnpd_soap_remote_host_is_ipv4_or_wildcard(text, 0))
		return -1;
	*normalized_out = text;
	return 0;
}

/* Validate RFC 1035 hostname labels using ASCII only (no locale rules). */
static inline int
miniupnpd_soap_hostname_is_valid(const char *text)
{
	size_t length, label_start = 0, i;

	if (!text || text[0] == '\0')
		return 0;
	length = strlen(text);
	if (length && text[length - 1] == '.')
		length--;
	if (length == 0 || length > 253)
		return 0;

	for (i = 0; i <= length; ++i) {
		unsigned char ch;

		if (i == length || text[i] == '.') {
			size_t label_length = i - label_start;

			if (label_length == 0 || label_length > 63 ||
			    text[label_start] == '-' || text[i - 1] == '-')
				return 0;
			label_start = i + 1;
			continue;
		}

		ch = (unsigned char)text[i];
		if (!((ch >= 'a' && ch <= 'z') ||
		      (ch >= 'A' && ch <= 'Z') ||
		      (ch >= '0' && ch <= '9') || ch == '-'))
			return 0;
	}

	return 1;
}

#define MINIUPNPD_SOAP_MAX_LEASE_DURATION 604800U

/*
 * IGD v2 limits a mapping lease to one week. Zero requests an infinite
 * lease, which must be represented by the protocol maximum instead.
 */
static inline unsigned int
miniupnpd_soap_normalize_lease_duration(unsigned int lease_duration)
{
	if (lease_duration == 0 ||
	    lease_duration > MINIUPNPD_SOAP_MAX_LEASE_DURATION)
		return MINIUPNPD_SOAP_MAX_LEASE_DURATION;
	return lease_duration;
}

static inline int
miniupnpd_soap_parse_protocol_number(const char *text, int *protocol_out)
{
	unsigned long value;

	if (!protocol_out) {
		errno = EINVAL;
		return -1;
	}
	if (miniupnpd_soap_parse_unsigned(text, 65535UL, &value) != 0)
		return -1;
	*protocol_out = (int)value;
	return 0;
}

static inline int
miniupnpd_soap_ipv6_peer_matches(const struct in6_addr *sender,
                                 const struct in6_addr *internal)
{
	return sender != NULL && internal != NULL &&
	       memcmp(sender, internal, sizeof(*sender)) == 0;
}

static inline int
miniupnpd_soap_ascii_equal_ci(const char *left, const char *right)
{
	while (*left && *right) {
		unsigned char a = (unsigned char)*left++;
		unsigned char b = (unsigned char)*right++;

		if (a >= 'a' && a <= 'z')
			a = (unsigned char)(a - 'a' + 'A');
		if (b >= 'a' && b <= 'z')
			b = (unsigned char)(b - 'a' + 'A');
		if (a != b)
			return 0;
	}
	return *left == '\0' && *right == '\0';
}

/* Required SOAP string arguments must exist; empty description remains valid. */
static inline int
miniupnpd_soap_required_text_present(const char *text)
{
	return text != NULL;
}

static inline int
miniupnpd_soap_protocol_valid(const char *protocol)
{
	return protocol &&
	       (miniupnpd_soap_ascii_equal_ci(protocol, "TCP") ||
	        miniupnpd_soap_ascii_equal_ci(protocol, "UDP")
#ifdef IPPROTO_UDPLITE
	        || miniupnpd_soap_ascii_equal_ci(protocol, "UDPLITE")
#endif
	       );
}


/* Compare IPv4 owner addresses without accepting missing identities. */
static inline int
miniupnpd_soap_ipv4_peer_matches(const struct in_addr *sender,
                                  const struct in_addr *internal)
{
	return sender != NULL && internal != NULL &&
	       sender->s_addr == internal->s_addr;
}


/*
 * Compare a SOAP RemoteHost key with the value returned by the firewall
 * backend. The nft cache renders the wildcard zero address as 0.0.0.0,
 * whereas the iptables backend leaves the output empty.
 */
static inline int
miniupnpd_soap_remote_host_matches_mapping(const char *requested,
                                            const char *mapped)
{
	int requested_wildcard;
	int mapped_wildcard;

	if (!requested || !mapped)
		return 0;
	requested_wildcard = requested[0] == '\0' ||
	                     strcmp(requested, "*") == 0 ||
	                     strcmp(requested, "0.0.0.0") == 0;
	mapped_wildcard = mapped[0] == '\0' ||
	                  strcmp(mapped, "*") == 0 ||
	                  strcmp(mapped, "0.0.0.0") == 0;
	if (requested_wildcard || mapped_wildcard)
		return requested_wildcard && mapped_wildcard;
	return strcmp(requested, mapped) == 0;
}

/*
 * Translate upnp_get_pinhole_info() results to the UPnP SOAP action error.
 * The backend documents -2 as NOT FOUND; other negative values are failures.
 */
static inline int
miniupnpd_soap_pinhole_backend_error(int result)
{
	if (result >= 0)
		return 0;
	if (result == -2)
		return 704; /* NoSuchEntry. */
	return 501; /* ActionFailed. */
}

/* A range-delete action must not report success after any backend failure. */
struct miniupnpd_soap_delete_range_status {
	unsigned int attempted;
	unsigned int failed;
};

static inline void
miniupnpd_soap_delete_range_status_init(
	struct miniupnpd_soap_delete_range_status *status)
{
	if (!status)
		return;
	status->attempted = 0;
	status->failed = 0;
}

static inline void
miniupnpd_soap_delete_range_record(
	struct miniupnpd_soap_delete_range_status *status, int delete_result)
{
	if (!status)
		return;
	if (status->attempted != UINT_MAX)
		status->attempted++;
	if (delete_result < 0 && status->failed != UINT_MAX)
		status->failed++;
}

static inline int
miniupnpd_soap_delete_range_error(
	const struct miniupnpd_soap_delete_range_status *status)
{
	if (!status)
		return 501; /* ActionFailed: do not claim an unverifiable success. */
	if (status->attempted == 0)
		return 730; /* PortMappingNotFound. */
	return status->failed ? 501 : 0;
}

#endif /* MINIUPNPD_SOAP_INPUT_POLICY_H */
