#ifndef LPRNG_CHECKREAD_OPEN_POLICY_H
#define LPRNG_CHECKREAD_OPEN_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Checkread accepts regular files only. Open nonblocking initially so a
 * substituted FIFO cannot stall the privileged LPD process before fstat().
 */
static int
lprng_checkread_open_nonblocking(const char *path)
{
	if (!path) {
		errno = EINVAL;
		return -1;
	}

	return open(path, O_RDONLY | O_NOCTTY | O_NONBLOCK, 0);
}

/* Restore the historical blocking-read behavior after Checkread() validates
 * that the opened descriptor refers to a regular file.
 */
static int
lprng_checkread_restore_blocking(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);

	if (flags < 0)
		return -1;
	if (!(flags & O_NONBLOCK))
		return 0;

	return fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
}

/*
 * Capture F_GETFL failures before Checkwrite() logging and descriptor cleanup
 * can replace errno. On success, leave the caller's saved error untouched.
 */
static int
lprng_checkwrite_get_flags(int fd, int *flags, int *saved_errno)
{
	int result;

	if (!flags || !saved_errno) {
		errno = EINVAL;
		return -1;
	}

	result = fcntl(fd, F_GETFL, 0);
	if (result < 0) {
		*saved_errno = errno;
		return -1;
	}

	*flags = result;
	return 0;
}

/*
 * Checkwrite() creates spool lock/hold files as a privileged writer. Refuse
 * a final-component symlink for every O_CREAT open, while preserving legacy
 * symlink behavior for existing printer/device/log paths that are not created.
 */
static int
lprng_checkwrite_apply_create_flags(int flags)
{
	if (flags & O_CREAT)
		flags |= O_NOFOLLOW;
	return flags;
}

/* Checkwrite() logs and dereferences both required arguments. */
/* Do not dup a descriptor on an already-failing path: dup() may overwrite saved errno. */
static int
lprng_checkwrite_should_duplicate_fd_zero(int fd, int status)
{
	return fd == STDIN_FILENO && status >= 0;
}

static int
lprng_checkwrite_validate_args(const char *path, const struct stat *statb)
{
	if (!path || !statb) {
		errno = EINVAL;
		return -1;
	}
	return 0;
}

/*
 * Checkwrite rejects directory targets after fstat(). Report a deterministic
 * error instead of returning a stale errno captured after a successful open.
 * On non-directory targets, preserve the caller's saved error.
 */
static int
lprng_checkwrite_reject_directory(mode_t mode, int *saved_errno)
{
	if (!saved_errno) {
		errno = EINVAL;
		return -1;
	}
	if (S_ISDIR(mode)) {
		*saved_errno = EISDIR;
		return -1;
	}
	return 0;
}

#endif /* LPRNG_CHECKREAD_OPEN_POLICY_H */
