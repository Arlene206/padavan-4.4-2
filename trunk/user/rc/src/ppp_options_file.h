#ifndef PADAVAN_PPP_OPTIONS_FILE_H
#define PADAVAN_PPP_OPTIONS_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define PPP_OPTIONS_FILE_MAX_UNLINK_EINTR_RETRIES 8U
#ifndef PPP_OPTIONS_FILE_UNLINK
#define PPP_OPTIONS_FILE_UNLINK unlink
#endif

typedef int (*ppp_options_file_unlink_fn)(const char *);

static inline int
ppp_options_file_remove_with(const char *path,
                             ppp_options_file_unlink_fn unlink_fn)
{
	unsigned int interruptions = 0;
	int saved_errno;

	if (!path || !unlink_fn) {
		errno = EINVAL;
		return -1;
	}
	if (!path[0])
		return 0;

	for (;;) {
		if (unlink_fn(path) == 0 || errno == ENOENT)
			return 0;
		saved_errno = errno ? errno : EIO;
		if (saved_errno != EINTR ||
		    interruptions >= PPP_OPTIONS_FILE_MAX_UNLINK_EINTR_RETRIES) {
			errno = saved_errno;
			return -1;
		}
		++interruptions;
	}
}

static inline int
ppp_options_file_remove(const char *path)
{
	return ppp_options_file_remove_with(path, PPP_OPTIONS_FILE_UNLINK);
}

/*
 * Close an options stream after a primary validation/write failure. Report a
 * secondary close error separately and keep the original errno for the caller.
 */
static inline int
ppp_options_file_abort_close(FILE **stream, int primary_errno,
                             int *close_errno_out)
{
	FILE *fp;
	int status, close_errno = 0;

	if (close_errno_out)
		*close_errno_out = 0;
	if (!stream) {
		if (close_errno_out)
			*close_errno_out = EINVAL;
		errno = primary_errno > 0 ? primary_errno : EIO;
		return -1;
	}
	if (!*stream) {
		errno = primary_errno > 0 ? primary_errno : EIO;
		return 0;
	}

	fp = *stream;
	*stream = NULL;
	status = fclose(fp);
	if (status != 0)
		close_errno = errno > 0 ? errno : EIO;
	if (close_errno_out)
		*close_errno_out = close_errno;
	errno = primary_errno > 0 ? primary_errno : EIO;
	return status;
}

/* The directory must never be a symlink, a non-directory or writable by
 * another uid. Repair permissive mode on a root-owned directory in /tmp. */
static inline int
ppp_options_directory_ready(const char *directory)
{
	struct stat st;
	mode_t safe_mode;

	if (!directory || !directory[0]) {
		errno = EINVAL;
		return -1;
	}
	if (mkdir(directory, 0700) != 0 && errno != EEXIST)
		return -1;
	if (lstat(directory, &st) != 0)
		return -1;
	if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid()) {
		errno = EPERM;
		return -1;
	}

	if (st.st_mode & (S_IWGRP | S_IWOTH)) {
		safe_mode = (st.st_mode & 0777) | S_IRWXU;
		safe_mode &= ~(S_IWGRP | S_IWOTH);
		if (chmod(directory, safe_mode) != 0)
			return -1;
		if (lstat(directory, &st) != 0)
			return -1;
		if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
		    (st.st_mode & (S_IWGRP | S_IWOTH))) {
			errno = EPERM;
			return -1;
		}
	}

	return 0;
}

/* Tighten/validate an old file before opening it for truncation. */
static inline int
ppp_options_path_ready(const char *path)
{
	struct stat st;

	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	if (lstat(path, &st) != 0)
		return errno == ENOENT ? 0 : -1;
	if (!S_ISREG(st.st_mode)) {
		errno = EINVAL;
		return -1;
	}
	if (st.st_uid != geteuid()) {
		errno = EPERM;
		return -1;
	}
	if (st.st_nlink != 1) {
		errno = EMLINK;
		return -1;
	}
	/* Protect leftovers from an interrupted older, post-hoc chmod workflow. */
	if ((st.st_mode & 0777) != (S_IRUSR | S_IWUSR)) {
		if (chmod(path, S_IRUSR | S_IWUSR) != 0)
			return -1;
	}

	return 0;
}

/* Make credential files private before truncation or writing any secret. */
static inline FILE *
ppp_options_file_open(const char *path)
{
	int fd, saved_errno;
	FILE *fp;
	struct stat st;
	const mode_t private_mode = S_IRUSR | S_IWUSR;

	if (ppp_options_path_ready(path) != 0)
		return NULL;

	fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK, private_mode);
	if (fd < 0)
		return NULL;

	if (fstat(fd, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return NULL;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		saved_errno = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM : EMLINK);
		close(fd);
		errno = saved_errno;
		return NULL;
	}
	if (fchmod(fd, private_mode) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return NULL;
	}
	if (ftruncate(fd, 0) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return NULL;
	}

	fp = fdopen(fd, "w");
	if (!fp) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return NULL;
	}

	return fp;
}

static inline int
ppp_options_file_finish(FILE *fp, const char *path)
{
	int failed = 0, saved_errno = 0;

	if (!fp) {
		errno = EINVAL;
		return -1;
	}
	if (fflush(fp) != 0) {
		failed = 1;
		saved_errno = errno ? errno : EIO;
	}
	if (ferror(fp) && !failed) {
		failed = 1;
		saved_errno = errno ? errno : EIO;
	}
	if (fclose(fp) != 0) {
		if (!saved_errno)
			saved_errno = errno ? errno : EIO;
		failed = 1;
	}
	if (failed) {
		int failure_errno = saved_errno ? saved_errno : EIO;

		if (path && path[0])
			(void)ppp_options_file_remove(path);
		errno = failure_errno;
		return -1;
	}

	return 0;
}


/* Keep PPP callbacks pinned to the in-image RC dispatcher. */
static inline int
ppp_options_symlink_ready(const char *path, const char *target)
{
	struct stat st;
	char actual[256];
	ssize_t length;
	size_t target_length;

	if (!path || !path[0] || !target || !target[0]) {
		errno = EINVAL;
		return -1;
	}
	target_length = strlen(target);
	if (target_length >= sizeof(actual)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	if (lstat(path, &st) != 0) {
		if (errno != ENOENT)
			return -1;
		if (symlink(target, path) == 0)
			return 0;
		if (errno != EEXIST)
			return -1;
		if (lstat(path, &st) != 0)
			return -1;
	}
	if (!S_ISLNK(st.st_mode)) {
		errno = EPERM;
		return -1;
	}
	length = readlink(path, actual, sizeof(actual));
	if (length < 0)
		return -1;
	if ((size_t)length != target_length ||
	    memcmp(actual, target, target_length) != 0) {
		errno = EPERM;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_PPP_OPTIONS_FILE_H */
