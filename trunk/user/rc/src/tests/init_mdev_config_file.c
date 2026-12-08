#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int injected_fsync(int fd);
static int injected_unlinkat(int directory_fd, const char *name, int flags);
static int injected_fchmod(int fd, mode_t mode);
#define CONFIG_FILE_SYNC_FSYNC(fd) injected_fsync(fd)
#define CONFIG_FILE_SYNC_UNLINKAT(directory_fd, name, flags) \
    injected_unlinkat((directory_fd), (name), (flags))
#define INIT_MDEV_CONFIG_FCHMOD injected_fchmod
#include "../init_mdev_config_file.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s (errno=%d)\n", \
                __FILE__, __LINE__, #condition, errno); \
        return 1; \
    } \
} while (0)

static int fsync_calls;
static int fsync_interruptions_remaining;
static int fsync_always_interrupt;
static int parent_sync_calls;
static int parent_sync_error;
static int unlink_failures;
static int fchmod_failures;

static int
injected_fsync(int fd)
{
    struct stat st;

    fsync_calls++;
    if (fstat(fd, &st) == 0 && S_ISDIR(st.st_mode)) {
        parent_sync_calls++;
        if (parent_sync_error != 0) {
            errno = parent_sync_error;
            return -1;
        }
    }
    if (fsync_always_interrupt || fsync_interruptions_remaining > 0) {
        if (fsync_interruptions_remaining > 0)
            fsync_interruptions_remaining--;
        errno = EINTR;
        return -1;
    }
    return fsync(fd);
}

static int
injected_unlinkat(int directory_fd, const char *name, int flags)
{
    if (unlink_failures > 0) {
        unlink_failures--;
        errno = EACCES;
        return -1;
    }
    return unlinkat(directory_fd, name, flags);
}

static int
injected_fchmod(int fd, mode_t mode)
{
    if (fchmod_failures > 0) {
        fchmod_failures--;
        errno = EPERM;
        return -1;
    }
    return fchmod(fd, mode);
}

static int
write_text_file(const char *path, const char *text)
{
    FILE *fp = fopen(path, "w");
    if (!fp)
        return -1;
    if (fputs(text, fp) == EOF) {
        fclose(fp);
        return -1;
    }
    return fclose(fp);
}

static int
file_equals(const char *path, const char *expected)
{
    char buffer[256];
    FILE *fp = fopen(path, "r");
    size_t length;

    if (!fp)
        return 0;
    length = fread(buffer, 1, sizeof(buffer) - 1, fp);
    if (ferror(fp)) {
        fclose(fp);
        return 0;
    }
    buffer[length] = '\0';
    if (fclose(fp) != 0)
        return 0;
    return strcmp(buffer, expected) == 0;
}

static int
join_stage_path(char *output, size_t output_size,
                const char *directory, const init_mdev_config_stage_t *stage)
{
    int length;

    if (!output || !directory || !stage || !stage->stage_name[0])
        return -1;
    length = snprintf(output, output_size, "%s/%s",
                      directory, stage->stage_name);
    if (length < 0 || (size_t)length >= output_size)
        return -1;
    return 0;
}

int
main(void)
{
    char directory[] = "/tmp/init-mdev-config.XXXXXX";
    char race_directory[] = "/tmp/init-mdev-race.XXXXXX";
    char external_directory[] = "/tmp/init-mdev-external.XXXXXX";
    char path[512];
    char staged_path[512];
    char blocked_path[512];
    char sentinel_path[512];
    char symlink_parent[512];
    char symlink_target_path[512];
    char moved_directory[512];
    char moved_target_path[512];
    char race_path[512];
    char external_path[512];
    char race_staged_path[512];
    char blocked_staged_path[512];
    FILE *fp = NULL;
    init_mdev_config_stage_t stage;
    struct stat st;
    mode_t old_umask;
    int calls_before_publish;
    int parent_fd;

    old_umask = umask(0000);
    CHECK(mkdtemp(directory) != NULL);
    CHECK(mkdtemp(external_directory) != NULL);
    CHECK(snprintf(path, sizeof(path), "%s/mdev.conf", directory) > 0);
    CHECK(snprintf(blocked_path, sizeof(blocked_path), "%s/blocked", directory) > 0);
    CHECK(snprintf(sentinel_path, sizeof(sentinel_path), "%s/keep", blocked_path) > 0);
    CHECK(write_text_file(path, "old-policy\n") == 0);

    /* A persistent unlink error must not leak the parent descriptor in PID 1. */
    fchmod_failures = 1;
    unlink_failures = 2;
    CHECK(init_mdev_config_open(path, &stage, &fp) == -EPERM);
    CHECK(fp == NULL);
    CHECK(stage.directory_fd >= 0);
    CHECK(stage.stage_name[0] != '\0');
    CHECK(join_stage_path(staged_path, sizeof(staged_path), directory, &stage) == 0);
    parent_fd = stage.directory_fd;
    CHECK(access(staged_path, F_OK) == 0);
    CHECK(init_mdev_config_remove_staged(&stage) == -EACCES);
    CHECK(stage.directory_fd == parent_fd);
    CHECK(init_mdev_config_release_parent(&stage) == 0);
    CHECK(stage.directory_fd < 0);
    CHECK(stage.stage_name[0] != '\0');
    errno = 0;
    CHECK(fcntl(parent_fd, F_GETFD) < 0 && errno == EBADF);
    CHECK(access(staged_path, F_OK) == 0);
    CHECK(unlink(staged_path) == 0);

    CHECK(init_mdev_config_open(path, &stage, &fp) == 0);
    CHECK(fp != NULL);
    CHECK(join_stage_path(staged_path, sizeof(staged_path), directory, &stage) == 0);
    CHECK(stat(staged_path, &st) == 0);
    CHECK((st.st_mode & 0777) == 0644);
    CHECK(file_equals(path, "old-policy\n"));
    CHECK(fputs("new-policy\n", fp) >= 0);
    CHECK(file_equals(path, "old-policy\n"));
    fsync_interruptions_remaining = 2;
    calls_before_publish = fsync_calls;
    CHECK(init_mdev_config_publish(&fp, &stage) == 0);
    CHECK(fsync_calls - calls_before_publish == 4);
    CHECK(fsync_interruptions_remaining == 0);
    CHECK(parent_sync_calls == 1);
    CHECK(fp == NULL);
    CHECK(stage.directory_fd < 0);
    CHECK(file_equals(path, "new-policy\n"));
    CHECK(access(staged_path, F_OK) != 0 && errno == ENOENT);

    /* Persistent EINTR is bounded and keeps a stage whose cleanup was denied. */
    CHECK(init_mdev_config_open(path, &stage, &fp) == 0);
    CHECK(fputs("must-not-publish\n", fp) >= 0);
    CHECK(join_stage_path(staged_path, sizeof(staged_path), directory, &stage) == 0);
    calls_before_publish = fsync_calls;
    fsync_always_interrupt = 1;
    unlink_failures = 1;
    CHECK(init_mdev_config_publish(&fp, &stage) == -EINTR);
    fsync_always_interrupt = 0;
    CHECK(fsync_calls - calls_before_publish ==
          (int)CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1);
    CHECK(fp == NULL);
    CHECK(parent_sync_calls == 1);
    CHECK(file_equals(path, "new-policy\n"));
    CHECK(stage.stage_name[0] != '\0');
    CHECK(stage.directory_fd >= 0);
    CHECK(access(staged_path, F_OK) == 0);
    CHECK(init_mdev_config_remove_staged(&stage) == 0);
    CHECK(stage.directory_fd < 0);
    CHECK(stage.stage_name[0] == '\0');

    /* Publish failure plus a persistent caller cleanup failure also releases. */
    CHECK(init_mdev_config_open(path, &stage, &fp) == 0);
    CHECK(fputs("orphan-on-publish-failure\n", fp) >= 0);
    CHECK(join_stage_path(staged_path, sizeof(staged_path), directory, &stage) == 0);
    parent_fd = stage.directory_fd;
    fsync_always_interrupt = 1;
    unlink_failures = 2;
    CHECK(init_mdev_config_publish(&fp, &stage) == -EINTR);
    fsync_always_interrupt = 0;
    CHECK(fp == NULL);
    CHECK(stage.directory_fd == parent_fd);
    CHECK(init_mdev_config_remove_staged(&stage) == -EACCES);
    CHECK(init_mdev_config_release_parent(&stage) == 0);
    CHECK(stage.directory_fd < 0);
    CHECK(stage.stage_name[0] != '\0');
    errno = 0;
    CHECK(fcntl(parent_fd, F_GETFD) < 0 && errno == EBADF);
    CHECK(access(staged_path, F_OK) == 0);
    CHECK(file_equals(path, "new-policy\n"));
    CHECK(unlink(staged_path) == 0);

    /* A directory-fsync error is reported after the atomic rename. */
    CHECK(init_mdev_config_open(path, &stage, &fp) == 0);
    CHECK(fputs("directory-sync-error\n", fp) >= 0);
    parent_sync_error = EIO;
    CHECK(init_mdev_config_publish(&fp, &stage) == -EIO);
    CHECK(fp == NULL);
    CHECK(parent_sync_calls == 2);
    CHECK(stage.directory_fd < 0);
    CHECK(file_equals(path, "directory-sync-error\n"));
    parent_sync_error = 0;

    /* A symlinked parent is rejected before a staged entry is created. */
    CHECK(snprintf(symlink_parent, sizeof(symlink_parent),
                   "%s/parent-link", directory) > 0);
    CHECK(symlink(directory, symlink_parent) == 0);
    CHECK(snprintf(symlink_target_path, sizeof(symlink_target_path),
                   "%s/mdev.conf", symlink_parent) > 0);
    CHECK(init_mdev_config_open(symlink_target_path, &stage, &fp) < 0);
    CHECK(stage.directory_fd < 0);
    CHECK(stage.stage_name[0] == '\0');
    CHECK(unlink(symlink_parent) == 0);

    /*
     * Rename the parent away and replace its old pathname with a symlink while
     * the transaction is open. Publication must remain on the original dirfd.
     */
    CHECK(mkdtemp(race_directory) != NULL);
    CHECK(snprintf(race_path, sizeof(race_path), "%s/mdev.conf", race_directory) > 0);
    CHECK(snprintf(external_path, sizeof(external_path), "%s/mdev.conf",
                   external_directory) > 0);
    CHECK(write_text_file(race_path, "old-race-policy\n") == 0);
    CHECK(write_text_file(external_path, "external-policy\n") == 0);
    CHECK(init_mdev_config_open(race_path, &stage, &fp) == 0);
    CHECK(fputs("pinned-parent-policy\n", fp) >= 0);
    CHECK(snprintf(moved_directory, sizeof(moved_directory),
                   "%s.pinned", race_directory) > 0);
    CHECK(snprintf(race_staged_path, sizeof(race_staged_path),
                   "%s/%s", moved_directory, stage.stage_name) > 0);
    CHECK(rename(race_directory, moved_directory) == 0);
    CHECK(symlink(external_directory, race_directory) == 0);
    CHECK(init_mdev_config_publish(&fp, &stage) == 0);
    CHECK(snprintf(moved_target_path, sizeof(moved_target_path),
                   "%s/mdev.conf", moved_directory) > 0);
    CHECK(file_equals(moved_target_path, "pinned-parent-policy\n"));
    CHECK(file_equals(external_path, "external-policy\n"));
    CHECK(access(race_staged_path, F_OK) != 0 && errno == ENOENT);
    CHECK(stage.directory_fd < 0);
    CHECK(unlink(race_directory) == 0);
    CHECK(unlink(moved_target_path) == 0);
    CHECK(rmdir(moved_directory) == 0);
    CHECK(unlink(external_path) == 0);
    CHECK(rmdir(external_directory) == 0);

    /* A directory target cannot be replaced with a regular generated file. */
    CHECK(mkdir(blocked_path, 0700) == 0);
    CHECK(write_text_file(sentinel_path, "preserve\n") == 0);
    CHECK(init_mdev_config_open(blocked_path, &stage, &fp) == 0);
    CHECK(fputs("must-not-publish\n", fp) >= 0);
    CHECK(join_stage_path(blocked_staged_path, sizeof(blocked_staged_path),
                          directory, &stage) == 0);
    CHECK(init_mdev_config_publish(&fp, &stage) < 0);
    CHECK(fp == NULL);
    CHECK(parent_sync_calls == 3);
    CHECK(stage.directory_fd < 0);
    CHECK(file_equals(sentinel_path, "preserve\n"));
    CHECK(access(blocked_staged_path, F_OK) != 0 && errno == ENOENT);

    CHECK(unlink(sentinel_path) == 0);
    CHECK(rmdir(blocked_path) == 0);
    CHECK(unlink(path) == 0);
    CHECK(rmdir(directory) == 0);
    umask(old_umask);

    puts("PID 1 mdev config staging, parent sync, path-swap and failed-cleanup descriptor release regression: PASS");
    return 0;
}
