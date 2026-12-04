#ifndef XL2TPD_CONTROL_POLICY_H
#define XL2TPD_CONTROL_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define XL2TPD_CONTROL_FIFO_PATH "/var/run/xl2tpd-control"
#define XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE "/var/run/xl2tpd-rc-XXXXXX"
#define XL2TPD_CONTROL_COMMAND_SIZE 1024U

/* xl2tpd's control protocol uses ';' as an option delimiter and newline as
 * a record delimiter. Never let an NVRAM value escape either grammar. */
static inline int
xl2tpd_control_value_is_safe(const char *value)
{
	const unsigned char *cursor = (const unsigned char *)value;

	if (!cursor)
		return 0;
	for (; *cursor; ++cursor) {
		if (*cursor < 0x20U || *cursor == 0x7fU || *cursor == ';')
			return 0;
	}
	return 1;
}

static inline int
xl2tpd_control_build_vpnc_lac_add(char *command, size_t command_size,
				  const char *peer, const char *username,
				  int default_route)
{
	int length;

	if (!command || command_size == 0U || !peer || !peer[0] ||
	    !username || (default_route != 0 && default_route != 2) ||
	    !xl2tpd_control_value_is_safe(peer) ||
	    !xl2tpd_control_value_is_safe(username)) {
		errno = EINVAL;
		return -1;
	}

	length = snprintf(command, command_size,
		"a VPNC pppoptfile=/tmp/ppp/options.vpnc;"
		"lns=%s;name=%s;require authentication=no;tunnel rws=8;"
		"route_rdgw=%d;autodial=no;redial=yes;redial timeout=15;"
		"tx bps=100000000;rx bps=100000000",
		peer, username, default_route);
	if (length < 0) {
		errno = EIO;
		return -1;
	}
	if ((size_t)length >= command_size ||
	    (size_t)length >= XL2TPD_CONTROL_COMMAND_SIZE) {
		errno = EMSGSIZE;
		return -1;
	}
	return 0;
}

/* xl2tpd acknowledges commands using two-digit lines such as "00 OK\\n". */
static inline int
xl2tpd_control_parse_response(const char *response, int *status)
{
	size_t length;

	if (!response || !status) {
		errno = EINVAL;
		return -1;
	}
	length = strlen(response);
	if (length < 4U ||
	    response[0] < '0' || response[0] > '9' ||
	    response[1] < '0' || response[1] > '9' ||
	    response[2] != ' ' || response[length - 1U] != '\n') {
		errno = EPROTO;
		return -1;
	}
	*status = (response[0] - '0') * 10 + (response[1] - '0');
	return 0;
}

static inline int
xl2tpd_control_response_errno(int status)
{
	switch (status) {
	case 0:
		return 0;
	case 2:
		return ENOMEM;
	case 3:
		return EINVAL;
	default:
		return EIO;
	}
}

#endif
