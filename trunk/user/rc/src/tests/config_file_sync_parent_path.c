#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int config_sync_test_open(const char *path, int flags);
static int config_sync_test_openat(int directory_fd, const char *path,
                                   int flags, mode_t mode);
static int config_sync_test_unlink(const char *path);
static unsigned int config_sync_test_unlink_calls;
static unsigned int config_sync_test_unlink_eintr_remaining;
static int config_sync_test_unlink_always_eintr;
static int config_sync_test_unlink_error;
static int config_sync_test_unlinkat(int directory_fd, const char *path,
                                     int flags);
static unsigned int config_sync_test_unlinkat_calls;
static unsigned int config_sync_test_unlinkat_eintr_remaining;
static int config_sync_test_unlinkat_always_eintr;
static int config_sync_test_unlinkat_error;
static unsigned int config_sync_test_open_calls;
static unsigned int config_sync_test_openat_calls;
static unsigned int config_sync_test_open_eintr_remaining;
static unsigned int config_sync_test_openat_eintr_remaining;
static int config_sync_test_open_always_eintr;
static int config_sync_test_openat_always_eintr;

#define CONFIG_FILE_SYNC_OPEN config_sync_test_open
#define CONFIG_FILE_SYNC_UNLINK config_sync_test_unlink
#define CONFIG_FILE_SYNC_OPENAT config_sync_test_openat
#define CONFIG_FILE_SYNC_UNLINKAT config_sync_test_unlinkat
#include "config_file_sync.h"

static int
config_sync_test_open(const char *path, int flags)
{
    ++config_sync_test_open_calls;
    assert(path != NULL && path[0] != '\0');
    assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
    if (config_sync_test_open_always_eintr ||
        config_sync_test_open_eintr_remaining > 0U) {
        if (config_sync_test_open_eintr_remaining > 0U)
            --config_sync_test_open_eintr_remaining;
        errno = EINTR;
        return -1;
    }
    return open(path, flags);
}

static int
config_sync_test_openat(int directory_fd, const char *path,
                        int flags, mode_t mode)
{
    ++config_sync_test_openat_calls;
    assert(directory_fd >= 0);
    assert(path != NULL && path[0] != '\0');
    if ((flags & O_CREAT) != 0) {
        assert(flags == (O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC));
        assert(mode == (mode_t)0600);
    } else {
        assert(flags == (O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC));
        assert(mode == (mode_t)0);
    }
    if (config_sync_test_openat_always_eintr ||
        config_sync_test_openat_eintr_remaining > 0U) {
        if (config_sync_test_openat_eintr_remaining > 0U)
            --config_sync_test_openat_eintr_remaining;
        errno = EINTR;
        return -1;
    }
    return openat(directory_fd, path, flags, mode);
}


static int
config_sync_test_unlink(const char *path)
{
    ++config_sync_test_unlink_calls;
    assert(path != NULL && path[0] != '\0');
    if (config_sync_test_unlink_always_eintr ||
        config_sync_test_unlink_eintr_remaining > 0U) {
        if (config_sync_test_unlink_eintr_remaining > 0U)
            --config_sync_test_unlink_eintr_remaining;
        errno = EINTR;
        return -1;
    }
    if (config_sync_test_unlink_error != 0) {
        errno = config_sync_test_unlink_error;
        return -1;
    }
    return unlink(path);
}


static int
config_sync_test_unlinkat(int directory_fd, const char *path, int flags)
{
    ++config_sync_test_unlinkat_calls;
    assert(directory_fd >= 0);
    assert(path != NULL && path[0] != '\0');
    assert(flags == 0);
    if (config_sync_test_unlinkat_always_eintr ||
        config_sync_test_unlinkat_eintr_remaining > 0U) {
        if (config_sync_test_unlinkat_eintr_remaining > 0U)
            --config_sync_test_unlinkat_eintr_remaining;
        errno = EINTR;
        return -1;
    }
    if (config_sync_test_unlinkat_error != 0) {
        errno = config_sync_test_unlinkat_error;
        return -1;
    }
    return unlinkat(directory_fd, path, flags);
}


static void expect_parent_traversal_rejected(const char *path)
{
    char name[PATH_MAX];
    int directory_fd;
    errno = 0;
    directory_fd = config_file_open_parent_dir(path, name, sizeof(name));
    assert(directory_fd == -1);
    assert(errno == EINVAL);
}

static void test_normalized_safe_parent_components(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char sub[PATH_MAX], path[PATH_MAX], name[PATH_MAX];
    int directory_fd;
    assert(mkdtemp(root) != NULL);
    assert(snprintf(sub, sizeof(sub), "%s/sub", root) > 0);
    assert(mkdir(sub, 0700) == 0);
    assert(snprintf(path, sizeof(path), "%s/./sub/target", root) > 0);
    directory_fd = config_file_open_parent_dir(path, name, sizeof(name));
    assert(directory_fd >= 0);
    assert(strcmp(name, "target") == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(sub) == 0);
    assert(rmdir(root) == 0);
}

static void test_intermediate_parent_components_are_rejected(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char sub[PATH_MAX], path[PATH_MAX];
    assert(mkdtemp(root) != NULL);
    assert(snprintf(sub, sizeof(sub), "%s/sub", root) > 0);
    assert(mkdir(sub, 0700) == 0);
    assert(snprintf(path, sizeof(path), "%s/sub/../target", root) > 0);
    expect_parent_traversal_rejected(path);
    expect_parent_traversal_rejected("../etc/exports");
    assert(rmdir(sub) == 0);
    assert(rmdir(root) == 0);
}

static void test_symlink_parents_remain_rejected(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char sub[PATH_MAX], link_path[PATH_MAX], path[PATH_MAX], name[PATH_MAX];
    int directory_fd;
    assert(mkdtemp(root) != NULL);
    assert(snprintf(sub, sizeof(sub), "%s/sub", root) > 0);
    assert(snprintf(link_path, sizeof(link_path), "%s/link", root) > 0);
    assert(snprintf(path, sizeof(path), "%s/target", link_path) > 0);
    assert(mkdir(sub, 0700) == 0);
    assert(symlink(sub, link_path) == 0);
    errno = 0;
    directory_fd = config_file_open_parent_dir(path, name, sizeof(name));
    assert(directory_fd == -1);
    assert(errno == ELOOP || errno == ENOTDIR);
    assert(unlink(link_path) == 0);
    assert(rmdir(sub) == 0);
    assert(rmdir(root) == 0);
}

static void test_staged_unlink_retries_eintr_and_preserves_errors(void)
{
    char root[] = "/tmp/padavan-config-unlink-XXXXXX";
    char path[PATH_MAX];
    int file_fd;

    assert(mkdtemp(root) != NULL);
    assert(snprintf(path, sizeof(path), "%s/staged-file", root) > 0);

    file_fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(file_fd >= 0 && close(file_fd) == 0);
    config_sync_test_unlink_calls = 0U;
    config_sync_test_unlink_eintr_remaining = 3U;
    config_sync_test_unlink_always_eintr = 0;
    config_sync_test_unlink_error = 0;
    assert(config_file_unlink_staged(path) == 0);
    assert(config_sync_test_unlink_calls == 4U);
    assert(access(path, F_OK) == -1 && errno == ENOENT);

    /* An absent path is already cleaned up. */
    config_sync_test_unlink_calls = 0U;
    assert(config_file_unlink_staged(path) == 0);
    assert(config_sync_test_unlink_calls == 1U);

    file_fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(file_fd >= 0 && close(file_fd) == 0);
    config_sync_test_unlink_calls = 0U;
    config_sync_test_unlink_eintr_remaining = 0U;
    config_sync_test_unlink_always_eintr = 1;
    errno = 0;
    assert(config_file_unlink_staged(path) == -1);
    assert(errno == EINTR);
    assert(config_sync_test_unlink_calls ==
           CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES + 1U);
    assert(access(path, F_OK) == 0);

    config_sync_test_unlink_always_eintr = 0;
    config_sync_test_unlink_error = EACCES;
    config_sync_test_unlink_calls = 0U;
    errno = 0;
    assert(config_file_unlink_staged(path) == -1);
    assert(errno == EACCES);
    assert(config_sync_test_unlink_calls == 1U);
    assert(access(path, F_OK) == 0);

    config_sync_test_unlink_error = 0;
    assert(config_file_unlink_staged(path) == 0);
    assert(rmdir(root) == 0);
}


static void
test_staged_unlinkat_rejects_non_leaf_names(void)
{
    char root[] = "/tmp/padavan-config-unlinkat-leaf-XXXXXX";
    struct stat entry_info;
    int directory_fd, child_fd, file_fd;

    assert(mkdtemp(root) != NULL);
    directory_fd = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(directory_fd >= 0);
    assert(mkdirat(directory_fd, "child", 0700) == 0);
    child_fd = openat(directory_fd, "child",
                      O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(child_fd >= 0);

    file_fd = openat(directory_fd, "parent-victim",
                     O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(file_fd >= 0 && close(file_fd) == 0);
    file_fd = openat(child_fd, "child-victim",
                     O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(file_fd >= 0 && close(file_fd) == 0);

    config_sync_test_unlinkat_calls = 0U;
    errno = 0;
    assert(config_file_unlink_staged_at(child_fd, "../parent-victim") == -1);
    assert(errno == EINVAL);
    assert(config_sync_test_unlinkat_calls == 0U);

    errno = 0;
    assert(config_file_unlink_staged_at(directory_fd,
                                         "child/child-victim") == -1);
    assert(errno == EINVAL);
    assert(config_sync_test_unlinkat_calls == 0U);

    errno = 0;
    assert(config_file_unlink_staged_at(directory_fd, ".") == -1);
    assert(errno == EINVAL);
    assert(config_file_unlink_staged_at(directory_fd, "..") == -1);
    assert(errno == EINVAL);
    assert(config_sync_test_unlinkat_calls == 0U);

    assert(fstatat(directory_fd, "parent-victim", &entry_info,
                   AT_SYMLINK_NOFOLLOW) == 0 && S_ISREG(entry_info.st_mode));
    assert(fstatat(child_fd, "child-victim", &entry_info,
                   AT_SYMLINK_NOFOLLOW) == 0 && S_ISREG(entry_info.st_mode));

    assert(unlinkat(child_fd, "child-victim", 0) == 0);
    assert(unlinkat(directory_fd, "parent-victim", 0) == 0);
    assert(close(child_fd) == 0);
    assert(unlinkat(directory_fd, "child", AT_REMOVEDIR) == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(root) == 0);
}


static void test_staged_unlinkat_retries_eintr_and_preserves_errors(void)
{
    char root[] = "/tmp/padavan-config-unlinkat-XXXXXX";
    struct stat entry_info;
    int directory_fd;

    assert(mkdtemp(root) != NULL);
    directory_fd = open(root, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    assert(directory_fd >= 0);

    assert(symlinkat("transient-target", directory_fd, "transient-link") == 0);
    config_sync_test_unlinkat_calls = 0U;
    config_sync_test_unlinkat_eintr_remaining = 2U;
    config_sync_test_unlinkat_always_eintr = 0;
    config_sync_test_unlinkat_error = 0;
    assert(config_file_unlink_staged_at(directory_fd, "transient-link") == 0);
    assert(config_sync_test_unlinkat_calls == 3U);
    assert(fstatat(directory_fd, "transient-link", &entry_info,
                   AT_SYMLINK_NOFOLLOW) == -1 && errno == ENOENT);

    /* ENOENT is idempotent success for rollback cleanup. */
    config_sync_test_unlinkat_calls = 0U;
    assert(config_file_unlink_staged_at(directory_fd, "already-absent") == 0);
    assert(config_sync_test_unlinkat_calls == 1U);

    assert(symlinkat("interrupted-target", directory_fd, "interrupted-link") == 0);
    config_sync_test_unlinkat_calls = 0U;
    config_sync_test_unlinkat_eintr_remaining = 0U;
    config_sync_test_unlinkat_always_eintr = 1;
    errno = 0;
    assert(config_file_unlink_staged_at(directory_fd, "interrupted-link") == -1);
    assert(errno == EINTR);
    assert(config_sync_test_unlinkat_calls ==
           CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
    assert(fstatat(directory_fd, "interrupted-link", &entry_info,
                   AT_SYMLINK_NOFOLLOW) == 0 && S_ISLNK(entry_info.st_mode));

    config_sync_test_unlinkat_always_eintr = 0;
    config_sync_test_unlinkat_error = EACCES;
    config_sync_test_unlinkat_calls = 0U;
    errno = 0;
    assert(config_file_unlink_staged_at(directory_fd, "interrupted-link") == -1);
    assert(errno == EACCES);
    assert(config_sync_test_unlinkat_calls == 1U);
    assert(fstatat(directory_fd, "interrupted-link", &entry_info,
                   AT_SYMLINK_NOFOLLOW) == 0 && S_ISLNK(entry_info.st_mode));

    config_sync_test_unlinkat_error = 0;
    assert(config_file_unlink_staged_at(directory_fd, "interrupted-link") == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(root) == 0);
}


static void test_parent_directory_opens_retry_eintr(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char sub[PATH_MAX], path[PATH_MAX], name[PATH_MAX];
    int directory_fd;

    assert(mkdtemp(root) != NULL);
    assert(snprintf(sub, sizeof(sub), "%s/sub", root) > 0);
    assert(mkdir(sub, 0700) == 0);
    assert(snprintf(path, sizeof(path), "%s/sub/target", root) > 0);

    config_sync_test_open_calls = 0U;
    config_sync_test_openat_calls = 0U;
    config_sync_test_open_eintr_remaining = 2U;
    config_sync_test_openat_eintr_remaining = 3U;
    directory_fd = config_file_open_parent_dir(path, name, sizeof(name));
    assert(directory_fd >= 0);
    assert(config_sync_test_open_eintr_remaining == 0U);
    assert(config_sync_test_openat_eintr_remaining == 0U);
    assert(config_sync_test_open_calls == 3U);
    /* /tmp/<root>/sub: three successful openat operations plus 3 EINTRs. */
    assert(config_sync_test_openat_calls == 6U);
    assert(strcmp(name, "target") == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(sub) == 0);
    assert(rmdir(root) == 0);
}

static void test_parent_directory_open_retry_budget_is_bounded(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char sub[PATH_MAX], path[PATH_MAX], name[PATH_MAX];

    assert(mkdtemp(root) != NULL);
    assert(snprintf(sub, sizeof(sub), "%s/sub", root) > 0);
    assert(mkdir(sub, 0700) == 0);
    assert(snprintf(path, sizeof(path), "%s/sub/target", root) > 0);

    config_sync_test_open_calls = 0U;
    config_sync_test_openat_calls = 0U;
    config_sync_test_open_always_eintr = 1;
    errno = 0;
    assert(config_file_open_parent_dir(path, name, sizeof(name)) == -1);
    config_sync_test_open_always_eintr = 0;
    assert(errno == EINTR);
    assert(config_sync_test_open_calls ==
           CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);
    assert(config_sync_test_openat_calls == 0U);

    config_sync_test_open_calls = 0U;
    config_sync_test_openat_calls = 0U;
    config_sync_test_openat_always_eintr = 1;
    errno = 0;
    assert(config_file_open_parent_dir(path, name, sizeof(name)) == -1);
    config_sync_test_openat_always_eintr = 0;
    assert(errno == EINTR);
    assert(config_sync_test_open_calls == 1U);
    assert(config_sync_test_openat_calls ==
           CONFIG_FILE_SYNC_MAX_EINTR_RETRIES + 1U);

    assert(rmdir(sub) == 0);
    assert(rmdir(root) == 0);
}

static void test_staged_openat_retries_eintr_with_private_mode(void)
{
    char root[] = "/tmp/padavan-config-sync-XXXXXX";
    char path[PATH_MAX], name[PATH_MAX], stage_name[PATH_MAX];
    int directory_fd, staged_fd;

    assert(mkdtemp(root) != NULL);
    assert(snprintf(path, sizeof(path), "%s/target", root) > 0);
    directory_fd = config_file_open_parent_dir(path, name, sizeof(name));
    assert(directory_fd >= 0);
    config_sync_test_openat_calls = 0U;
    config_sync_test_openat_eintr_remaining = 2U;
    staged_fd = config_file_create_staged_at(directory_fd, stage_name,
                                              sizeof(stage_name));
    assert(staged_fd >= 0);
    assert(config_sync_test_openat_eintr_remaining == 0U);
    assert(config_sync_test_openat_calls == 3U);
    assert(close(staged_fd) == 0);
    assert(config_file_unlink_staged_at(directory_fd, stage_name) == 0);
    assert(close(directory_fd) == 0);
    assert(rmdir(root) == 0);
}

int main(void)
{
    test_staged_unlinkat_rejects_non_leaf_names();
    test_staged_unlink_retries_eintr_and_preserves_errors();
    test_staged_unlinkat_retries_eintr_and_preserves_errors();
    test_parent_directory_opens_retry_eintr();
    test_parent_directory_open_retry_budget_is_bounded();
    test_staged_openat_retries_eintr_with_private_mode();
    test_normalized_safe_parent_components();
    test_intermediate_parent_components_are_rejected();
    test_symlink_parents_remain_rejected();
    puts("Config-file sync parent path safety regression: PASS");
    return 0;
}
