#ifndef PADAVAN_OPENVPN_CONFIG_FILE_H
#define PADAVAN_OPENVPN_CONFIG_FILE_H

#include "config_file_sync.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef OPENVPN_CONFIG_FILE_MKSTEMP
#define OPENVPN_CONFIG_FILE_MKSTEMP(path) mkstemp(path)
#endif

/* Keep a staged configuration private and its parent directory pinned. */
static inline FILE *
openvpn_config_file_open(const char *path, char *staged_path,
                         size_t staged_path_size, int *directory_fd)
{
	char target_name[PATH_MAX];
	int parent_fd = -1;
	int fd = -1;
	int path_len;
	int saved_errno;
	FILE *fp;
	struct stat st;

	if (!path || !path[0] || !staged_path || staged_path_size == 0 ||
	    !directory_fd) {
		errno = EINVAL;
		return NULL;
	}
	staged_path[0] = '\0';
	*directory_fd = -1;

	parent_fd = config_file_open_parent_dir(
		path, target_name, sizeof(target_name));
	if (parent_fd < 0)
		return NULL;

	/*
	 * /proc/self/fd pins mkstemp() to the verified directory. The basename
	 * is later installed with renameat() against the same directory fd.
	 */
	path_len = snprintf(staged_path, staged_path_size,
			    "/proc/self/fd/%d/%s.tmp.XXXXXX",
			    parent_fd, target_name);
	if (path_len < 0 || (size_t)path_len >= staged_path_size) {
		staged_path[0] = '\0';
		errno = ENAMETOOLONG;
		goto failed;
	}

	fd = OPENVPN_CONFIG_FILE_MKSTEMP(staged_path);
	if (fd < 0) {
		/* Only a successful allocation creates a stage we may unlink. */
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
	fd = -1;
	*directory_fd = parent_fd;
	return fp;

failed:
	saved_errno = errno ? errno : EIO;
	if (fd >= 0)
		(void)close(fd);
	if (staged_path[0])
		(void)unlink(staged_path);
	if (parent_fd >= 0)
		(void)close(parent_fd);
	errno = saved_errno;
	return NULL;
}

/* Remove an uncommitted stage and release the pinned parent descriptor. */
static inline int
openvpn_config_file_discard(FILE **stream, const char *staged_path,
                            int *directory_fd)
{
	const char *staged_name = NULL;
	int status = 0;
	int saved_errno = 0;

	if (staged_path && staged_path[0]) {
		staged_name = strrchr(staged_path, '/');
		if (staged_name && staged_name[1])
			++staged_name;
		else
			staged_name = NULL;
	}

	if (stream && *stream) {
		if (fclose(*stream) != 0) {
			status = -1;
			saved_errno = errno ? errno : EIO;
		}
		*stream = NULL;
	}

	if (directory_fd && *directory_fd >= 0) {
		if (staged_name &&
		    unlinkat(*directory_fd, staged_name, 0) != 0 &&
		    errno != ENOENT && status == 0) {
			status = -1;
			saved_errno = errno ? errno : EIO;
		}
		if (close(*directory_fd) != 0 && status == 0) {
			status = -1;
			saved_errno = errno ? errno : EIO;
		}
		*directory_fd = -1;
	}
	if (status != 0)
		errno = saved_errno;
	return status;
}

/* Publish only into the directory pinned when the stage was created. */
static inline int
openvpn_config_file_publish_ex(FILE **stream, const char *staged_path,
                               const char *path, mode_t mode,
                               int *directory_fd, int *published)
{
	const char *staged_name;
	const char *target_name;
	const char *slash;
	int fd;
	int sync_result;
	int saved_errno;
	FILE *fp;

	if (published)
		*published = 0;
	if (!stream || !*stream || !staged_path || !staged_path[0] ||
	    !path || !path[0] || !directory_fd || *directory_fd < 0) {
		errno = EINVAL;
		return -1;
	}

	slash = strrchr(staged_path, '/');
	if (!slash || !slash[1]) {
		errno = EINVAL;
		return -1;
	}
	staged_name = slash + 1;
	slash = strrchr(path, '/');
	target_name = slash ? slash + 1 : path;
	if (!target_name[0] || strcmp(target_name, ".") == 0 ||
	    strcmp(target_name, "..") == 0) {
		errno = EINVAL;
		return -1;
	}

	fp = *stream;
	if (fflush(fp) != 0)
		goto failed;
	if (ferror(fp)) {
		errno = EIO;
		goto failed;
	}

	fd = fileno(fp);
	if (fd < 0)
		goto failed;
	sync_result = config_file_sync_fd(fd);
	if (sync_result != 0)
		goto failed;

	/* The stage remains owner-only while data is being generated. */
	if (fchmod(fd, mode) != 0)
		goto failed;
	sync_result = config_file_sync_fd(fd);
	if (sync_result != 0)
		goto failed;

	if (fclose(fp) != 0) {
		*stream = NULL;
		if (!errno)
			errno = EIO;
		goto failed;
	}
	*stream = NULL;

	if (renameat(*directory_fd, staged_name,
		     *directory_fd, target_name) != 0)
		goto failed;
	/* The target is visible now; a later directory-sync failure is post-commit. */
	if (published)
		*published = 1;
	if (config_file_sync_fd(*directory_fd) != 0)
		goto failed;
	if (close(*directory_fd) != 0) {
		*directory_fd = -1;
		if (!errno)
			errno = EIO;
		goto failed;
	}
	*directory_fd = -1;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	(void)openvpn_config_file_discard(stream, staged_path, directory_fd);
	errno = saved_errno;
	return -1;
}

static inline int
openvpn_config_file_publish(FILE **stream, const char *staged_path,
                            const char *path, mode_t mode, int *directory_fd)
{
	return openvpn_config_file_publish_ex(
		stream, staged_path, path, mode, directory_fd, NULL);
}

#endif /* PADAVAN_OPENVPN_CONFIG_FILE_H */
