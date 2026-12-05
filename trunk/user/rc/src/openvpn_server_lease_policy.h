#ifndef PADAVAN_OPENVPN_SERVER_LEASE_POLICY_H
#define PADAVAN_OPENVPN_SERVER_LEASE_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <limits.h>
#include <sys/types.h>
#include <string.h>

static inline int
openvpn_server_lease_field_token_valid(const char *value, size_t capacity)
{
	size_t i;

	if (!value || capacity == 0)
		return 0;
	for (i = 0; i < capacity; ++i) {
		unsigned char ch = (unsigned char)value[i];

		if (ch == '\0')
			return i != 0;
		if (ch <= 0x20 || ch == 0x7f)
			return 0;
	}
	return 0;
}

static inline int
openvpn_server_lease_peer_name_span_valid(const char *peer_name, size_t length)
{
	size_t i;

	if (!peer_name || length == 0 || length >= 64 ||
	    peer_name[0] == ' ' || peer_name[length - 1] == ' ')
		return 0;
	for (i = 0; i < length; ++i) {
		unsigned char ch = (unsigned char)peer_name[i];

		if (ch < 0x20 || ch == 0x7f)
			return 0;
	}
	return 1;
}

static inline int
openvpn_server_lease_peer_name_valid(const char *peer_name)
{
	size_t length;

	if (!peer_name)
		return 0;
	for (length = 0; length < 64 && peer_name[length]; ++length)
		;
	return openvpn_server_lease_peer_name_span_valid(peer_name, length);
}

/* An OpenVPN CN becomes a shared PPP/OpenVPN lease identity and is passed
 * through the configured up/down hook. Validate every callback field before
 * logging, publishing it, or forwarding it to another process. Disconnects
 * may have no device when the mode snapshot is unavailable; connects may not. */
static inline int
openvpn_server_lease_callback_values_valid(const char *ifname,
					   const char *peer_addr_l,
					   const char *peer_addr_r,
					   const char *peer_name,
					   int require_ifname)
{
	if (!ifname || (require_ifname && !ifname[0]) ||
	    (ifname[0] && !openvpn_server_lease_field_token_valid(ifname, 16)) ||
	    !openvpn_server_lease_field_token_valid(peer_addr_l, 64) ||
	    !openvpn_server_lease_field_token_valid(peer_addr_r, 64) ||
	    !openvpn_server_lease_peer_name_valid(peer_name))
		return 0;
	return 1;
}

/* Lease rows are emitted with exactly one ASCII-space delimiter between the
 * first three fields. Do not use scanf whitespace collapsing here: it erases
 * leading CN spaces and accepts tabs/control bytes that the PPP reader rejects. */
static inline int
openvpn_server_lease_parse_field(const char **cursor, char *destination,
				 size_t destination_size)
{
	const char *start;
	size_t length = 0;

	if (!cursor || !*cursor || !destination || destination_size == 0) {
		errno = EINVAL;
		return -1;
	}
	start = *cursor;
	while (start[length] && start[length] != ' ' && start[length] != '\n') {
		unsigned char ch = (unsigned char)start[length];

		if (ch <= 0x20 || ch == 0x7f) {
			errno = EINVAL;
			return -1;
		}
		++length;
	}
	if (length == 0 || start[length] != ' ') {
		errno = EINVAL;
		return -1;
	}
	if (length >= destination_size) {
		errno = EOVERFLOW;
		return -1;
	}
	memcpy(destination, start, length);
	destination[length] = '\0';
	*cursor = start + length + 1;
	return 0;
}

static inline int
openvpn_server_lease_parse_line(const char *line, char ifname[16],
				char addr_l[64], char addr_r[64], char peer_name[64])
{
	const char *cursor, *peer_start;
	size_t peer_length = 0;

	if (!line || !ifname || !addr_l || !addr_r || !peer_name) {
		errno = EINVAL;
		return -1;
	}
	memset(ifname, 0, 16);
	memset(addr_l, 0, 64);
	memset(addr_r, 0, 64);
	memset(peer_name, 0, 64);
	cursor = line;
	if (openvpn_server_lease_parse_field(&cursor, ifname, 16) != 0 ||
	    openvpn_server_lease_parse_field(&cursor, addr_l, 64) != 0 ||
	    openvpn_server_lease_parse_field(&cursor, addr_r, 64) != 0)
		return -1;

	peer_start = cursor;
	while (peer_start[peer_length] && peer_start[peer_length] != '\n')
		++peer_length;
	if (peer_start[peer_length] == '\n' && peer_start[peer_length + 1] != '\0') {
		errno = EINVAL;
		return -1;
	}
	if (!openvpn_server_lease_peer_name_span_valid(peer_start, peer_length)) {
		errno = EINVAL;
		return -1;
	}
	memcpy(peer_name, peer_start, peer_length);
	peer_name[peer_length] = '\0';
	return 0;
}

static inline int
openvpn_server_lease_line_matches(const char *line, const char *peer_addr_l,
				  const char *peer_addr_r)
{
	char ifname[16], addr_l[64], addr_r[64], peer_name[64];

	if (!peer_addr_l || !peer_addr_r ||
	    openvpn_server_lease_parse_line(line, ifname, addr_l, addr_r, peer_name) != 0) {
		errno = EINVAL;
		return -1;
	}
	return strcmp(addr_l, peer_addr_l) == 0 && strcmp(addr_r, peer_addr_r) == 0;
}

static inline int
openvpn_server_lease_copy(FILE *source, FILE *destination,
			  const char *peer_addr_l, const char *peer_addr_r,
			  int remove_match, int *trailing_newline)
{
	char line[256];
	int ch;

	if (!source || !destination || !trailing_newline ||
	    (remove_match && (!peer_addr_l || !peer_addr_r))) {
		errno = EINVAL;
		return -1;
	}
	*trailing_newline = 1;
	for (;;) {
		char ifname[16], addr_l[64], addr_r[64], peer_name[64];
		size_t length = 0;
		int matches = 0, got_line = 0;

		while ((ch = fgetc(source)) != EOF) {
			got_line = 1;
			if (ch == '\0') {
				errno = EINVAL;
				return -1;
			}
			if (length + 1 >= sizeof(line)) {
				errno = EOVERFLOW;
				return -1;
			}
			line[length++] = (char)ch;
			if (ch == '\n')
				break;
		}
		if (ch == EOF && ferror(source)) {
			errno = EIO;
			return -1;
		}
		if (!got_line)
			break;
		line[length] = '\0';
		if (!length || openvpn_server_lease_parse_line(line, ifname, addr_l,
							       addr_r, peer_name) != 0)
			return -1;
		if (remove_match)
			matches = strcmp(addr_l, peer_addr_l) == 0 &&
				  strcmp(addr_r, peer_addr_r) == 0;
		*trailing_newline = (line[length - 1] == '\n');
		if (!matches && fwrite(line, 1, length, destination) != length) {
			if (!errno)
				errno = EIO;
			return -1;
		}
		if (ch == EOF)
			break;
	}
	return 0;
}

/* client-connect/client-disconnect scripts are direct OpenVPN children. The
 * pidfile fence rejects a callback re-parented after stop, even if it acquires
 * the shared lease lock after the stop path has already cleared the snapshot. */
static inline int
openvpn_server_lease_pid_matches(const char *pid_text, size_t pid_length,
                                 pid_t parent_pid)
{
	size_t i;
	unsigned long value = 0;

	if (!pid_text || !pid_length || parent_pid <= (pid_t)1) {
		errno = EINVAL;
		return -1;
	}
	if (pid_text[pid_length - 1] == '\n')
		--pid_length;
	if (!pid_length) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < pid_length; ++i) {
		unsigned int digit;

		if (pid_text[i] < '0' || pid_text[i] > '9') {
			errno = EINVAL;
			return -1;
		}
		digit = (unsigned int)(pid_text[i] - '0');
		if (value > (ULONG_MAX - digit) / 10UL) {
			errno = ERANGE;
			return -1;
		}
		value = value * 10UL + digit;
	}
	if (value <= 1UL || (unsigned long)parent_pid != value) {
		errno = ESTALE;
		return 0;
	}
	return 1;
}

#endif /* PADAVAN_OPENVPN_SERVER_LEASE_POLICY_H */
