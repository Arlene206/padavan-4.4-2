#define _GNU_SOURCE

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../safe_extract_path.h"


static void
test_overwrite_unlinks_symlink_without_following_target(void)
{
	struct stat st;
	int fd;
	char contents[8] = { 0 };

	fd = open("overwrite-target", O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "keep", 4) == 4);
	assert(close(fd) == 0);
	assert(symlink("overwrite-target", "overwrite-link") == 0);

	assert(bb_archive_unlink_old_entry("overwrite-link") == 0);
	assert(lstat("overwrite-link", &st) == -1);
	assert(errno == ENOENT);
	fd = open("overwrite-target", O_RDONLY);
	assert(fd >= 0);
	assert(read(fd, contents, sizeof(contents)) == 4);
	assert(memcmp(contents, "keep", 4) == 0);
	assert(close(fd) == 0);

	assert(bb_archive_unlink_old_entry("overwrite-missing") == 0);
	assert(unlink("overwrite-target") == 0);
}

static void
test_overwrite_unlinks_hardlink_not_shared_inode(void)
{
	struct stat st;
	int fd;

	fd = open("overwrite-original", O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "preserve", 8) == 8);
	assert(close(fd) == 0);
	assert(link("overwrite-original", "overwrite-alias") == 0);
	assert(stat("overwrite-original", &st) == 0);
	assert(st.st_nlink == 2);

	assert(bb_archive_unlink_old_entry("overwrite-alias") == 0);
	assert(stat("overwrite-original", &st) == 0);
	assert(st.st_nlink == 1);
	assert(st.st_size == 8);

	assert(unlink("overwrite-original") == 0);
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
	int fd;

	assert(mkdtemp(temp_root) != NULL);
	assert(chdir(temp_root) == 0);
	assert(mkdir("safe", 0700) == 0);

	fd = open("plain", O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(symlink("/etc", "escape") == 0);

	assert(!bb_archive_path_has_unsafe_component("safe/file", 0));
	assert(!bb_archive_path_has_unsafe_component("safe/missing/file", 0));
	assert(!bb_archive_path_has_unsafe_component("escape", 0));
	assert(bb_archive_path_has_unsafe_component("escape/passwd", 0));
	assert(bb_archive_path_has_unsafe_component("escape", 1));
	assert(bb_archive_path_has_unsafe_component("plain", 1));
	assert(!bb_archive_path_has_unsafe_component("safe", 1));
	assert(!bb_archive_path_has_unsafe_component("safe/missing", 1));
	/* The same predicate protects hardlink sources as well as member names. */
	assert(bb_archive_path_has_unsafe_component("plain/child", 0));
	assert(bb_archive_path_has_unsafe_component("../etc/passwd", 0));
	assert(bb_archive_path_has_unsafe_component("safe/../etc/passwd", 0));
	assert(bb_archive_path_has_unsafe_component("/etc/passwd", 0));
	assert(bb_archive_path_has_unsafe_component(NULL, 0));
	assert(bb_archive_path_has_unsafe_component("", 0));

	test_overwrite_unlinks_symlink_without_following_target();
	test_overwrite_unlinks_hardlink_not_shared_inode();
	test_symlink_target_validation_rejects_null_and_empty_values();
	test_current_directory_path_aliases();
	assert(unlink("escape") == 0);
	assert(unlink("plain") == 0);
	assert(rmdir("safe") == 0);
	assert(chdir("/") == 0);
	assert(rmdir(temp_root) == 0);
	return 0;
}
