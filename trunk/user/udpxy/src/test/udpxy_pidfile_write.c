/* Exercise make_pidfile against short writes through the production write_buf(). */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "uopt.h"
#include "util.h"
#include "udpxy_pidfile_policy.h"
#include <sys/stat.h>

struct udpxy_opt g_uopt;

/* util.c's focused link keeps write_buf() but not the production udpxy.c
 * error classifiers. These equivalents satisfy the error-only paths; the
 * regression exercises the successful partial-write path. */
int
would_block(int err)
{
    return err == EAGAIN || err == EWOULDBLOCK;
}

int
no_fault(int err)
{
    return err == EPIPE || err == ECONNRESET ||
           err == EAGAIN || err == EWOULDBLOCK;
}

static unsigned int write_calls;
static off_t write_offset;
static int fail_after_first;

ssize_t
udpxy_test_write(int fd, const void *buffer, size_t count)
{
    size_t chunk;
    ssize_t written;
    if (fail_after_first && write_calls > 0) {
        ++write_calls;
        errno = EIO;
        return -1;
    }
    chunk = (write_calls == 0 && count > 2) ? 2 : count;
    written = pwrite(fd, buffer, chunk, write_offset);
    assert(written == (ssize_t)chunk);
    write_offset += written;
    ++write_calls;
    return written;
}

static void test_make_pidfile_rejects_unsafe_existing_targets(void)
{
    char target[] = "/tmp/udpxy-pidfile-target-XXXXXX";
    char link_path[] = "/tmp/udpxy-pidfile-link-XXXXXX";
    char hard_path[] = "/tmp/udpxy-pidfile-hard-XXXXXX";
    char contents[16] = { 0 };
    int fd, temp_fd, read_fd;
    ssize_t count;
    fd = mkstemp(target);
    assert(fd >= 0 && pwrite(fd, "keep", 4, 0) == 4 && close(fd) == 0);
    temp_fd = mkstemp(link_path);
    assert(temp_fd >= 0 && close(temp_fd) == 0 && unlink(link_path) == 0);
    assert(symlink(target, link_path) == 0);
    errno = 0;
    assert(make_pidfile(link_path, (pid_t)765432, NULL) != 0 && errno == ELOOP);
    read_fd = open(target, O_RDONLY);
    assert(read_fd >= 0);
    count = read(read_fd, contents, sizeof(contents));
    assert(count == 4 && memcmp(contents, "keep", 4) == 0 && close(read_fd) == 0);
    assert(unlink(link_path) == 0);
    temp_fd = mkstemp(hard_path);
    assert(temp_fd >= 0 && close(temp_fd) == 0 && unlink(hard_path) == 0);
    assert(link(target, hard_path) == 0);
    errno = 0;
    assert(make_pidfile(target, (pid_t)765433, NULL) != 0 && errno == EPERM);
    memset(contents, 0, sizeof(contents));
    read_fd = open(target, O_RDONLY);
    assert(read_fd >= 0);
    count = read(read_fd, contents, sizeof(contents));
    assert(count == 4 && memcmp(contents, "keep", 4) == 0 && close(read_fd) == 0);
    assert(unlink(hard_path) == 0 && unlink(target) == 0);
}

int main(void)
{
    char path[128], failure_path[128], contents[32] = { 0 };
    struct stat created_stat;
    ssize_t count;
    int fd;
    snprintf(path, sizeof(path), "/tmp/udpxy-pidfile-short-write-%ld", (long)getpid());
    (void)unlink(path);
    write_calls = 0; write_offset = 0; fail_after_first = 0;
    assert(make_pidfile_with_stat(path, (pid_t)123456, NULL, &created_stat) == 0);
    assert(write_calls == 2);
    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    count = read(fd, contents, sizeof(contents) - 1);
    assert(count == 6 && strcmp(contents, "123456") == 0 && close(fd) == 0);
    assert(udpxy_pidfile_unlink_if_same(path, created_stat.st_dev, created_stat.st_ino) == 0);

    snprintf(failure_path, sizeof(failure_path), "/tmp/udpxy-pidfile-partial-failure-%ld", (long)getpid());
    (void)unlink(failure_path);
    write_calls = 0; write_offset = 0; fail_after_first = 1;
    errno = 0;
    assert(make_pidfile_with_stat(failure_path, (pid_t)654321, NULL, NULL) != 0);
    assert(errno == EIO && write_calls == 2);
    errno = 0;
    assert(access(failure_path, F_OK) == -1 && errno == ENOENT);
    test_make_pidfile_rejects_unsafe_existing_targets();
    puts("UDPXY pid-file short-write and partial-failure rollback: PASS");
    return 0;
}
