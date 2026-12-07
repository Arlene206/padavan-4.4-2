#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

#include "storage_media_link_policy.h"

static int
test_known_media_link_pairs_are_enforced(void)
{
	assert(storage_media_link_pair_status("transmission", "/mnt/transmission") == 0);
	assert(storage_media_link_pair_status("aria", "/mnt/aria") == 0);
	assert(storage_media_link_pair_status(".dms", "/mnt/minidlna") == 0);
	assert(storage_media_link_pair_status(".itunes", "/mnt/firefly") == 0);
	assert(storage_media_link_pair_status("transmission", "/mnt/aria") == EINVAL);
	assert(storage_media_link_pair_status("aria", "/mnt/transmission") == EINVAL);
	assert(storage_media_link_pair_status("other", "/mnt/other") == EINVAL);
	assert(storage_media_link_pair_status(NULL, "/mnt/aria") == EINVAL);
	assert(storage_media_link_pair_status("aria", NULL) == EINVAL);
	return 0;
}

static int
test_root_owned_nonwritable_parent_is_required(void)
{
	assert(storage_media_link_parent_status(0, 0, 1, 0, 0, 0755) == 0);
	assert(storage_media_link_parent_status(0, 0, 1, 0, 0, 0700) == 0);
	assert(storage_media_link_parent_status(0, 0, 1, 0, 1000, 0755) == EPERM);
	return 0;
}

static int
test_symlink_and_writable_parents_are_rejected(void)
{
	assert(storage_media_link_parent_status(0, 0, 1, 1, 0, 0755) == EPERM);
	assert(storage_media_link_parent_status(0, 0, 0, 0, 0, 0755) == EPERM);
	assert(storage_media_link_parent_status(0, 0, 1, 0, 0, 0775) == EPERM);
	assert(storage_media_link_parent_status(0, 0, 1, 0, 0, 0757) == EPERM);
	return 0;
}

static int
test_only_existing_symlink_may_be_replaced(void)
{
	assert(storage_media_link_destination_status(0, 0, 1) == 0);
	assert(storage_media_link_destination_status(0, 0, 0) == EEXIST);
	assert(storage_media_link_destination_status(-1, ENOENT, 0) == 0);
	return 0;
}

static int
test_lookup_errors_are_preserved(void)
{
	assert(storage_media_link_parent_status(-1, EACCES, 0, 0, 0, 0755) == EACCES);
	assert(storage_media_link_parent_status(-1, 0, 0, 0, 0, 0755) == EIO);
	assert(storage_media_link_destination_status(-1, EACCES, 0) == EACCES);
	assert(storage_media_link_destination_status(-1, 0, 0) == EIO);
	return 0;
}

static int
test_media_target_must_be_a_real_directory(void)
{
	assert(storage_media_link_target_status(0, 0, 1, 0) == 0);
	assert(storage_media_link_target_status(0, 0, 1, 1) == EPERM);
	assert(storage_media_link_target_status(0, 0, 0, 0) == ENOTDIR);
	assert(storage_media_link_target_status(-1, ENOENT, 0, 0) == ENOENT);
	assert(storage_media_link_target_status(-1, EACCES, 0, 0) == EACCES);
	assert(storage_media_link_target_status(-1, 0, 0, 0) == EIO);
	return 0;
}


static void
test_pinned_parent_publication_survives_path_replacement(void)
{
	char root_template[] = "/tmp/storage-media-link.XXXXXX";
	char *root;
	char mount_path[PATH_MAX], moved_path[PATH_MAX];
	char replacement_target[PATH_MAX], original_target[PATH_MAX];
	char readback[128];
	struct stat staged_info, target_info;
	int directory_fd, file_fd;
	ssize_t read_length;

	root = mkdtemp(root_template);
	assert(root != NULL);
	assert(snprintf(mount_path, sizeof(mount_path), "%s/mnt", root) > 0);
	assert(snprintf(moved_path, sizeof(moved_path), "%s/mnt-old", root) > 0);
	assert(mkdir(mount_path, 0700) == 0);

	directory_fd = open(mount_path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	assert(directory_fd >= 0);
	assert(symlinkat("original-volume-target", directory_fd,
			 ".storage-media-link.stage") == 0);
	assert(fstatat(directory_fd, ".storage-media-link.stage", &staged_info,
		       AT_SYMLINK_NOFOLLOW) == 0);

	/* Simulate /mnt being replaced after the parent was opened. */
	assert(rename(mount_path, moved_path) == 0);
	assert(mkdir(mount_path, 0700) == 0);
	assert(snprintf(replacement_target, sizeof(replacement_target),
			"%s/transmission", mount_path) > 0);
	file_fd = open(replacement_target, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(file_fd >= 0);
	assert(close(file_fd) == 0);

	assert(storage_media_link_publish_staged_at(
		       directory_fd, ".storage-media-link.stage",
		       "transmission", &staged_info) == 0);
	assert(lstat(replacement_target, &target_info) == 0);
	assert(S_ISREG(target_info.st_mode));

	assert(snprintf(original_target, sizeof(original_target),
			"%s/transmission", moved_path) > 0);
	assert(lstat(original_target, &target_info) == 0);
	assert(S_ISLNK(target_info.st_mode));
	read_length = readlink(original_target, readback, sizeof(readback) - 1);
	assert(read_length > 0 && (size_t)read_length < sizeof(readback));
	readback[read_length] = '\0';
	assert(strcmp(readback, "original-volume-target") == 0);

	assert(close(directory_fd) == 0);
	assert(unlink(replacement_target) == 0);
	assert(rmdir(mount_path) == 0);
	assert(unlink(original_target) == 0);
	assert(rmdir(moved_path) == 0);
	assert(rmdir(root) == 0);
}

static void
test_existing_symlink_may_be_replaced_but_regular_file_may_not(void)
{
	char root_template[] = "/tmp/storage-media-link-replace.XXXXXX";
	char *root;
	char readback[128];
	char path[PATH_MAX];
	struct stat staged_info, target_info;
	int directory_fd, file_fd;
	ssize_t read_length;

	root = mkdtemp(root_template);
	assert(root != NULL);
	directory_fd = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	assert(directory_fd >= 0);

	assert(symlinkat("old-media-target", directory_fd, "firefly") == 0);
	assert(symlinkat("new-media-target", directory_fd, ".stage-link") == 0);
	assert(fstatat(directory_fd, ".stage-link", &staged_info,
		       AT_SYMLINK_NOFOLLOW) == 0);
	assert(storage_media_link_publish_staged_at(
		       directory_fd, ".stage-link", "firefly", &staged_info) == 0);
	read_length = readlinkat(directory_fd, "firefly", readback,
				 sizeof(readback) - 1);
	assert(read_length > 0 && (size_t)read_length < sizeof(readback));
	readback[read_length] = '\0';
	assert(strcmp(readback, "new-media-target") == 0);

	file_fd = openat(directory_fd, "regular-target",
			 O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(file_fd >= 0);
	assert(close(file_fd) == 0);
	assert(symlinkat("must-not-publish", directory_fd, ".stage-regular") == 0);
	assert(fstatat(directory_fd, ".stage-regular", &staged_info,
		       AT_SYMLINK_NOFOLLOW) == 0);
	assert(storage_media_link_publish_staged_at(
		       directory_fd, ".stage-regular", "regular-target",
		       &staged_info) == EEXIST);
	assert(fstatat(directory_fd, "regular-target", &target_info,
		       AT_SYMLINK_NOFOLLOW) == 0);
	assert(S_ISREG(target_info.st_mode));
	assert(storage_media_link_remove_staged_at(
		       directory_fd, ".stage-regular", &staged_info) == 0);

	assert(close(directory_fd) == 0);
	assert(snprintf(path, sizeof(path), "%s/firefly", root) > 0);
	assert(unlink(path) == 0);
	assert(snprintf(path, sizeof(path), "%s/regular-target", root) > 0);
	assert(unlink(path) == 0);
	assert(rmdir(root) == 0);
}

static void
test_staged_symlink_identity_is_revalidated(void)
{
	char root_template[] = "/tmp/storage-media-link-identity.XXXXXX";
	char *root;
	struct stat expected_info, replacement_info, target_info;
	int directory_fd;

	root = mkdtemp(root_template);
	assert(root != NULL);
	directory_fd = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	assert(directory_fd >= 0);
	assert(symlinkat("expected-target", directory_fd, ".stage-race") == 0);
	assert(fstatat(directory_fd, ".stage-race", &expected_info,
		       AT_SYMLINK_NOFOLLOW) == 0);

	/* Keep the original inode allocated so the replacement cannot reuse it. */
	assert(renameat(directory_fd, ".stage-race",
			directory_fd, ".stage-original") == 0);
	assert(symlinkat("replacement-target", directory_fd, ".stage-race") == 0);
	assert(storage_media_link_publish_staged_at(
		       directory_fd, ".stage-race", "transmission",
		       &expected_info) == EIO);
	assert(fstatat(directory_fd, "transmission", &target_info,
		       AT_SYMLINK_NOFOLLOW) != 0 && errno == ENOENT);
	assert(storage_media_link_remove_staged_at(
		       directory_fd, ".stage-race", &expected_info) == EIO);
	assert(fstatat(directory_fd, ".stage-race", &replacement_info,
		       AT_SYMLINK_NOFOLLOW) == 0);
	assert(S_ISLNK(replacement_info.st_mode));
	assert(storage_media_link_remove_staged_at(
		       directory_fd, ".stage-race", &replacement_info) == 0);
	assert(unlinkat(directory_fd, ".stage-original", 0) == 0);
	assert(close(directory_fd) == 0);
	assert(rmdir(root) == 0);
}


static void
test_media_target_directory_fd_survives_leaf_replacement(void)
{
	char root_template[] = "/tmp/storage-media-target-fd.XXXXXX";
	char *root;
	char mount_path[PATH_MAX], outside_path[PATH_MAX];
	char moved_path[PATH_MAX], marker_path[PATH_MAX];
	struct stat marker_info;
	int mount_fd, target_fd, file_fd;

	root = mkdtemp(root_template);
	assert(root != NULL);
	assert(snprintf(mount_path, sizeof(mount_path), "%s/volume", root) > 0);
	assert(snprintf(outside_path, sizeof(outside_path), "%s/outside", root) > 0);
	assert(snprintf(moved_path, sizeof(moved_path), "%s/aria-original", mount_path) > 0);
	assert(mkdir(mount_path, 0700) == 0);
	assert(mkdir(outside_path, 0700) == 0);
	mount_fd = open(mount_path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
	assert(mount_fd >= 0);

	/* Non-forced media-link discovery must not create a missing target. */
	assert(storage_media_link_open_target_directory_at(
		       mount_fd, "aria", 0, &target_fd) == ENOENT);
	assert(target_fd == -1);
	assert(fstatat(mount_fd, "aria", &marker_info, AT_SYMLINK_NOFOLLOW) != 0);
	assert(errno == ENOENT);

	assert(storage_media_link_open_target_directory_at(
		       mount_fd, "aria", 1, &target_fd) == 0);
	assert(target_fd >= 0);
	assert(storage_media_link_target_directory_matches_at(
		       mount_fd, "aria", target_fd) == 0);

	/* Replace the visible child name with a symlink after its fd is pinned. */
	assert(renameat(mount_fd, "aria", mount_fd, "aria-original") == 0);
	assert(symlinkat(outside_path, mount_fd, "aria") == 0);
	assert(storage_media_link_target_directory_matches_at(
		       mount_fd, "aria", target_fd) == EPERM);

	/* Relative operations through the pinned fd still reach the original inode. */
	assert(mkdirat(target_fd, "marker", 0700) == 0);
	assert(snprintf(marker_path, sizeof(marker_path), "%s/marker", moved_path) > 0);
	assert(lstat(marker_path, &marker_info) == 0 && S_ISDIR(marker_info.st_mode));
	assert(snprintf(marker_path, sizeof(marker_path), "%s/marker", outside_path) > 0);
	assert(lstat(marker_path, &marker_info) != 0 && errno == ENOENT);

	/* Symlink and regular-file children must never be accepted as target dirs. */
	assert(storage_media_link_open_target_directory_at(
		       mount_fd, "aria", 1, &file_fd) != 0);
	assert(file_fd == -1);
	file_fd = openat(mount_fd, "regular", O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(file_fd >= 0);
	assert(close(file_fd) == 0);
	assert(storage_media_link_open_target_directory_at(
		       mount_fd, "regular", 1, &file_fd) == ENOTDIR);
	assert(file_fd == -1);

	assert(close(target_fd) == 0);
	assert(unlinkat(mount_fd, "aria", 0) == 0);
	assert(unlinkat(mount_fd, "regular", 0) == 0);
	assert(snprintf(marker_path, sizeof(marker_path), "%s/marker", moved_path) > 0);
	assert(unlink(marker_path) == 0);
	assert(rmdir(moved_path) == 0);
	assert(close(mount_fd) == 0);
	assert(rmdir(mount_path) == 0);
	assert(rmdir(outside_path) == 0);
	assert(rmdir(root) == 0);
}

int
main(void)
{
	assert(test_known_media_link_pairs_are_enforced() == 0);
	assert(test_root_owned_nonwritable_parent_is_required() == 0);
	assert(test_symlink_and_writable_parents_are_rejected() == 0);
	assert(test_only_existing_symlink_may_be_replaced() == 0);
	assert(test_lookup_errors_are_preserved() == 0);
	assert(test_media_target_must_be_a_real_directory() == 0);
	test_pinned_parent_publication_survives_path_replacement();
	test_existing_symlink_may_be_replaced_but_regular_file_may_not();
	test_staged_symlink_identity_is_revalidated();
	test_media_target_directory_fd_survives_leaf_replacement();
	puts("Storage media-link publication policy: PASS");
	return 0;
}
