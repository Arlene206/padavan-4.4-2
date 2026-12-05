#ifndef PADAVAN_VPN_SERVER_LEASE_POLICY_H
#define PADAVAN_VPN_SERVER_LEASE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "rc_io_retry_policy.h"

#define VPN_SERVER_LEASE_IFNAME_SIZE 16
#define VPN_SERVER_LEASE_FIELD_SIZE 64
#define VPN_SERVER_LEASE_LINE_SIZE 256

struct vpn_server_lease_record {
	char ifname[VPN_SERVER_LEASE_IFNAME_SIZE];
	char local_address[VPN_SERVER_LEASE_FIELD_SIZE];
	char remote_address[VPN_SERVER_LEASE_FIELD_SIZE];
	char peer_name[VPN_SERVER_LEASE_FIELD_SIZE];
};

static inline int
vpn_server_lease_record_count_increment(size_t *record_count, size_t max_records)
{
	if (!record_count || max_records == 0) {
		errno = EINVAL;
		return -1;
	}
	if (*record_count >= max_records) {
		errno = EOVERFLOW;
		return -1;
	}
	++*record_count;
	return 0;
}

/* Exact PPP up replays are idempotent. A different identity reusing the same
 * interface before the old lease is cleared must fail closed. */
static inline int
vpn_server_lease_record_match_status(
	const struct vpn_server_lease_record *existing,
	const struct vpn_server_lease_record *candidate)
{
	if (!existing || !candidate) {
		errno = EINVAL;
		return -1;
	}
	if (strcmp(existing->ifname, candidate->ifname) != 0)
		return 0;
	if (strcmp(existing->local_address, candidate->local_address) == 0 &&
	    strcmp(existing->remote_address, candidate->remote_address) == 0 &&
	    strcmp(existing->peer_name, candidate->peer_name) == 0)
		return 1;
	errno = EEXIST;
	return -1;
}

/* Match the lease parser's peer-name bounds and control-byte policy. */
static inline int
vpn_server_lease_peer_name_valid(const char *peer_name)
{
	size_t i, length;
	if (!peer_name)
		return 0;
	length = strlen(peer_name);
	if (length == 0 || length >= VPN_SERVER_LEASE_FIELD_SIZE ||
	    peer_name[0] == ' ' || peer_name[length - 1] == ' ')
		return 0;
	for (i = 0; i < length; ++i) {
		unsigned char ch = (unsigned char)peer_name[i];
		if (ch < 0x20 || ch == 0x7f)
			return 0;
	}
	return 1;
}

/* Read one complete newline-terminated record. Reject binary, truncated and
 * overlong input rather than allowing a partial inventory to be published. */
typedef int (*vpn_server_lease_getc_callback)(FILE *fp, void *context);

static int
vpn_server_lease_stdio_getc(FILE *fp, void *context)
{
	(void)context;
	return fgetc(fp);
}

/* Retry a signal-interrupted stdio read with a bounded consecutive budget. */
static int
vpn_server_lease_read_line_with(FILE *fp, char *line, size_t line_size,
                                size_t *line_length,
                                vpn_server_lease_getc_callback getc_callback,
                                void *context)
{
	size_t used = 0;
	unsigned int interruptions = 0;
	int ch;

	if (!fp || !line || line_size < 2 || !line_length || !getc_callback) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		errno = 0;
		ch = getc_callback(fp, context);
		if (ch == EOF && errno == EINTR) {
			if (rc_io_retry_on_eintr(errno, &interruptions)) {
				clearerr(fp);
				continue;
			}
			return -1;
		}
		if (ch == EOF)
			break;
		rc_io_retry_progress(&interruptions);
		if (ch == '\0') {
			errno = EINVAL;
			return -1;
		}
		if (used + 1 >= line_size) {
			errno = EOVERFLOW;
			return -1;
		}
		line[used++] = (char)ch;
		if (ch == '\n') {
			line[used] = '\0';
			*line_length = used;
			return 1;
		}
	}

	if (ferror(fp)) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	if (used != 0) {
		errno = EINVAL;
		return -1;
	}

	*line_length = 0;
	return 0;
}

static int
vpn_server_lease_read_line(FILE *fp, char *line, size_t line_size,
                           size_t *line_length)
{
	return vpn_server_lease_read_line_with(fp, line, line_size, line_length,
					       vpn_server_lease_stdio_getc, NULL);
}

/* Lease rows are written as: ifname local-address remote-address peer-name. */
static int
vpn_server_lease_parse_record(const char *line, size_t line_length,
                              struct vpn_server_lease_record *record)
{
	size_t pos = 0, token_start, token_length;
	size_t field, limits[3];
	char *destinations[3];

	if (!line || !record || line_length < 8 ||
	    line[line_length - 1] != '\n') {
		errno = EINVAL;
		return -1;
	}
	for (pos = 0; pos + 1 < line_length; ++pos) {
		unsigned char ch = (unsigned char)line[pos];
		if (ch == '\0' || ch == '\r' || ch == '\t' ||
		    ch < 0x20 || ch == 0x7f) {
			errno = EINVAL;
			return -1;
		}
	}

	memset(record, 0, sizeof(*record));
	destinations[0] = record->ifname;
	destinations[1] = record->local_address;
	destinations[2] = record->remote_address;
	limits[0] = sizeof(record->ifname);
	limits[1] = sizeof(record->local_address);
	limits[2] = sizeof(record->remote_address);

	pos = 0;
	for (field = 0; field < 3; ++field) {
		token_start = pos;
		while (pos + 1 < line_length && line[pos] != ' ')
			++pos;
		token_length = pos - token_start;
		if (token_length == 0 || token_length >= limits[field] ||
		    pos + 1 >= line_length) {
			errno = EINVAL;
			return -1;
		}
		memcpy(destinations[field], line + token_start, token_length);
		destinations[field][token_length] = '\0';
		while (pos + 1 < line_length && line[pos] == ' ')
			++pos;
	}

	if (pos + 1 >= line_length || line[pos] == ' ' ||
	    line[line_length - 2] == ' ') {
		errno = EINVAL;
		return -1;
	}
	token_length = line_length - 1 - pos;
	if (token_length == 0 || token_length >= sizeof(record->peer_name)) {
		errno = EINVAL;
		return -1;
	}
	memcpy(record->peer_name, line + pos, token_length);
	record->peer_name[token_length] = '\0';
	return 0;
}

static int
vpn_server_lease_parse_line(const char *line, size_t line_length,
                            char *ifname, size_t ifname_size)
{
	struct vpn_server_lease_record record;

	if (!ifname || ifname_size == 0) {
		errno = EINVAL;
		return -1;
	}
	if (vpn_server_lease_parse_record(line, line_length, &record) != 0)
		return -1;
	if (strlen(record.ifname) >= ifname_size) {
		errno = EOVERFLOW;
		return -1;
	}
	strcpy(ifname, record.ifname);
	return 0;
}

static int
vpn_server_lease_read_records(FILE *fp,
                              struct vpn_server_lease_record *records,
                              size_t max_records, size_t *record_count)
{
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	struct vpn_server_lease_record pending;
	size_t line_length, count = 0;
	int line_status;

	if (!fp || !record_count || (max_records && !records)) {
		errno = EINVAL;
		return -1;
	}
	while ((line_status = vpn_server_lease_read_line(
			fp, line, sizeof(line), &line_length)) > 0) {
		if (vpn_server_lease_parse_record(line, line_length, &pending) != 0)
			return -1;
		if (count >= max_records) {
			errno = EOVERFLOW;
			return -1;
		}
		records[count++] = pending;
	}
	if (line_status < 0)
		return -1;
	if (ferror(fp)) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	*record_count = count;
	return 0;
}


/* Publish interface names only after every row has been read and validated. */
static int
vpn_server_lease_read_inventory(FILE *fp,
                                char interfaces[][VPN_SERVER_LEASE_IFNAME_SIZE],
                                size_t max_interfaces, size_t *interface_count)
{
	char line[VPN_SERVER_LEASE_LINE_SIZE];
	char ifname[VPN_SERVER_LEASE_IFNAME_SIZE];
	size_t line_length, count = 0;
	int line_status;

	if (!fp || !interface_count || (max_interfaces && !interfaces)) {
		errno = EINVAL;
		return -1;
	}
	while ((line_status = vpn_server_lease_read_line(fp, line, sizeof(line),
							 &line_length)) > 0) {
		if (vpn_server_lease_parse_line(line, line_length, ifname,
						 sizeof(ifname)) != 0)
			return -1;
		if (count >= max_interfaces) {
			errno = EOVERFLOW;
			return -1;
		}
		memcpy(interfaces[count], ifname, sizeof(ifname));
		++count;
	}
	if (line_status < 0)
		return -1;
	if (ferror(fp)) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	*interface_count = count;
	return 0;
}

typedef int (*vpn_server_lease_cleanup_fn)(
	const struct vpn_server_lease_record *record, void *context);

static inline int
vpn_server_lease_cleanup_records(
	const struct vpn_server_lease_record *records, size_t record_count,
	vpn_server_lease_cleanup_fn cleanup, void *context)
{
	size_t i;
	if ((record_count && !records) || !cleanup) {
		errno = EINVAL;
		return -1;
	}
	for (i = 0; i < record_count; ++i) {
		if (cleanup(&records[i], context) != 0) {
			if (errno == 0)
				errno = EIO;
			return -1;
		}
	}
	return 0;
}

static inline int
vpn_server_lease_fsync_with_retry(int fd)
{
	unsigned int interruptions = 0;

	if (fd < 0) {
		errno = EBADF;
		return -1;
	}
	for (;;) {
		if (fsync(fd) == 0)
			return 0;
		if (!rc_io_retry_on_eintr(errno, &interruptions))
			return -1;
	}
}

/* Append through O_APPEND and force filesystem state out before close(). */
static inline int
vpn_server_lease_append_record(int fd, const char *record, size_t record_length)
{
	size_t written = 0;
	ssize_t result;
	unsigned int interruptions = 0;

	if (fd < 0 || !record || record_length == 0) {
		errno = EINVAL;
		return -1;
	}
	while (written < record_length) {
		result = write(fd, record + written, record_length - written);
		if (result < 0 &&
		    rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (result <= 0) {
			if (result == 0 || errno == 0)
				errno = EIO;
			return -1;
		}
		rc_io_retry_progress(&interruptions);
		written += (size_t)result;
	}
	return vpn_server_lease_fsync_with_retry(fd);
}


static inline int
vpn_server_lease_should_keep(const char *ifname, const char *disconnected_ifname)
{
	if (!ifname || !disconnected_ifname)
		return 0;
	return strcmp(ifname, disconnected_ifname) != 0;
}

#endif /* PADAVAN_VPN_SERVER_LEASE_POLICY_H */
