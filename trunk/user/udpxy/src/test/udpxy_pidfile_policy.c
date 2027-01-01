/* PID-file open and cleanup policy regression, including descriptor zero. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "udpxy_pidfile_policy.h"

static void test_pidfile_open_policy(void)
{
    int flags = udpxy_pidfile_open_flags();
    assert(flags & O_WRONLY);
    assert(flags & O_NOFOLLOW);
    assert(flags & O_NONBLOCK);
    assert(flags & O_NOCTTY);
    assert(flags & O_CLOEXEC);
    assert(!(flags & O_TRUNC));
    assert(!(flags & O_CREAT));
}
static void test_pidfile_fd_validation(void)
{
    char path[] = "/tmp/udpxy-pidfile-policy-XXXXXX";
    char hard_path[] = "/tmp/udpxy-pidfile-hardlink-XXXXXX";
    char link_path[] = "/tmp/udpxy-pidfile-symlink-XXXXXX";
    char fifo_path[] = "/tmp/udpxy-pidfile-fifo-XXXXXX";
    struct stat st;
    uid_t other_owner;
    int fd, temp_fd, flags;
    flags = udpxy_pidfile_open_flags();
    fd = mkstemp(path);
    assert(fd >= 0);
    assert(udpxy_pidfile_fd_is_safe(fd, geteuid(), &st) == 0);
    assert(fchmod(fd, 0660) == 0);
    assert(udpxy_pidfile_fd_is_safe(fd, geteuid(), &st) == -1);
    assert(errno == EPERM);
    assert(fchmod(fd, 0600) == 0);
    assert(fstat(fd, &st) == 0);
    other_owner = (geteuid() == (uid_t)0) ? (uid_t)1 : (uid_t)0;
    errno = 0;
    assert(udpxy_pidfile_stat_is_safe(&st, other_owner) == -1);
    assert(errno == EPERM);
    temp_fd = mkstemp(hard_path);
    assert(temp_fd >= 0 && close(temp_fd) == 0 && unlink(hard_path) == 0);
    assert(link(path, hard_path) == 0);
    assert(udpxy_pidfile_fd_is_safe(fd, geteuid(), &st) == -1 && errno == EPERM);
    assert(unlink(hard_path) == 0);
    assert(udpxy_pidfile_fd_is_safe(fd, geteuid(), &st) == 0);
    assert(close(fd) == 0);
    temp_fd = mkstemp(link_path);
    assert(temp_fd >= 0 && close(temp_fd) == 0 && unlink(link_path) == 0);
    assert(symlink(path, link_path) == 0);
    errno = 0;
    fd = open(link_path, flags, 0644);
    assert(fd == -1 && errno == ELOOP);
    assert(unlink(link_path) == 0);
    temp_fd = mkstemp(fifo_path);
    assert(temp_fd >= 0 && close(temp_fd) == 0 && unlink(fifo_path) == 0);
    assert(mkfifo(fifo_path, 0600) == 0);
    errno = 0;
    fd = open(fifo_path, flags, 0644);
    assert(fd == -1 && errno == ENXIO);
    assert(unlink(fifo_path) == 0);
    fd = open("/dev/null", flags, 0644);
    assert(fd >= 0);
    assert(udpxy_pidfile_fd_is_safe(fd, geteuid(), &st) == -1 && errno == EINVAL);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}
static void test_pidfile_unlink_identity(void)
{
    char path[] = "/tmp/udpxy-pidfile-unlink-XXXXXX";
    char replace_path[] = "/tmp/udpxy-pidfile-replace-XXXXXX";
    char content[8] = { 0 };
    struct stat original, replacement_stat;
    int fd, replacement;
    fd = mkstemp(path);
    assert(fd >= 0 && fstat(fd, &original) == 0);
    assert(udpxy_pidfile_unlink_if_same(path, original.st_dev, original.st_ino) == 0);
    errno = 0;
    assert(access(path, F_OK) == -1 && errno == ENOENT);
    assert(close(fd) == 0);
    fd = mkstemp(replace_path);
    assert(fd >= 0 && fstat(fd, &original) == 0);
    assert(unlink(replace_path) == 0);
    replacement = open(replace_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(replacement >= 0);
    assert(write(replacement, "keep", 4) == 4);
    assert(fstat(replacement, &replacement_stat) == 0 && close(replacement) == 0);
    errno = 0;
    assert(udpxy_pidfile_unlink_if_same(replace_path, original.st_dev, original.st_ino) == -1);
    assert(errno == ESTALE);
    replacement = open(replace_path, O_RDONLY);
    assert(replacement >= 0);
    assert(read(replacement, content, sizeof(content)) == 4);
    assert(strcmp(content, "keep") == 0 && close(replacement) == 0);
    assert(udpxy_pidfile_unlink_if_same(replace_path, replacement_stat.st_dev, replacement_stat.st_ino) == 0);
    assert(close(fd) == 0);
}
int main(void)
{
    test_pidfile_open_policy();
    test_pidfile_fd_validation();
    test_pidfile_unlink_identity();
    assert(udpxy_pidfile_close_on_error(1, 0));
    assert(udpxy_pidfile_close_on_error(-1, 0));
    assert(udpxy_pidfile_close_on_error(1, 1));
    assert(!udpxy_pidfile_close_on_error(0, 0));
    assert(!udpxy_pidfile_close_on_error(1, -1));
    assert(udpxy_pidfile_path_fits(0, 1));
    assert(udpxy_pidfile_path_fits(3, 4));
    assert(!udpxy_pidfile_path_fits(4, 4));
    assert(!udpxy_pidfile_path_fits(-1, 4));
    assert(!udpxy_pidfile_path_fits(0, 0));
    puts("UDPXY pid-file target and inode cleanup policy: PASS");
    puts("UDPXY pid-file fd-zero cleanup policy: PASS");
    puts("UDPXY pid-file path capacity policy: PASS");
    return 0;
}
