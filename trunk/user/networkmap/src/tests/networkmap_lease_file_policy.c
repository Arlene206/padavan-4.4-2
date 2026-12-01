#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "networkmap_lease_file_policy.h"

static void
join_path(char *dst, size_t capacity, const char *dir, const char *name)
{
	int length = snprintf(dst, capacity, "%s/%s", dir, name);
	assert(length > 0 && (size_t)length < capacity);
}

static void
expect_rejected(const char *path, int expected_errno)
{
	FILE *fp;

	errno = 0;
	fp = networkmap_open_regular_file_nofollow(path);
	assert(fp == NULL);
	assert(errno == expected_errno);
}

int
main(void)
{
	char template[] = "/tmp/networkmap-lease-policy-XXXXXX";
	char regular[256], link_path[256], fifo_path[256], dir_path[256];
	char missing_path[256], line[64];
	char *directory;
	FILE *fp;
	int fd, flags;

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

	/* A normal file remains readable, blocking-normal and close-on-exec. */
	fp = networkmap_open_regular_file_nofollow(regular);
	assert(fp != NULL);
	fd = fileno(fp);
	assert(fd >= 0);
	flags = fcntl(fd, F_GETFD);
	assert(flags >= 0 && (flags & FD_CLOEXEC));
	flags = fcntl(fd, F_GETFL);
	assert(flags >= 0 && !(flags & O_NONBLOCK));
	assert(fgets(line, sizeof(line), fp) != NULL);
	assert(strcmp(line, "lease-row\n") == 0);
	assert(fclose(fp) == 0);

	/* An overlong row must be drained, not returned as a truncated record. */
	{
		char bounded_line[16];
		FILE *line_fp = tmpfile();

		assert(line_fp != NULL);
		assert(fputs("0123456789abcdef\nnext-row\n", line_fp) >= 0);
		rewind(line_fp);
		assert(networkmap_lease_read_line(line_fp, bounded_line,
						  sizeof(bounded_line)) ==
		       NETWORKMAP_LEASE_LINE_TOO_LONG);
		assert(bounded_line[0] == '\0');
		assert(networkmap_lease_read_line(line_fp, bounded_line,
						  sizeof(bounded_line)) ==
		       NETWORKMAP_LEASE_LINE_OK);
		assert(strcmp(bounded_line, "next-row\n") == 0);
		assert(networkmap_lease_read_line(line_fp, bounded_line,
						  sizeof(bounded_line)) ==
		       NETWORKMAP_LEASE_LINE_EOF);
		assert(fclose(line_fp) == 0);
	}

	/* A final unterminated record is valid only when it fits completely. */
	{
		char bounded_line[16];
		FILE *line_fp = tmpfile();

		assert(line_fp != NULL);
		assert(fputs("123456789012345", line_fp) >= 0);
		rewind(line_fp);
		assert(networkmap_lease_read_line(line_fp, bounded_line,
						  sizeof(bounded_line)) ==
		       NETWORKMAP_LEASE_LINE_OK);
		assert(strcmp(bounded_line, "123456789012345") == 0);
		assert(networkmap_lease_read_line(line_fp, bounded_line,
						  sizeof(bounded_line)) ==
		       NETWORKMAP_LEASE_LINE_EOF);
		assert(fclose(line_fp) == 0);
	}

	errno = 0;
	assert(networkmap_lease_read_line(NULL, line, sizeof(line)) ==
	       NETWORKMAP_LEASE_LINE_IO_ERROR);
	assert(errno == EINVAL);

	assert(symlink(regular, link_path) == 0);
	expect_rejected(link_path, ELOOP);
	assert(mkfifo(fifo_path, 0600) == 0);
	expect_rejected(fifo_path, EINVAL);
	assert(mkdir(dir_path, 0700) == 0);
	expect_rejected(dir_path, EINVAL);
	expect_rejected(missing_path, ENOENT);
	expect_rejected("", EINVAL);
	expect_rejected(NULL, EINVAL);

	assert(unlink(regular) == 0);
	assert(unlink(link_path) == 0);
	assert(unlink(fifo_path) == 0);
	assert(rmdir(dir_path) == 0);
	assert(rmdir(directory) == 0);

	puts("networkmap dnsmasq lease open rejects symlinks, FIFOs, directories and invalid paths: PASS");
	return 0;
}
