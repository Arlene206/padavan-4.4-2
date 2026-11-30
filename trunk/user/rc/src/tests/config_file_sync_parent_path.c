#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "config_file_sync.h"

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

int main(void)
{
    test_normalized_safe_parent_components();
    test_intermediate_parent_components_are_rejected();
    test_symlink_parents_remain_rejected();
    puts("Config-file sync parent path safety regression: PASS");
    return 0;
}
