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

#ifndef FTP_CONFIG_FILE_UNLINKAT
#define FTP_CONFIG_FILE_UNLINKAT unlinkat
#endif

typedef int (*ftp_config_file_unlinkat_fn)(int directory_fd,
                                           const char *name, int flags);

/*
 * Keep the parent directory descriptor for the complete staging/publication
 * lifetime. Re-resolving an absolute pathname after staging could let a
 * replaced parent symlink redirect rename() away from the directory where
 * the private file was created.
 */
struct ftp_config_file_stage {
	int directory_fd;
	char target_name[PATH_MAX];
	char stage_name[64];
};

/* Retry interrupted durability barriers without weakening the commit point. */
static int
ftp_config_file_sync_fd(int fd)
{
	return config_file_sync_fd(fd);
}

/* Preserve the stage name and directory descriptor when unlink fails. */
static int
ftp_config_file_remove_with(struct ftp_config_file_stage *stage,
                            ftp_config_file_unlinkat_fn unlinkat_fn)
{
	unsigned int interruptions = 0;
	int saved_errno = 0;

	if (!stage || !unlinkat_fn) {
		errno = EINVAL;
		return -1;
	}
	if (stage->directory_fd < 0) {
		if (stage->stage_name[0]) {
			errno = EINVAL;
			return -1;
		}
		return 0;
	}
	if (stage->stage_name[0]) {
		for (;;) {
			errno = 0;
			if (unlinkat_fn(stage->directory_fd, stage->stage_name, 0) == 0 ||
			    errno == ENOENT) {
				stage->stage_name[0] = '\0';
				break;
			}
			saved_errno = errno;
			if (saved_errno != EINTR ||
			    interruptions >= CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES) {
				errno = saved_errno ? saved_errno : EIO;
				return -1;
			}
			++interruptions;
		}
	}
	if (close(stage->directory_fd) != 0) {
		saved_errno = errno ? errno : EIO;
		stage->directory_fd = -1;
		errno = saved_errno;
		return -1;
	}
	stage->directory_fd = -1;
	return 0;
}

static int
ftp_config_file_remove(struct ftp_config_file_stage *stage)
{
	return ftp_config_file_remove_with(stage, FTP_CONFIG_FILE_UNLINKAT);
}

/*
 * Resolve and pin every parent component without following symlinks, then
 * create the exclusive stage relative to that descriptor.
 */
static int
ftp_config_file_open(const char *target_path,
                     struct ftp_config_file_stage *stage, FILE **stream)
{
	int fd;
	int saved_errno;

	if (!target_path || !target_path[0] || !stage || !stream) {
		errno = EINVAL;
		return -1;
	}
	memset(stage, 0, sizeof(*stage));
	stage->directory_fd = -1;
	*stream = NULL;

	stage->directory_fd = config_file_open_parent_dir(
		target_path, stage->target_name, sizeof(stage->target_name));
	if (stage->directory_fd < 0)
		return -1;

	fd = config_file_create_staged_at(stage->directory_fd,
					  stage->stage_name,
					  sizeof(stage->stage_name));
	if (fd < 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(stage->directory_fd);
		stage->directory_fd = -1;
		errno = saved_errno;
		return -1;
	}
	if (fchmod(fd, 0644) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}

	*stream = fdopen(fd, "w");
	if (!*stream) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

/*
 * Do not replace a working configuration until buffered output and file data
 * are durable. Rename relative to the pinned directory, then sync that same
 * directory descriptor instead of resolving the path again.
 */
static int
ftp_config_file_publish(FILE **stream, struct ftp_config_file_stage *stage)
{
	FILE *fp;
	int saved_errno;
	int status = 0;

	if (!stream || !*stream || !stage || stage->directory_fd < 0 ||
	    !stage->stage_name[0] || !stage->target_name[0]) {
		errno = EINVAL;
		return -1;
	}

	fp = *stream;
	*stream = NULL;

	errno = 0;
	if (ferror(fp) || fflush(fp) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)fclose(fp);
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}

	errno = 0;
	if (ftp_config_file_sync_fd(fileno(fp)) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)fclose(fp);
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}

	if (fclose(fp) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}

	if (renameat(stage->directory_fd, stage->stage_name,
		     stage->directory_fd, stage->target_name) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)ftp_config_file_remove(stage);
		errno = saved_errno;
		return -1;
	}
	stage->stage_name[0] = '\0';

	/* The rename is visible, but is not durable until the pinned parent syncs. */
	if (ftp_config_file_sync_fd(stage->directory_fd) != 0)
		status = errno ? errno : EIO;
	if (close(stage->directory_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	stage->directory_fd = -1;
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

/* Retain a standalone parent-sync check for callers and path-safety tests. */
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
