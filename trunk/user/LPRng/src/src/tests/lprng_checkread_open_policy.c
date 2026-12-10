#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "lprng_checkread_open_policy.h"

static void
join_path(char *dst, size_t size, const char *dir, const char *name)
{
	int length = snprintf(dst, size, "%s/%s", dir, name);
	assert(length > 0 && (size_t)length < size);
}

static unsigned int
count_open_fds(void)
{
	DIR *dir = opendir("/proc/self/fd");
	struct dirent *entry;
	unsigned int count = 0;

	assert(dir != NULL);
	while ((entry = readdir(dir)) != NULL) {
		if (entry->d_name[0] != '.')
			++count;
	}
	(void)closedir(dir);
	return count;
}

/* Mirrors Checkread's fstat -> regular-file check -> restore-blocking order. */
static int
open_regular_for_test(const char *path, struct stat *statb)
{
	int fd, saved_errno;

	fd = lprng_checkread_open_nonblocking(path);
	if (fd < 0)
		return -1;
	if (fstat(fd, statb) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(statb->st_mode)) {
		(void)close(fd);
		errno = EINVAL;
		return -1;
	}
	if (lprng_checkread_restore_blocking(fd) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	return fd;
}

static void
expect_error(const char *path, int expected_errno)
{
	struct stat st;
	int fd;

	errno = 0;
	fd = open_regular_for_test(path, &st);
	assert(fd == -1);
	assert(errno == expected_errno);
}


static void
test_checkwrite_directory_error_is_deterministic(void)
{
	int saved_error = EDOM;

	errno = ERANGE;
	assert(lprng_checkwrite_reject_directory(S_IFDIR, &saved_error) == -1);
	assert(saved_error == EISDIR);

	saved_error = EDOM;
	errno = ERANGE;
	assert(lprng_checkwrite_reject_directory(S_IFREG, &saved_error) == 0);
	assert(saved_error == EDOM);
	assert(errno == ERANGE);

	errno = 0;
	assert(lprng_checkwrite_reject_directory(S_IFDIR, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_checkwrite_get_flags_preserves_failure_errno(void)
{
	int fd, flags = -1, saved_error = EDOM;

	fd = open("/dev/null", O_WRONLY);
	assert(fd >= 0);
	assert(lprng_checkwrite_get_flags(fd, &flags, &saved_error) == 0);
	assert((flags & O_ACCMODE) == O_WRONLY);
	assert(saved_error == EDOM);
	assert(close(fd) == 0);

	saved_error = 0;
	errno = 0;
	assert(lprng_checkwrite_get_flags(-1, &flags, &saved_error) == -1);
	assert(errno == EBADF);
	assert(saved_error == EBADF);

	saved_error = EDOM;
	errno = 0;
	assert(lprng_checkwrite_get_flags(-1, NULL, &saved_error) == -1);
	assert(errno == EINVAL);
	assert(saved_error == EDOM);
}


static void
test_checkwrite_fd_zero_is_not_duplicated_after_failure(void)
{
	assert(lprng_checkwrite_should_duplicate_fd_zero(STDIN_FILENO, 0));
	assert(!lprng_checkwrite_should_duplicate_fd_zero(STDIN_FILENO, -1));
	assert(!lprng_checkwrite_should_duplicate_fd_zero(STDOUT_FILENO, 0));
}


static void
test_checkwrite_validates_required_arguments(void)
{
	char path[] = "/tmp/lprng-checkwrite-argument-test";
	struct stat status;

	errno = EACCES;
	assert(lprng_checkwrite_validate_args(path, &status) == 0);
	assert(errno == EACCES);

	errno = 0;
	assert(lprng_checkwrite_validate_args(NULL, &status) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(lprng_checkwrite_validate_args(path, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_checkwrite_created_files_do_not_follow_symlinks(const char *symlink_path, const char *regular)
{
	char content[4] = {0};
	int fd;

	assert(lprng_checkwrite_apply_create_flags(O_WRONLY | O_CREAT) & O_NOFOLLOW);
	assert(!(lprng_checkwrite_apply_create_flags(O_WRONLY) & O_NOFOLLOW));

	errno = 0;
	fd = open(symlink_path,
		lprng_checkwrite_apply_create_flags(O_WRONLY | O_CREAT | O_APPEND), 0600);
	assert(fd == -1);
	assert(errno == ELOOP);

	/* Non-creating device/log opens retain their historical symlink behavior. */
	fd = open(symlink_path,
		lprng_checkwrite_apply_create_flags(O_WRONLY | O_APPEND), 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);

	fd = open(regular, O_RDONLY);
	assert(fd >= 0);
	assert(read(fd, content, 3) == 3);
	assert(memcmp(content, "abc", 3) == 0);
	assert(close(fd) == 0);
}

int
main(void)
{
	char template[] = "/tmp/lprng-checkread-XXXXXX";
	char regular[256], symlink_path[256], fifo[256], directory[256], missing[256];
	char content[8] = {0};
	struct stat st;
	char *root;
	unsigned int before, after, i;
	int fd, flags;

	test_checkwrite_get_flags_preserves_failure_errno();
	test_checkwrite_validates_required_arguments();
	test_checkwrite_directory_error_is_deterministic();
	test_checkwrite_fd_zero_is_not_duplicated_after_failure();

	root = mkdtemp(template);
	assert(root != NULL);
	join_path(regular, sizeof(regular), root, "regular");
	join_path(symlink_path, sizeof(symlink_path), root, "alias");
	join_path(fifo, sizeof(fifo), root, "fifo");
	join_path(directory, sizeof(directory), root, "directory");
	join_path(missing, sizeof(missing), root, "missing");

	fd = open(regular, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(fd >= 0);
	assert(write(fd, "abc", 3) == 3);
	assert(close(fd) == 0);

	fd = open_regular_for_test(regular, &st);
	assert(fd >= 0 && S_ISREG(st.st_mode));
	flags = fcntl(fd, F_GETFL, 0);
	assert(flags >= 0 && !(flags & O_NONBLOCK));
	assert(read(fd, content, sizeof(content)) == 3);
	assert(memcmp(content, "abc", 3) == 0);
	assert(close(fd) == 0);

	/* Checkread has historically followed file symlinks; retain that behavior. */
	assert(symlink(regular, symlink_path) == 0);
	fd = open_regular_for_test(symlink_path, &st);
	assert(fd >= 0 && S_ISREG(st.st_mode));
	assert(close(fd) == 0);
	test_checkwrite_created_files_do_not_follow_symlinks(symlink_path, regular);

	assert(mkfifo(fifo, 0600) == 0);
	before = count_open_fds();
	for (i = 0; i < 64U; ++i)
		expect_error(fifo, EINVAL);
	after = count_open_fds();
	assert(after == before);

	assert(mkdir(directory, 0700) == 0);
	expect_error(directory, EINVAL);
	expect_error(missing, ENOENT);
	expect_error("", ENOENT);
	expect_error(NULL, EINVAL);

	assert(unlink(symlink_path) == 0);
	assert(unlink(regular) == 0);
	assert(unlink(fifo) == 0);
	assert(rmdir(directory) == 0);
	assert(rmdir(root) == 0);

	puts("LPRng Checkread FIFO and Checkwrite create-symlink safety: PASS");
	return 0;
}
