#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "lpd_status_file_policy.h"

static void path_join(char *out, size_t capacity, const char *dir, const char *leaf)
{
	int n = snprintf(out, capacity, "%s/%s", dir, leaf);
	assert(n > 0 && (size_t)n < capacity);
}
static void fixture(const char *path, const char *value, mode_t mode)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
	ssize_t n;
	assert(fd >= 0);
	n = write(fd, value, strlen(value));
	assert(n == (ssize_t)strlen(value));
	assert(close(fd) == 0);
}
static void expect_contents(const char *path, const char *expected)
{
	char buf[128];
	ssize_t n;
	int fd = open(path, O_RDONLY);
	assert(fd >= 0);
	n = read(fd, buf, sizeof(buf));
	assert(n == (ssize_t)strlen(expected));
	assert(memcmp(buf, expected, (size_t)n) == 0);
	assert(close(fd) == 0);
}
static void test_regular_file_replacement(void)
{
	char root[] = "/tmp/lpd-status-policy.XXXXXX", path[256];
	struct stat st;
	int fd;
	assert(mkdtemp(root) != NULL);
	path_join(path, sizeof(path), root, "status");
	fixture(path, "stale-content", 0600);
	fd = lpd_status_file_open(root, "status", 0600);
	assert(fd >= 0 && fstat(fd, &st) == 0);
	assert(S_ISREG(st.st_mode) && st.st_uid == geteuid() && st.st_nlink == 1);
	assert(write(fd, "ready\n", 6) == 6);
	assert(close(fd) == 0);
	expect_contents(path, "ready\n");
	assert(unlink(path) == 0 && rmdir(root) == 0);
}
static void test_symlink_is_not_followed(void)
{
	char root[] = "/tmp/lpd-status-symlink.XXXXXX", target[256], alias[256];
	int fd;
	assert(mkdtemp(root) != NULL);
	path_join(target, sizeof(target), root, "victim");
	path_join(alias, sizeof(alias), root, "status");
	fixture(target, "keep-this", 0600);
	assert(symlink(target, alias) == 0);
	errno = 0;
	fd = lpd_status_file_open(root, "status", 0600);
	assert(fd < 0 && (errno == ELOOP || errno == ENOTDIR));
	expect_contents(target, "keep-this");
	assert(unlink(alias) == 0 && unlink(target) == 0 && rmdir(root) == 0);
}
static void test_hard_link_is_not_truncated(void)
{
	char root[] = "/tmp/lpd-status-hardlink.XXXXXX", target[256], alias[256];
	int fd;
	assert(mkdtemp(root) != NULL);
	path_join(target, sizeof(target), root, "victim");
	path_join(alias, sizeof(alias), root, "status");
	fixture(target, "keep-hard-link", 0600);
	assert(link(target, alias) == 0);
	errno = 0;
	fd = lpd_status_file_open(root, "status", 0600);
	assert(fd < 0 && errno == EPERM);
	expect_contents(target, "keep-hard-link");
	assert(unlink(alias) == 0 && unlink(target) == 0 && rmdir(root) == 0);
}
static void test_special_files_and_unsafe_file_mode(void)
{
	char root[] = "/tmp/lpd-status-special.XXXXXX", path[256];
	int fd;
	assert(mkdtemp(root) != NULL);
	path_join(path, sizeof(path), root, "pipe");
	assert(mkfifo(path, 0600) == 0);
	assert(lpd_status_file_open(root, "pipe", 0600) < 0);
	assert(unlink(path) == 0);
	path_join(path, sizeof(path), root, "directory");
	assert(mkdir(path, 0700) == 0);
	assert(lpd_status_file_open(root, "directory", 0600) < 0);
	assert(rmdir(path) == 0);
	path_join(path, sizeof(path), root, "unsafe");
	fixture(path, "preserve", 0600);
	assert(chmod(path, 0666) == 0);
	errno = 0;
	fd = lpd_status_file_open(root, "unsafe", 0600);
	assert(fd < 0 && errno == EPERM);
	expect_contents(path, "preserve");
	assert(unlink(path) == 0 && rmdir(root) == 0);
}
static void test_unsafe_parent_and_leaf_names(void)
{
	char root[] = "/tmp/lpd-status-dir.XXXXXX", alias[256], path[256];
	int fd;
	assert(mkdtemp(root) != NULL);
	path_join(alias, sizeof(alias), "/tmp", "lpd-status-dir-link");
	(void)unlink(alias);
	assert(symlink(root, alias) == 0);
	assert(lpd_status_file_open(alias, "status", 0600) < 0);
	assert(chmod(root, 0777) == 0);
	errno = 0;
	fd = lpd_status_file_open(root, "missing", 0600);
	assert(fd < 0 && errno == EPERM);
	path_join(path, sizeof(path), root, "missing");
	assert(access(path, F_OK) != 0 && errno == ENOENT);
	assert(chmod(root, 0700) == 0);
	errno = 0;
	fd = lpd_status_file_open(root, "../victim", 0600);
	assert(fd < 0 && errno == EINVAL);
	assert(unlink(alias) == 0 && rmdir(root) == 0);
}
int main(void)
{
	test_regular_file_replacement();
	test_symlink_is_not_followed();
	test_hard_link_is_not_truncated();
	test_special_files_and_unsafe_file_mode();
	test_unsafe_parent_and_leaf_names();
	puts("LPRng privileged status-file path policy: PASS");
	return 0;
}
