/* GNU89 regression for UDPXY's descriptor presence convention. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <unistd.h>

#include "udpxy_fd_presence_policy.h"

static void
test_descriptor_presence_boundaries(void)
{
    assert(!udpxy_fd_is_present(-1));
    assert(udpxy_fd_is_present(0));
    assert(udpxy_fd_is_present(1));
    assert(udpxy_fd_is_present(FD_SETSIZE - 1));
    assert(udpxy_fd_is_present(INT_MAX));
}

static void
test_open_can_return_descriptor_zero(void)
{
    char path[] = "/tmp/udpxy-fd-zero.XXXXXX";
    int seed = mkstemp(path);
    int fd;

    assert(seed >= 0);
    assert(close(seed) == 0);
    if (close(STDIN_FILENO) != 0)
        assert(errno == EBADF);

    fd = open(path, O_WRONLY | O_TRUNC);
    assert(fd == STDIN_FILENO);
    assert(udpxy_fd_is_present(fd));
    assert(write(fd, "x", 1) == 1);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
}

int
main(void)
{
    test_descriptor_presence_boundaries();
    test_open_can_return_descriptor_zero();
    puts("UDPXY fd 0 presence policy: PASS");
    return 0;
}
