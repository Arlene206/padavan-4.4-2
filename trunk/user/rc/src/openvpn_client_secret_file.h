#ifndef PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H
#define PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H

#include "config_file_sync.h"

#include <errno.h>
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

/* Publish credentials in a pinned, no-follow parent directory. */
static inline int
openvpn_client_secret_publish(const char *path, const char *username,
                              const char *password,
                              struct openvpn_client_secret_cleanup *cleanup)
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

	fd = mkstemp(staged_path);
	if (fd < 0)
		goto failed;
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

#endif /* PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H */
