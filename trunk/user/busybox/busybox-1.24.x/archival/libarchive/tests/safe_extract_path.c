#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../safe_extract_path.h"


static void
write_file(const char *path, const char *contents)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);

	assert(fd >= 0);
	assert(write(fd, contents, strlen(contents)) == (ssize_t)strlen(contents));
	assert(close(fd) == 0);
}


static void
assert_file_contents(const char *path, const char *expected)
{
	char buffer[64] = { 0 };
	int fd = open(path, O_RDONLY);
	ssize_t length;

	assert(fd >= 0);
	length = read(fd, buffer, sizeof(buffer));
	assert(length == (ssize_t)strlen(expected));
	assert(memcmp(buffer, expected, (size_t)length) == 0);
	assert(close(fd) == 0);
}


static void
test_unlink_symlink_without_following_target(void)
{
	int parent_fd;
	char *leaf = NULL;

	write_file("overwrite-target", "keep");
	assert(symlink("overwrite-target", "overwrite-link") == 0);
	assert(bb_archive_open_parent_dir("overwrite-link", 0, &parent_fd, &leaf) == 0);
	assert(bb_archive_unlink_old_entry_at(parent_fd, leaf) == 0);
	assert(access("overwrite-link", F_OK) == -1);
	assert(errno == ENOENT);
	assert_file_contents("overwrite-target", "keep");
	assert(bb_archive_unlink_old_entry_at(parent_fd, "overwrite-missing") == 0);
	close(parent_fd);
	free(leaf);
	assert(unlink("overwrite-target") == 0);
}


static void
test_unlink_hardlink_without_changing_shared_inode(void)
{
	struct stat st;
	int parent_fd;
	char *leaf = NULL;

	write_file("overwrite-original", "preserve");
	assert(link("overwrite-original", "overwrite-alias") == 0);
	assert(stat("overwrite-original", &st) == 0);
	assert(st.st_nlink == 2);

	assert(bb_archive_open_parent_dir("overwrite-alias", 0, &parent_fd, &leaf) == 0);
	assert(bb_archive_unlink_old_entry_at(parent_fd, leaf) == 0);
	close(parent_fd);
	free(leaf);

	assert(stat("overwrite-original", &st) == 0);
	assert(st.st_nlink == 1);
	assert(st.st_size == 8);
	assert_file_contents("overwrite-original", "preserve");
	assert(unlink("overwrite-original") == 0);
}


static void
test_parent_fd_pins_directory_after_symlink_swap(void)
{
	char *leaf = NULL;
	int parent_fd;
	int fd;

	assert(mkdir("pinned-parent", 0700) == 0);
	assert(mkdir("outside-victim", 0700) == 0);
	write_file("pinned-parent/member", "inside");
	write_file("outside-victim/member", "outside");

	assert(bb_archive_open_parent_dir("pinned-parent/member", 0,
					  &parent_fd, &leaf) == 0);
	assert(strcmp(leaf, "member") == 0);

	/* Replace the path after its directory has been opened. */
	assert(rename("pinned-parent", "pinned-parent-held") == 0);
	assert(symlink("outside-victim", "pinned-parent") == 0);

	/* Both unlink and create remain anchored to the original directory fd. */
	assert(bb_archive_unlink_old_entry_at(parent_fd, leaf) == 0);
	assert(access("pinned-parent-held/member", F_OK) == -1);
	assert(errno == ENOENT);
	assert_file_contents("outside-victim/member", "outside");

	fd = openat(parent_fd, "created", O_WRONLY | O_CREAT | O_EXCL |
		    O_NOFOLLOW | O_CLOEXEC, 0600);
	assert(fd >= 0);
	assert(write(fd, "inside", 6) == 6);
	assert(close(fd) == 0);
	assert_file_contents("pinned-parent-held/created", "inside");
	assert(access("outside-victim/created", F_OK) == -1);
	assert(errno == ENOENT);

	close(parent_fd);
	free(leaf);
	assert(unlink("pinned-parent") == 0);
	assert(unlink("pinned-parent-held/created") == 0);
	assert(rmdir("pinned-parent-held") == 0);
	assert(unlink("outside-victim/member") == 0);
	assert(rmdir("outside-victim") == 0);
}


static void
test_parent_open_rejects_symlink_and_non_directory_components(void)
{
	int parent_fd = -1;
	char *leaf = NULL;

	assert(mkdir("safe-parent", 0700) == 0);
	write_file("plain-file", "x");
	assert(symlink("safe-parent", "parent-link") == 0);

	assert(bb_archive_open_parent_dir("parent-link/child", 0,
					  &parent_fd, &leaf) == -1);
	assert(parent_fd == -1);
	assert(leaf == NULL);
	assert(bb_archive_open_parent_dir("plain-file/child", 0,
					  &parent_fd, &leaf) == -1);
	assert(parent_fd == -1);
	assert(leaf == NULL);
	assert(bb_archive_open_parent_dir("../outside", 1,
					  &parent_fd, &leaf) == -1);
	assert(bb_archive_open_parent_dir("/etc/passwd", 0,
					  &parent_fd, &leaf) == -1);
	assert(bb_archive_open_parent_dir("leaf/..", 0,
					  &parent_fd, &leaf) == -1);

	assert(unlink("parent-link") == 0);
	assert(unlink("plain-file") == 0);
	assert(rmdir("safe-parent") == 0);
}


static void
test_missing_parent_directories_are_created_safely(void)
{
	char *leaf = NULL;
	struct stat st;
	int parent_fd;
	int fd;

	assert(bb_archive_open_parent_dir("new-parent/child/member", 1,
					  &parent_fd, &leaf) == 0);
	assert(strcmp(leaf, "member") == 0);
	assert(stat("new-parent", &st) == 0 && S_ISDIR(st.st_mode));
	assert(stat("new-parent/child", &st) == 0 && S_ISDIR(st.st_mode));
	fd = openat(parent_fd, leaf, O_WRONLY | O_CREAT | O_EXCL |
		    O_NOFOLLOW | O_CLOEXEC, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);
	close(parent_fd);
	free(leaf);

	assert(unlink("new-parent/child/member") == 0);
	assert(rmdir("new-parent/child") == 0);
	assert(rmdir("new-parent") == 0);
	assert(bb_archive_open_parent_dir("missing-parent/child/member", 0,
					  &parent_fd, &leaf) == -1);
}


static void
test_symlink_target_validation_rejects_null_and_empty_values(void)
{
	assert(bb_archive_symlink_target_is_valid("relative-target"));
	assert(!bb_archive_symlink_target_is_valid(""));
	assert(!bb_archive_symlink_target_is_valid(NULL));
}


static void
test_current_directory_path_aliases(void)
{
	assert(bb_archive_path_is_current_directory("."));
	assert(bb_archive_path_is_current_directory("./"));
	assert(bb_archive_path_is_current_directory("./."));
	assert(bb_archive_path_is_current_directory("././"));
	assert(bb_archive_path_is_current_directory(".///./"));
	assert(!bb_archive_path_is_current_directory("./child"));
	assert(!bb_archive_path_is_current_directory("child/."));
	assert(!bb_archive_path_is_current_directory("../"));
	assert(!bb_archive_path_is_current_directory("/"));
	assert(!bb_archive_path_is_current_directory(""));
	assert(!bb_archive_path_is_current_directory(NULL));
}


int
main(void)
{
	char temp_root[] = "/tmp/bb-safe-extract-XXXXXX";

	assert(mkdtemp(temp_root) != NULL);
	assert(chdir(temp_root) == 0);

	test_unlink_symlink_without_following_target();
	test_unlink_hardlink_without_changing_shared_inode();
	test_parent_fd_pins_directory_after_symlink_swap();
	test_parent_open_rejects_symlink_and_non_directory_components();
	test_missing_parent_directories_are_created_safely();
	test_symlink_target_validation_rejects_null_and_empty_values();
	test_current_directory_path_aliases();

	assert(chdir("/") == 0);
	assert(rmdir(temp_root) == 0);
	return 0;
}
