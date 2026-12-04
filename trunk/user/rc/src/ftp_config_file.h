#ifndef PADAVAN_FTP_CONFIG_FILE_H
#define PADAVAN_FTP_CONFIG_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "config_file_sync.h"
#include "rc_io_retry_policy.h"

#ifndef FTP_CONFIG_FILE_OPEN_DIRECTORY
#define FTP_CONFIG_FILE_OPEN_DIRECTORY rc_io_system_open
#endif

#ifndef FTP_CONFIG_FILE_UNLINK
#define FTP_CONFIG_FILE_UNLINK unlink
#endif

typedef int (*ftp_config_file_unlink_fn)(const char *path);

/* Preserve the stage pathname when unlink fails so the owner can retry. */
static int
ftp_config_file_remove_with(char *staged_path,
                             ftp_config_file_unlink_fn unlink_fn)
{
	unsigned int interruptions = 0;
	int saved_errno;

	if (!staged_path || !unlink_fn) {
		errno = EINVAL;
		return -1;
	}
	if (!staged_path[0])
		return 0;

	for (;;) {
		errno = 0;
		if (unlink_fn(staged_path) == 0) {
			staged_path[0] = '\0';
			return 0;
		}
		saved_errno = errno;
		if (saved_errno == ENOENT) {
			staged_path[0] = '\0';
			return 0;
		}
		if (saved_errno != EINTR ||
		    interruptions >= CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES) {
			errno = saved_errno ? saved_errno : EIO;
			return -1;
		}
		++interruptions;
	}
}

static int
ftp_config_file_remove(char *staged_path)
{
	return ftp_config_file_remove_with(staged_path, FTP_CONFIG_FILE_UNLINK);
}

/*
 * Build generated FTP configuration beside its destination. Keeping the
 * temporary file in the same directory makes the final rename atomic.
 */
static int ftp_config_file_sync_fd(int fd);
static int ftp_config_file_sync_parent(const char *target_path);

static int
ftp_config_file_open(const char *target_path, char *staged_path,
                     size_t staged_path_size, FILE **stream)
{
	int fd;
	int path_len;
	int saved_errno;

	if (!target_path || !*target_path || !staged_path ||
	    staged_path_size == 0 || !stream) {
		errno = EINVAL;
		return -1;
	}
	*stream = NULL;
	staged_path[0] = '\0';

	path_len = snprintf(staged_path, staged_path_size, "%s.XXXXXX",
			    target_path);
	if (path_len < 0) {
		staged_path[0] = '\0';
		errno = EINVAL;
		return -1;
	}
	if ((size_t)path_len >= staged_path_size) {
		staged_path[0] = '\0';
		errno = ENAMETOOLONG;
		return -1;
	}

	fd = mkstemp(staged_path);
	if (fd < 0) {
		saved_errno = errno;
		staged_path[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	if (fchmod(fd, 0644) != 0)
		goto failed;

	*stream = fdopen(fd, "w");
	if (!*stream)
		goto failed;

	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	close(fd);
	(void)ftp_config_file_remove(staged_path);
	errno = saved_errno;
	return -1;
}

/*
 * Do not replace a working configuration until all buffered output and the
 * close operation have succeeded. On every failure, discard the staged file.
 */
static int
ftp_config_file_publish(FILE **stream, char *staged_path,
                        const char *target_path)
{
	FILE *fp;
	int saved_errno;

	if (!stream || !*stream || !staged_path || !*staged_path ||
	    !target_path || !*target_path) {
		errno = EINVAL;
		return -1;
	}

	fp = *stream;
	*stream = NULL;

	errno = 0;
	if (ferror(fp) || fflush(fp) != 0) {
		saved_errno = errno ? errno : EIO;
		fclose(fp);
		(void)ftp_config_file_remove(staged_path);
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	if (ftp_config_file_sync_fd(fileno(fp)) != 0) {
		saved_errno = errno ? errno : EIO;
		fclose(fp);
		(void)ftp_config_file_remove(staged_path);
		errno = saved_errno;
		return -1;
	}

	if (fclose(fp) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)ftp_config_file_remove(staged_path);
		errno = saved_errno;
		return -1;
	}

	if (rename(staged_path, target_path) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)ftp_config_file_remove(staged_path);
		errno = saved_errno;
		return -1;
	}

	staged_path[0] = '\0';

	/*
	 * rename() already made the complete candidate visible. If the parent
	 * sync fails, report failure so callers keep the daemon stopped; do not
	 * claim that the new configuration will survive a power loss.
	 */
	if (ftp_config_file_sync_parent(target_path) != 0)
		return -1;

	return 0;
}

/* Retry interrupted durability barriers without weakening the commit point. */
static int
ftp_config_file_sync_fd(int fd)
{
	return config_file_sync_fd(fd);
}

/* Persist the directory entry installed by rename(), not just file contents. */
static int
ftp_config_file_sync_parent(const char *target_path)
{
	char parent_path[PATH_MAX];
	const char *slash;
	size_t parent_length;
	int directory_fd;
	int status, saved_errno;

	if (!target_path || !*target_path) {
		errno = EINVAL;
		return -1;
	}

	slash = strrchr(target_path, '/');
	if (!slash) {
		parent_path[0] = '.';
		parent_path[1] = '\0';
	} else if (slash == target_path) {
		parent_path[0] = '/';
		parent_path[1] = '\0';
	} else {
		parent_length = (size_t)(slash - target_path);
		if (parent_length >= sizeof(parent_path)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		memcpy(parent_path, target_path, parent_length);
		parent_path[parent_length] = '\0';
	}

	directory_fd = rc_io_open_with_retry(parent_path,
					     O_RDONLY | O_DIRECTORY | O_NOFOLLOW,
					     FTP_CONFIG_FILE_OPEN_DIRECTORY, NULL);
	if (directory_fd < 0)
		return -1;

	status = ftp_config_file_sync_fd(directory_fd);
	saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
	if (close(directory_fd) != 0 && status == 0) {
		status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (status != 0) {
		errno = saved_errno;
		return -1;
	}

	return 0;
}

#endif /* PADAVAN_FTP_CONFIG_FILE_H */
