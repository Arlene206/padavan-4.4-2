#ifndef PADAVAN_STORAGE_MEDIA_LINK_POLICY_H
#define PADAVAN_STORAGE_MEDIA_LINK_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Restrict the privileged publisher to fixed in-tree storage compatibility links. */
static inline int
storage_media_link_pair_status(const char *dest_dir, const char *link_path)
{
	if (!dest_dir || !link_path)
		return EINVAL;
	if ((strcmp(dest_dir, "transmission") == 0 &&
	     strcmp(link_path, "/mnt/transmission") == 0) ||
	    (strcmp(dest_dir, "aria") == 0 &&
	     strcmp(link_path, "/mnt/aria") == 0) ||
	    (strcmp(dest_dir, ".dms") == 0 &&
	     strcmp(link_path, "/mnt/minidlna") == 0) ||
	    (strcmp(dest_dir, ".itunes") == 0 &&
	     strcmp(link_path, "/mnt/firefly") == 0))
		return 0;
	return EINVAL;
}

static inline int
storage_media_link_parent_status(int stat_status, int stat_error,
                                 int is_directory, int is_symlink,
                                 unsigned long owner, unsigned long mode)
{
	if (stat_status != 0)
		return stat_error > 0 ? stat_error : EIO;
	if (!is_directory || is_symlink || owner != 0 || (mode & 0022UL) != 0)
		return EPERM;
	return 0;
}

static inline int
storage_media_link_destination_status(int lstat_status, int saved_error,
                                       int is_symlink)
{
	if (lstat_status == 0)
		return is_symlink ? 0 : EEXIST;
	if (saved_error == ENOENT)
		return 0;
	return saved_error > 0 ? saved_error : EIO;
}

/* User-writable removable volumes must not redirect a root daemon through
 * a symlinked database/config directory. */
static inline int
storage_media_link_target_status(int lstat_status, int saved_error,
                                 int is_directory, int is_symlink)
{
	if (lstat_status != 0)
		return saved_error > 0 ? saved_error : EIO;
	if (is_symlink)
		return EPERM;
	if (!is_directory)
		return ENOTDIR;
	return 0;
}


/*
 * Validate a single directory entry name before using descriptor-relative
 * storage-link operations. These helpers never resolve a caller-supplied
 * parent pathname after the directory descriptor is opened.
 */
static inline int
storage_media_link_leaf_name_status(const char *name)
{
	if (!name || !name[0] || strchr(name, '/') ||
	    strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
		return EINVAL;
	return 0;
}

static inline int
storage_media_link_destination_at_status(int directory_fd,
                                         const char *link_name)
{
	struct stat link_info;
	int saved_error;

	if (directory_fd < 0 ||
	    storage_media_link_leaf_name_status(link_name) != 0)
		return EINVAL;

	if (fstatat(directory_fd, link_name, &link_info,
		    AT_SYMLINK_NOFOLLOW) == 0)
		return S_ISLNK(link_info.st_mode) ? 0 : EEXIST;

	saved_error = errno;
	if (saved_error == ENOENT)
		return 0;
	return saved_error > 0 ? saved_error : EIO;
}

/*
 * Revalidate the staged symlink inode and destination through the pinned
 * parent descriptor immediately before the atomic renameat().
 */
static inline int
storage_media_link_publish_staged_at(int directory_fd,
                                     const char *staged_name,
                                     const char *link_name,
                                     const struct stat *expected_stage)
{
	struct stat staged_info;
	int status;

	if (directory_fd < 0 ||
	    storage_media_link_leaf_name_status(staged_name) != 0 ||
	    storage_media_link_leaf_name_status(link_name) != 0)
		return EINVAL;

	if (fstatat(directory_fd, staged_name, &staged_info,
		    AT_SYMLINK_NOFOLLOW) != 0)
		return errno > 0 ? errno : EIO;
	if (!S_ISLNK(staged_info.st_mode))
		return EIO;
	if (expected_stage != NULL &&
	    (staged_info.st_dev != expected_stage->st_dev ||
	     staged_info.st_ino != expected_stage->st_ino))
		return EIO;

	status = storage_media_link_destination_at_status(directory_fd,
						   link_name);
	if (status != 0)
		return status;

	if (renameat(directory_fd, staged_name,
		     directory_fd, link_name) != 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

/*
 * Rollback is pinned to the same directory and removes only the staged
 * symlink inode created by this invocation.
 */
static inline int
storage_media_link_remove_staged_at(int directory_fd,
                                    const char *staged_name,
                                    const struct stat *expected_stage)
{
	struct stat staged_info;
	unsigned int interruptions = 0;
	int saved_error;

	if (directory_fd < 0 ||
	    storage_media_link_leaf_name_status(staged_name) != 0 ||
	    expected_stage == NULL)
		return EINVAL;

	if (fstatat(directory_fd, staged_name, &staged_info,
		    AT_SYMLINK_NOFOLLOW) != 0) {
		saved_error = errno;
		return saved_error == ENOENT ? 0 :
			(saved_error > 0 ? saved_error : EIO);
	}
	if (!S_ISLNK(staged_info.st_mode) ||
	    staged_info.st_dev != expected_stage->st_dev ||
	    staged_info.st_ino != expected_stage->st_ino)
		return EIO;

	for (;;) {
		errno = 0;
		if (unlinkat(directory_fd, staged_name, 0) == 0 ||
		    errno == ENOENT)
			return 0;
		saved_error = errno > 0 ? errno : EIO;
		if (saved_error != EINTR || interruptions >= 4U)
			return saved_error;
		++interruptions;
	}
}


/*
 * Open a fixed child directory beneath an already-open mount directory.
 * O_NOFOLLOW plus the returned descriptor pins the selected inode; callers
 * must not return to the removable-volume pathname for privileged I/O.
 */
static inline int
storage_media_link_open_target_directory_at(int mount_directory_fd,
                                             const char *target_name,
                                             int create_if_missing,
                                             int *target_directory_fd)
{
	struct stat target_info;
	int opened_fd;

	if (mount_directory_fd < 0 || !target_directory_fd ||
	    (create_if_missing != 0 && create_if_missing != 1) ||
	    storage_media_link_leaf_name_status(target_name) != 0)
		return EINVAL;
	*target_directory_fd = -1;

	opened_fd = openat(mount_directory_fd, target_name,
			   O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	if (opened_fd < 0 && errno == ENOENT) {
		if (!create_if_missing)
			return ENOENT;
		if (mkdirat(mount_directory_fd, target_name, 0777) != 0 &&
		    errno != EEXIST)
			return errno > 0 ? errno : EIO;
		opened_fd = openat(mount_directory_fd, target_name,
				   O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	}
	if (opened_fd < 0)
		return errno > 0 ? errno : EIO;

	if (fstat(opened_fd, &target_info) != 0) {
		int saved_error = errno;
		close(opened_fd);
		return saved_error > 0 ? saved_error : EIO;
	}
	if (!S_ISDIR(target_info.st_mode)) {
		close(opened_fd);
		return ENOTDIR;
	}

	*target_directory_fd = opened_fd;
	return 0;
}

/*
 * Verify that a directory entry still names the inode held by the caller's
 * descriptor. A removable-volume user may rename the name after openat().
 */
static inline int
storage_media_link_target_directory_matches_at(int mount_directory_fd,
                                                const char *target_name,
                                                int target_directory_fd)
{
	struct stat pinned_info;
	struct stat named_info;

	if (mount_directory_fd < 0 || target_directory_fd < 0 ||
	    storage_media_link_leaf_name_status(target_name) != 0)
		return EINVAL;
	if (fstat(target_directory_fd, &pinned_info) != 0)
		return errno > 0 ? errno : EIO;
	if (fstatat(mount_directory_fd, target_name, &named_info,
		    AT_SYMLINK_NOFOLLOW) != 0)
		return errno > 0 ? errno : EIO;
	if (S_ISLNK(named_info.st_mode) || !S_ISDIR(named_info.st_mode))
		return EPERM;
	if (pinned_info.st_dev != named_info.st_dev ||
	    pinned_info.st_ino != named_info.st_ino)
		return EIO;
	return 0;
}

#endif /* PADAVAN_STORAGE_MEDIA_LINK_POLICY_H */
