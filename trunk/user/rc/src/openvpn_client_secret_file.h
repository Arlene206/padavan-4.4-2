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

/* Publish credentials only after a private, same-directory staging file is
 * complete. mkstemp creates mode 0600 regardless of the caller's umask. */
static inline int
openvpn_client_secret_publish(const char *path, const char *username,
                              const char *password)
{
	char staged_path[PATH_MAX];
	int fd = -1;
	int saved_errno;
	int path_len;
	FILE *fp = NULL;
	struct stat st;

	if (!path || !path[0] || !username || !password ||
	    strpbrk(username, "\r\n") || strpbrk(password, "\r\n")) {
		errno = EINVAL;
		return -1;
	}

	path_len = snprintf(staged_path, sizeof(staged_path), "%s.tmp.XXXXXX", path);
	if (path_len < 0 || (size_t)path_len >= sizeof(staged_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	fd = mkstemp(staged_path);
	if (fd < 0)
		return -1;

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

	if (rename(staged_path, path) != 0)
		goto failed;
	if (config_file_sync_parent(path) != 0)
		goto failed;

	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	if (fp)
		(void)fclose(fp);
	else if (fd >= 0)
		(void)close(fd);
	if (openvpn_client_secret_unlink_staged(staged_path) != 0)
		saved_errno = errno ? errno : EIO;
	errno = saved_errno;
	return -1;
}

#endif /* PADAVAN_OPENVPN_CLIENT_SECRET_FILE_H */
