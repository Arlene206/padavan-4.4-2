#ifndef PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H
#define PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H

#include "config_file_sync.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#ifndef OPENVPN_CLIENT_SECRET_UNLINK
#define OPENVPN_CLIENT_SECRET_UNLINK(path) unlink(path)
#endif
#ifndef OPENVPN_CLIENT_SECRET_MKSTEMP
#define OPENVPN_CLIENT_SECRET_MKSTEMP(path) mkstemp(path)
#endif
#define OPENVPN_CLIENT_SECRET_MAX_UNLINK_EINTR_RETRIES 8U

struct openvpn_client_secret_cleanup {
	int directory_fd;
	char staged_path[PATH_MAX];
};

static inline void
openvpn_client_secret_cleanup_init(struct openvpn_client_secret_cleanup *cleanup)
{
	if (!cleanup)
		return;
	cleanup->directory_fd = -1;
	cleanup->staged_path[0] = '\0';
}

static inline int
openvpn_client_secret_unlink_staged(const char *path)
{
	unsigned int interruptions = 0;

	for (;;) {
		if (OPENVPN_CLIENT_SECRET_UNLINK(path) == 0 || errno == ENOENT)
			return 0;
		if (errno != EINTR ||
		    interruptions >= OPENVPN_CLIENT_SECRET_MAX_UNLINK_EINTR_RETRIES)
			return -1;
		interruptions++;
	}
}


static inline int
openvpn_client_secret_cleanup_staged(struct openvpn_client_secret_cleanup *cleanup)
{
	int saved_errno;

	if (!cleanup) {
		errno = EINVAL;
		return -1;
	}
	if (cleanup->directory_fd < 0) {
		if (cleanup->staged_path[0]) {
			errno = EBADF;
			return -1;
		}
		return 0;
	}
	if (cleanup->staged_path[0] &&
	    openvpn_client_secret_unlink_staged(cleanup->staged_path) != 0)
		return -1;
	if (config_file_sync_fd(cleanup->directory_fd) != 0)
		return -1;

	if (close(cleanup->directory_fd) != 0) {
		saved_errno = errno ? errno : EIO;
		cleanup->directory_fd = -1;
		cleanup->staged_path[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	cleanup->directory_fd = -1;
	cleanup->staged_path[0] = '\0';
	return 0;
}


/*
 * A process may exit after bounded cleanup retries, so the stack-owned cleanup
 * descriptor cannot be the only retry path. On the next client lifecycle pass,
 * remove only the exact private mkstemp names created for this secret file.
 */
static inline int
openvpn_client_secret_cleanup_stale(const char *secret_path)
{
	char target_name[PATH_MAX];
	DIR *directory = NULL;
	struct dirent *entry;
	struct stat st;
	size_t target_length, prefix_length, name_length, i;
	int directory_fd = -1, scan_fd = -1;
	int removed = 0, saved_errno = 0;

	directory_fd = config_file_open_parent_dir(
		secret_path, target_name, sizeof(target_name));
	if (directory_fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}

	target_length = strlen(target_name);
	prefix_length = target_length + sizeof(".tmp.") - 1;
	scan_fd = dup(directory_fd);
	if (scan_fd < 0)
		goto failed;
	if (fcntl(scan_fd, F_SETFD, FD_CLOEXEC) != 0)
		goto failed;
	directory = fdopendir(scan_fd);
	if (!directory)
		goto failed;
	scan_fd = -1; /* directory stream owns the duplicated descriptor. */

	for (;;) {
		errno = 0;
		entry = readdir(directory);
		if (!entry) {
			if (errno != 0)
				goto failed;
			break;
		}
		if (strncmp(entry->d_name, target_name, target_length) != 0 ||
		    strncmp(entry->d_name + target_length, ".tmp.", 5) != 0)
			continue;
		name_length = strlen(entry->d_name);
		if (name_length != prefix_length + 6)
			continue;
		for (i = prefix_length; i < name_length; ++i) {
			unsigned char c = (unsigned char)entry->d_name[i];
			if (!((c >= '0' && c <= '9') ||
			      (c >= 'a' && c <= 'z') ||
			      (c >= 'A' && c <= 'Z')))
				break;
		}
		if (i != name_length)
			continue;

		if (fstatat(directory_fd, entry->d_name, &st,
			    AT_SYMLINK_NOFOLLOW) != 0) {
			if (errno == ENOENT)
				continue;
			goto failed;
		}
		if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
		    st.st_nlink != 1 ||
		    (st.st_mode & 07777) != (S_IRUSR | S_IWUSR)) {
			errno = EPERM;
			goto failed;
		}
		if (config_file_unlink_staged_at(directory_fd, entry->d_name) != 0)
			goto failed;
		removed++;
	}

	if (removed && config_file_sync_fd(directory_fd) != 0)
		goto failed;
	if (closedir(directory) != 0) {
		directory = NULL;
		goto failed;
	}
	directory = NULL;
	if (close(directory_fd) != 0) {
		saved_errno = errno ? errno : EIO;
		directory_fd = -1;
		errno = saved_errno;
		return -1;
	}
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	if (removed && directory_fd >= 0)
		(void)config_file_sync_fd(directory_fd);
	if (directory)
		(void)closedir(directory);
	else if (scan_fd >= 0)
		(void)close(scan_fd);
	if (directory_fd >= 0)
		(void)close(directory_fd);
	errno = saved_errno;
	return -1;
}

/* Remove the published credential after the client daemon has stopped. */
static inline int
openvpn_client_secret_remove(const char *secret_path)
{
	char target_name[PATH_MAX];
	int directory_fd;
	int saved_errno;

	directory_fd = config_file_open_parent_dir(
		secret_path, target_name, sizeof(target_name));
	if (directory_fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}

	/* unlinkat removes a symlink itself; it never follows the final component. */
	if (config_file_unlink_staged_at(directory_fd, target_name) != 0)
		goto failed;
	if (config_file_sync_fd(directory_fd) != 0)
		goto failed;
	if (close(directory_fd) != 0) {
		saved_errno = errno ? errno : EIO;
		directory_fd = -1;
		errno = saved_errno;
		return -1;
	}
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(directory_fd);
	errno = saved_errno;
	return -1;
}

/* Publish credentials in a pinned, no-follow parent directory. */
static inline int
openvpn_client_secret_publish_ex(
	const char *path, const char *username, const char *password,
	struct openvpn_client_secret_cleanup *cleanup, int *published)
{
	char staged_path[PATH_MAX];
	char target_name[PATH_MAX];
	const char *staged_name;
	const char *slash;
	int directory_fd = -1;
	int fd = -1;
	int saved_errno;
	int path_len;
	FILE *fp = NULL;
	struct stat st;

	if (published)
		*published = 0;
	if (!cleanup) {
		errno = EINVAL;
		return -1;
	}
	openvpn_client_secret_cleanup_init(cleanup);
	staged_path[0] = '\0';
	if (!path || !path[0] || !username || !password ||
	    strpbrk(username, "\r\n") || strpbrk(password, "\r\n")) {
		errno = EINVAL;
		return -1;
	}

	directory_fd = config_file_open_parent_dir(
		path, target_name, sizeof(target_name));
	if (directory_fd < 0)
		return -1;
	path_len = snprintf(staged_path, sizeof(staged_path),
			    "/proc/self/fd/%d/%s.tmp.XXXXXX",
			    directory_fd, target_name);
	if (path_len < 0 || (size_t)path_len >= sizeof(staged_path)) {
		staged_path[0] = '\0';
		errno = ENAMETOOLONG;
		goto failed;
	}

	fd = OPENVPN_CLIENT_SECRET_MKSTEMP(staged_path);
	if (fd < 0) {
		/* A failed allocator does not transfer ownership of its template. */
		staged_path[0] = '\0';
		goto failed;
	}
	if (fcntl(fd, F_SETFD, FD_CLOEXEC) != 0)
		goto failed;

	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = EPERM;
		goto failed;
	}
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0)
		goto failed;

	fp = fdopen(fd, "w");
	if (!fp)
		goto failed;
	fd = -1; /* fp owns the descriptor from here onward. */

	if (fprintf(fp, "%s\n%s\n", username, password) < 0) {
		if (!errno)
			errno = EIO;
		goto failed;
	}
	if (fflush(fp) != 0 || ferror(fp)) {
		if (!errno)
			errno = EIO;
		goto failed;
	}

	if (config_file_sync_fd(fileno(fp)) != 0)
		goto failed;

	if (fclose(fp) != 0) {
		fp = NULL;
		if (!errno)
			errno = EIO;
		goto failed;
	}
	fp = NULL;

	slash = strrchr(staged_path, '/');
	if (!slash || !slash[1]) {
		errno = EINVAL;
		goto failed;
	}
	staged_name = slash + 1;
	if (renameat(directory_fd, staged_name,
		     directory_fd, target_name) != 0)
		goto failed;
	/* renameat made the credential visible, even if parent fsync fails. */
	if (published)
		*published = 1;
	if (config_file_sync_fd(directory_fd) != 0)
		goto failed;
	if (close(directory_fd) != 0) {
		directory_fd = -1;
		if (!errno)
			errno = EIO;
		goto failed;
	}
	directory_fd = -1;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	if (fp)
		(void)fclose(fp);
	else if (fd >= 0)
		(void)close(fd);
	if (directory_fd >= 0) {
		if (staged_path[0] &&
		    (openvpn_client_secret_unlink_staged(staged_path) != 0 ||
		     config_file_sync_fd(directory_fd) != 0)) {
			cleanup->directory_fd = directory_fd;
			memcpy(cleanup->staged_path, staged_path,
			       strlen(staged_path) + 1);
			directory_fd = -1;
		}
		if (directory_fd >= 0 && close(directory_fd) != 0 && !saved_errno)
			saved_errno = errno ? errno : EIO;
	}
	errno = saved_errno;
	return -1;
}

static inline int
openvpn_client_secret_publish(
	const char *path, const char *username, const char *password,
	struct openvpn_client_secret_cleanup *cleanup)
{
	return openvpn_client_secret_publish_ex(
		path, username, password, cleanup, NULL);
}

#endif /* PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H */
