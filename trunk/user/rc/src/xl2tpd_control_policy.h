#ifndef XL2TPD_CONTROL_POLICY_H
#define XL2TPD_CONTROL_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define XL2TPD_CONTROL_FIFO_PATH "/var/run/xl2tpd-control"
#define XL2TPD_CONTROL_RESPONSE_DIRECTORY "/tmp/xl2tpd-control-results"
#define XL2TPD_CONTROL_RESPONSE_PATH_TEMPLATE XL2TPD_CONTROL_RESPONSE_DIRECTORY "/rc-XXXXXX"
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
/*
 * /var/run is intentionally mode 0777 without the sticky bit on this firmware.
 * Never place a privileged ACK file there: use a root-owned private directory
 * beneath the root-owned sticky /tmp instead.
 */
static inline int
xl2tpd_control_prepare_response_directory(void)
{
	struct stat temporary_stat, response_stat;
	int created = 0;

	if (lstat("/tmp", &temporary_stat) != 0)
		return -1;
	if (!S_ISDIR(temporary_stat.st_mode) || temporary_stat.st_uid != 0 ||
	    ((temporary_stat.st_mode & 0022) != 0 &&
	     (temporary_stat.st_mode & S_ISVTX) == 0)) {
		errno = EPERM;
		return -1;
	}

	if (mkdir(XL2TPD_CONTROL_RESPONSE_DIRECTORY, 0700) == 0)
		created = 1;
	else if (errno != EEXIST)
		return -1;

	/* A fresh directory is owned by this process; seal it despite a restrictive umask. */
	if (created && chmod(XL2TPD_CONTROL_RESPONSE_DIRECTORY, 0700) != 0)
		return -1;
	if (lstat(XL2TPD_CONTROL_RESPONSE_DIRECTORY, &response_stat) != 0)
		return -1;
	if (!S_ISDIR(response_stat.st_mode) ||
	    response_stat.st_uid != geteuid() ||
	    (response_stat.st_mode & 07777) != 0700) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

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


/*
 * A successful FIFO write can already have changed live state. If its ACK is
 * absent or malformed, callers must keep the dependency marker until they
 * can reconcile the actual daemon state.
 */
static inline int
xl2tpd_control_policy_command_result(int transport_status, int request_sent,
				     int parse_status, int response_status,
				     int delete_is_idempotent,
				     int unknown_status)
{
	if (transport_status != 0 || parse_status != 0)
		return request_sent ? unknown_status : -1;
	if (response_status == 0 ||
	    (delete_is_idempotent && response_status == 1))
		return 0;
	return -1;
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
