/* Exercise make_pidfile against short writes through the production write_buf(). */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "uopt.h"
#include "util.h"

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

ssize_t
udpxy_test_write(int fd, const void *buffer, size_t count)
{
    size_t chunk = (write_calls == 0 && count > 2) ? 2 : count;
    ssize_t written = pwrite(fd, buffer, chunk, write_offset);

    assert(written == (ssize_t)chunk);
    write_offset += written;
    ++write_calls;
    return written;
}

int
main(void)
{
    char path[128];
    char contents[32] = { 0 };
    ssize_t count;
    int fd;

    snprintf(path, sizeof(path), "/tmp/udpxy-pidfile-short-write-%ld",
             (long)getpid());
    (void)unlink(path);
    assert(make_pidfile(path, (pid_t)123456, NULL) == 0);
    assert(write_calls == 2);

    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    count = read(fd, contents, sizeof(contents) - 1);
    assert(count == 6);
    assert(strcmp(contents, "123456") == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);

    puts("UDPXY pid-file short-write completion regression: PASS");
    return 0;
}
