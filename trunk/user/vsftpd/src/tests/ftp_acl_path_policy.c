#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <limits.h>

static unsigned int ftp_acl_test_unpinned_openat_calls;
static unsigned int ftp_acl_test_descriptor_open_calls;

static int
ftp_acl_test_openat(int directory_fd, const char *path, int flags, mode_t mode)
{
  if (!(flags & O_PATH) && !(flags & O_CREAT) && !(flags & O_EXCL))
    ++ftp_acl_test_unpinned_openat_calls;
  return openat(directory_fd, path, flags, mode);
}

static int
ftp_acl_test_open_descriptor(const char *path, int flags)
{
  ++ftp_acl_test_descriptor_open_calls;
  return open(path, flags);
}

#define FTP_ACL_PATH_OPENAT(directory_fd, path, flags, mode) \
  ftp_acl_test_openat((directory_fd), (path), (flags), (mode))
#define FTP_ACL_PATH_OPEN_DESCRIPTOR(path, flags) \
  ftp_acl_test_open_descriptor((path), (flags))

#include "ftp_acl_path_policy.h"
#include "ftp_stou_collision_policy.h"
#include "ftp_listing_policy.h"


static void
create_fixture_file(const char *path)
{
  FILE *fp = fopen(path, "w");
  if (!fp) {
    perror("create fixture file");
    exit(1);
  }
  if (fputs("fixture\n", fp) < 0) {
    fclose(fp);
    perror("write fixture file");
    exit(1);
  }
  if (fclose(fp) != 0) {
    perror("close fixture file");
    exit(1);
  }
}

static void
expect_parent(const char *path, const char *expected)
{
  char parent[PATH_MAX] = "";
  if (ftp_acl_path_parent(path, parent, sizeof(parent)) != 0 ||
      strcmp(parent, expected) != 0) {
    fprintf(stderr, "parent mismatch for '%s': '%s' != '%s'\n",
            path ? path : "(null)", parent, expected);
    exit(1);
  }
}
static void
checked_path(char *out, size_t size, const char *base, const char *name)
{
  int n = snprintf(out, size, "%s/%s", base, name);
  if (n < 0 || (size_t)n >= size) {
    fprintf(stderr, "fixture path overflow\n");
    exit(1);
  }
}

static int
test_rename_source_entry_stat(void)
{
  char template[] = "/tmp/ftp-rename-entry-XXXXXX";
  char share[PATH_MAX], target[PATH_MAX], outside_link[PATH_MAX];
  char dangling_link[PATH_MAX];
  char *root;
  int dir_fd = -1;
  struct stat entry_stat, link_stat, followed_stat;

  root = mkdtemp(template);
  if (!root) {
    perror("create RNFR entry fixture");
    return 1;
  }
  checked_path(share, sizeof(share), root, "share");
  checked_path(target, sizeof(target), root, "outside-target");
  checked_path(outside_link, sizeof(outside_link), share, "outside-link");
  checked_path(dangling_link, sizeof(dangling_link), share, "dangling-link");
  if (mkdir(share, 0700) != 0) {
    perror("create RNFR share fixture");
    return 1;
  }
  create_fixture_file(target);
  if (symlink(target, outside_link) != 0 ||
      symlink("missing-target", dangling_link) != 0) {
    perror("create RNFR symlink fixtures");
    return 1;
  }
  dir_fd = open(share, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (dir_fd < 0) {
    perror("open RNFR share fixture");
    return 1;
  }

  if (ftp_acl_path_stat_entry_at(dir_fd, "outside-link", &entry_stat) != 0 ||
      !S_ISLNK(entry_stat.st_mode) ||
      lstat(outside_link, &link_stat) != 0 ||
      entry_stat.st_dev != link_stat.st_dev ||
      entry_stat.st_ino != link_stat.st_ino ||
      stat(outside_link, &followed_stat) != 0 ||
      !S_ISREG(followed_stat.st_mode)) {
    fprintf(stderr, "RNFR source stat followed an external symlink target\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, "dangling-link", &entry_stat) != 0 ||
      !S_ISLNK(entry_stat.st_mode) ||
      stat(dangling_link, &followed_stat) == 0 || errno != ENOENT) {
    fprintf(stderr, "dangling RNFR source symlink was treated as missing\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, "missing-entry", &entry_stat) == 0 ||
      errno != ENOENT) {
    fprintf(stderr, "RNFR source stat accepted a genuinely missing entry\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, ".__alice_var.txt", &entry_stat) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "RNFR source stat accepted reserved FTP metadata\\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, ".hidden", &entry_stat) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "RNFR source stat accepted partition control metadata\\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, "bad/leaf", &entry_stat) == 0 ||
      errno != EINVAL) {
    fprintf(stderr, "RNFR source stat accepted a slash-containing leaf\\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_stat_entry_at(dir_fd, "..", &entry_stat) == 0 ||
      errno != EINVAL) {
    fprintf(stderr, "RNFR source stat accepted a dot-dot leaf\\n");
    return 1;
  }

  if (close(dir_fd) != 0 || unlink(dangling_link) != 0 ||
      unlink(outside_link) != 0 || unlink(target) != 0 ||
      rmdir(share) != 0 || rmdir(root) != 0) {
    perror("clean RNFR entry fixture");
    return 1;
  }
  return 0;
}

static int
test_write_entry_canonical_parent_metadata(void)
{
  char template[] = "/tmp/ftp-write-metadata-parent-XXXXXX";
  char reserved_dir[PATH_MAX], alias_dir[PATH_MAX], candidate[PATH_MAX];
  char allowed_dir[PATH_MAX], allowed_alias[PATH_MAX], allowed_candidate[PATH_MAX];
  char resolved_parent[PATH_MAX], leaf[PATH_MAX];
  char *root;
  int cleanup_allowed = 0;

  root = mkdtemp(template);
  if (!root) {
    perror("create write metadata-parent fixture");
    return 1;
  }
  checked_path(reserved_dir, sizeof(reserved_dir), root, ".hidden");
  checked_path(alias_dir, sizeof(alias_dir), root, "reserved-alias");
  checked_path(candidate, sizeof(candidate), alias_dir, "new-upload.bin");
  if (mkdir(reserved_dir, 0700) != 0 ||
      symlink(reserved_dir, alias_dir) != 0) {
    perror("create reserved-parent alias fixture");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_resolve_write_entry(candidate, resolved_parent,
                                       sizeof(resolved_parent), leaf,
                                       sizeof(leaf), &cleanup_allowed) == 0 ||
      errno != EACCES || cleanup_allowed != 0) {
    fprintf(stderr, "FTP upload accepted a symlinked reserved directory parent\n");
    return 1;
  }

  /*
   * A normal symlinked parent remains supported; only canonical reserved
   * metadata components are denied.
   */
  checked_path(allowed_dir, sizeof(allowed_dir), root, "ordinary");
  checked_path(allowed_alias, sizeof(allowed_alias), root, "ordinary-alias");
  checked_path(allowed_candidate, sizeof(allowed_candidate), allowed_alias,
               "new-upload.bin");
  if (mkdir(allowed_dir, 0700) != 0 ||
      symlink(allowed_dir, allowed_alias) != 0 ||
      ftp_acl_path_resolve_write_entry(allowed_candidate, resolved_parent,
                                       sizeof(resolved_parent), leaf,
                                       sizeof(leaf), &cleanup_allowed) != 0 ||
      strcmp(resolved_parent, allowed_dir) != 0 ||
      strcmp(leaf, "new-upload.bin") != 0 || cleanup_allowed != 0) {
    fprintf(stderr, "FTP upload rejected an ordinary symlinked parent\n");
    return 1;
  }

  if (unlink(allowed_alias) != 0 || rmdir(allowed_dir) != 0 ||
      unlink(alias_dir) != 0 || rmdir(reserved_dir) != 0 ||
      rmdir(root) != 0) {
    perror("clean write metadata-parent fixture");
    return 1;
  }
  return 0;
}

static int
test_share_permission_records(void)
{
  static const char contents[] =
      "*public=000\n*secret=033\n*media=123\n";
  static const char malformed[] = "*secret=0x3\n";
  static const char unterminated[] = "*secret=033";
  static const char duplicate[] = "*secret=033\n*secret=000\n";
  static const char embedded_nul_duplicate[] = "*secret=033\n\0*secret=000\n";
  static const char malformed_suffix[] = "*secret=033EXTRA\n";
  static const char malformed_then_valid[] = "*secret=000EXTRA\n*secret=033\n";
  static const char valid_then_malformed[] = "*secret=033\n*secret=000EXTRA\n";
  static const char valid_then_unterminated[] = "*secret=033\n*secret=000EXTRA";
  static const char valid_then_unterminated_duplicate[] = "*secret=033\n*secret=000";
  static const char injected_folder[] = "public=000\n*secret";
  static const char reversed_injection[] = "secret\n*public";
  static const char crlf_injection[] = "public=000\r\n*secret";

  if (ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    "public") != 0 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    "secret") != 3 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    "media") != 2 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    "missing") != -1 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    injected_folder) != -1 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    reversed_injection) != -1 ||
      ftp_acl_path_share_permission(contents, sizeof(contents) - 1U,
                                    crlf_injection) != -1 ||
      ftp_acl_path_share_permission(malformed, sizeof(malformed) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(unterminated,
                                    sizeof(unterminated) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(duplicate, sizeof(duplicate) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(embedded_nul_duplicate,
                                    sizeof(embedded_nul_duplicate) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(malformed_suffix,
                                    sizeof(malformed_suffix) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(malformed_then_valid,
                                    sizeof(malformed_then_valid) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(valid_then_malformed,
                                    sizeof(valid_then_malformed) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(valid_then_unterminated,
                                    sizeof(valid_then_unterminated) - 1U,
                                    "secret") != -1 ||
      ftp_acl_path_share_permission(valid_then_unterminated_duplicate,
                                    sizeof(valid_then_unterminated_duplicate) - 1U,
                                    "secret") != -1)
  {
    fprintf(stderr, "FTP share ACL record-boundary injection policy failed\n");
    return 1;
  }
  return 0;
}

static int
test_account_permission_path_builder(void)
{
  char path[PATH_MAX];
  char short_path[8];

  if (ftp_acl_path_build_account_permission_path(
          "/mnt", "alice", path, sizeof(path)) != 0 ||
      strcmp(path, "/mnt/.__alice_var.txt") != 0)
  {
    fprintf(stderr, "valid account ACL path construction failed\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_build_account_permission_path(
          "/mnt", "/../../etc/.__alice", path, sizeof(path)) == 0 ||
      errno != EACCES)
  {
    fprintf(stderr, "account path separator was not rejected\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_build_account_permission_path(
          "mnt", "alice", path, sizeof(path)) == 0 ||
      errno != EINVAL)
  {
    fprintf(stderr, "relative mount path was accepted\n");
    return 1;
  }

  errno = 0;
  if (ftp_acl_path_build_account_permission_path(
          "/mnt", "alice", short_path, sizeof(short_path)) == 0 ||
      errno != ENAMETOOLONG)
  {
    fprintf(stderr, "truncated account ACL path was accepted\n");
    return 1;
  }
  return 0;
}

static int
test_share_read_permission_policy(void)
{
  if (!ftp_acl_share_rights_allow_read(1) ||
      ftp_acl_share_rights_allow_read(0) ||
      ftp_acl_share_rights_allow_read(2) ||
      !ftp_acl_share_rights_allow_read(3) ||
      ftp_acl_share_rights_allow_read(-1) ||
      ftp_acl_share_rights_allow_read(4)) {
    fprintf(stderr, "FTP share read permission policy mismatch\\n");
    return 1;
  }
  return 0;
}

static int
test_listing_entry_visibility_policy(void)
{
  if (ftp_acl_path_listing_entry_is_visible(0, 0, 0) != 1 ||
      ftp_acl_path_listing_entry_is_visible(-1, 0, 0) != 0 ||
      ftp_acl_path_listing_entry_is_visible(0, 1, 0) != 1 ||
      ftp_acl_path_listing_entry_is_visible(0, 1, -1) != 0) {
    fprintf(stderr, "FTP LIST visibility did not fail closed on lookup errors\n");
    return 1;
  }
  return 0;
}

static int
test_listing_directory_entry_replacement_is_rejected(void)
{
  char template[] = "/tmp/ftp-listing-race-XXXXXX";
  char share[PATH_MAX], target_a[PATH_MAX], target_b[PATH_MAX];
  char alias[PATH_MAX], replacement[PATH_MAX];
  char resolved_a[PATH_MAX], resolved_b[PATH_MAX];
  char *root;
  int dir_fd = -1, result = 1;
  struct stat original_entry, replacement_entry;

  root = mkdtemp(template);
  if (!root) {
    perror("create FTP listing replacement fixture");
    return 1;
  }
  checked_path(share, sizeof(share), root, "share");
  checked_path(target_a, sizeof(target_a), root, "target-a");
  checked_path(target_b, sizeof(target_b), root, "target-b");
  checked_path(alias, sizeof(alias), share, "directory-link");
  checked_path(replacement, sizeof(replacement), share, "replacement-link");

  if (mkdir(share, 0700) != 0 || mkdir(target_a, 0700) != 0 ||
      mkdir(target_b, 0700) != 0 ||
      symlink(target_a, alias) != 0 ||
      symlink(target_b, replacement) != 0) {
    perror("create FTP listing replacement entries");
    goto out;
  }
  dir_fd = open(share, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (dir_fd < 0 ||
      fstatat(dir_fd, "directory-link", &original_entry,
              AT_SYMLINK_NOFOLLOW) != 0 ||
      realpath(alias, resolved_a) == NULL) {
    perror("inspect original FTP listing symlink");
    goto out;
  }
  if (!ftp_acl_path_listing_directory_entry_is_current(
          dir_fd, "directory-link", &original_entry, resolved_a)) {
    fprintf(stderr, "stable FTP listing symlink was rejected\n");
    goto out;
  }

  /* Both links coexist before rename, so their inode identities differ. */
  if (rename(replacement, alias) != 0) {
    perror("replace FTP listing symlink");
    goto out;
  }
  if (ftp_acl_path_listing_directory_entry_is_current(
          dir_fd, "directory-link", &original_entry, resolved_a)) {
    fprintf(stderr, "listing symlink replacement was accepted after target authorization\n");
    goto out;
  }
  if (fstatat(dir_fd, "directory-link", &replacement_entry,
              AT_SYMLINK_NOFOLLOW) != 0 ||
      realpath(alias, resolved_b) == NULL ||
      !ftp_acl_path_listing_directory_entry_is_current(
          dir_fd, "directory-link", &replacement_entry, resolved_b)) {
    fprintf(stderr, "current FTP listing symlink failed revalidation\n");
    goto out;
  }

  result = 0;
out:
  if (dir_fd >= 0)
    close(dir_fd);
  unlink(alias);
  unlink(replacement);
  rmdir(share);
  rmdir(target_a);
  rmdir(target_b);
  rmdir(root);
  return result;
}

static int
test_hidden_share_marker_fails_closed(void)
{
  char template[] = "/tmp/ftp-hidden-share-XXXXXX";
  char share[PATH_MAX], marker[PATH_MAX], target[PATH_MAX];
  char *root;
  int marker_fd;

  root = mkdtemp(template);
  if (!root) {
    perror("create hidden-share fixture");
    return 1;
  }
  checked_path(share, sizeof(share), root, "share");
  checked_path(marker, sizeof(marker), share, ".hidden");
  checked_path(target, sizeof(target), root, "outside-target");
  if (mkdir(share, 0700) != 0) {
    perror("create hidden-share directory");
    return 1;
  }

  if (ftp_acl_path_share_is_hidden(share) != 0) {
    fprintf(stderr, "share without a .hidden entry was not visible\n");
    return 1;
  }

  /* Empty regular files are the normal marker format and must hide the share. */
  marker_fd = open(marker, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
  if (marker_fd < 0 || close(marker_fd) != 0) {
    perror("create empty hidden-share marker");
    return 1;
  }
  if (ftp_acl_path_share_is_hidden(share) != 1) {
    fprintf(stderr, "empty .hidden marker did not hide the share\n");
    return 1;
  }
  if (unlink(marker) != 0) {
    perror("remove empty hidden-share marker");
    return 1;
  }

  if (mkfifo(marker, 0600) != 0) {
    perror("create FIFO hidden-share marker");
    return 1;
  }
  if (ftp_acl_path_share_is_hidden(share) != 1) {
    fprintf(stderr, "FIFO .hidden entry did not fail closed\n");
    return 1;
  }
  if (unlink(marker) != 0) {
    perror("remove FIFO hidden-share marker");
    return 1;
  }

  if (mkdir(marker, 0700) != 0) {
    perror("create directory hidden-share marker");
    return 1;
  }
  if (ftp_acl_path_share_is_hidden(share) != 1) {
    fprintf(stderr, "directory .hidden entry did not fail closed\n");
    return 1;
  }
  if (rmdir(marker) != 0) {
    perror("remove directory hidden-share marker");
    return 1;
  }

  create_fixture_file(target);
  if (symlink(target, marker) != 0 ||
      ftp_acl_path_share_is_hidden(share) != 1 ||
      unlink(marker) != 0) {
    fprintf(stderr, "symlink .hidden entry did not fail closed\n");
    return 1;
  }
  if (symlink("missing-target", marker) != 0 ||
      ftp_acl_path_share_is_hidden(share) != 1 ||
      unlink(marker) != 0) {
    fprintf(stderr, "dangling .hidden symlink did not fail closed\n");
    return 1;
  }

  if (unlink(target) != 0 || rmdir(share) != 0 || rmdir(root) != 0) {
    perror("remove hidden-share fixture");
    return 1;
  }
  return 0;
}


static int
test_special_device_nodes_rejected_before_open(void)
{
  int device_dir_fd, file_fd, cleanup_allowed = 0;
  unsigned int unpinned_before, descriptor_before;
  struct stat st;

  device_dir_fd = open("/dev", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (device_dir_fd < 0) {
    perror("open device fixture directory");
    return 1;
  }

  unpinned_before = ftp_acl_test_unpinned_openat_calls;
  descriptor_before = ftp_acl_test_descriptor_open_calls;
  errno = 0;
  file_fd = ftp_acl_path_open_bounded_regular_file_at(
      device_dir_fd, "null", 16 * 1024 * 1024, &st);
  if (file_fd >= 0 || errno != EINVAL ||
      ftp_acl_test_unpinned_openat_calls != unpinned_before ||
      ftp_acl_test_descriptor_open_calls != descriptor_before) {
    if (file_fd >= 0)
      close(file_fd);
    close(device_dir_fd);
    fprintf(stderr, "ACL metadata reader opened a device node before rejecting it\n");
    return 1;
  }

  errno = 0;
  file_fd = ftp_acl_path_open_upload_entry(
      device_dir_fd, "null", 0, 0, 0600, &cleanup_allowed);
  if (file_fd >= 0 || errno != EINVAL || cleanup_allowed ||
      ftp_acl_test_unpinned_openat_calls != unpinned_before ||
      ftp_acl_test_descriptor_open_calls != descriptor_before) {
    if (file_fd >= 0)
      close(file_fd);
    close(device_dir_fd);
    fprintf(stderr, "existing STOR target opened a device node before rejecting it\n");
    return 1;
  }
  if (close(device_dir_fd) != 0) {
    perror("close device fixture directory");
    return 1;
  }
  return 0;
}


static int
test_upload_descriptor_identity_revalidation(void)
{
  char template[] = "/tmp/ftp-upload-identity-XXXXXX";
  char *root;
  int dir_fd = -1, file_fd = -1, replacement_fd = -1;
  int cleanup_allowed = 0, result = 1;
  struct stat opened, named, replacement;

  root = mkdtemp(template);
  if (!root) {
    perror("create upload identity fixture");
    return 1;
  }
  dir_fd = open(root, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  if (dir_fd < 0) {
    perror("open upload identity fixture");
    goto out;
  }

  file_fd = ftp_acl_path_open_upload_entry(
      dir_fd, "target", 1, 0, 0600, &cleanup_allowed);
  if (file_fd < 0 || !cleanup_allowed || fstat(file_fd, &opened) != 0 ||
      ftp_acl_path_verify_upload_file_entry_at(dir_fd, "target", &opened) != 0) {
    fprintf(stderr, "new upload entry failed descriptor/name identity validation\n");
    goto out;
  }

  if (linkat(dir_fd, "target", dir_fd, "hardlink", 0) != 0) {
    perror("create upload hard-link race fixture");
    goto out;
  }
  errno = 0;
  if (ftp_acl_path_verify_upload_file_entry_at(dir_fd, "target", &opened) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "upload entry revalidation accepted a newly-linked inode\n");
    goto out;
  }
  if (unlinkat(dir_fd, "hardlink", 0) != 0) {
    perror("remove upload hard-link race fixture");
    goto out;
  }

  if (renameat(dir_fd, "target", dir_fd, "target.saved") != 0) {
    perror("replace upload target fixture");
    goto out;
  }
  replacement_fd = openat(dir_fd, "target",
      O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC, 0600);
  if (replacement_fd < 0 || write(replacement_fd, "replacement", 11) != 11 ||
      fstatat(dir_fd, "target", &replacement, AT_SYMLINK_NOFOLLOW) != 0 ||
      fstatat(dir_fd, "target.saved", &named, AT_SYMLINK_NOFOLLOW) != 0) {
    perror("install upload pathname replacement");
    goto out;
  }

  errno = 0;
  if (ftp_acl_path_verify_upload_file_entry_at(dir_fd, "target", &opened) == 0 ||
      errno != ESTALE || opened.st_dev != named.st_dev ||
      opened.st_ino != named.st_ino ||
      (replacement.st_dev == opened.st_dev && replacement.st_ino == opened.st_ino)) {
    fprintf(stderr, "upload descriptor was accepted after its authorized leaf was replaced\n");
    goto out;
  }

  result = 0;
out:
  if (replacement_fd >= 0)
    close(replacement_fd);
  if (file_fd >= 0)
    close(file_fd);
  if (dir_fd >= 0) {
    (void)unlinkat(dir_fd, "target", 0);
    (void)unlinkat(dir_fd, "target.saved", 0);
    (void)unlinkat(dir_fd, "hardlink", 0);
    close(dir_fd);
  }
  if (rmdir(root) != 0 && result == 0) {
    perror("remove upload identity fixture");
    result = 1;
  }
  return result;
}


int
main(void)
{
  char template[] = "/tmp/ftp-acl-policy-XXXXXX";
  char cwd[PATH_MAX], root[PATH_MAX], a[PATH_MAX], b[PATH_MAX];
  char alias[PATH_MAX], path[PATH_MAX], parent[PATH_MAX], resolved[PATH_MAX];
  char file_a[PATH_MAX], file_b[PATH_MAX], link_file[PATH_MAX];
  char hardlink_file[PATH_MAX];
  char broken_link[PATH_MAX], dir_b[PATH_MAX], dir_alias[PATH_MAX];
  char metadata_file[PATH_MAX], metadata_alias[PATH_MAX];
  char metadata_hardlink[PATH_MAX];
  char new_file[PATH_MAX], leaf[PATH_MAX];
  char held_a[PATH_MAX], race_link[PATH_MAX];
  char rollback_path[PATH_MAX], rollback_saved[PATH_MAX];
  char cleanup_dir_leaf[96], cleanup_dir_path[PATH_MAX];
  char cleanup_alias[PATH_MAX];
  char tiny[2];
  char marker_path[PATH_MAX], marker_small[256], long_mount_path[257];
  int cleanup_allowed, dir_fd, race_fd, rollback_fd, replacement_fd;
  int metadata_dir_fd;
  int upload_dir_fd, upload_fd, existing_upload_fd;
  int upload_fifo_reader_fd;
  int append_fd_a, append_fd_b, rest_append_fd;
  int duplicate_cleanup_allowed;
  int existing_dir_fd, existing_file_fd, remove_parent_fd;
  int child_parent_fd, child_dir_fd;
  int rename_source_fd, rename_destination_fd, metadata_fd;
  int metadata_original_fd, metadata_replacement_fd, metadata_seed_fd;
  char existing_leaf[PATH_MAX], readback[16];
  char link_target[PATH_MAX];
  char remove_link[PATH_MAX], remove_dir_link[PATH_MAX], empty_dir[PATH_MAX];
  char rename_source[PATH_MAX], rename_destination[PATH_MAX];
  char rename_link[PATH_MAX], rename_link_destination[PATH_MAX];
  char rename_dir[PATH_MAX], rename_dir_link[PATH_MAX];
  char rename_parent_a[PATH_MAX], rename_parent_b[PATH_MAX];
  char fifo_file[PATH_MAX];
  ssize_t read_length, link_target_length;
  struct stat st, canonical_st, cleanup_st, replacement_st;
  char *created;

  if (test_special_device_nodes_rejected_before_open() != 0 ||
      test_upload_descriptor_identity_revalidation() != 0 ||
      test_share_read_permission_policy() != 0 ||
      test_hidden_share_marker_fails_closed() != 0 ||
      test_write_entry_canonical_parent_metadata() != 0 ||
      test_share_permission_records() != 0 ||
      test_rename_source_entry_stat() != 0 ||
      test_account_permission_path_builder() != 0 ||
      ftp_acl_path_cleanup_directory_name(cleanup_dir_leaf,
                                          sizeof(cleanup_dir_leaf)) != 0)
    return 1;

  if (!ftp_acl_path_is_internal_metadata("/mnt/.__folder_list.txt") ||
      !ftp_acl_path_is_internal_metadata(".__alice_var.txt") ||
      !ftp_acl_path_is_internal_metadata("/mnt/.hidden") ||
      !ftp_acl_path_is_internal_metadata(".hidden") ||
      !ftp_acl_path_is_internal_metadata("/mnt/share/.hidden") ||
      ftp_acl_path_is_internal_metadata("/mnt/share/.__notes.txt") ||
      !ftp_acl_path_is_internal_metadata("/mnt/share/.__vsftpd_cleanup_123") ||
      !ftp_acl_path_is_internal_metadata("/mnt/share/.__vsftpd_cleanup_123/partial.bin") ||
      ftp_acl_path_is_internal_metadata("/mnt/share/.visible-file") ||
      ftp_acl_path_is_internal_metadata("/mnt/.hidden-copy") ||
      ftp_acl_path_is_internal_metadata("/mnt/.__alice_var.tx")) {
    fprintf(stderr, "reserved FTP metadata classification failed\n");
    return 1;
  }
  if (ftp_acl_path_build_child_path("/mnt/usb", ".hidden",
                                    marker_path, sizeof(marker_path)) != 0 ||
      strcmp(marker_path, "/mnt/usb/.hidden") != 0) {
    fprintf(stderr, "hidden-share marker path construction failed\n");
    return 1;
  }
  memset(long_mount_path, 'm', sizeof(long_mount_path) - 1);
  long_mount_path[0] = '/';
  long_mount_path[sizeof(long_mount_path) - 1] = '\0';
  errno = 0;
  if (ftp_acl_path_build_child_path(long_mount_path, ".hidden",
                                    marker_small, sizeof(marker_small)) == 0 ||
      errno != ENAMETOOLONG ||
      ftp_acl_path_build_child_path(long_mount_path, ".hidden",
                                    marker_path, sizeof(marker_path)) != 0 ||
      strlen(marker_path) != 264 ||
      strcmp(marker_path + 256, "/.hidden") != 0) {
    fprintf(stderr, "hidden-share marker path truncation policy failed\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_build_child_path("/mnt/usb", "bad/name",
                                    marker_path, sizeof(marker_path)) == 0 ||
      errno != EINVAL) {
    fprintf(stderr, "hidden-share marker accepted an invalid leaf\n");
    return 1;
  }
  expect_parent("file", ".");
  expect_parent("share/file", "share");
  expect_parent("../share/file", "../share");
  expect_parent("/share/file", "/share");
  expect_parent("/share/dir/", "/share");
  expect_parent("/", "/");
  expect_parent("////", "/");
  if (ftp_acl_path_parent("", parent, sizeof(parent)) == 0 ||
      ftp_acl_path_parent(NULL, parent, sizeof(parent)) == 0 ||
      ftp_acl_path_parent("/long/path", tiny, sizeof(tiny)) == 0) {
    fprintf(stderr, "invalid path/buffer accepted\n"); return 1;
  }
  if (vsf_listing_entry_limit_reached(
          VSF_LISTING_MAX_ENTRIES_PER_DIR - 1, 0) ||
      !vsf_listing_entry_limit_reached(VSF_LISTING_MAX_ENTRIES_PER_DIR, 0) ||
      !vsf_listing_entry_limit_reached(0, VSF_LISTING_MAX_ENTRIES_TOTAL) ||
      vsf_listing_depth_limit_reached(VSF_LISTING_MAX_DEPTH - 1, 1) ||
      !vsf_listing_depth_limit_reached(VSF_LISTING_MAX_DEPTH, 1) ||
      vsf_listing_depth_limit_reached(VSF_LISTING_MAX_DEPTH, 0)) {
    fprintf(stderr, "FTP listing resource limits are inconsistent\n");
    return 1;
  }
  if (strcmp(VSF_LISTING_STAT_COMPLETE_TEXT, "End of status") != 0 ||
      strcmp(VSF_LISTING_STAT_INCOMPLETE_TEXT,
             "End of status (listing unavailable or incomplete)") != 0) {
    fprintf(stderr, "FTP STAT completion message policy failed\n");
    return 1;
  }
  if (!getcwd(cwd, sizeof(cwd)) || !(created = mkdtemp(template))) {
    perror("prepare fixture"); return 1;
  }
  if (snprintf(root, sizeof(root), "%s", created) < 0 ||
      strlen(created) >= sizeof(root)) {
    fprintf(stderr, "fixture path overflow\n"); return 1;
  }
  checked_path(a, sizeof(a), root, "shareA");
  checked_path(b, sizeof(b), root, "shareB");
  checked_path(alias, sizeof(alias), root, "alias");
  if (mkdir(a, 0700) || mkdir(b, 0700) || symlink(b, alias)) {
    perror("create fixture"); return 1;
  }
  checked_path(path, sizeof(path), a, "file");
  if (ftp_acl_path_resolve_parent(path, parent, sizeof(parent),
                                  resolved, sizeof(resolved)) ||
      strcmp(resolved, a)) {
    fprintf(stderr, "absolute parent resolution failed\n"); return 1;
  }
  checked_path(path, sizeof(path), alias, "file");
  if (ftp_acl_path_resolve_parent(path, parent, sizeof(parent),
                                  resolved, sizeof(resolved)) ||
      strcmp(resolved, b)) {
    fprintf(stderr, "symlinked parent was not canonicalized\n"); return 1;
  }
  if (chdir(a) || ftp_acl_path_resolve_parent("../shareB/file", parent,
        sizeof(parent), resolved, sizeof(resolved)) || strcmp(resolved, b)) {
    fprintf(stderr, "relative traversal parent was not canonicalized\n"); return 1;
  }
  if (chdir(cwd) || ftp_acl_path_resolve_parent("/nonexistent-parent/file",
        parent, sizeof(parent), resolved, sizeof(resolved)) == 0) {
    fprintf(stderr, "cwd restore or missing-parent rejection failed\n"); return 1;
  }

  checked_path(file_a, sizeof(file_a), a, "owned.txt");
  checked_path(file_b, sizeof(file_b), b, "protected.txt");
  checked_path(link_file, sizeof(link_file), a, "cross-share-link");
  checked_path(hardlink_file, sizeof(hardlink_file), a, "cross-share-hardlink");
  checked_path(broken_link, sizeof(broken_link), a, "dangling-link");
  checked_path(dir_b, sizeof(dir_b), b, "subdir");
  checked_path(dir_alias, sizeof(dir_alias), a, "directory-link");
  checked_path(metadata_file, sizeof(metadata_file), root, ".__alice_var.txt");
  checked_path(metadata_alias, sizeof(metadata_alias), a, "metadata-alias");
  checked_path(metadata_hardlink, sizeof(metadata_hardlink), a, "metadata-hardlink");
  checked_path(remove_link, sizeof(remove_link), a, "remove-link");
  checked_path(remove_dir_link, sizeof(remove_dir_link), a, "remove-dir-link");
  checked_path(empty_dir, sizeof(empty_dir), a, "empty-dir");
  create_fixture_file(file_a);
  create_fixture_file(file_b);
  if (chdir(b) ||
      ftp_acl_path_build_child_path(a, "owned.txt", resolved, sizeof(resolved)) != 0 ||
      strcmp(resolved, file_a) != 0 ||
      ftp_acl_path_build_child_path(a, "../owned.txt", resolved,
                                    sizeof(resolved)) == 0 ||
      ftp_acl_path_build_child_path(a, "bad/name", resolved,
                                    sizeof(resolved)) == 0 ||
      chdir(cwd) != 0) {
    fprintf(stderr, "listing child path did not honor the canonical base or accepted traversal\n");
    return 1;
  }

  create_fixture_file(metadata_file);
  if (mkdir(dir_b, 0700) || symlink(file_b, link_file) ||
      symlink("/no-such-ftp-acl-target", broken_link) ||
      symlink(dir_b, dir_alias) || symlink(metadata_file, metadata_alias) ||
      symlink(file_b, remove_link) || symlink(dir_b, remove_dir_link) ||
      mkdir(empty_dir, 0700)) {
    perror("create symlink/removal fixtures"); return 1;
  }
  child_parent_fd = ftp_acl_path_open_verified_directory(a);
  if (child_parent_fd < 0 ||
      ftp_acl_path_resolve_listing_symlink(child_parent_fd, "directory-link",
          resolved, sizeof(resolved)) != 0 ||
      strcmp(resolved, dir_b) != 0) {
    fprintf(stderr, "FTP listing symlink target was not canonicalized\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_resolve_listing_symlink(child_parent_fd, "metadata-alias",
          resolved, sizeof(resolved)) == 0 || errno != EACCES) {
    fprintf(stderr, "FTP listing exposed an internal-metadata symlink\n");
    return 1;
  }
  if (ftp_acl_path_resolve_listing_symlink(child_parent_fd, "dangling-link",
          resolved, sizeof(resolved)) == 0) {
    fprintf(stderr, "FTP listing accepted a dangling symlink target\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_resolve_listing_symlink(child_parent_fd, "owned.txt",
          resolved, sizeof(resolved)) == 0 || errno != EINVAL ||
      close(child_parent_fd) != 0) {
    fprintf(stderr, "FTP listing symlink resolver accepted a regular file\n");
    return 1;
  }

  checked_path(fifo_file, sizeof(fifo_file), a, "acl-config-fifo");
  if (mkfifo(fifo_file, 0600) != 0) {
    perror("create ACL config FIFO fixture"); return 1;
  }
  metadata_fd = ftp_acl_path_open_bounded_regular_file(
      metadata_file, 16 * 1024 * 1024, &st);
  if (metadata_fd < 0 || !S_ISREG(st.st_mode) || st.st_size <= 0 ||
      close(metadata_fd) != 0) {
    fprintf(stderr, "regular ACL config file was not opened and verified\n");
    return 1;
  }
  if (link(metadata_file, metadata_hardlink) != 0) {
    perror("create hard-linked ACL metadata fixture");
    return 1;
  }
  errno = 0;
  metadata_fd = ftp_acl_path_open_bounded_regular_file(
      metadata_file, 16 * 1024 * 1024, &st);
  if (metadata_fd >= 0 || errno != EACCES) {
    if (metadata_fd >= 0) close(metadata_fd);
    fprintf(stderr, "hard-linked ACL metadata was accepted through pathname\\n");
    return 1;
  }
  if (ftp_acl_path_open_bounded_regular_file(
          fifo_file, 16 * 1024 * 1024, &st) >= 0) {
    fprintf(stderr, "ACL config FIFO was accepted (or blocked the reader)\n");
    return 1;
  }
  if (ftp_acl_path_open_bounded_regular_file(
          metadata_alias, 16 * 1024 * 1024, &st) >= 0) {
    fprintf(stderr, "ACL config symlink was followed\\n");
    return 1;
  }
  checked_path(path, sizeof(path), dir_alias, ".__alice_var.txt");
  checked_path(marker_path, sizeof(marker_path), dir_b, ".__alice_var.txt");
  create_fixture_file(marker_path);
  metadata_fd = ftp_acl_path_open_bounded_regular_file(
      path, 16 * 1024 * 1024, &st);
  if (metadata_fd >= 0) {
    close(metadata_fd);
    fprintf(stderr, "ACL config symlinked parent was followed\\n");
    return 1;
  }
  if (unlink(marker_path) != 0) {
    perror("remove symlinked-parent ACL fixture");
    return 1;
  }
  if (ftp_acl_path_open_bounded_regular_file(metadata_file, 1, &st) >= 0) {
    fprintf(stderr, "oversized ACL config fixture was accepted\n");
    return 1;
  }
  metadata_dir_fd = ftp_acl_path_open_verified_directory(root);
  if (metadata_dir_fd < 0) {
    perror("pin hard-linked ACL metadata root");
    return 1;
  }
  errno = 0;
  metadata_fd = ftp_acl_path_open_bounded_regular_file_at(
      metadata_dir_fd, ".__alice_var.txt", 16 * 1024 * 1024, &st);
  if (metadata_fd >= 0 || errno != EACCES) {
    if (metadata_fd >= 0) close(metadata_fd);
    close(metadata_dir_fd);
    fprintf(stderr, "descriptor-relative ACL metadata read accepted a hard link\\n");
    return 1;
  }
  if (close(metadata_dir_fd) != 0 || unlink(metadata_hardlink) != 0) {
    perror("close/unlink hard-linked ACL metadata fixture");
    return 1;
  }

  metadata_dir_fd = ftp_acl_path_open_verified_directory(root);
  if (metadata_dir_fd < 0) {
    perror("pin ACL metadata entry replacement fixture");
    return 1;
  }
  metadata_fd = ftp_acl_path_open_bounded_regular_file_at(
      metadata_dir_fd, ".__alice_var.txt", 16 * 1024 * 1024, &st);
  if (metadata_fd < 0 ||
      renameat(metadata_dir_fd, ".__alice_var.txt",
               metadata_dir_fd, ".__alice_var.saved") != 0) {
    perror("open and rename ACL metadata entry");
    return 1;
  }
  metadata_seed_fd = openat(metadata_dir_fd, ".__alice_var.txt",
      O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (metadata_seed_fd < 0 ||
      write(metadata_seed_fd, "replacement\n", 12) != 12) {
    perror("publish replacement ACL metadata entry");
    return 1;
  }
  {
    struct stat opened_stat;

    errno = 0;
    if (fstat(metadata_fd, &opened_stat) != 0 ||
        ftp_acl_path_verify_opened_file_entry_at(
            metadata_dir_fd, ".__alice_var.txt", &opened_stat) == 0 ||
        errno != EAGAIN) {
      fprintf(stderr,
          "ACL metadata entry replacement after open was accepted\n");
      return 1;
    }
  }
  if (close(metadata_fd) != 0 || close(metadata_seed_fd) != 0 ||
      unlinkat(metadata_dir_fd, ".__alice_var.txt", 0) != 0 ||
      renameat(metadata_dir_fd, ".__alice_var.saved",
               metadata_dir_fd, ".__alice_var.txt") != 0 ||
      close(metadata_dir_fd) != 0) {
    perror("restore ACL metadata entry replacement fixture");
    return 1;
  }

  metadata_dir_fd = ftp_acl_path_open_verified_directory(a);
  if (metadata_dir_fd < 0) {
    perror("pin ACL metadata symlink/FIFO fixtures");
    return 1;
  }
  if (ftp_acl_path_open_bounded_regular_file_at(
          metadata_dir_fd, "metadata-alias", 16 * 1024 * 1024, &st) >= 0) {
    close(metadata_dir_fd);
    fprintf(stderr, "descriptor-relative ACL metadata read followed a symlink\n");
    return 1;
  }
  if (ftp_acl_path_open_bounded_regular_file_at(
          metadata_dir_fd, "acl-config-fifo", 16 * 1024 * 1024, &st) >= 0) {
    close(metadata_dir_fd);
    fprintf(stderr, "descriptor-relative ACL metadata read accepted a FIFO\n");
    return 1;
  }
  if (close(metadata_dir_fd) != 0) {
    perror("close ACL metadata fixture directory");
    return 1;
  }

  /*
   * LIST metadata must be obtained relative to the directory descriptor:
   * lstat semantics retain symlink identity and readlinkat sees its target.
   */
  child_parent_fd = ftp_acl_path_open_verified_directory(a);
  if (child_parent_fd < 0 ||
      fstatat(child_parent_fd, "cross-share-link", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || !S_ISLNK(st.st_mode)) {
    fprintf(stderr, "descriptor-relative lstat did not preserve symlink entry identity\n");
    return 1;
  }
  link_target_length = readlinkat(child_parent_fd, "cross-share-link",
                                  link_target, sizeof(link_target) - 1);
  if (link_target_length < 0 ||
      (size_t) link_target_length >= sizeof(link_target)) {
    fprintf(stderr, "descriptor-relative readlink failed\n");
    return 1;
  }
  link_target[link_target_length] = '\0';
  if (strcmp(link_target, file_b) != 0 || close(child_parent_fd) != 0) {
    fprintf(stderr, "descriptor-relative readlink returned the wrong target\n");
    return 1;
  }

  /*
   * Recursive listing must open direct child directories through the pinned
   * parent and must not follow a directory symlink substituted for a child.
   */
  child_parent_fd = ftp_acl_path_open_verified_directory(b);
  child_dir_fd = child_parent_fd < 0 ? -1 :
      ftp_acl_path_open_child_directory(child_parent_fd, "subdir");
  if (child_dir_fd < 0 || fstat(child_dir_fd, &st) != 0 ||
      stat(dir_b, &canonical_st) != 0 || !S_ISDIR(st.st_mode) ||
      st.st_dev != canonical_st.st_dev || st.st_ino != canonical_st.st_ino) {
    fprintf(stderr, "recursive child open did not pin the direct directory\n");
    return 1;
  }
  if (close(child_dir_fd) != 0 || close(child_parent_fd) != 0) {
    perror("close recursive child directory fixture");
    return 1;
  }
  child_parent_fd = ftp_acl_path_open_verified_directory(a);
  if (child_parent_fd < 0) {
    perror("open recursive symlink parent");
    return 1;
  }
  child_dir_fd = ftp_acl_path_open_child_directory(child_parent_fd,
                                                    "directory-link");
  if (child_dir_fd >= 0) {
    close(child_dir_fd);
    close(child_parent_fd);
    fprintf(stderr, "recursive child open followed a substituted directory symlink\n");
    return 1;
  }
  if (close(child_parent_fd) != 0) {
    perror("close recursive symlink parent");
    return 1;
  }

  /*
   * DELE must unlink the final symlink itself; RMD must not follow a symlink
   * to a directory. The same helper also supports removing an empty directory.
   */
  remove_parent_fd = ftp_acl_path_open_verified_directory(a);
  if (remove_parent_fd < 0 ||
      ftp_acl_path_remove_entry(remove_parent_fd, "remove-link", 0) != 0 ||
      lstat(remove_link, &st) == 0 || stat(file_b, &st) != 0) {
    fprintf(stderr, "DELE removed symlink target instead of link entry\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_remove_entry(remove_parent_fd, "remove-dir-link", 1) == 0 ||
      lstat(remove_dir_link, &st) != 0 || stat(dir_b, &st) != 0) {
    fprintf(stderr, "RMD followed or removed a final directory symlink\n");
    return 1;
  }
  if (ftp_acl_path_remove_entry(remove_parent_fd, "remove-dir-link", 0) != 0 ||
      lstat(remove_dir_link, &st) == 0) {
    fprintf(stderr, "DELE could not remove the directory symlink entry\n");
    return 1;
  }
  if (ftp_acl_path_remove_entry(remove_parent_fd, "empty-dir", 1) != 0 ||
      lstat(empty_dir, &st) == 0) {
    fprintf(stderr, "RMD could not remove an empty directory entry\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_remove_entry(remove_parent_fd, ".__alice_var.txt", 0) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "descriptor-relative removal accepted reserved metadata\n");
    return 1;
  }
  if (ftp_acl_path_make_directory_at(remove_parent_fd, "mkdir-created", 0777) != 0 ||
      fstatat(remove_parent_fd, "mkdir-created", &st, AT_SYMLINK_NOFOLLOW) != 0 ||
      !S_ISDIR(st.st_mode)) {
    fprintf(stderr, "descriptor-relative MKD did not create directory\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_make_directory_at(remove_parent_fd, ".__alice_var.txt", 0777) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "descriptor-relative MKD accepted reserved metadata\n");
    return 1;
  }
  if (ftp_acl_path_remove_entry(remove_parent_fd, "mkdir-created", 1) != 0) {
    fprintf(stderr, "descriptor-relative MKD fixture cleanup failed\n");
    return 1;
  }
  if (close(remove_parent_fd) != 0) {
    perror("close removal fixture directory");
    return 1;
  }
  checked_path(rename_source, sizeof(rename_source), a, "rename-source.txt");
  checked_path(rename_destination, sizeof(rename_destination), b, "rename-destination.txt");
  checked_path(rename_link, sizeof(rename_link), a, "rename-link");
  checked_path(rename_link_destination, sizeof(rename_link_destination), b,
               "rename-link-moved");
  checked_path(rename_dir, sizeof(rename_dir), a, "rename-directory");
  checked_path(rename_dir_link, sizeof(rename_dir_link), a, "rename-directory-link");
  checked_path(rename_parent_a, sizeof(rename_parent_a), root, "shareA-held-rename");
  checked_path(rename_parent_b, sizeof(rename_parent_b), root, "shareB-held-rename");
  create_fixture_file(rename_source);
  create_fixture_file(rename_destination);
  if (symlink(file_b, rename_link) != 0 || mkdir(rename_dir, 0700) != 0 ||
      symlink(rename_dir, rename_dir_link) != 0) {
    perror("create rename fixtures");
    return 1;
  }
  if (ftp_acl_path_resolve_rename_entry(rename_link, resolved, sizeof(resolved),
                                        existing_leaf, sizeof(existing_leaf)) != 0 ||
      strcmp(resolved, a) || strcmp(existing_leaf, "rename-link")) {
    fprintf(stderr, "rename resolver followed an ordinary final symlink\n");
    return 1;
  }
  if (snprintf(path, sizeof(path), "%s/", rename_dir_link) < 0 ||
      ftp_acl_path_resolve_rename_entry(path, resolved, sizeof(resolved),
          existing_leaf, sizeof(existing_leaf)) != 0 ||
      strcmp(resolved, a) || strcmp(existing_leaf, "rename-directory")) {
    fprintf(stderr, "rename resolver did not follow trailing-slash directory link\n");
    return 1;
  }
  if (ftp_acl_path_resolve_rename_entry(metadata_file, resolved,
          sizeof(resolved), existing_leaf, sizeof(existing_leaf)) == 0 ||
      ftp_acl_path_resolve_rename_entry("/share/.", resolved,
          sizeof(resolved), existing_leaf, sizeof(existing_leaf)) == 0 ||
      ftp_acl_path_resolve_rename_entry("/share/..", resolved,
          sizeof(resolved), existing_leaf, sizeof(existing_leaf)) == 0) {
    fprintf(stderr, "rename resolver accepted metadata or dot entries\n");
    return 1;
  }
  if (snprintf(path, sizeof(path), "%s/", rename_source) < 0 ||
      ftp_acl_path_resolve_rename_entry(path, resolved, sizeof(resolved),
          existing_leaf, sizeof(existing_leaf)) == 0) {
    fprintf(stderr, "rename resolver accepted a trailing slash on a regular file\n");
    return 1;
  }

  rename_source_fd = ftp_acl_path_open_verified_directory(a);
  rename_destination_fd = ftp_acl_path_open_verified_directory(b);
  if (rename_source_fd < 0 || rename_destination_fd < 0 ||
      stat(rename_source, &canonical_st) != 0 ||
      ftp_acl_path_rename_entry(rename_source_fd, "rename-source.txt",
          rename_destination_fd, "rename-destination.txt") != 0 ||
      stat(rename_destination, &st) != 0 ||
      st.st_dev != canonical_st.st_dev || st.st_ino != canonical_st.st_ino) {
    fprintf(stderr, "cross-directory renameat or overwrite semantics failed\n");
    return 1;
  }
  if (lstat(rename_source, &st) == 0) {
    fprintf(stderr, "renameat left its source entry behind\n");
    return 1;
  }

  /*
   * Directory link counts naturally exceed one. The quarantine path must
   * preserve ordinary cross-share directory rename semantics.
   */
  if (fstatat(rename_source_fd, "rename-directory", &st,
              AT_SYMLINK_NOFOLLOW) != 0 ||
      !S_ISDIR(st.st_mode) || st.st_nlink <= 1 ||
      ftp_acl_path_rename_entry(rename_source_fd, "rename-directory",
          rename_destination_fd, "rename-directory-moved") != 0 ||
      fstatat(rename_destination_fd, "rename-directory-moved", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || !S_ISDIR(st.st_mode) ||
      ftp_acl_path_rename_entry(rename_destination_fd,
          "rename-directory-moved", rename_source_fd,
          "rename-directory") != 0 ||
      fstatat(rename_source_fd, "rename-directory", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || !S_ISDIR(st.st_mode) ||
      lstat(rename_dir_link, &st) != 0 || !S_ISLNK(st.st_mode)) {
    fprintf(stderr, "renameat rejected a directory with multiple links\n");
    return 1;
  }

  /*
   * A destination publication failure must restore the original source leaf
   * rather than strand the entry in the private quarantine directory.
   */
  {
    int restore_source_fd, blocked_destination_fd, rename_status, rename_errno;
    restore_source_fd = openat(rename_source_fd, "rename-restore.txt",
        O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (restore_source_fd < 0 ||
        write(restore_source_fd, "restore", 7) != 7 ||
        close(restore_source_fd) != 0) {
      perror("create failed-rename restoration fixture");
      return 1;
    }
    blocked_destination_fd = open(file_b, O_RDONLY | O_CLOEXEC);
    if (blocked_destination_fd < 0) {
      perror("open non-directory rename destination");
      return 1;
    }
    errno = 0;
    rename_status = ftp_acl_path_rename_entry(rename_source_fd,
        "rename-restore.txt", blocked_destination_fd, "not-a-directory");
    rename_errno = errno;
    if (rename_status == 0 || rename_errno != ENOTDIR ||
        fstatat(rename_source_fd, "rename-restore.txt", &st,
                AT_SYMLINK_NOFOLLOW) != 0 ||
        !S_ISREG(st.st_mode) || st.st_nlink != 1) {
      close(blocked_destination_fd);
      fprintf(stderr, "failed rename publication did not restore its source entry\n");
      return 1;
    }
    if (close(blocked_destination_fd) != 0 ||
        unlinkat(rename_source_fd, "rename-restore.txt", 0) != 0) {
      perror("remove failed-rename restoration fixture");
      return 1;
    }
  }

  /*
   * Do not move a multiply-linked file from one ACL share into another.
   * Otherwise a remaining external name can be laundered across the share
   * boundary when its link count later drops.
   */
  if (link(file_b, hardlink_file) != 0) {
    perror("create hard-linked rename source");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_rename_entry(rename_source_fd, "cross-share-hardlink",
          rename_destination_fd, "cross-share-hardlink-moved") == 0 ||
      errno != EACCES) {
    fprintf(stderr, "renameat moved a multiply-linked file across shares\n");
    return 1;
  }
  if (lstat(hardlink_file, &st) != 0 || st.st_nlink != 2 ||
      lstat(file_b, &st) != 0 || st.st_nlink != 2 ||
      lstat(rename_destination, &st) != 0 ||
      fstatat(rename_destination_fd, "cross-share-hardlink-moved", &st,
              AT_SYMLINK_NOFOLLOW) == 0 || errno != ENOENT) {
    fprintf(stderr, "hard-linked rename rejection changed source or destination\n");
    return 1;
  }
  if (unlink(hardlink_file) != 0) {
    perror("remove hard-linked rename source");
    return 1;
  }
  if (ftp_acl_path_rename_entry(rename_source_fd, "rename-link",
          rename_destination_fd, "rename-link-moved") != 0 ||
      lstat(rename_link_destination, &st) != 0 || !S_ISLNK(st.st_mode) ||
      stat(file_b, &st) != 0 || !S_ISREG(st.st_mode)) {
    fprintf(stderr, "renameat followed the final symlink instead of moving it\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_rename_entry(rename_source_fd, ".__alice_var.txt",
          rename_destination_fd, "not-moved") == 0 || errno != EACCES) {
    fprintf(stderr, "renameat allowed a reserved source leaf\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_rename_entry(rename_source_fd, "rename-directory",
          rename_destination_fd, ".__alice_var.txt") == 0 || errno != EACCES) {
    fprintf(stderr, "renameat allowed a reserved destination leaf\n");
    return 1;
  }
  if (ftp_acl_path_rename_entry(rename_source_fd, ".",
          rename_destination_fd, "invalid-dot") == 0) {
    fprintf(stderr, "renameat allowed a dot source leaf\n");
    return 1;
  }

  {
    int fd_a = openat(rename_source_fd, "pinned-source",
                      O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
    int fd_b = openat(rename_destination_fd, "pinned-source",
                      O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd_a < 0 || fd_b < 0 || write(fd_a, "source", 6) != 6 ||
        write(fd_b, "decoy", 5) != 5 || close(fd_a) != 0 || close(fd_b) != 0) {
      perror("create pinned rename source and decoy");
      return 1;
    }
  }
  if (rename(a, rename_parent_a) != 0 || rename(b, rename_parent_b) != 0 ||
      symlink(rename_parent_b, a) != 0 || symlink(rename_parent_a, b) != 0 ||
      ftp_acl_path_rename_entry(rename_source_fd, "pinned-source",
          rename_destination_fd, "pinned-source-moved") != 0) {
    perror("rename through replaced source and destination paths");
    return 1;
  }
  checked_path(path, sizeof(path), rename_parent_a, "pinned-source");
  if (lstat(path, &st) == 0) {
    fprintf(stderr, "renameat used the replaced source pathname\n");
    return 1;
  }
  checked_path(path, sizeof(path), rename_parent_b, "pinned-source-moved");
  if (stat(path, &st) != 0 || st.st_size != 6) {
    fprintf(stderr, "renameat did not use both pinned parent descriptors\n");
    return 1;
  }
  checked_path(path, sizeof(path), rename_parent_b, "pinned-source");
  if (stat(path, &st) != 0 || st.st_size != 5) {
    fprintf(stderr, "renameat moved the decoy from the replaced source path\n");
    return 1;
  }
  if (unlink(path) != 0) {
    perror("remove pinned rename decoy");
    return 1;
  }
  checked_path(path, sizeof(path), rename_parent_b, "pinned-source-moved");
  if (unlink(path) != 0 ||
      unlinkat(rename_source_fd, "rename-directory-link", 0) != 0 ||
      unlinkat(rename_destination_fd, "rename-link-moved", 0) != 0 ||
      unlinkat(rename_destination_fd, "rename-destination.txt", 0) != 0 ||
      unlinkat(rename_source_fd, "rename-directory", AT_REMOVEDIR) != 0 ||
      unlinkat(rename_source_fd, cleanup_dir_leaf, AT_REMOVEDIR) != 0 ||
      unlinkat(rename_destination_fd, cleanup_dir_leaf, AT_REMOVEDIR) != 0) {
    perror("remove rename fixtures through pinned descriptors");
    return 1;
  }
  close(rename_source_fd);
  close(rename_destination_fd);
  if (unlink(a) != 0 || unlink(b) != 0 ||
      rename(rename_parent_a, a) != 0 || rename(rename_parent_b, b) != 0) {
    perror("restore pinned rename directories");
    return 1;
  }
  if (ftp_acl_path_resolve_existing_parent(file_a, resolved, sizeof(resolved)) ||
      strcmp(resolved, a)) {
    fprintf(stderr, "existing file parent resolution failed\n"); return 1;
  }
  if (ftp_acl_path_resolve_existing_parent(link_file, resolved, sizeof(resolved)) ||
      strcmp(resolved, b)) {
    fprintf(stderr, "read through cross-share symlink was not canonicalized\n"); return 1;
  }
  if (ftp_acl_path_resolve_write_parent(link_file, resolved, sizeof(resolved)) ||
      strcmp(resolved, b)) {
    fprintf(stderr, "write through cross-share symlink was not canonicalized\n"); return 1;
  }
  if (ftp_acl_path_resolve_existing_entry(link_file, resolved, sizeof(resolved),
                                           existing_leaf, sizeof(existing_leaf)) ||
      strcmp(resolved, b) || strcmp(existing_leaf, "protected.txt")) {
    fprintf(stderr, "existing final symlink target was not canonicalized\n");
    return 1;
  }
  existing_dir_fd = ftp_acl_path_open_verified_directory(resolved);
  if (existing_dir_fd < 0) {
    perror("pin existing target directory");
    return 1;
  }
  existing_file_fd = ftp_acl_path_open_existing_file(existing_dir_fd,
                                                      existing_leaf, 0);
  if (existing_file_fd < 0 || fstat(existing_file_fd, &st) != 0 ||
      stat(file_b, &canonical_st) != 0 ||
      st.st_dev != canonical_st.st_dev || st.st_ino != canonical_st.st_ino) {
    fprintf(stderr, "descriptor-relative existing target open failed\n");
    return 1;
  }
  close(existing_file_fd);
  existing_file_fd = ftp_acl_path_open_existing_file(existing_dir_fd,
                                                       existing_leaf, 1);
  if (existing_file_fd < 0 || fstat(existing_file_fd, &st) != 0 ||
      (fcntl(existing_file_fd, F_GETFL) & O_PATH) != O_PATH ||
      st.st_dev != canonical_st.st_dev || st.st_ino != canonical_st.st_ino) {
    fprintf(stderr, "stat-only descriptor did not pin the regular target\n");
    return 1;
  }
  close(existing_file_fd);
  close(existing_dir_fd);

  /*
   * A hard link in shareA to a file physically stored in shareB must not be
   * readable, stat-able, or writable by an ACL path resolved in either share.
   */
  if (link(file_b, hardlink_file) != 0) {
    perror("create cross-share hard-link fixture");
    return 1;
  }
  existing_dir_fd = ftp_acl_path_open_verified_directory(a);
  if (existing_dir_fd < 0) {
    perror("open cross-share hard-link target directory");
    return 1;
  }
  errno = 0;
  existing_file_fd = ftp_acl_path_open_existing_file(
      existing_dir_fd, "cross-share-hardlink", 0);
  if (existing_file_fd >= 0 || errno != EACCES) {
    if (existing_file_fd >= 0)
      close(existing_file_fd);
    fprintf(stderr, "cross-share hard link was readable through its protected pathname\n");
    return 1;
  }
  errno = 0;
  existing_file_fd = ftp_acl_path_open_existing_file(
      existing_dir_fd, "cross-share-hardlink", 1);
  if (existing_file_fd >= 0 || errno != EACCES) {
    if (existing_file_fd >= 0)
      close(existing_file_fd);
    fprintf(stderr, "cross-share hard link was stat-able through its protected pathname\n");
    return 1;
  }
  cleanup_allowed = 1;
  errno = 0;
  upload_fd = ftp_acl_path_open_upload_entry(
      existing_dir_fd, "cross-share-hardlink", 0, 0, 0600, &cleanup_allowed);
  if (upload_fd >= 0 || errno != EACCES || cleanup_allowed) {
    if (upload_fd >= 0)
      close(upload_fd);
    fprintf(stderr, "cross-share hard link was writable through its protected pathname\n");
    return 1;
  }
  if (fstatat(existing_dir_fd, "cross-share-hardlink", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || st.st_nlink != 2) {
    fprintf(stderr, "cross-share hard-link rejection changed the protected inode\n");
    return 1;
  }
  close(existing_dir_fd);
  if (unlink(hardlink_file) != 0) {
    perror("remove cross-share hard-link fixture");
    return 1;
  }

  if (ftp_acl_path_resolve_existing_entry(broken_link, resolved,
          sizeof(resolved), existing_leaf, sizeof(existing_leaf)) == 0 ||
      ftp_acl_path_resolve_existing_entry(metadata_alias, resolved,
          sizeof(resolved), existing_leaf, sizeof(existing_leaf)) == 0) {
    fprintf(stderr, "dangling or metadata symlink accepted for existing open\n");
    return 1;
  }

  if (ftp_acl_path_resolve_write_entry(link_file, resolved, sizeof(resolved),
                                       leaf, sizeof(leaf), &cleanup_allowed) ||
      strcmp(resolved, b) || strcmp(leaf, "protected.txt") ||
      cleanup_allowed) {
    fprintf(stderr, "canonical upload symlink target resolution failed\n"); return 1;
  }
  if (ftp_acl_path_resolve_write_parent(broken_link, resolved, sizeof(resolved)) == 0 ||
      ftp_acl_path_resolve_write_entry(broken_link, resolved, sizeof(resolved),
                                       leaf, sizeof(leaf), &cleanup_allowed) == 0) {
    fprintf(stderr, "dangling final symlink accepted for upload\n"); return 1;
  }
  if (ftp_acl_path_resolve_existing_parent(metadata_file, resolved, sizeof(resolved)) == 0 ||
      ftp_acl_path_resolve_existing_parent(metadata_alias, resolved, sizeof(resolved)) == 0 ||
      ftp_acl_path_resolve_write_parent(metadata_alias, resolved, sizeof(resolved)) == 0) {
    fprintf(stderr, "reserved metadata file or symlink alias was accepted\n"); return 1;
  }
  checked_path(new_file, sizeof(new_file), a, "new-upload.txt");
  if (ftp_acl_path_resolve_write_parent(new_file, resolved, sizeof(resolved)) ||
      strcmp(resolved, a) ||
      ftp_acl_path_resolve_write_entry(new_file, resolved, sizeof(resolved),
                                       leaf, sizeof(leaf), &cleanup_allowed) ||
      strcmp(resolved, a) || strcmp(leaf, "new-upload.txt") ||
      cleanup_allowed) {
    fprintf(stderr, "new upload preflight incorrectly authorized rollback\n"); return 1;
  }
  /*
   * Cleanup eligibility is granted only by the actual O_EXCL create, never
   * by a preflight existence check. An interrupted overwrite must preserve
   * the pre-existing file; a newly-created partial upload may be removed.
   */
  checked_path(path, sizeof(path), a, "failed-existing-upload.txt");
  existing_upload_fd = open(path, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
  if (existing_upload_fd < 0 ||
      write(existing_upload_fd, "keep", 4) != 4 ||
      close(existing_upload_fd) != 0) {
    perror("prepare existing failed-upload fixture");
    return 1;
  }
  upload_dir_fd = ftp_acl_path_open_verified_directory(a);
  if (upload_dir_fd < 0) {
    perror("open failed-upload fixture directory");
    return 1;
  }
  if (mkfifoat(upload_dir_fd, "failed-upload-fifo", 0600) != 0) {
    perror("create existing STOR FIFO fixture");
    return 1;
  }
  upload_fifo_reader_fd = openat(upload_dir_fd, "failed-upload-fifo",
                                 O_RDONLY | O_NONBLOCK | O_CLOEXEC);
  if (upload_fifo_reader_fd < 0) {
    perror("open existing STOR FIFO reader");
    return 1;
  }
  cleanup_allowed = 1;
  errno = 0;
  upload_fd = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "failed-upload-fifo", 0, 0, 0600,
      &cleanup_allowed);
  if (upload_fd >= 0 || errno != EINVAL || cleanup_allowed) {
    if (upload_fd >= 0)
      close(upload_fd);
    close(upload_fifo_reader_fd);
    fprintf(stderr, "existing STOR FIFO was accepted as a regular upload target\n");
    return 1;
  }
  if (fstatat(upload_dir_fd, "failed-upload-fifo", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || !S_ISFIFO(st.st_mode)) {
    close(upload_fifo_reader_fd);
    fprintf(stderr, "rejected STOR FIFO was modified or replaced\n");
    return 1;
  }
  if (close(upload_fifo_reader_fd) != 0 ||
      unlinkat(upload_dir_fd, "failed-upload-fifo", 0) != 0) {
    perror("clean existing STOR FIFO fixture");
    return 1;
  }

  cleanup_allowed = 1;
  upload_fd = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "failed-existing-upload.txt", 0, 0, 0600,
      &cleanup_allowed);
  if (upload_fd < 0 || cleanup_allowed) {
    fprintf(stderr, "existing STOR target became cleanup-eligible\n");
    return 1;
  }
  if (cleanup_allowed &&
      ftp_acl_path_unlink_opened_entry(upload_dir_fd,
          "failed-existing-upload.txt", upload_fd) == 0) {
    fprintf(stderr, "failed STOR cleanup removed a pre-existing file\n");
    return 1;
  }
  if (close(upload_fd) != 0) {
    perror("close existing failed-upload fixture");
    return 1;
  }
  existing_upload_fd = open(path, O_RDONLY | O_CLOEXEC);
  read_length = existing_upload_fd < 0 ? -1 : read(existing_upload_fd, readback, 4);
  if (existing_upload_fd < 0 || read_length != 4 ||
      memcmp(readback, "keep", 4) != 0 || close(existing_upload_fd) != 0) {
    fprintf(stderr, "failed STOR did not preserve pre-existing file contents\n");
    return 1;
  }

  existing_upload_fd = openat(upload_dir_fd, "appe-target.txt",
                               O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC,
                               0600);
  if (existing_upload_fd < 0 ||
      write(existing_upload_fd, "base", 4) != 4 ||
      close(existing_upload_fd) != 0) {
    perror("prepare APPE concurrency fixture");
    return 1;
  }
  append_fd_a = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "appe-target.txt", 0, 1, 0600, &cleanup_allowed);
  if (append_fd_a >= 0 && !(fcntl(append_fd_a, F_GETFL) & O_APPEND)) {
    fprintf(stderr, "ordinary APPE lost O_APPEND semantics\n");
    return 1;
  }
  if (append_fd_a < 0 || cleanup_allowed) {
    fprintf(stderr, "first APPE session could not open existing target\n");
    return 1;
  }
  append_fd_b = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "appe-target.txt", 0, 1, 0600, &cleanup_allowed);
  if (append_fd_b < 0 || cleanup_allowed) {
    fprintf(stderr, "second APPE session could not open existing target\n");
    return 1;
  }
  if (lseek(append_fd_a, 0, SEEK_SET) != 0 ||
      lseek(append_fd_b, 0, SEEK_SET) != 0 ||
      write(append_fd_a, "A", 1) != 1 ||
      write(append_fd_b, "B", 1) != 1 ||
      close(append_fd_a) != 0 || close(append_fd_b) != 0) {
    perror("exercise independent APPE file offsets");
    return 1;
  }
  existing_upload_fd = openat(upload_dir_fd, "appe-target.txt",
                              O_RDONLY | O_CLOEXEC);
  read_length = existing_upload_fd < 0 ? -1 :
      read(existing_upload_fd, readback, sizeof(readback));
  if (existing_upload_fd < 0 || read_length != 6 ||
      memcmp(readback, "baseAB", 6) != 0 ||
      close(existing_upload_fd) != 0) {
    fprintf(stderr, "concurrent APPE sessions overwrote appended data\n");
    return 1;
  }
  if (unlinkat(upload_dir_fd, "appe-target.txt", 0) != 0) {
    perror("clean APPE concurrency fixture");
    return 1;
  }

  existing_upload_fd = openat(upload_dir_fd, "appe-target.txt",
                               O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC,
                               0600);
  if (existing_upload_fd < 0 ||
      write(existing_upload_fd, "base", 4) != 4 ||
      close(existing_upload_fd) != 0) {
    perror("prepare APPE REST offset fixture");
    return 1;
  }
  rest_append_fd = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "appe-target.txt", 0, 0, 0600, &cleanup_allowed);
  if (rest_append_fd < 0 || cleanup_allowed ||
      (fcntl(rest_append_fd, F_GETFL) & O_APPEND) != 0 ||
      lseek(rest_append_fd, 2, SEEK_SET) != 2 ||
      write(rest_append_fd, "R", 1) != 1 ||
      close(rest_append_fd) != 0) {
    fprintf(stderr, "APPE with REST did not open a seekable non-append target\n");
    return 1;
  }
  existing_upload_fd = openat(upload_dir_fd, "appe-target.txt",
                              O_RDONLY | O_CLOEXEC);
  read_length = existing_upload_fd < 0 ? -1 :
      read(existing_upload_fd, readback, sizeof(readback));
  if (existing_upload_fd < 0 || read_length != 4 ||
      memcmp(readback, "baRe", 4) != 0 ||
      close(existing_upload_fd) != 0) {
    fprintf(stderr, "APPE with REST ignored the restart marker\n");
    return 1;
  }
  if (unlinkat(upload_dir_fd, "appe-target.txt", 0) != 0) {
    perror("clean APPE REST fixture");
    return 1;
  }

  upload_fd = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "failed-new-upload.txt", 0, 0, 0600, &cleanup_allowed);
  if (upload_fd < 0 || !cleanup_allowed ||
      write(upload_fd, "partial", 7) != 7 ||
      ftp_acl_path_unlink_opened_entry(upload_dir_fd,
          "failed-new-upload.txt", upload_fd) != 0 ||
      close(upload_fd) != 0) {
    fprintf(stderr, "new partial upload could not be safely rolled back\n");
    return 1;
  }
  checked_path(path, sizeof(path), a, "failed-new-upload.txt");
  if (lstat(path, &st) == 0 || errno != ENOENT) {
    fprintf(stderr, "failed new upload remained after rollback\n");
    return 1;
  }

  /*
   * A second name can appear after STOR opened a new file. Rollback must
   * retain the public entry until the cross-share hard link is removed.
   */
  upload_fd = ftp_acl_path_open_upload_entry(
      upload_dir_fd, "failed-linked-upload.txt", 0, 0, 0600,
      &cleanup_allowed);
  if (upload_fd < 0 || !cleanup_allowed ||
      write(upload_fd, "partial", 7) != 7) {
    fprintf(stderr, "could not prepare linked-upload rollback fixture\n");
    return 1;
  }
  existing_dir_fd = ftp_acl_path_open_verified_directory(b);
  if (existing_dir_fd < 0 ||
      linkat(upload_dir_fd, "failed-linked-upload.txt",
             existing_dir_fd, "cleanup-upload-alias.txt", 0) != 0) {
    perror("create cross-share hard link to in-flight upload");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_unlink_opened_entry(
          upload_dir_fd, "failed-linked-upload.txt", upload_fd) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "failed-upload rollback removed a multiply-linked inode\n");
    return 1;
  }
  if (fstatat(upload_dir_fd, "failed-linked-upload.txt", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || st.st_nlink != 2 ||
      fstatat(existing_dir_fd, "cleanup-upload-alias.txt", &st,
              AT_SYMLINK_NOFOLLOW) != 0 || st.st_nlink != 2) {
    fprintf(stderr, "failed-upload rollback did not restore both hard-link names\n");
    return 1;
  }
  if (unlinkat(existing_dir_fd, "cleanup-upload-alias.txt", 0) != 0 ||
      ftp_acl_path_unlink_opened_entry(
          upload_dir_fd, "failed-linked-upload.txt", upload_fd) != 0 ||
      close(upload_fd) != 0 || close(existing_dir_fd) != 0) {
    perror("remove cross-share alias and retry upload rollback");
    return 1;
  }
  errno = 0;
  if (fstatat(upload_dir_fd, "failed-linked-upload.txt", &st,
              AT_SYMLINK_NOFOLLOW) == 0 || errno != ENOENT) {
    fprintf(stderr, "linked upload remained after its final rollback\n");
    return 1;
  }
  if (fstatat(upload_dir_fd, cleanup_dir_leaf, &cleanup_st,
              AT_SYMLINK_NOFOLLOW) != 0 || !S_ISDIR(cleanup_st.st_mode) ||
      cleanup_st.st_uid != geteuid() || (cleanup_st.st_mode & 0777) != 0700) {
    fprintf(stderr, "upload cleanup quarantine is not private to its effective UID\n");
    return 1;
  }
  checked_path(cleanup_dir_path, sizeof(cleanup_dir_path), a,
               cleanup_dir_leaf);
  checked_path(cleanup_alias, sizeof(cleanup_alias), a,
               "cleanup-directory-alias");
  if (symlink(cleanup_dir_path, cleanup_alias) != 0) {
    perror("create symlink to internal cleanup directory");
    return 1;
  }
  checked_path(new_file, sizeof(new_file), cleanup_alias,
               "new-through-quarantine-link.txt");
  errno = 0;
  if (ftp_acl_path_resolve_write_parent(new_file, resolved, sizeof(resolved)) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "new upload through symlinked quarantine parent was accepted\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_resolve_rename_entry(new_file, resolved, sizeof(resolved),
                                        leaf, sizeof(leaf)) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "rename destination through symlinked quarantine parent was accepted\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_resolve_directory(cleanup_alias, resolved, sizeof(resolved)) == 0 ||
      errno != EACCES) {
    fprintf(stderr, "directory resolver exposed cleanup quarantine through symlink\n");
    return 1;
  }
  if (unlink(cleanup_alias) != 0) {
    perror("remove symlink to internal cleanup directory");
    return 1;
  }

  {
    int duplicate_upload_fd;
    int duplicate_open_errno;

    upload_fd = ftp_acl_path_open_upload_entry(
        upload_dir_fd, "failed-unique-upload.txt", 1, 0, 0600,
        &cleanup_allowed);
    if (upload_fd < 0 || !cleanup_allowed) {
      fprintf(stderr, "exclusive upload fixture creation failed\n");
      return 1;
    }
    duplicate_cleanup_allowed = 1;
    errno = 0;
    duplicate_upload_fd = ftp_acl_path_open_upload_entry(
        upload_dir_fd, "failed-unique-upload.txt", 1, 0, 0600,
        &duplicate_cleanup_allowed);
    duplicate_open_errno = errno;
    if (duplicate_upload_fd >= 0 ||
        duplicate_open_errno != EEXIST || duplicate_cleanup_allowed ||
        !ftp_stou_collision_should_retry(duplicate_upload_fd,
                                         duplicate_open_errno, 0) ||
        !ftp_stou_collision_should_retry(
            duplicate_upload_fd, duplicate_open_errno,
            FTP_STOU_COLLISION_MAX_RETRIES - 1U) ||
        ftp_stou_collision_should_retry(
            duplicate_upload_fd, duplicate_open_errno,
            FTP_STOU_COLLISION_MAX_RETRIES) ||
        ftp_stou_collision_should_retry(0, EEXIST, 0) ||
        ftp_stou_collision_should_retry(-1, EACCES, 0) ||
        !ftp_stou_candidate_probe_allowed(0U) ||
        !ftp_stou_candidate_probe_allowed(
            FTP_STOU_CANDIDATE_MAX_PROBES - 1U) ||
        ftp_stou_candidate_probe_allowed(FTP_STOU_CANDIDATE_MAX_PROBES) ||
        ftp_stou_candidate_probe_allowed(FTP_STOU_CANDIDATE_MAX_PROBES + 1U) ||
        ftp_stou_candidate_probe_allowed(UINT_MAX)) {
      if (duplicate_upload_fd >= 0)
        close(duplicate_upload_fd);
      fprintf(stderr, "exclusive upload collision retry policy failed\n");
      return 1;
    }
    if (ftp_acl_path_unlink_opened_entry(upload_dir_fd,
            "failed-unique-upload.txt", upload_fd) != 0 ||
        close(upload_fd) != 0) {
      fprintf(stderr, "exclusive upload rollback failed\n");
      return 1;
    }
  }
  if (unlinkat(upload_dir_fd, "failed-existing-upload.txt", 0) != 0 ||
      close(upload_dir_fd) != 0) {
    perror("clean failed-upload fixtures");
    return 1;
  }

  checked_path(new_file, sizeof(new_file), dir_alias, "new-through-dir-link.txt");
  if (ftp_acl_path_resolve_write_parent(new_file, resolved, sizeof(resolved)) ||
      strcmp(resolved, dir_b)) {
    fprintf(stderr, "upload through symlinked parent was not canonicalized\n"); return 1;
  }
  if (ftp_acl_path_resolve_directory(dir_alias, resolved, sizeof(resolved)) ||
      strcmp(resolved, dir_b)) {
    fprintf(stderr, "directory symlink target was not canonicalized\n"); return 1;
  }

  /*
   * A directory descriptor must remain attached to the authorized directory
   * when its pathname is replaced by a symlink to another share.
   */
  checked_path(held_a, sizeof(held_a), root, "shareA-held");
  dir_fd = ftp_acl_path_open_verified_directory(a);
  if (dir_fd < 0) {
    perror("pin authorized upload directory");
    return 1;
  }
  metadata_seed_fd = openat(dir_fd, ".__acl-reader-race.txt",
      O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (metadata_seed_fd < 0 ||
      write(metadata_seed_fd, "pinned\n", 7) != 7 ||
      close(metadata_seed_fd) != 0 ||
      rename(a, held_a) || symlink(b, a)) {
    perror("prepare pinned ACL metadata path substitution");
    return 1;
  }
  metadata_fd = ftp_acl_path_open_bounded_regular_file_at(
      dir_fd, ".__acl-reader-race.txt", 16 * 1024 * 1024, &st);
  if (metadata_fd < 0 || read(metadata_fd, readback, 7) != 7 ||
      close(metadata_fd) != 0) {
    fprintf(stderr, "pinned ACL metadata read failed after path replacement\n");
    return 1;
  }
  readback[7] = '\0';
  if (strcmp(readback, "pinned\n") != 0) {
    fprintf(stderr, "pinned ACL metadata read followed the replaced mount path\n");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_verify_directory_identity(a, dir_fd) == 0 ||
      errno != ESTALE) {
    fprintf(stderr, "directory identity check accepted a substituted parent\n");
    return 1;
  }
  if (unlink(a) != 0 || mkdir(a, 0700) != 0) {
    perror("replace pinned upload parent with a real directory");
    return 1;
  }
  errno = 0;
  if (ftp_acl_path_verify_directory_identity(a, dir_fd) == 0 ||
      errno != ESTALE) {
    fprintf(stderr, "directory identity check accepted a real-directory substitute\n");
    return 1;
  }
  {
    struct stat pinned_directory, current_directory;

    if (ftp_acl_path_chdir_procfd(dir_fd) != 0 ||
        fstat(dir_fd, &pinned_directory) != 0 ||
        stat(".", &current_directory) != 0 ||
        pinned_directory.st_dev != current_directory.st_dev ||
        pinned_directory.st_ino != current_directory.st_ino ||
        chdir(cwd) != 0) {
      perror("CWD procfs fallback did not enter the pinned directory");
      return 1;
    }
    if (ftp_acl_path_chdir(dir_fd) != 0 ||
        fstat(dir_fd, &pinned_directory) != 0 ||
        stat(".", &current_directory) != 0 ||
        pinned_directory.st_dev != current_directory.st_dev ||
        pinned_directory.st_ino != current_directory.st_ino ||
        chdir(cwd) != 0) {
      perror("CWD descriptor helper followed a substituted pathname");
      return 1;
    }
  }
  race_fd = openat(dir_fd, "dirfd-created.txt",
                   O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC,
                   0600);
  if (race_fd < 0 || write(race_fd, "pinned", 6) != 6 || close(race_fd) != 0) {
    perror("create entry through pinned directory");
    return 1;
  }
  checked_path(path, sizeof(path), held_a, "dirfd-created.txt");
  if (stat(path, &st) != 0) {
    fprintf(stderr, "directory descriptor did not stay on original share\n");
    return 1;
  }
  checked_path(path, sizeof(path), a, "dirfd-created.txt");
  if (lstat(path, &st) == 0) {
    fprintf(stderr, "directory descriptor followed replaced share symlink\n");
    return 1;
  }

  checked_path(race_link, sizeof(race_link), held_a, "race-link");
  if (symlink(file_b, race_link) != 0) {
    perror("create final symlink race fixture");
    return 1;
  }
  errno = 0;
  existing_file_fd = ftp_acl_path_open_existing_file(dir_fd, "race-link", 0);
  if (existing_file_fd >= 0 || errno != EINVAL) {
    fprintf(stderr, "existing-file helper did not reject a substituted final symlink\n");
    return 1;
  }
  errno = 0;
  race_fd = openat(dir_fd, "race-link",
                   O_WRONLY | O_NOFOLLOW | O_CLOEXEC);
  if (race_fd >= 0 || errno != ELOOP) {
    fprintf(stderr, "O_NOFOLLOW accepted a substituted final symlink\n");
    return 1;
  }
  existing_file_fd = ftp_acl_path_open_existing_file(dir_fd, "owned.txt", 0);
  if (existing_file_fd < 0) {
    perror("open existing file through pinned original directory");
    return 1;
  }
  read_length = read(existing_file_fd, readback, sizeof(readback) - 1);
  close(existing_file_fd);
  if (read_length != 8 || memcmp(readback, "fixture\n", 8) != 0) {
    fprintf(stderr, "existing-file open escaped the pinned directory\n");
    return 1;
  }

  /*
   * Cleanup must not unlink a different inode already installed at the
   * upload leaf. This covers replacement before the identity check.
   */
  checked_path(rollback_path, sizeof(rollback_path), held_a, "rollback.txt");
  checked_path(rollback_saved, sizeof(rollback_saved), held_a, "rollback.saved");
  rollback_fd = openat(dir_fd, "rollback.txt",
                       O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC,
                       0600);
  if (rollback_fd < 0 || write(rollback_fd, "old", 3) != 3 ||
      renameat(dir_fd, "rollback.txt", dir_fd, "rollback.saved") != 0) {
    perror("prepare upload cleanup replacement");
    return 1;
  }
  replacement_fd = openat(dir_fd, "rollback.txt",
                           O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC,
                           0600);
  if (replacement_fd < 0 || write(replacement_fd, "new", 3) != 3) {
    perror("create replacement upload entry");
    return 1;
  }
  if (ftp_acl_path_unlink_opened_entry(dir_fd, "rollback.txt", rollback_fd) == 0) {
    fprintf(stderr, "cleanup removed a replacement upload entry\n");
    return 1;
  }
  if (stat(rollback_path, &st) != 0 || stat(rollback_saved, &st) != 0 ||
      fstat(replacement_fd, &replacement_st) != 0 ||
      fstatat(dir_fd, "rollback.txt", &canonical_st,
              AT_SYMLINK_NOFOLLOW) != 0 ||
      replacement_st.st_dev != canonical_st.st_dev ||
      replacement_st.st_ino != canonical_st.st_ino) {
    fprintf(stderr, "cleanup failed to restore the replacement upload after quarantine\n");
    return 1;
  }
  close(rollback_fd);
  close(replacement_fd);
  if (unlinkat(dir_fd, "rollback.txt", 0) != 0 ||
      unlinkat(dir_fd, "rollback.saved", 0) != 0 ||
      unlinkat(dir_fd, ".__acl-reader-race.txt", 0) != 0 ||
      unlinkat(dir_fd, "dirfd-created.txt", 0) != 0 ||
      unlinkat(dir_fd, "race-link", 0) != 0 ||
      unlinkat(dir_fd, cleanup_dir_leaf, AT_REMOVEDIR) != 0 ||
      close(dir_fd) != 0 || rmdir(a) != 0 || rename(held_a, a) != 0) {
    perror("restore descriptor race fixtures");
    return 1;
  }

  /*
   * MDTM and SITE CHMOD must mutate the inode authorized at open time.
   * Pin the original through the existing-file helper, replace its old leaf,
   * then apply the metadata operations through the pinned descriptor.
   */
  existing_dir_fd = ftp_acl_path_open_verified_directory(a);
  if (existing_dir_fd < 0) {
    perror("open metadata race directory");
    return 1;
  }
  metadata_seed_fd = openat(existing_dir_fd, "metadata-target",
      O_CREAT | O_EXCL | O_WRONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (metadata_seed_fd < 0 ||
      write(metadata_seed_fd, "original", 8) != 8 ||
      close(metadata_seed_fd) != 0) {
    perror("prepare descriptor-relative metadata target");
    return 1;
  }
  metadata_original_fd = ftp_acl_path_open_existing_file(
      existing_dir_fd, "metadata-target", 0);
  if (metadata_original_fd < 0 ||
      renameat(existing_dir_fd, "metadata-target",
               existing_dir_fd, "metadata-target.saved") != 0) {
    perror("pin and rename metadata target");
    return 1;
  }
  metadata_replacement_fd = openat(existing_dir_fd, "metadata-target",
      O_CREAT | O_EXCL | O_RDWR | O_NOFOLLOW | O_CLOEXEC, 0600);
  if (metadata_replacement_fd < 0 ||
      write(metadata_replacement_fd, "replacement", 11) != 11 ||
      fchmod(metadata_replacement_fd, 0600) != 0) {
    perror("install metadata replacement entry");
    return 1;
  }
  {
    struct timeval target_times[2];
    struct stat original_opened, original_named, replacement_named;

    target_times[0].tv_sec = 1234567890;
    target_times[0].tv_usec = 0;
    target_times[1] = target_times[0];
    if (fchmod(metadata_original_fd, 0640) != 0 ||
        futimes(metadata_original_fd, target_times) != 0 ||
        fstat(metadata_original_fd, &original_opened) != 0 ||
        fstatat(existing_dir_fd, "metadata-target.saved", &original_named,
                AT_SYMLINK_NOFOLLOW) != 0 ||
        fstatat(existing_dir_fd, "metadata-target", &replacement_named,
                AT_SYMLINK_NOFOLLOW) != 0 ||
        original_opened.st_dev != original_named.st_dev ||
        original_opened.st_ino != original_named.st_ino ||
        (original_opened.st_mode & 0777) != 0640 ||
        original_opened.st_mtime != (time_t)1234567890 ||
        (replacement_named.st_mode & 0777) != 0600 ||
        replacement_named.st_mtime == (time_t)1234567890) {
      fprintf(stderr, "descriptor metadata mutation followed a replaced pathname\n");
      return 1;
    }
  }
  if (close(metadata_original_fd) != 0 ||
      close(metadata_replacement_fd) != 0 ||
      unlinkat(existing_dir_fd, "metadata-target", 0) != 0 ||
      unlinkat(existing_dir_fd, "metadata-target.saved", 0) != 0 ||
      close(existing_dir_fd) != 0) {
    perror("clean descriptor metadata fixtures");
    return 1;
  }

  if (unlink(fifo_file) || unlink(metadata_alias) || unlink(metadata_file) ||
      unlink(dir_alias) || unlink(broken_link) || unlink(link_file) ||
      unlink(file_a) || unlink(file_b) || rmdir(dir_b) ||
      unlink(alias) || rmdir(a) || rmdir(b) || rmdir(root)) {
    perror("remove fixture"); return 1;
  }
  if (test_listing_entry_visibility_policy() != 0 ||
      test_listing_directory_entry_replacement_is_rejected() != 0)
    return 1;

  puts("vsftpd ACL path, descriptor metadata and CWD policy: PASS");
  return 0;
}
