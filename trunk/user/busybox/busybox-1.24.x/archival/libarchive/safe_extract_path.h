#ifndef BB_ARCHIVE_SAFE_EXTRACT_PATH_H
#define BB_ARCHIVE_SAFE_EXTRACT_PATH_H

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Open and pin the parent directory of an archive member relative to the
 * extraction root. Every component is opened separately with O_NOFOLLOW, so
 * replacing a checked directory with a symlink between validation and the
 * eventual write cannot redirect the operation outside the pinned tree.
 *
 * Missing parent directories may be created only when the caller requested
 * ARCHIVE_CREATE_LEADING_DIRS. mkdirat() is followed by a fresh no-follow
 * openat(), which also catches a competing symlink replacement.
 *
 * The caller owns both returned values: close(*parent_fd) and free(*leaf).
 */
static int
bb_archive_open_parent_dir(const char *path, int create_missing,
			   int *parent_fd, char **leaf_name)
{
	char *copy;
	char *slash;
	char *leaf;
	char *parent_path;
	char *cursor;
	char *component;
	char delimiter;
	size_t length;
	int dir_fd = -1;
	int next_fd = -1;
	int saved_errno;

	if (!parent_fd || !leaf_name || !path || !path[0] || path[0] == '/') {
		errno = EINVAL;
		return -1;
	}
	*parent_fd = -1;
	*leaf_name = NULL;

	copy = malloc(strlen(path) + 1);
	if (!copy)
		return -1;
	strcpy(copy, path);

	length = strlen(copy);
	while (length > 0 && copy[length - 1] == '/')
		copy[--length] = '\0';
	if (length == 0) {
		errno = EINVAL;
		goto fail;
	}

	slash = strrchr(copy, '/');
	if (slash) {
		*slash = '\0';
		leaf = slash + 1;
		parent_path = copy[0] ? copy : ".";
	} else {
		leaf = copy;
		parent_path = ".";
	}
	if (!leaf[0] || strcmp(leaf, ".") == 0 || strcmp(leaf, "..") == 0) {
		errno = EINVAL;
		goto fail;
	}

	*leaf_name = malloc(strlen(leaf) + 1);
	if (!*leaf_name)
		goto fail;
	strcpy(*leaf_name, leaf);

	dir_fd = open(".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
	if (dir_fd < 0)
		goto fail;

	/* A member without a slash is relative to the already-open root. */
	if (strcmp(parent_path, ".") != 0) {
		cursor = parent_path;
		while (*cursor) {
			component = cursor;
			while (*cursor && *cursor != '/')
				cursor++;
			delimiter = *cursor;
			*cursor = '\0';

			if (component[0] && strcmp(component, ".") != 0) {
				if (strcmp(component, "..") == 0) {
					errno = EINVAL;
					goto fail;
				}

				next_fd = openat(dir_fd, component,
						 O_RDONLY | O_DIRECTORY |
						 O_NOFOLLOW | O_CLOEXEC);
				if (next_fd < 0 && errno == ENOENT && create_missing) {
					if (mkdirat(dir_fd, component, 0777) == 0 ||
					    errno == EEXIST) {
						next_fd = openat(dir_fd, component,
								 O_RDONLY | O_DIRECTORY |
								 O_NOFOLLOW | O_CLOEXEC);
					}
				}
				if (next_fd < 0)
					goto fail;

				close(dir_fd);
				dir_fd = next_fd;
				next_fd = -1;
			}

			if (delimiter == '\0')
				break;
			*cursor++ = delimiter;
		}
	}

	free(copy);
	*parent_fd = dir_fd;
	return 0;

fail:
	saved_errno = errno;
	if (next_fd >= 0)
		close(next_fd);
	if (dir_fd >= 0)
		close(dir_fd);
	if (*leaf_name) {
		free(*leaf_name);
		*leaf_name = NULL;
	}
	free(copy);
	errno = saved_errno;
	return -1;
}


/*
 * Remove only the directory entry relative to an already pinned parent.
 * unlinkat() cannot follow a symlink substituted for a parent component.
 */
static int
bb_archive_unlink_old_entry_at(int parent_fd, const char *leaf_name)
{
	if (parent_fd < 0 || !leaf_name || !leaf_name[0]) {
		errno = EINVAL;
		return -1;
	}
	if (unlinkat(parent_fd, leaf_name, 0) == 0 || errno == ENOENT)
		return 0;
	return -1;
}


/*
 * A directory header for "." (or repeated "./" components) names the
 * extraction root itself, not a child. It must not be allowed to replace the
 * caller's ownership or permissions while extracting an untrusted archive.
 */
static int
bb_archive_path_is_current_directory(const char *path)
{
	int saw_dot = 0;

	if (!path || !path[0])
		return 0;
	while (*path) {
		if (*path == '/') {
			path++;
			continue;
		}
		if (path[0] != '.' || (path[1] != '/' && path[1] != '\0'))
			return 0;
		saw_dot = 1;
		path++;
	}
	return saw_dot;
}


/* A symlink target must be non-NULL and contain at least one byte. */
static int
bb_archive_symlink_target_is_valid(const char *target)
{
	return target != NULL && target[0] != '\0';
}

#endif /* BB_ARCHIVE_SAFE_EXTRACT_PATH_H */
