#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "os_daemonize_pidfile.h"

static void
write_file(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    size_t length = strlen(text);
    size_t offset = 0;

    assert(fd >= 0);
    while (offset < length) {
        ssize_t count = write(fd, text + offset, length - offset);
        assert(count > 0);
        offset += (size_t)count;
    }
    assert(close(fd) == 0);
}

static void
assert_file_equals(const char *path, const char *expected)
{
    char buffer[128];
    ssize_t count;
    int fd = open(path, O_RDONLY);

    assert(fd >= 0);
    count = read(fd, buffer, sizeof(buffer) - 1U);
    assert(count >= 0);
    buffer[count] = '\0';
    assert(close(fd) == 0);
    assert(strcmp(buffer, expected) == 0);
}

static void
test_atomic_pid_record_and_owner_cleanup(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/wpa.pid", directory) > 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)12345, &identity) == 0);
    assert(identity.valid == 1);
    assert_file_equals(path, "12345\n");
    assert(stat(path, &st) == 0);
    assert(S_ISREG(st.st_mode) && st.st_nlink == 1);
    assert((st.st_mode & 0777) == 0644);
    assert(st.st_dev == identity.device && st.st_ino == identity.inode);

    assert(wpa_daemon_pidfile_publish(path, (pid_t)23456, &identity) == 0);
    assert(identity.valid == 1);
    assert_file_equals(path, "23456\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert(access(path, F_OK) != 0 && errno == ENOENT);
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
}

static void
test_legacy_pidfile_permissions_are_migrated(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/legacy.pid", directory) > 0);
    write_file(path, "old-record\n");
    assert(chmod(path, 0666) == 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)6789, &identity) == 0);
    assert_file_equals(path, "6789\n");
    assert(stat(path, &st) == 0);
    assert((st.st_mode & 0777) == 0644);
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
}

static void
test_symlink_and_hardlink_targets_are_rejected(const char *directory)
{
    char path[256], target[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/link.pid", directory) > 0);
    assert(snprintf(target, sizeof(target), "%s/victim", directory) > 0);
    write_file(target, "protected\n");
    assert(symlink(target, path) == 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)123, &identity) == -1);
    assert(errno == EPERM);
    assert_file_equals(target, "protected\n");
    assert(lstat(path, &st) == 0 && S_ISLNK(st.st_mode));
    assert(unlink(path) == 0);

    assert(link(target, path) == 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)124, &identity) == -1);
    assert(errno == EPERM);
    assert_file_equals(target, "protected\n");
    assert(stat(path, &st) == 0 && st.st_nlink == 2);
    assert(unlink(path) == 0);
}

static void
test_non_daemon_cleanup_does_not_remove_existing_file(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(path, sizeof(path), "%s/not-owned.pid", directory) > 0);
    write_file(path, "another-process\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert_file_equals(path, "another-process\n");
}

static void
test_cleanup_preserves_replacement(const char *directory)
{
    char path[256], old_path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(path, sizeof(path), "%s/replace.pid", directory) > 0);
    assert(snprintf(old_path, sizeof(old_path), "%s/old.pid", directory) > 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)3456, &identity) == 0);
    assert(rename(path, old_path) == 0);
    write_file(path, "replacement\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert_file_equals(path, "replacement\n");
    assert_file_equals(old_path, "3456\n");
}

static void
test_unsafe_parent_and_invalid_arguments(const char *directory)
{
    char unsafe_dir[256], path[320];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(unsafe_dir, sizeof(unsafe_dir), "%s/unsafe", directory) > 0);
    assert(mkdir(unsafe_dir, 0700) == 0);
    assert(chmod(unsafe_dir, 0777) == 0);
    assert(snprintf(path, sizeof(path), "%s/wpa.pid", unsafe_dir) > 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)123, &identity) == -1);
    assert(errno == EPERM);
    assert(chmod(unsafe_dir, 0700) == 0);
    assert(rmdir(unsafe_dir) == 0);

    errno = 0;
    assert(wpa_daemon_pidfile_publish("", (pid_t)123, &identity) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(wpa_daemon_pidfile_publish("/tmp/invalid.pid", (pid_t)0, &identity) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    char directory[] = "/tmp/wpa-daemon-pidfile.XXXXXX";

    assert(mkdtemp(directory) != NULL);
    test_atomic_pid_record_and_owner_cleanup(directory);
    test_legacy_pidfile_permissions_are_migrated(directory);
    test_symlink_and_hardlink_targets_are_rejected(directory);
    test_non_daemon_cleanup_does_not_remove_existing_file(directory);
    test_cleanup_preserves_replacement(directory);
    test_unsafe_parent_and_invalid_arguments(directory);
    puts("wpa_supplicant daemon PID-file atomic publication/identity cleanup regression: PASS");
    return 0;
}
