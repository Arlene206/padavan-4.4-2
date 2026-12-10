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

#include "xl2tpd_pidfile_policy.h"

static void
test_pidfile_pid_parser(void)
{
    pid_t pid = 0;
    const char valid[] = "431\n";
    const char no_newline[] = "432";
    const char malformed[] = "431junk";
    const char zero[] = "0\n";
    const char negative[] = "-2\n";
    const char overflow[] = "999999999999999999999999999999\n";

    assert(xl2tpd_pidfile_parse_pid(valid, sizeof(valid) - 1, &pid) == 0);
    assert(pid == 431);
    assert(xl2tpd_pidfile_parse_pid(no_newline, sizeof(no_newline) - 1, &pid) == 0);
    assert(pid == 432);

    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(malformed, sizeof(malformed) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(zero, sizeof(zero) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(negative, sizeof(negative) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(overflow, sizeof(overflow) - 1, &pid) == -1);
    assert(errno == ERANGE);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid("", 0, &pid) == -1);
    assert(errno == EINVAL);
}

static void
test_pidfile_live_owner_executable_identity(void)
{
    char proc_root[] = "/tmp/xl2tpd-proc-XXXXXX";
    char self_dir[256], same_dir[256], other_dir[256];
    char self_exe[256], same_exe[256], other_exe[256];

    assert(mkdtemp(proc_root) != NULL);
    assert(snprintf(self_dir, sizeof(self_dir), "%s/self", proc_root) > 0);
    assert(snprintf(same_dir, sizeof(same_dir), "%s/4242", proc_root) > 0);
    assert(snprintf(other_dir, sizeof(other_dir), "%s/4243", proc_root) > 0);
    assert(snprintf(self_exe, sizeof(self_exe), "%s/exe", self_dir) > 0);
    assert(snprintf(same_exe, sizeof(same_exe), "%s/exe", same_dir) > 0);
    assert(snprintf(other_exe, sizeof(other_exe), "%s/exe", other_dir) > 0);
    assert(mkdir(self_dir, 0700) == 0);
    assert(mkdir(same_dir, 0700) == 0);
    assert(mkdir(other_dir, 0700) == 0);
    assert(symlink("/proc/self/exe", self_exe) == 0);
    assert(symlink("/proc/self/exe", same_exe) == 0);
    assert(symlink("/dev/null", other_exe) == 0);

    assert(xl2tpd_pidfile_owner_matches(4242, getpid(), proc_root) == 1);
    assert(xl2tpd_pidfile_owner_matches(4243, getpid(), proc_root) == 0);
    /* A missing proc entry means the old daemon exited before this check. */
    assert(xl2tpd_pidfile_owner_matches(4244, getpid(), proc_root) == 0);
    assert(xl2tpd_pidfile_owner_matches(getpid(), getpid(), proc_root) == 0);

    errno = 0;
    assert(xl2tpd_pidfile_owner_matches(4242, getpid(), "/tmp") == -1);
    assert(errno == ENOENT);
    errno = 0;
    assert(xl2tpd_pidfile_owner_matches(0, getpid(), proc_root) == 0);

    assert(unlink(self_exe) == 0);
    assert(unlink(same_exe) == 0);
    assert(unlink(other_exe) == 0);
    assert(rmdir(self_dir) == 0);
    assert(rmdir(same_dir) == 0);
    assert(rmdir(other_dir) == 0);
    assert(rmdir(proc_root) == 0);
}

static void
test_pidfile_open_and_descriptor_policy(void)
{
    char regular_path[] = "/tmp/xl2tpd-pidfile-XXXXXX";
    int regular_fd;
    int pipe_fds[2];

    assert(xl2tpd_pidfile_open_error_is_missing(ENOENT) == 1);
    assert(xl2tpd_pidfile_open_error_is_missing(EACCES) == 0);
    assert(xl2tpd_pidfile_open_error_is_missing(EIO) == 0);

    regular_fd = mkstemp(regular_path);
    assert(regular_fd >= 0);
    assert(xl2tpd_pidfile_fd_is_regular_file(regular_fd) == 0);
    assert(close(regular_fd) == 0);
    assert(unlink(regular_path) == 0);

    assert(pipe(pipe_fds) == 0);
    errno = 0;
    assert(xl2tpd_pidfile_fd_is_regular_file(pipe_fds[0]) == -1);
    assert(errno == EINVAL);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}



static int scripted_write_calls;

static ssize_t
scripted_pidfile_write(int fd, const void *buffer, size_t length)
{
    scripted_write_calls++;
    if (scripted_write_calls == 1) {
        errno = EINTR;
        return -1;
    }
    if (scripted_write_calls == 2 && length > 2)
        length = 2;
    return write(fd, buffer, length);
}

static ssize_t
zero_pidfile_write(int fd, const void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return 0;
}

static void
test_pidfile_write_all_retries_and_short_writes(void)
{
    char path[] = "/tmp/xl2tpd-write-XXXXXX";
    char content[32];
    int fd;
    ssize_t length;

    fd = mkstemp(path);
    assert(fd >= 0);
    scripted_write_calls = 0;
    assert(xl2tpd_pidfile_write_all_with(fd, "abcdef", 6,
                                         scripted_pidfile_write) == 0);
    assert(scripted_write_calls >= 3);
    assert(lseek(fd, 0, SEEK_SET) == 0);
    length = read(fd, content, sizeof(content));
    assert(length == 6);
    assert(memcmp(content, "abcdef", 6) == 0);

    errno = 0;
    assert(xl2tpd_pidfile_write_all_with(fd, "x", 1,
                                         zero_pidfile_write) == -1);
    assert(errno == EIO);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}

static void
test_pidfile_owned_file_and_inode_cleanup(void)
{
    char path[] = "/tmp/xl2tpd-owned-XXXXXX";
    char replacement_path[] = "/tmp/xl2tpd-replacement-XXXXXX";
    struct stat original_status;
    struct stat replacement_status;
    int fd;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(xl2tpd_pidfile_fd_is_owned_regular_file(fd, geteuid()) == 0);
    errno = 0;
    assert(xl2tpd_pidfile_fd_is_owned_regular_file(fd, geteuid() + 1) == -1);
    assert(errno == EPERM);
    assert(fstat(fd, &original_status) == 0);
    assert(close(fd) == 0);

    /*
     * Keep both inodes allocated until the atomic rename so the filesystem
     * cannot immediately recycle the original inode for the replacement.
     */
    fd = mkstemp(replacement_path);
    assert(fd >= 0);
    assert(write(fd, "replacement\\n", 12) == 12);
    assert(fstat(fd, &replacement_status) == 0);
    assert(close(fd) == 0);
    assert(original_status.st_dev != replacement_status.st_dev ||
           original_status.st_ino != replacement_status.st_ino);
    assert(rename(replacement_path, path) == 0);

    assert(xl2tpd_pidfile_unlink_if_same(path, original_status.st_dev,
                                        original_status.st_ino) == 0);
    assert(access(path, F_OK) == 0);
    assert(xl2tpd_pidfile_unlink_if_same(path, replacement_status.st_dev,
                                        replacement_status.st_ino) == 1);
    assert(access(path, F_OK) != 0 && errno == ENOENT);
    assert(xl2tpd_pidfile_unlink_if_same(path, replacement_status.st_dev,
                                        replacement_status.st_ino) == 0);
}

static void
test_pidfile_publish_rejects_symlink(void)
{
    char target[] = "/tmp/xl2tpd-target-XXXXXX";
    char link_path[] = "/tmp/xl2tpd-link-XXXXXX";
    char content[32];
    dev_t device;
    ino_t inode;
    int fd;
    int published_fd = -1;
    ssize_t length;

    fd = mkstemp(target);
    assert(fd >= 0);
    assert(write(fd, "keep", 4) == 4);
    assert(close(fd) == 0);

    fd = mkstemp(link_path);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(unlink(link_path) == 0);
    assert(symlink(target, link_path) == 0);

    errno = 0;
    assert(xl2tpd_pidfile_publish(link_path, getpid(), geteuid(),
                                  &device, &inode, &published_fd) == -1);
    assert(errno == ELOOP);
    fd = open(target, O_RDONLY);
    assert(fd >= 0);
    length = read(fd, content, sizeof(content));
    assert(length == 4 && memcmp(content, "keep", 4) == 0);
    assert(close(fd) == 0);
    assert(unlink(link_path) == 0);
    assert(unlink(target) == 0);
}

static void
test_pidfile_publish_complete_record_and_cleanup(void)
{
    char path[] = "/tmp/xl2tpd-publish-XXXXXX";
    char expected[64];
    char actual[64];
    struct stat status;
    struct stat pinned_status;
    struct stat replacement_status;
    char replacement_path[] = "/tmp/xl2tpd-published-replacement-XXXXXX";
    dev_t device;
    ino_t inode;
    int fd;
    int published_fd = -1;
    int replacement_fd;
    int length;
    ssize_t actual_length;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);

    assert(xl2tpd_pidfile_publish(path, getpid(), geteuid(),
                                  &device, &inode, &published_fd) == 0);
    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    actual_length = read(fd, actual, sizeof(actual));
    assert(actual_length > 0);
    length = snprintf(expected, sizeof(expected), "%ld\n", (long)getpid());
    assert(length == actual_length);
    assert(memcmp(actual, expected, (size_t)length) == 0);
    assert(fstat(fd, &status) == 0);
    assert(status.st_dev == device && status.st_ino == inode);
    assert(close(fd) == 0);
    assert(published_fd >= 0);
    assert(fstat(published_fd, &pinned_status) == 0);
    assert(pinned_status.st_dev == device && pinned_status.st_ino == inode);

    /* Replacing the pathname must not recycle the inode pinned by the daemon. */
    replacement_fd = mkstemp(replacement_path);
    assert(replacement_fd >= 0);
    assert(write(replacement_fd, "replacement\\n", 12) == 12);
    assert(fstat(replacement_fd, &replacement_status) == 0);
    assert(close(replacement_fd) == 0);
    assert(replacement_status.st_dev != device ||
           replacement_status.st_ino != inode);
    assert(rename(replacement_path, path) == 0);
    assert(xl2tpd_pidfile_unlink_if_same(path, device, inode) == 0);
    assert(access(path, F_OK) == 0);
    assert(xl2tpd_pidfile_unlink_if_same(path, replacement_status.st_dev,
                                        replacement_status.st_ino) == 1);
    assert(close(published_fd) == 0);
}

static void
test_pidfile_lock_serializes_daemon_start(void)
{
    char path[] = "/tmp/xl2tpd-lock-XXXXXX";
    char lock_path[128];
    int fd;
    int first_lock;
    int second_lock;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
    assert(snprintf(lock_path, sizeof(lock_path), "%s.lock", path) > 0);

    first_lock = xl2tpd_pidfile_open_lock(path, geteuid());
    assert(first_lock >= 0);
    errno = 0;
    second_lock = xl2tpd_pidfile_open_lock(path, geteuid());
    assert(second_lock == -1);
    assert(errno == EWOULDBLOCK || errno == EAGAIN);
    assert(close(first_lock) == 0);

    second_lock = xl2tpd_pidfile_open_lock(path, geteuid());
    assert(second_lock >= 0);
    assert(close(second_lock) == 0);
    assert(unlink(lock_path) == 0);
}

int
main(void)
{
    test_pidfile_pid_parser();
    test_pidfile_live_owner_executable_identity();
    test_pidfile_open_and_descriptor_policy();
    test_pidfile_write_all_retries_and_short_writes();
    test_pidfile_owned_file_and_inode_cleanup();
    test_pidfile_publish_rejects_symlink();
    test_pidfile_publish_complete_record_and_cleanup();
    test_pidfile_lock_serializes_daemon_start();
    puts("xl2tpd PID-file lock, publication, write and inode-cleanup regressions: PASS");
    return 0;
}
