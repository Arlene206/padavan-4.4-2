#ifndef BB_ARCHIVE_SAFE_EXTRACT_PATH_H
#define BB_ARCHIVE_SAFE_EXTRACT_PATH_H

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Archive member names are relative to the extraction directory. Reject an
 * absolute path, a parent component, or any existing unsafe parent component.
 * lstat() detects symlink parents before the extractor can unlink/open a child
 * through them. For directory entries, check the final component too: tar's
 * metadata updates must not follow an existing symlink at the entry itself.
 *
 * Missing components are allowed because tar can create them as archive
 * members arrive. Each later member is checked again before filesystem writes.
 */
static int
bb_archive_path_has_unsafe_component(const char *path, int check_leaf)
{
	char *copy;
	char *component;
	char *cursor;
	struct stat st;

	if (!path || !path[0] || path[0] == '/')
		return 1;

	copy = malloc(strlen(path) + 1);
	if (!copy)
		return 1;
	strcpy(copy, path);

	component = copy;
	for (cursor = copy; ; ++cursor) {
		char delimiter;

		if (*cursor != '/' && *cursor != '\0')
			continue;

		delimiter = *cursor;
		*cursor = '\0';

		if (strcmp(component, "..") == 0) {
			free(copy);
			return 1;
		}

		if ((delimiter == '/' || check_leaf) && component[0] != '\0') {
			if (lstat(copy, &st) == 0) {
				if (!S_ISDIR(st.st_mode)) {
					free(copy);
					return 1;
				}
			} else if (errno != ENOENT) {
				free(copy);
				return 1;
			}
		}

		if (delimiter == '\0')
			break;

		*cursor = delimiter;
		component = cursor + 1;
	}

	free(copy);
	return 0;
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


/*
 * ARCHIVE_O_TRUNC is used by tar --overwrite. Unlinking a leaf is safe for
 * both symlinks and hardlinks; opening it with O_TRUNC is not, because that
 * follows symlinks and truncates the shared inode of a hardlink. Recreate
 * with O_EXCL so a racing replacement cannot redirect the archive write.
 */
static int
bb_archive_unlink_old_entry(const char *path)
{
	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	if (unlink(path) == 0 || errno == ENOENT)
		return 0;
	return -1;
}

#endif /* BB_ARCHIVE_SAFE_EXTRACT_PATH_H */
