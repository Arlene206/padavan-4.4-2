#ifndef LPRNG_CHECKPC_MKDIR_POLICY_H
#define LPRNG_CHECKPC_MKDIR_POLICY_H

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>

typedef int (*lprng_checkpc_stat_function)(const char *, struct stat *);
typedef int (*lprng_checkpc_mkdir_function)(const char *, mode_t);

/*
 * Create a missing directory and its parents. Existing directories (including
 * directory symlinks, as accepted by the historical stat()-based check) are
 * successful. Do not treat permission, type, or other stat failures as an
 * indication that a path component is absent.
 */
static int
lprng_checkpc_mkdir_path_with(char *path,
			      lprng_checkpc_stat_function stat_fn,
			      lprng_checkpc_mkdir_function mkdir_fn)
{
	struct stat status;
	char *slash;
	int saved_errno;

	if (!path || !path[0] || !stat_fn || !mkdir_fn) {
		errno = EINVAL;
		return -1;
	}

	if (stat_fn(path, &status) == 0) {
		if (S_ISDIR(status.st_mode))
			return 0;
		errno = ENOTDIR;
		return -1;
	}
	if (errno != ENOENT)
		return -1;

	/* Build parents first, but never recurse past the filesystem root. */
	slash = strrchr(path, '/');
	if (slash && slash != path) {
		*slash = '\0';
		if (lprng_checkpc_mkdir_path_with(path, stat_fn, mkdir_fn) < 0) {
			saved_errno = errno;
			*slash = '/';
			errno = saved_errno;
			return -1;
		}
		*slash = '/';
	}

	if (mkdir_fn(path, 0755) == 0)
		return 0;

	saved_errno = errno;
	if (saved_errno != EEXIST) {
		errno = saved_errno > 0 ? saved_errno : EIO;
		return -1;
	}

	/* Another creator may have won the race; accept only a real directory. */
	if (stat_fn(path, &status) < 0)
		return -1;
	if (!S_ISDIR(status.st_mode)) {
		errno = ENOTDIR;
		return -1;
	}
	return 0;
}

static int
lprng_checkpc_mkdir_path(char *path)
{
	return lprng_checkpc_mkdir_path_with(path, stat, mkdir);
}

#endif /* LPRNG_CHECKPC_MKDIR_POLICY_H */
