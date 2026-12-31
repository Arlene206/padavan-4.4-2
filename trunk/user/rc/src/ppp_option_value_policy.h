#ifndef PADAVAN_PPP_OPTION_VALUE_POLICY_H
#define PADAVAN_PPP_OPTION_VALUE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/*
 * Escape values written into pppd's single-quoted option syntax.
 * Reject control characters so one configured value cannot turn into multiple
 * option lines. Custom option text has a separate mode that preserves LF/TAB.
 * Both modes fail on overflow instead of returning raw or truncated input.
 */
static int
ppp_option_escape_internal(const char *value, char *out, size_t out_size,
                           int allow_line_breaks)
{
	const unsigned char *src;
	size_t needed, extra, used;

	if (!out || out_size == 0) {
		errno = EINVAL;
		return -1;
	}
	out[0] = '\0';
	if (!value) {
		errno = EINVAL;
		return -1;
	}

	needed = 1; /* terminating NUL */
	for (src = (const unsigned char *)value; *src; ++src) {
		if (*src < 0x20 &&
		    !(allow_line_breaks && (*src == '\n' || *src == '\t'))) {
			errno = EINVAL;
			return -1;
		}
		if (*src == 0x7f) {
			errno = EINVAL;
			return -1;
		}

		extra = (*src == '\'' || *src == '\\') ? 2U : 1U;
		if (needed > (size_t)-1 - extra) {
			errno = EOVERFLOW;
			return -1;
		}
		needed += extra;
	}

	if (needed > out_size) {
		errno = EOVERFLOW;
		return -1;
	}

	used = 0;
	for (src = (const unsigned char *)value; *src; ++src) {
		if (*src == '\'' || *src == '\\')
			out[used++] = '\\';
		out[used++] = (char)*src;
	}
	out[used] = '\0';

	return 0;
}

static int
ppp_option_value_escape(const char *value, char *out, size_t out_size)
{
	return ppp_option_escape_internal(value, out, out_size, 0);
}

/*
 * PPPD 2.4.7 getword() removes quote delimiters and decodes C-style escapes
 * before looking up an option name. Decode the same escapes here so custom
 * options cannot disguise the RC-owned ipparam token as octal or hex text.
 */
static int
ppp_option_text_hex_digit(unsigned char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

static int
ppp_option_text_decode_escape(const unsigned char **source,
			      unsigned char *decoded)
{
	const unsigned char *p;
	unsigned int value;
	int digit, digits;

	if (!source || !*source || !decoded) {
		errno = EINVAL;
		return -1;
	}
	p = *source;
	if (!*p) {
		errno = EINVAL;
		return -1;
	}

	switch (*p) {
	case 'a': value = '\a'; ++p; break;
	case 'b': value = '\b'; ++p; break;
	case 'f': value = '\f'; ++p; break;
	case 'n': value = '\n'; ++p; break;
	case 'r': value = '\r'; ++p; break;
	case 's': value = ' '; ++p; break;
	case 't': value = '\t'; ++p; break;
	case 'x':
		++p;
		value = 0;
		digits = 0;
		while (digits < 2 &&
		       (digit = ppp_option_text_hex_digit(*p)) >= 0) {
			value = (value << 4) | (unsigned int)digit;
			++p;
			++digits;
		}
		break;
	default:
		if (*p >= '0' && *p <= '7') {
			value = 0;
			digits = 0;
			while (digits < 3 && *p >= '0' && *p <= '7') {
				value = (value << 3) | (unsigned int)(*p - '0');
				++p;
				++digits;
			}
		} else {
			value = *p;
			++p;
		}
		break;
	}

	*decoded = (unsigned char)value;
	*source = p;
	return 0;
}

static int
ppp_option_text_reject_option(const char *value, const char *forbidden)
{
	const unsigned char *p;
	size_t key_length, forbidden_length;
	int quoted, matches;
	unsigned char decoded, c;

	if (!value || !forbidden || !forbidden[0]) {
		errno = EINVAL;
		return -1;
	}
	forbidden_length = strlen(forbidden);

	p = (const unsigned char *)value;
	while (*p) {
		/* Match pppd getword() whitespace and comment handling. */
		while (*p == ' ' || *p == '\t' || *p == '\n' ||
		       *p == '\r' || *p == '\f' || *p == '\v')
			++p;
		if (*p == '#') {
			while (*p && *p != '\n')
				++p;
			continue;
		}
		if (!*p)
			break;

		key_length = 0;
		matches = 1;
		quoted = 0;

		while (*p) {
			c = *p;
			if (c == '\\') {
				++p;
				if (!*p)
					break;
				/* PPPD ignores backslash-newline continuations. */
				if (*p == '\n') {
					++p;
					continue;
				}
				if (ppp_option_text_decode_escape(&p, &decoded) != 0)
					return -1;

				/*
				 * getword() stores decoded bytes in a C string.
				 * A NUL therefore terminates the name seen by
				 * find_option(); reject an exact protected prefix.
				 */
				if (decoded == '\0') {
					if (matches && key_length == forbidden_length) {
						errno = EPERM;
						return -1;
					}
					matches = 0;
					++key_length;
					continue;
				}

				if (key_length >= forbidden_length ||
				    forbidden[key_length] != decoded)
					matches = 0;
				++key_length;
				continue;
			}

			if (quoted) {
				if (c == (unsigned char)quoted) {
					/* Closing quotes do not end the getword() token. */
					quoted = 0;
					++p;
					continue;
				}
			} else {
				if (c == '"' || c == '\'') {
					/* Quote segments may start in the middle of a word. */
					quoted = c;
					++p;
					continue;
				}
				if (c == ' ' || c == '\t' || c == '\n' ||
				    c == '\r' || c == '\f' || c == '\v' ||
				    c == '#' || c == '=')
					break;
			}

			if (key_length >= forbidden_length ||
			    forbidden[key_length] != c)
				matches = 0;
			++key_length;
			++p;
		}

		if (matches && key_length == forbidden_length) {
			errno = EPERM;
			return -1;
		}

		/* Retain the legacy key=value spelling as a safety guard. */
		if (*p == '=') {
			while (*p && *p != ' ' && *p != '\t' && *p != '\n' &&
			       *p != '\r' && *p != '\f' && *p != '\v')
				++p;
		}
	}
	return 0;
}

/*
 * PPPD's tty_channel has a wildcard "device name" option. In an xl2tpd
 * userspace fallback, the command-line PTY is parsed before the generated
 * WAN pppoptfile, but devnam_fixed is not set until parse_args() completes.
 * Thus a character-device token in the later file can replace the PTY.
 *
 * Reject character-device references in WAN custom text rather than trying
 * to duplicate pppd's full option-argument table here. Relative names are
 * resolved under /dev/, exactly like tty.c:setdevname().
 */
static int
ppp_option_text_reject_device_token(const char *token, size_t token_length)
{
	char *path;
	struct stat st;
	size_t prefix_length;
	int result;

	if (!token || token_length == 0) {
		errno = EINVAL;
		return -1;
	}
	prefix_length = token[0] == '/' ? 0 : sizeof("/dev/") - 1;
	if (token_length > (size_t)-1 - prefix_length - 1) {
		errno = EOVERFLOW;
		return -1;
	}
	path = (char *)malloc(prefix_length + token_length + 1);
	if (!path)
		return -1;
	if (prefix_length)
		memcpy(path, "/dev/", prefix_length);
	memcpy(path + prefix_length, token, token_length);
	path[prefix_length + token_length] = '\0';

	result = 0;
	if (stat(path, &st) == 0) {
		if (S_ISCHR(st.st_mode)) {
			errno = EPERM;
			result = -1;
		}
	} else if (errno != ENOENT) {
		/* setdevname() treats non-ENOENT stat errors as a wildcard match. */
		errno = EPERM;
		result = -1;
	}
	free(path);
	return result;
}

/*
 * Scan decoded pppd tokens for both tty-channel device overrides and IPCP's
 * wildcard IP-address form. setipaddr() can copy a remote hostname into
 * remote_name, bypassing the explicit remotename denylist. IPv6CP's explicit
 * ipv6 option is the only custom token allowed to consume a colon value.
 */
static int
ppp_option_text_reject_unsafe_tokens(const char *value)
{
	const unsigned char *p;
	char *token;
	size_t value_length, token_length;
	int quoted, nul_terminated, ipv6_argument_pending = 0;
	unsigned char c, decoded;
	int saved_errno;

	if (!value) {
		errno = EINVAL;
		return -1;
	}
	value_length = strlen(value);
	token = (char *)malloc(value_length + 1);
	if (!token)
		return -1;

	p = (const unsigned char *)value;
	while (*p) {
		while (*p == ' ' || *p == '\t' || *p == '\n' ||
		       *p == '\r' || *p == '\f' || *p == '\v')
			++p;
		if (*p == '#') {
			while (*p && *p != '\n')
				++p;
			continue;
		}
		if (!*p)
			break;

		token_length = 0;
		quoted = 0;
		nul_terminated = 0;
		while (*p) {
			c = *p;
			if (c == '\\') {
				++p;
				if (!*p)
					break;
				if (*p == '\n') {
					++p;
					continue;
				}
				if (ppp_option_text_decode_escape(&p, &decoded) != 0)
					goto error;
				if (decoded == '\0') {
					nul_terminated = 1;
					continue;
				}
				if (!nul_terminated)
					token[token_length++] = (char)decoded;
				continue;
			}

			if (quoted) {
				if (c == (unsigned char)quoted) {
					quoted = 0;
					++p;
					continue;
				}
			} else {
				if (c == '"' || c == '\'') {
					quoted = c;
					++p;
					continue;
				}
				if (c == ' ' || c == '\t' || c == '\n' ||
				    c == '\r' || c == '\f' || c == '\v' ||
				    c == '#' || c == '=')
					break;
			}
			if (!nul_terminated)
				token[token_length++] = (char)c;
			++p;
		}
		if (token_length != 0) {
			token[token_length] = '\0';
			/*
			 * IPCP's wildcard "IP addresses" option dispatches any token
			 * containing ':' to setipaddr(). A remote hostname there is
			 * copied into remote_name when it is unset, bypassing the
			 * explicit remotename denylist and changing secret lookup.
			 * Preserve colon/comma IPv6CP arguments to the explicit ipv6
			 * option; reject other wildcard address tokens.
			 */
			if (strchr(token, ':') && !ipv6_argument_pending) {
				errno = EPERM;
				goto error;
			}
			if (ppp_option_text_reject_device_token(token, token_length) != 0)
				goto error;
			ipv6_argument_pending = strcmp(token, "ipv6") == 0;
		}
		if (*p == '=') {
			/* An inline ipv6=value spelling already consumed its argument. */
			ipv6_argument_pending = 0;
			while (*p && *p != ' ' && *p != '\t' && *p != '\n' &&
			       *p != '\r' && *p != '\f' && *p != '\v')
				++p;
		}
	}
	free(token);
	return 0;

error:
	saved_errno = errno ? errno : EPERM;
	free(token);
	errno = saved_errno;
	return -1;
}

static int
ppp_option_text_escape(const char *value, char *out, size_t out_size)
{
	int saved_errno;

	/*
	 * Validate the exact bytes pppd will read. Backslashes and single quotes
	 * are escaped by the serializer, so scanning raw NVRAM text first can
	 * mistake a literal escape sequence for active pppd syntax.
	 */
	if (ppp_option_escape_internal(value, out, out_size, 1) != 0)
		return -1;
	/*
	 * This helper validates custom PPP text for WAN and VPN-client callers;
	 * serial/USB modem option files do not pass through it. xl2tpd can use kernel
	 * PPPoL2TP, but forced or unavailable kernel mode falls back to pppd's
	 * tty_channel. That fallback exposes privileged TTY hooks and a wildcard
	 * device-name option. logfile/logfd can redirect privileged logging;
	 * show-password exposes PAP credentials in debug logs; +ua reads a local
	 * file into PAP credentials sent to the peer; and chap-secrets changes the
	 * CHAP file opened for authentication (including @/path indirection).
	 * remotename can select a different peer-specific CHAP secret. CCP controls
	 * can disable MPPE, weaken its key-size/state policy, or enable MPPC; keep
	 * those transport-security settings RC-owned. ECP disable aliases are also
	 * reserved so future ECP enablement cannot be silently disabled by custom text.
	 * Custom text must not replace RC-owned username/password, local/remote auth
	 * identity, or the generated peer-authentication direction/protocol policy.
	 * auth/noauth and require-* options change peer-auth negotiation after the
	 * generated noauth setting; refuse-* controls can contradict the UI-selected
	 * outbound method. Keep both directions and all protocol aliases RC-owned.
	 * Recursive includes, plugin loads and user set/unset directives bypass the
	 * audited model or execute privileged code outside it.
	 */
	if (ppp_option_text_reject_option(out, "ipparam") != 0 ||
	    ppp_option_text_reject_option(out, "linkname") != 0 ||
	    ppp_option_text_reject_option(out, "unit") != 0 ||
	    ppp_option_text_reject_option(out, "minunit") != 0 ||
	    ppp_option_text_reject_option(out, "file") != 0 ||
	    ppp_option_text_reject_option(out, "call") != 0 ||
	    ppp_option_text_reject_option(out, "plugin") != 0 ||
	    ppp_option_text_reject_option(out, "logfile") != 0 ||
	    ppp_option_text_reject_option(out, "logfd") != 0 ||
	    ppp_option_text_reject_option(out, "nolog") != 0 ||
	    ppp_option_text_reject_option(out, "nologfd") != 0 ||
	    ppp_option_text_reject_option(out, "show-password") != 0 ||
	    ppp_option_text_reject_option(out, "+ua") != 0 ||
	    ppp_option_text_reject_option(out, "chap-secrets") != 0 ||
	    ppp_option_text_reject_option(out, "remotename") != 0 ||
	    ppp_option_text_reject_option(out, "name") != 0 ||
	    ppp_option_text_reject_option(out, "user") != 0 ||
	    ppp_option_text_reject_option(out, "password") != 0 ||
	    ppp_option_text_reject_option(out, "usehostname") != 0 ||
	    ppp_option_text_reject_option(out, "domain") != 0 ||
	    ppp_option_text_reject_option(out, "auth") != 0 ||
	    ppp_option_text_reject_option(out, "noauth") != 0 ||
	    ppp_option_text_reject_option(out, "require-pap") != 0 ||
	    ppp_option_text_reject_option(out, "+pap") != 0 ||
	    ppp_option_text_reject_option(out, "require-chap") != 0 ||
	    ppp_option_text_reject_option(out, "+chap") != 0 ||
	    ppp_option_text_reject_option(out, "require-mschap") != 0 ||
	    ppp_option_text_reject_option(out, "+mschap") != 0 ||
	    ppp_option_text_reject_option(out, "require-mschap-v2") != 0 ||
	    ppp_option_text_reject_option(out, "+mschap-v2") != 0 ||
	    ppp_option_text_reject_option(out, "require-eap") != 0 ||
	    ppp_option_text_reject_option(out, "refuse-pap") != 0 ||
	    ppp_option_text_reject_option(out, "-pap") != 0 ||
	    ppp_option_text_reject_option(out, "refuse-chap") != 0 ||
	    ppp_option_text_reject_option(out, "-chap") != 0 ||
	    ppp_option_text_reject_option(out, "refuse-mschap") != 0 ||
	    ppp_option_text_reject_option(out, "-mschap") != 0 ||
	    ppp_option_text_reject_option(out, "refuse-mschap-v2") != 0 ||
	    ppp_option_text_reject_option(out, "-mschap-v2") != 0 ||
	    ppp_option_text_reject_option(out, "refuse-eap") != 0 ||
	    ppp_option_text_reject_option(out, "nopersist") != 0 ||
	    ppp_option_text_reject_option(out, "persist") != 0 ||
	    ppp_option_text_reject_option(out, "holdoff") != 0 ||
	    ppp_option_text_reject_option(out, "maxfail") != 0 ||
	    ppp_option_text_reject_option(out, "nodetach") != 0 ||
	    ppp_option_text_reject_option(out, "-detach") != 0 ||
	    ppp_option_text_reject_option(out, "updetach") != 0 ||
	    ppp_option_text_reject_option(out, "usepeerdns") != 0 ||
	    ppp_option_text_reject_option(out, "noccp") != 0 ||
	    ppp_option_text_reject_option(out, "-ccp") != 0 ||
	    ppp_option_text_reject_option(out, "require-mppe") != 0 ||
	    ppp_option_text_reject_option(out, "+mppe") != 0 ||
	    ppp_option_text_reject_option(out, "nomppe") != 0 ||
	    ppp_option_text_reject_option(out, "-mppe") != 0 ||
	    ppp_option_text_reject_option(out, "require-mppe-40") != 0 ||
	    ppp_option_text_reject_option(out, "+mppe-40") != 0 ||
	    ppp_option_text_reject_option(out, "nomppe-40") != 0 ||
	    ppp_option_text_reject_option(out, "-mppe-40") != 0 ||
	    ppp_option_text_reject_option(out, "require-mppe-56") != 0 ||
	    ppp_option_text_reject_option(out, "+mppe-56") != 0 ||
	    ppp_option_text_reject_option(out, "nomppe-56") != 0 ||
	    ppp_option_text_reject_option(out, "-mppe-56") != 0 ||
	    ppp_option_text_reject_option(out, "require-mppe-128") != 0 ||
	    ppp_option_text_reject_option(out, "+mppe-128") != 0 ||
	    ppp_option_text_reject_option(out, "nomppe-128") != 0 ||
	    ppp_option_text_reject_option(out, "-mppe-128") != 0 ||
	    ppp_option_text_reject_option(out, "nomppe-stateful") != 0 ||
	    ppp_option_text_reject_option(out, "mppe-stateful") != 0 ||
	    ppp_option_text_reject_option(out, "mppc") != 0 ||
	    ppp_option_text_reject_option(out, "+mppc") != 0 ||
	    ppp_option_text_reject_option(out, "nomppc") != 0 ||
	    ppp_option_text_reject_option(out, "-mppc") != 0 ||
	    ppp_option_text_reject_option(out, "noecp") != 0 ||
	    ppp_option_text_reject_option(out, "-ecp") != 0 ||
	    ppp_option_text_reject_option(out, "pptp_server") != 0 ||
	    ppp_option_text_reject_option(out, "pptp_client") != 0 ||
	    ppp_option_text_reject_option(out, "pptp_sock") != 0 ||
	    ppp_option_text_reject_option(out, "pptp_phone") != 0 ||
	    ppp_option_text_reject_option(out, "route_rdgw") != 0 ||
	    ppp_option_text_reject_option(out, "rp_pppoe_ac") != 0 ||
	    ppp_option_text_reject_option(out, "rp_pppoe_service") != 0 ||
	    ppp_option_text_reject_option(out, "rp_pppoe_sess") != 0 ||
	    ppp_option_text_reject_option(out, "rp_pppoe_mac") != 0 ||
	    ppp_option_text_reject_option(out, "pppol2tp_ifname") != 0 ||
	    ppp_option_text_reject_option(out, "pppol2tp_lns_mode") != 0 ||
	    ppp_option_text_reject_option(out, "defaultroute") != 0 ||
	    ppp_option_text_reject_option(out, "proxyarp") != 0 ||
	    ppp_option_text_reject_option(out, "set") != 0 ||
	    ppp_option_text_reject_option(out, "unset") != 0 ||
	    ppp_option_text_reject_option(out, "ip-up-script") != 0 ||
	    ppp_option_text_reject_option(out, "ip-down-script") != 0 ||
	    ppp_option_text_reject_option(out, "ip-pre-up-script") != 0 ||
	    ppp_option_text_reject_option(out, "ipv6-up-script") != 0 ||
	    ppp_option_text_reject_option(out, "ipv6-down-script") != 0 ||
	    ppp_option_text_reject_option(out, "init") != 0 ||
	    ppp_option_text_reject_option(out, "connect") != 0 ||
	    ppp_option_text_reject_option(out, "disconnect") != 0 ||
	    ppp_option_text_reject_option(out, "welcome") != 0 ||
	    ppp_option_text_reject_option(out, "pty") != 0 ||
	    ppp_option_text_reject_option(out, "notty") != 0 ||
	    ppp_option_text_reject_option(out, "socket") != 0) {
		saved_errno = errno ? errno : EPERM;
		out[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	if (ppp_option_text_reject_unsafe_tokens(out) != 0) {
		saved_errno = errno ? errno : EPERM;
		out[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	return 0;
}


/*
 * Escape NVRAM-backed multiline text without a fixed-size truncation.
 * Every input byte may require an escape prefix, so allocate the worst case.
 */
static inline int
ppp_option_text_escape_alloc(const char *value, char **out)
{
	size_t length, capacity;
	char *buffer;
	int saved_errno;

	if (!out) {
		errno = EINVAL;
		return -1;
	}
	*out = NULL;
	if (!value) {
		errno = EINVAL;
		return -1;
	}

	length = strlen(value);
	if (length > ((size_t)-1 - 1U) / 2U) {
		errno = EOVERFLOW;
		return -1;
	}
	capacity = length * 2U + 1U;
	buffer = (char *)malloc(capacity);
	if (!buffer)
		return -1;
	if (ppp_option_text_escape(value, buffer, capacity) != 0) {
		saved_errno = errno ? errno : EINVAL;
		free(buffer);
		errno = saved_errno;
		return -1;
	}

	*out = buffer;
	return 0;
}

/*
 * Copy one unquoted scalar into line-oriented L2TP config syntax.
 * xl2tpd treats ';' as an end-of-line comment delimiter. Reject it and all
 * control bytes so configured values cannot be silently truncated or create
 * additional options or sections.
 */
static int
ppp_config_line_value_copy(const char *value, char *out, size_t out_size)
{
	const unsigned char *src;
	size_t used;

	if (!out || out_size == 0) {
		errno = EINVAL;
		return -1;
	}
	out[0] = '\0';
	if (!value) {
		errno = EINVAL;
		return -1;
	}

	used = 0;
	for (src = (const unsigned char *)value; *src; ++src) {
		if (*src < 0x20 || *src == 0x7f || *src == ';') {
			out[0] = '\0';
			errno = EINVAL;
			return -1;
		}
		if (used >= out_size - 1) {
			out[0] = '\0';
			errno = EOVERFLOW;
			return -1;
		}
		out[used++] = (char)*src;
	}
	out[used] = '\0';
	return 0;
}

#endif /* PADAVAN_PPP_OPTION_VALUE_POLICY_H */
