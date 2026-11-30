/* Force positive short reads and verify txtf_read never exceeds remaining capacity. */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "util.h"

static unsigned int read_calls;

ssize_t
udpxy_test_read(int fd, void *buffer, size_t count)
{
    (void)fd;
    if (read_calls == 0) {
        assert(count == 7);
        memcpy(buffer, "abc", 3);
        ++read_calls;
        return 3;
    }
    if (read_calls == 1) {
        /* After the first short read, exactly four bytes remain. */
        assert(count == 4);
        memcpy(buffer, "defg", 4);
        ++read_calls;
        return 4;
    }
    errno = EIO;
    assert(!"txtf_read issued an unexpected extra read");
    return -1;
}

/* util.c's mperror() retains this diagnostic edge in the focused link. */
int
tmfprintf(FILE *stream, const char *format, ...)
{
    (void)stream;
    (void)format;
    return 0;
}

int
main(void)
{
    char destination[8];
    ssize_t length;

    memset(destination, 0xa5, sizeof(destination));
    length = txtf_read("/dev/null", destination, sizeof(destination), NULL);
    assert(length == 7);
    assert(read_calls == 2);
    assert(memcmp(destination, "abcdefg", 7) == 0);
    assert(destination[7] == '\0');
    puts("UDPXY text-file short-read destination bounds regression: PASS");
    return 0;
}
