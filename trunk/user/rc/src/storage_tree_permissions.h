#ifndef PADAVAN_STORAGE_TREE_PERMISSIONS_H
#define PADAVAN_STORAGE_TREE_PERMISSIONS_H
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#define STORAGE_TREE_PERMISSIONS_MAX_DEPTH 128U
struct storage_tree_permissions_options {
	uid_t owner;
	mode_t mode;
	mode_t directory_mode;
	mode_t file_mode;
	int set_owner;
	int set_mode;
	int set_directory_mode;
	int set_file_mode;
};
#ifdef STORAGE_TREE_PERMISSIONS_TEST
extern void storage_tree_permissions_test_before_open(int parent_fd, const char *name);
#define STORAGE_TREE_PERMISSIONS_BEFORE_OPEN(fd, name) storage_tree_permissions_test_before_open((fd), (name))
#else
#define STORAGE_TREE_PERMISSIONS_BEFORE_OPEN(fd, name) ((void)0)
#endif
static int
storage_tree_permissions_apply_metadata(int fd, const struct storage_tree_permissions_options *options, int is_directory)
{
	if (options->set_owner && fchown(fd, options->owner, (gid_t)-1) != 0)
		return -1;
	if (options->set_mode && fchmod(fd, options->mode) != 0)
		return -1;
	if (is_directory && options->set_directory_mode &&
	    fchmod(fd, options->directory_mode) != 0)
		return -1;
	if (!is_directory && options->set_file_mode &&
	    fchmod(fd, options->file_mode) != 0)
		return -1;
	return 0;
}
static int
storage_tree_permissions_walk(int directory_fd, dev_t root_device, const struct storage_tree_permissions_options *options, int reject_unsafe, int require_other_writable, unsigned int depth)
{
	DIR *directory;
	struct dirent *entry;
	int scan_fd;
	int result = 0;
	int saved_errno = 0;
	if (depth >= STORAGE_TREE_PERMISSIONS_MAX_DEPTH) {
		errno = ELOOP;
		return -1;
	}
	/* Give fdopendir an independent directory offset; dup() shares the
	 * caller's open-file description and would make a second scan skip
	 * entries already consumed by the first one. */
	scan_fd = openat(directory_fd, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (scan_fd < 0)
		return -1;
	directory = fdopendir(scan_fd);
	if (!directory) {
		saved_errno = errno;
		close(scan_fd);
		errno = saved_errno;
		return -1;
	}
	for (;;) {
		struct stat before;
		struct stat opened;
		int child_fd;
		int flags;
		int is_directory;
		errno = 0;
		entry = readdir(directory);
		if (!entry) {
			if (errno != 0) {
				result = -1;
				saved_errno = errno;
			}
			break;
		}
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
			continue;
		if (fstatat(directory_fd, entry->d_name, &before, AT_SYMLINK_NOFOLLOW) != 0) {
			if (errno == ENOENT && !reject_unsafe)
				continue;
			result = -1;
			saved_errno = errno == ENOENT ? ESTALE : errno;
			break;
		}
		if (S_ISLNK(before.st_mode)) {
			if (!reject_unsafe)
				continue;
			result = -1;
			saved_errno = ELOOP;
			break;
		}
		is_directory = S_ISDIR(before.st_mode);
		if (!is_directory && !S_ISREG(before.st_mode)) {
			if (!reject_unsafe)
				continue;
			result = -1;
			saved_errno = EINVAL;
			break;
		}
		if (before.st_dev != root_device) {
			result = -1;
			saved_errno = EXDEV;
			break;
		}
		if (!is_directory && before.st_nlink > 1) {
			if (!reject_unsafe)
				continue;
			result = -1;
			saved_errno = EMLINK;
			break;
		}
		STORAGE_TREE_PERMISSIONS_BEFORE_OPEN(directory_fd, entry->d_name);
		flags = O_RDONLY | O_NOFOLLOW;
		if (is_directory)
			flags |= O_DIRECTORY;
		else
			flags |= O_NONBLOCK;
		child_fd = openat(directory_fd, entry->d_name, flags);
		if (child_fd < 0) {
			if (errno == ENOENT && !reject_unsafe)
				continue;
			result = -1;
			saved_errno = errno == ENOENT ? ESTALE : errno;
			break;
		}
		if (fstat(child_fd, &opened) != 0) {
			saved_errno = errno;
			close(child_fd);
			result = -1;
			break;
		}
		if (opened.st_dev != root_device) {
			saved_errno = EXDEV;
			close(child_fd);
			result = -1;
			break;
		}
		if (opened.st_dev != before.st_dev ||
		    opened.st_ino != before.st_ino ||
		    (opened.st_mode & S_IFMT) != (before.st_mode & S_IFMT) ||
		    (is_directory && !S_ISDIR(opened.st_mode)) ||
		    (!is_directory && !S_ISREG(opened.st_mode))) {
			/* fstat succeeded, so errno may still contain an unrelated
			 * earlier value. Report the descriptor/name race explicitly. */
			saved_errno = ESTALE;
			close(child_fd);
			result = -1;
			break;
		}
		if (!is_directory && opened.st_nlink > 1) {
			saved_errno = reject_unsafe ? EMLINK : ESTALE;
			close(child_fd);
			result = -1;
			break;
		}

		if (require_other_writable &&
		    ((is_directory &&
		      (opened.st_mode & (S_IWOTH | S_IXOTH)) != (S_IWOTH | S_IXOTH)) ||
		     (!is_directory && (opened.st_mode & S_IWOTH) == 0))) {
			saved_errno = EACCES;
			close(child_fd);
			result = -1;
			break;
		}
		if ((!reject_unsafe && storage_tree_permissions_apply_metadata(child_fd, options, is_directory) != 0) ||
		    (is_directory && storage_tree_permissions_walk(child_fd, root_device, options, reject_unsafe, require_other_writable, depth + 1U) != 0)) {
			saved_errno = errno ? errno : EIO;
			close(child_fd);
			result = -1;
			break;
		}
		if (close(child_fd) != 0) {
			result = -1;
			saved_errno = errno;
			break;
		}
	}
	if (closedir(directory) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}
static int
storage_tree_permissions_validate(int root_fd)
{
	struct stat root_status;
	int pinned_fd;
	int result;
	int saved_errno;

	if (root_fd < 0) {
		errno = EINVAL;
		return -1;
	}
	pinned_fd = dup(root_fd);
	if (pinned_fd < 0)
		return -1;
	if (fstat(pinned_fd, &root_status) != 0) {
		saved_errno = errno;
		close(pinned_fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISDIR(root_status.st_mode)) {
		close(pinned_fd);
		errno = ENOTDIR;
		return -1;
	}
	result = storage_tree_permissions_walk(pinned_fd, root_status.st_dev,
					       NULL, 1, 0, 0U);
	saved_errno = result == 0 ? 0 : (errno ? errno : EIO);
	if (close(pinned_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}

static inline int
storage_tree_permissions_validate_other_writable(int root_fd)
{
	struct stat root_status;
	int pinned_fd;
	int result;
	int saved_errno;

	if (root_fd < 0) {
		errno = EINVAL;
		return -1;
	}
	pinned_fd = dup(root_fd);
	if (pinned_fd < 0)
		return -1;
	if (fstat(pinned_fd, &root_status) != 0) {
		saved_errno = errno;
		close(pinned_fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISDIR(root_status.st_mode)) {
		close(pinned_fd);
		errno = ENOTDIR;
		return -1;
	}
	if ((root_status.st_mode & (S_IWOTH | S_IXOTH)) != (S_IWOTH | S_IXOTH)) {
		close(pinned_fd);
		errno = EACCES;
		return -1;
	}
	result = storage_tree_permissions_walk(pinned_fd, root_status.st_dev,
					       NULL, 1, 1, 0U);
	saved_errno = result == 0 ? 0 : (errno ? errno : EIO);
	if (close(pinned_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}

static int
storage_tree_permissions_apply(int root_fd, const struct storage_tree_permissions_options *options)
{
	struct stat root_status;
	int pinned_fd;
	int result;
	int saved_errno;
	if (root_fd < 0 || !options || (!options->set_owner && !options->set_mode &&
	   !options->set_directory_mode && !options->set_file_mode)) {
		errno = EINVAL;
		return -1;
	}
	pinned_fd = dup(root_fd);
	if (pinned_fd < 0)
		return -1;
	if (fstat(pinned_fd, &root_status) != 0 || !S_ISDIR(root_status.st_mode)) {
		saved_errno = errno ? errno : ENOTDIR;
		close(pinned_fd);
		errno = saved_errno;
		return -1;
	}
	if (storage_tree_permissions_apply_metadata(pinned_fd, options, 1) != 0) {
		saved_errno = errno;
		close(pinned_fd);
		errno = saved_errno;
		return -1;
	}
	result = storage_tree_permissions_walk(pinned_fd, root_status.st_dev, options, 0, 0, 0U);
	saved_errno = errno;
	if (close(pinned_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}
#endif
