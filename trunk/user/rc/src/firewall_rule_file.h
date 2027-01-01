#ifndef PADAVAN_FIREWALL_RULE_FILE_H
#define PADAVAN_FIREWALL_RULE_FILE_H
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "rc_io_retry_policy.h"

#ifndef FIREWALL_RULE_FILE_UNLINK
#define FIREWALL_RULE_FILE_UNLINK unlink
#endif
#ifndef FIREWALL_RULE_FILE_MKSTEMP
#define FIREWALL_RULE_FILE_MKSTEMP mkstemp
#endif
#ifndef FIREWALL_RULE_FILE_FCHMOD
#define FIREWALL_RULE_FILE_FCHMOD fchmod
#endif

typedef int (*firewall_rule_file_mkstemp_fn)(char *);
typedef int (*firewall_rule_file_fchmod_fn)(int, mode_t);
typedef int (*firewall_rule_file_unlink_fn)(const char *);

/*
 * mkstemp changes its XXXXXX template only after a successful create. Reset
 * the caller's template before every bounded EINTR retry and on final failure.
 */
static int
firewall_rule_file_create_fd_with_retry(
    char *path, firewall_rule_file_mkstemp_fn create_fn)
{
    char original[512];
    size_t path_length;
    unsigned int interruptions = 0;

    if (!path || !path[0] || !create_fn) {
        errno = EINVAL;
        return -1;
    }
    path_length = strlen(path);
    if (path_length >= sizeof(original)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(original, path, path_length + 1);

    for (;;) {
        int fd, saved_errno;

        memcpy(path, original, path_length + 1);
        errno = 0;
        fd = create_fn(path);
        if (fd >= 0)
            return fd;

        saved_errno = errno ? errno : EIO;
        if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
            memcpy(path, original, path_length + 1);
            errno = saved_errno;
            return -1;
        }
    }
}

static int
firewall_rule_file_fchmod_with_retry(int fd, mode_t mode,
                                     firewall_rule_file_fchmod_fn fchmod_fn)
{
    unsigned int interruptions = 0;

    if (fd < 0 || !fchmod_fn) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int status, saved_errno;

        errno = 0;
        status = fchmod_fn(fd, mode);
        if (status == 0)
            return 0;
        saved_errno = errno ? errno : EIO;
        if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
            errno = saved_errno;
            return -1;
        }
    }
}

/* Keep the owned pathname when unlink fails so the transaction can retry. */
static int
firewall_rule_file_remove_with(char *path,
                               firewall_rule_file_unlink_fn unlink_fn)
{
	unsigned int interruptions = 0;

	if (!path || !unlink_fn) {
		errno = EINVAL;
		return -1;
	}
	if (!path[0])
		return 0;

	for (;;) {
		int status, saved_errno;

		errno = 0;
		status = unlink_fn(path);
		if (status == 0) {
			path[0] = '\0';
			return 0;
		}
		saved_errno = errno ? errno : EIO;
		if (saved_errno == ENOENT) {
			path[0] = '\0';
			return 0;
		}
		if (rc_io_retry_on_eintr(saved_errno, &interruptions))
			continue;
		errno = saved_errno;
		return -1;
	}
}
static int
firewall_rule_file_remove(char *path)
{
	return firewall_rule_file_remove_with(path, FIREWALL_RULE_FILE_UNLINK);
}

/* Atomically claim a private /tmp rule file; never follow a pre-existing path. */
static FILE *
firewall_rule_file_open(char *path)
{
	int fd;
	FILE *fp;
	if (!path || !*path) {
		errno = EINVAL;
		return NULL;
	}
	fd = firewall_rule_file_create_fd_with_retry(
		path, FIREWALL_RULE_FILE_MKSTEMP);
	if (fd < 0) {
		path[0] = '\0';
		return NULL;
	}
	if (firewall_rule_file_fchmod_with_retry(
            fd, S_IRUSR | S_IWUSR, FIREWALL_RULE_FILE_FCHMOD) != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		(void)firewall_rule_file_remove(path);
		errno = saved_errno;
		return NULL;
	}
	fp = fdopen(fd, "w");
	if (!fp) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		(void)firewall_rule_file_remove(path);
		errno = saved_errno;
		return NULL;
	}
	return fp;
}

/* A rule set must be fully flushed and closed before it is applied. */
static int
firewall_rule_file_finish(FILE *fp, char *path)
{
	int failed = 0;
	int saved_errno = 0;

	if (!fp) {
		if (path && path[0])
			(void)firewall_rule_file_remove(path);
		errno = EINVAL;
		return -1;
	}
	if (fflush(fp) != 0) {
		failed = 1;
		saved_errno = errno;
	}
	if (ferror(fp)) {
		failed = 1;
		if (!saved_errno)
			saved_errno = errno ? errno : EIO;
	}
	if (fclose(fp) != 0) {
		if (!saved_errno)
			saved_errno = errno;
		failed = 1;
	}
	if (failed) {
		if (path && path[0])
			(void)firewall_rule_file_remove(path);
		errno = saved_errno ? saved_errno : EIO;
		return -1;
	}
	return 0;
}
#endif /* PADAVAN_FIREWALL_RULE_FILE_H */
