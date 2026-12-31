#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int race_injected;

static void inject_destination(const char *path, int result, int saved_errno)
{
	const char *target;
	static const char contents[] = "raced destination\n";
	size_t offset = 0;
	int fd;

	if (result == 0 || saved_errno != ENOENT || race_injected)
		return;
	target = getenv("MV_NOCLOBBER_RACE_TARGET");
	if (target == NULL || strcmp(path, target) != 0)
		return;

	fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0)
		return;
	race_injected = 1;
	while (offset < sizeof(contents) - 1) {
		ssize_t written = write(fd, contents + offset,
					sizeof(contents) - 1 - offset);
		if (written <= 0)
			break;
		offset += (size_t)written;
	}
	(void)close(fd);
}

int lstat(const char *path, struct stat *buffer)
{
	static int (*real_lstat)(const char *, struct stat *);
	int result;
	int saved_errno;

	if (real_lstat == NULL)
		real_lstat = (int (*)(const char *, struct stat *))dlsym(RTLD_NEXT, "lstat");
	if (real_lstat == NULL) {
		errno = ENOSYS;
		return -1;
	}
	result = real_lstat(path, buffer);
	saved_errno = errno;
	inject_destination(path, result, saved_errno);
	errno = saved_errno;
	return result;
}

int lstat64(const char *path, struct stat64 *buffer)
{
	static int (*real_lstat64)(const char *, struct stat64 *);
	int result;
	int saved_errno;

	if (real_lstat64 == NULL)
		real_lstat64 = (int (*)(const char *, struct stat64 *))dlsym(RTLD_NEXT, "lstat64");
	if (real_lstat64 == NULL) {
		errno = ENOSYS;
		return -1;
	}
	result = real_lstat64(path, buffer);
	saved_errno = errno;
	inject_destination(path, result, saved_errno);
	errno = saved_errno;
	return result;
}
