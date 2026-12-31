#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "httpd_dnsmasq_lease_file_policy.h"

static void
join_path(char *dst, size_t capacity, const char *dir, const char *name)
{
	int length = snprintf(dst, capacity, "%s/%s", dir, name);
	assert(length > 0 && (size_t)length < capacity);
}

static void
expect_rejected(const char *path, int expected_errno)
{
	int fd;

	errno = 0;
	fd = httpd_open_regular_file_nofollow(path);
	assert(fd == -1);
	assert(errno == expected_errno);
}

static void
expect_stream_rejected(const char *path, int expected_errno)
{
	FILE *fp;

	errno = 0;
	fp = httpd_open_regular_file_stream(path);
	assert(fp == NULL);
	assert(errno == expected_errno);
}

int
main(void)
{
	char template[] = "/tmp/httpd-lease-policy-XXXXXX";
	char regular[256], link_path[256], fifo_path[256], dir_path[256];
	char missing_path[256], content[32];
	char *directory;
	int fd, flags;
	FILE *fp;
	ssize_t count;

	directory = mkdtemp(template);
	assert(directory != NULL);
	join_path(regular, sizeof(regular), directory, "leases");
	join_path(link_path, sizeof(link_path), directory, "leases-link");
	join_path(fifo_path, sizeof(fifo_path), directory, "leases-fifo");
	join_path(dir_path, sizeof(dir_path), directory, "leases-dir");
	join_path(missing_path, sizeof(missing_path), directory, "missing");

	fd = open(regular, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "lease-row\n", 10) == 10);
	assert(close(fd) == 0);

	/* Regular files remain readable, blocking-normal and close-on-exec. */
	fd = httpd_open_regular_file_nofollow(regular);
	assert(fd >= 0);
	flags = fcntl(fd, F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC));
	flags = fcntl(fd, F_GETFL);
	assert(flags >= 0 && !(flags & O_NONBLOCK));
	count = read(fd, content, sizeof(content));
	assert(count == 10 && memcmp(content, "lease-row\n", 10) == 0);
	assert(close(fd) == 0);

	/* The shared stream adapter preserves regular-file reads. */
	fp = httpd_open_regular_file_stream(regular);
	assert(fp != NULL);
	assert(fgets(content, sizeof(content), fp) != NULL);
	assert(strcmp(content, "lease-row\n") == 0);
	assert(fclose(fp) == 0);

	assert(symlink(regular, link_path) == 0);
	expect_rejected(link_path, ELOOP);
	expect_stream_rejected(link_path, ELOOP);
	assert(mkfifo(fifo_path, 0600) == 0);
	expect_rejected(fifo_path, EINVAL);
	expect_stream_rejected(fifo_path, EINVAL);
	assert(mkdir(dir_path, 0700) == 0);
	expect_rejected(dir_path, EINVAL);
	expect_stream_rejected(dir_path, EINVAL);
	expect_rejected(missing_path, ENOENT);
	expect_stream_rejected(missing_path, ENOENT);
	expect_rejected("", EINVAL);
	expect_stream_rejected("", EINVAL);
	expect_rejected(NULL, EINVAL);
	expect_stream_rejected(NULL, EINVAL);

	assert(unlink(regular) == 0);
	assert(unlink(link_path) == 0);
	assert(unlink(fifo_path) == 0);
	assert(rmdir(dir_path) == 0);
	assert(rmdir(directory) == 0);

	puts("HTTPD shared lease fd/stream opens reject symlinks, FIFOs, directories and invalid paths: PASS");
	return 0;
}
