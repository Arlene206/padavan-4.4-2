#ifndef PADAVAN_VPN_CLIENT_ROUTE_LEASE_FILE_H
#define PADAVAN_VPN_CLIENT_ROUTE_LEASE_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "openvpn_config_file.h"
#include "ppp_options_file.h"
#include "vpn_client_route_lease_policy.h"

static inline int
vpn_client_route_lease_file_parent(const char *path,
				   char *parent, size_t parent_size)
{
	const char *slash;
	size_t length;

	if (!path || !path[0] || !parent || parent_size == 0) {
		errno = EINVAL;
		return -1;
	}
	slash = strrchr(path, '/');
	if (!slash || slash[1] == '\0' ||
	    strcmp(slash + 1, ".") == 0 || strcmp(slash + 1, "..") == 0) {
		errno = EINVAL;
		return -1;
	}
	length = slash == path ? 1U : (size_t)(slash - path);
	if (length >= parent_size) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(parent, path, length);
	parent[length] = '\0';
	return 0;
}

static inline int
vpn_client_route_lease_file_directory_ready(const char *path)
{
	char parent[PATH_MAX];
	struct stat st;

	if (vpn_client_route_lease_file_parent(
		    path, parent, sizeof(parent)) != 0)
		return -1;
	if (ppp_options_directory_ready(parent) != 0)
		return -1;
	if (lstat(parent, &st) != 0)
		return -1;
	if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid()) {
		errno = EPERM;
		return -1;
	}

	/* Route leases contain active network identity; require owner-only access.
	 * The generic PPP options helper intentionally allows read-only 0755 dirs. */
	if ((st.st_mode & 07777) != S_IRWXU) {
		if (chmod(parent, S_IRWXU) != 0)
			return -1;
		if (lstat(parent, &st) != 0)
			return -1;
		if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
		    (st.st_mode & 07777) != S_IRWXU) {
			errno = EPERM;
			return -1;
		}
	}
	return 0;
}

static inline int
vpn_client_route_lease_file_stat_valid(const struct stat *st)
{
	if (!st || !S_ISREG(st->st_mode) || st->st_uid != geteuid() ||
	    st->st_nlink != 1 ||
	    (st->st_mode & 07777) != (S_IRUSR | S_IWUSR)) {
		errno = EPERM;
		return 0;
	}
	if (st->st_size <= 0 ||
	    st->st_size >= VPN_CLIENT_ROUTE_LEASE_LINE_SIZE) {
		errno = EOVERFLOW;
		return 0;
	}
	return 1;
}

/* Atomic replace through a pinned, no-symlink parent directory. */
static inline int
vpn_client_route_lease_file_publish(
	const char *path, const struct vpn_client_route_lease_record *record)
{
	char line[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	char staged_path[PATH_MAX];
	FILE *fp;
	int directory_fd = -1;
	int length, saved_errno;

	if (!path || !record ||
	    !vpn_client_route_lease_record_valid(record)) {
		errno = EINVAL;
		return -1;
	}
	if (vpn_client_route_lease_file_directory_ready(path) != 0)
		return -1;
	length = vpn_client_route_lease_format(record, line, sizeof(line));
	if (length < 0)
		return -1;

	fp = openvpn_config_file_open(
		path, staged_path, sizeof(staged_path), &directory_fd);
	if (!fp)
		return -1;
	if (fwrite(line, 1, (size_t)length, fp) != (size_t)length) {
		saved_errno = errno ? errno : EIO;
		(void)openvpn_config_file_discard(
			&fp, staged_path, &directory_fd);
		errno = saved_errno;
		return -1;
	}
	return openvpn_config_file_publish(
		&fp, staged_path, path, S_IRUSR | S_IWUSR, &directory_fd);
}

/* Reject symlinks, non-regular files, hard links and non-private state. */
static inline int
vpn_client_route_lease_file_read(
	const char *path, struct vpn_client_route_lease_record *record,
	int *present)
{
	char line[VPN_CLIENT_ROUTE_LEASE_LINE_SIZE];
	struct stat st;
	size_t used = 0;
	ssize_t amount;
	int fd, saved_errno;

	if (!path || !record || !present) {
		errno = EINVAL;
		return -1;
	}
	*present = 0;
	if (vpn_client_route_lease_file_directory_ready(path) != 0)
		return -1;

	fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
	if (fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (fstat(fd, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!vpn_client_route_lease_file_stat_valid(&st)) {
		saved_errno = errno ? errno : EPERM;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}

	while (used < (size_t)st.st_size) {
		amount = read(fd, line + used, (size_t)st.st_size - used);
		if (amount < 0 && errno == EINTR)
			continue;
		if (amount <= 0) {
			saved_errno = amount == 0 ? EIO : (errno ? errno : EIO);
			(void)close(fd);
			errno = saved_errno;
			return -1;
		}
		used += (size_t)amount;
	}
	do {
		amount = read(fd, line + used, 1);
	} while (amount < 0 && errno == EINTR);
	if (amount != 0) {
		saved_errno = amount > 0 ? EOVERFLOW : (errno ? errno : EIO);
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) != 0)
		return -1;
	if (vpn_client_route_lease_parse(line, used, record) != 0)
		return -1;
	*present = 1;
	return 0;
}

/* Only unlink a state file after revalidating its inode and canonical record. */
static inline int
vpn_client_route_lease_file_remove(const char *path)
{
	struct vpn_client_route_lease_record record;
	struct stat st;
	int present = 0, fd, saved_errno;

	if (vpn_client_route_lease_file_read(path, &record, &present) != 0)
		return -1;
	if (!present)
		return 0;
	fd = open(path, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!vpn_client_route_lease_file_stat_valid(&st)) {
		saved_errno = errno ? errno : EPERM;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) != 0)
		return -1;
	if (unlink(path) != 0 && errno != ENOENT)
		return -1;
	return config_file_sync_parent(path);
}

#endif /* PADAVAN_VPN_CLIENT_ROUTE_LEASE_FILE_H */
