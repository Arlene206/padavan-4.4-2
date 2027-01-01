#ifndef XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H
#define XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config_file_sync.h"

#define XUPNPD_CONFIG_DIRECTORY_SYNC_MAX_DEPTH 64U

#define XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES 8U

#ifndef XUPNPD_CONFIG_DIRECTORY_OPENAT
#define XUPNPD_CONFIG_DIRECTORY_OPENAT(directory_fd, path, flags) \
	openat((directory_fd), (path), (flags))
#endif
#ifndef XUPNPD_CONFIG_DIRECTORY_FSTATAT
#define XUPNPD_CONFIG_DIRECTORY_FSTATAT(directory_fd, path, st, flags) \
	fstatat((directory_fd), (path), (st), (flags))
#endif
#ifndef XUPNPD_CONFIG_DIRECTORY_FSTAT
#define XUPNPD_CONFIG_DIRECTORY_FSTAT(fd, st) fstat((fd), (st))
#endif
#ifndef XUPNPD_CONFIG_DIRECTORY_READDIR
#define XUPNPD_CONFIG_DIRECTORY_READDIR(directory) readdir((directory))
#endif

/* These tree-walk probes have no side effects; retry only bounded EINTR. */
static inline int
xupnpd_config_directory_openat_with_retry(int directory_fd,
                                          const char *path, int flags)
{
	unsigned int interruptions = 0;

	for (;;) {
		int fd = XUPNPD_CONFIG_DIRECTORY_OPENAT(directory_fd, path, flags);

		if (fd >= 0 || errno != EINTR ||
		    interruptions >= XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES)
			return fd;
		++interruptions;
	}
}

static inline int
xupnpd_config_directory_fstatat_with_retry(int directory_fd,
                                           const char *path,
                                           struct stat *st, int flags)
{
	unsigned int interruptions = 0;

	for (;;) {
		int status = XUPNPD_CONFIG_DIRECTORY_FSTATAT(
			directory_fd, path, st, flags);

		if (status == 0 || errno != EINTR ||
		    interruptions >= XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES)
			return status;
		++interruptions;
	}
}

static inline int
xupnpd_config_directory_fstat_with_retry(int fd, struct stat *st)
{
	unsigned int interruptions = 0;

	for (;;) {
		int status = XUPNPD_CONFIG_DIRECTORY_FSTAT(fd, st);

		if (status == 0 || errno != EINTR ||
		    interruptions >= XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES)
			return status;
		++interruptions;
	}
}

static inline struct dirent *
xupnpd_config_directory_readdir_with_retry(DIR *directory)
{
	unsigned int interruptions = 0;

	for (;;) {
		struct dirent *entry;

		errno = 0;
		entry = XUPNPD_CONFIG_DIRECTORY_READDIR(directory);
		if (entry || errno != EINTR ||
		    interruptions >= XUPNPD_CONFIG_DIRECTORY_MAX_EINTR_RETRIES)
			return entry;
		++interruptions;
	}
}

struct xupnpd_config_directory_copy_ops {
	int (*create_stage)(void *context, const char *destination,
			    char *stage_path, size_t stage_path_size);
	int (*copy_into_stage)(void *context, const char *source,
			       const char *stage_path);
	int (*prepare_stage)(void *context, const char *source,
			     const char *stage_path);
	int (*validate_stage)(void *context, const char *stage_path);
	int (*sync_stage)(void *context, const char *stage_path);
	int (*publish_stage)(void *context, char *stage_path,
			     const char *destination);
	int (*discard_stage)(void *context, const char *stage_path);
};

/*
 * Flush every regular file and directory entry in a copied tree before its
 * name is atomically published. Symlinks are not followed; their directory
 * entries become durable when the containing directory is synced.
 */
static inline int
xupnpd_config_directory_sync_fd(int directory_fd, unsigned int depth)
{
	DIR *directory;
	struct dirent *entry;
	int scan_fd;

	if (depth > XUPNPD_CONFIG_DIRECTORY_SYNC_MAX_DEPTH) {
		errno = ELOOP;
		return -1;
	}
	scan_fd = xupnpd_config_directory_openat_with_retry(directory_fd, ".",
			 O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (scan_fd < 0)
		return -1;
	directory = fdopendir(scan_fd);
	if (!directory) {
		int saved_errno = errno ? errno : EIO;
		(void)close(scan_fd);
		errno = saved_errno;
		return -1;
	}

	for (;;) {
		struct stat path_stat, opened_stat;
		int entry_fd, status, saved_errno;

		entry = xupnpd_config_directory_readdir_with_retry(directory);
		if (!entry) {
			if (errno != 0)
				goto failed;
			break;
		}
		if (strcmp(entry->d_name, ".") == 0 ||
		    strcmp(entry->d_name, "..") == 0)
			continue;
		if (xupnpd_config_directory_fstatat_with_retry(dirfd(directory), entry->d_name, &path_stat,
			    AT_SYMLINK_NOFOLLOW) != 0)
			goto failed;

		/* Preserve symlinks without ever traversing their targets. */
		if (S_ISLNK(path_stat.st_mode))
			continue;
		if (S_ISDIR(path_stat.st_mode)) {
			if (depth >= XUPNPD_CONFIG_DIRECTORY_SYNC_MAX_DEPTH) {
				errno = ELOOP;
				goto failed;
			}
			entry_fd = xupnpd_config_directory_openat_with_retry(dirfd(directory), entry->d_name,
					 O_RDONLY | O_DIRECTORY | O_NOFOLLOW |
					 O_CLOEXEC);
			if (entry_fd < 0)
				goto failed;
			if (xupnpd_config_directory_fstat_with_retry(entry_fd, &opened_stat) != 0) {
				saved_errno = errno ? errno : EIO;
				(void)close(entry_fd);
				errno = saved_errno;
				goto failed;
			}
			if (!S_ISDIR(opened_stat.st_mode) ||
			    opened_stat.st_dev != path_stat.st_dev ||
			    opened_stat.st_ino != path_stat.st_ino) {
				(void)close(entry_fd);
				errno = EAGAIN;
				goto failed;
			}
			status = xupnpd_config_directory_sync_fd(entry_fd,
								 depth + 1U);
			saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
			if (close(entry_fd) != 0 && status == 0) {
				status = -1;
				saved_errno = errno ? errno : EIO;
			}
			if (status != 0) {
				errno = saved_errno;
				goto failed;
			}
			continue;
		}
		if (!S_ISREG(path_stat.st_mode)) {
			errno = EINVAL;
			goto failed;
		}
		entry_fd = xupnpd_config_directory_openat_with_retry(dirfd(directory), entry->d_name,
				 O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
		if (entry_fd < 0)
			goto failed;
		if (xupnpd_config_directory_fstat_with_retry(entry_fd, &opened_stat) != 0) {
			saved_errno = errno ? errno : EIO;
			(void)close(entry_fd);
			errno = saved_errno;
			goto failed;
		}
		if (!S_ISREG(opened_stat.st_mode) ||
		    opened_stat.st_dev != path_stat.st_dev ||
		    opened_stat.st_ino != path_stat.st_ino) {
			(void)close(entry_fd);
			errno = EAGAIN;
			goto failed;
		}
		status = config_file_sync_fd(entry_fd);
		saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
		if (close(entry_fd) != 0 && status == 0) {
			status = -1;
			saved_errno = errno ? errno : EIO;
		}
		if (status != 0) {
			errno = saved_errno;
			goto failed;
		}
	}

	if (closedir(directory) != 0)
		return -1;
	return config_file_sync_fd(directory_fd);

failed:
	{
		int saved_errno = errno ? errno : EIO;
		(void)closedir(directory);
		errno = saved_errno;
	}
	return -1;
}

/*
 * Pin every parent path component without following symlinks, then traverse
 * the staging directory by descriptor. Files are synced before directories,
 * and each directory is synced after all of its children.
 */
static inline int
xupnpd_config_directory_sync_tree(const char *directory_path)
{
	char directory_name[PATH_MAX];
	int parent_fd, directory_fd, status, saved_errno;

	parent_fd = config_file_open_parent_dir(
		directory_path, directory_name, sizeof(directory_name));
	if (parent_fd < 0)
		return -1;
	directory_fd = xupnpd_config_directory_openat_with_retry(parent_fd, directory_name,
			     O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (directory_fd < 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(parent_fd);
		errno = saved_errno;
		return -1;
	}
	status = xupnpd_config_directory_sync_fd(directory_fd, 0U);
	saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
	if (close(directory_fd) != 0 && status == 0) {
		status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (close(parent_fd) != 0 && status == 0) {
		status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (status != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

/*
 * A copied tree is not publishable until every file and nested directory has
 * been flushed. The publish callback clears stage_path immediately after
 * rename, so a later parent-fsync failure preserves the visible tree.
 * Primary failure is returned even when staging cleanup also fails.
 */
static inline int
xupnpd_config_directory_copy_publish_with_ops(
	const char *source, const char *destination,
	const struct xupnpd_config_directory_copy_ops *ops, void *context,
	char *stage_path, size_t stage_path_size, int *cleanup_status_out)
{
	int status, cleanup_status = 0;

	if (cleanup_status_out)
		*cleanup_status_out = 0;
	if (!source || !source[0] || !destination || !destination[0] ||
	    !ops || !ops->create_stage || !ops->copy_into_stage ||
	    !ops->prepare_stage || !ops->validate_stage || !ops->sync_stage ||
	    !ops->publish_stage || !ops->discard_stage ||
	    !stage_path || stage_path_size == 0) {
		errno = EINVAL;
		return EINVAL;
	}

	stage_path[0] = '\0';
	status = ops->create_stage(context, destination,
				   stage_path, stage_path_size);
	if (status == 0 && stage_path[0] == '\0')
		status = EIO;
	if (status == 0)
		status = ops->copy_into_stage(context, source, stage_path);
	if (status == 0)
		status = ops->prepare_stage(context, source, stage_path);
	if (status == 0)
		status = ops->validate_stage(context, stage_path);
	if (status == 0)
		status = ops->sync_stage(context, stage_path);
	if (status == 0)
		status = ops->publish_stage(context, stage_path, destination);
	if (status == 0)
		return 0;

	if (status < 0)
		status = EIO;
	if (stage_path[0] != '\0') {
		cleanup_status = ops->discard_stage(context, stage_path);
		if (cleanup_status < 0)
			cleanup_status = EIO;
	}
	if (cleanup_status_out)
		*cleanup_status_out = cleanup_status;
	errno = status;
	return status;
}

#endif /* XUPNPD_CONFIG_DIRECTORY_COPY_POLICY_H */
