#ifndef UPNPPERMISSIONS_PARSE_POLICY_H
#define UPNPPERMISSIONS_PARSE_POLICY_H

#include <arpa/inet.h>
#include <ctype.h>
#include <stddef.h>
#include <string.h>

/* Parse one bounded unsigned decimal value without atoi()/strtol() prefix
 * acceptance or signed-overflow behavior. */
static inline int
upnppermissions_parse_uint(const char **cursor, unsigned int maximum,
                           unsigned int *value)
{
	const unsigned char *p;
	unsigned int parsed = 0;
	int digits = 0;

	if (cursor == NULL || *cursor == NULL || value == NULL)
		return -1;
	p = (const unsigned char *)*cursor;
	while (*p >= '0' && *p <= '9') {
		unsigned int digit = (unsigned int)(*p - '0');

		if (parsed > (maximum - digit) / 10)
			return -1;
		parsed = parsed * 10 + digit;
		p++;
		digits = 1;
	}
	if (!digits)
		return -1;
	*cursor = (const char *)p;
	*value = parsed;
	return 0;
}

static inline void
upnppermissions_skip_space(const char **cursor)
{
	while (**cursor != '\0' && isspace((unsigned char)**cursor))
		(*cursor)++;
}

/* Parse a single port or a closed port range and stop at its delimiter. */
static inline int
upnppermissions_parse_port_range(const char **cursor,
                                 unsigned short *minimum,
                                 unsigned short *maximum)
{
	unsigned int first, last;
	const char *p;

	if (cursor == NULL || *cursor == NULL ||
	    minimum == NULL || maximum == NULL)
		return -1;
	p = *cursor;
	if (upnppermissions_parse_uint(&p, 65535U, &first) != 0)
		return -1;
	last = first;
	if (*p == '-') {
		p++;
		if (upnppermissions_parse_uint(&p, 65535U, &last) != 0)
			return -1;
		if (first > last)
			return -1;
	}
	if (*p != '\0' && !isspace((unsigned char)*p))
		return -1;
	*minimum = (unsigned short)first;
	*maximum = (unsigned short)last;
	*cursor = p;
	return 0;
}

/* Preserve inet_aton's legacy numeric/dotted syntax without accepting
 * hexadecimal letters or other non-config token characters. */
static inline int
upnppermissions_ipv4_text_valid(const char *text)
{
	const unsigned char *p = (const unsigned char *)text;

	if (p == NULL || *p == '\0')
		return 0;
	for (; *p != '\0'; p++) {
		if ((*p < '0' || *p > '9') && *p != '.')
			return 0;
	}
	return 1;
}

/* The caller's struct upnpperm is intentionally defined by
 * upnppermissions.h. Publish it only after the entire rule validates. */
static inline int
upnppermissions_parse_policy_line(struct upnpperm *perm, const char *line)
{
	struct upnpperm parsed;
	const char *p;
	char address_token[64];
	char *slash;
	char *mask_text;
	size_t address_length;
	unsigned int prefix;
	unsigned short external_min, external_max;
	unsigned short internal_min, internal_max;

	if (perm == NULL || line == NULL)
		return -1;
	memset(&parsed, 0, sizeof(parsed));
	p = line;
	upnppermissions_skip_space(&p);

	if (strncmp(p, "allow", 5) == 0 &&
	    isspace((unsigned char)p[5])) {
		parsed.type = UPNPPERM_ALLOW;
		p += 5;
	} else if (strncmp(p, "deny", 4) == 0 &&
	           isspace((unsigned char)p[4])) {
		parsed.type = UPNPPERM_DENY;
		p += 4;
	} else {
		return -1;
	}
	upnppermissions_skip_space(&p);

	if (upnppermissions_parse_port_range(
		    &p, &external_min, &external_max) != 0 ||
	    *p == '\0' || !isspace((unsigned char)*p))
		return -1;
	upnppermissions_skip_space(&p);

	{
		const char *end = p;

		while (*end != '\0' && !isspace((unsigned char)*end))
			end++;
		address_length = (size_t)(end - p);
		if (address_length == 0 ||
		    address_length >= sizeof(address_token))
			return -1;
		memcpy(address_token, p, address_length);
		address_token[address_length] = '\0';
		p = end;
	}
	if (*p == '\0' || !isspace((unsigned char)*p))
		return -1;
	upnppermissions_skip_space(&p);

	slash = strchr(address_token, '/');
	if (slash != NULL) {
		*slash = '\0';
		mask_text = slash + 1;
		if (*mask_text == '\0' || strchr(mask_text, '/') != NULL)
			return -1;
		if (!upnppermissions_ipv4_text_valid(address_token) ||
		    inet_aton(address_token, &parsed.address) == 0)
			return -1;
		if (strchr(mask_text, '.') != NULL) {
			if (!upnppermissions_ipv4_text_valid(mask_text) ||
			    inet_aton(mask_text, &parsed.mask) == 0)
				return -1;
		} else {
			const char *mask_cursor = mask_text;

			if (upnppermissions_parse_uint(
				    &mask_cursor, 32U, &prefix) != 0 ||
			    *mask_cursor != '\0')
				return -1;
			parsed.mask.s_addr = prefix == 0
				? 0
				: htonl(0xffffffffU << (32U - prefix));
		}
	} else {
		if (!upnppermissions_ipv4_text_valid(address_token) ||
		    inet_aton(address_token, &parsed.address) == 0)
			return -1;
		parsed.mask.s_addr = htonl(0xffffffffU);
	}

	if (upnppermissions_parse_port_range(
		    &p, &internal_min, &internal_max) != 0)
		return -1;
	upnppermissions_skip_space(&p);
	if (*p != '\0')
		return -1;

	parsed.eport_min = external_min;
	parsed.eport_max = external_max;
	parsed.iport_min = internal_min;
	parsed.iport_max = internal_max;
	*perm = parsed;
	return 0;
}

#endif /* UPNPPERMISSIONS_PARSE_POLICY_H */
