/* Verify save_buffer() reports delayed close errors and preserves write errno. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "util.h"

static int injected_close_errno;
static int injected_write_errno;
static int injected_creat_errno;

int
udpxy_test_creat(const char *path, mode_t mode)
{
    if (injected_creat_errno) {
        int err = injected_creat_errno;
        injected_creat_errno = 0;
        errno = err;
        return -1;
    }
    return creat(path, mode);
}

ssize_t
udpxy_test_write(int fd, const void *buffer, size_t count)
{
    if (injected_write_errno) {
        int err = injected_write_errno;
        injected_write_errno = 0;
        errno = err;
        return -1;
    }
    return write(fd, buffer, count);
}

/* Close the real descriptor first, then emulate a delayed close/writeback error.
 * This keeps the test deterministic and guarantees the descriptor is released. */
int
udpxy_test_close(int fd)
{
    int rc = close(fd);
    int err = injected_close_errno;

    injected_close_errno = 0;
    if (rc != 0)
        return rc;
    if (err) {
        errno = err;
        return -1;
    }
    return 0;
}

static void
verify_file(const char *path, const char *expected, ssize_t expected_len)
{
    char actual[64];
    ssize_t count;
    int fd = open(path, O_RDONLY);

    assert(fd >= 0);
    count = read(fd, actual, sizeof(actual));
    assert(count == expected_len);
    assert(0 == memcmp(actual, expected, (size_t)expected_len));
    assert(close(fd) == 0);
}

int
main(void)
{
    static const char payload[] = "router";
    char path[128];

    snprintf(path, sizeof(path), "/tmp/udpxy-save-buffer-close-%ld",
             (long)getpid());

    /* Successful writes followed by a delayed close error must fail. */
    (void)unlink(path);
    injected_close_errno = EIO;
    errno = 0;
    assert(save_buffer(payload, sizeof(payload) - 1, path) == -1);
    assert(errno == EIO);
    verify_file(path, payload, (ssize_t)(sizeof(payload) - 1));

    /* A close failure must not overwrite an earlier write failure. */
    (void)unlink(path);
    injected_write_errno = EACCES;
    injected_close_errno = EIO;
    errno = 0;
    assert(save_buffer(payload, sizeof(payload) - 1, path) == -1);
    assert(errno == EACCES);
    verify_file(path, "", 0);

    /* Normal close still returns the number of bytes written. */
    (void)unlink(path);
    errno = 0;
    assert(save_buffer(payload, sizeof(payload) - 1, path) ==
           (ssize_t)(sizeof(payload) - 1));
    verify_file(path, payload, (ssize_t)(sizeof(payload) - 1));
    assert(unlink(path) == 0);

    /* Create failure must not masquerade as one byte written. */
    injected_creat_errno = EACCES;
    errno = 0;
    assert(save_buffer(payload, sizeof(payload) - 1, path) == -1);
    assert(errno == EACCES);

    puts("UDPXY save_buffer close-error regression: PASS");
    return 0;
}
