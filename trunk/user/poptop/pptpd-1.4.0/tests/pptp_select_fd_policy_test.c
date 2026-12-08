#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>

#include "../pptp_select_fd_policy.h"

int main(void)
{
    int pipe_fds[2];
    int max_fd = STDIN_FILENO;
    fd_set read_fds;
    struct timeval timeout;
    char signal_byte = 'T';
    int ready;

    /* pptpctrl receives its TCP control socket on fd 0. */
    if (fcntl(STDIN_FILENO, F_GETFD) < 0) {
        int null_fd = open("/dev/null", O_RDONLY);
        assert(null_fd == STDIN_FILENO);
    }

    assert(pipe(pipe_fds) == 0);
    assert(pipe_fds[0] > max_fd);
    assert(write(pipe_fds[1], &signal_byte, sizeof(signal_byte)) ==
           (ssize_t)sizeof(signal_byte));

    /* Reproduce the old bug: FD_SET(signal_fd) but select(1) ignores it. */
    FD_ZERO(&read_fds);
    FD_SET(pipe_fds[0], &read_fds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    ready = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);
    assert(ready == 0);

    /* The signal descriptor must be included in nfds before select(). */
    assert(pptp_select_fd_include(&max_fd, pipe_fds[0]) == 0);
    assert(max_fd == pipe_fds[0]);
    FD_ZERO(&read_fds);
    FD_SET(pipe_fds[0], &read_fds);
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    ready = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);
    assert(ready == 1);
    assert(FD_ISSET(pipe_fds[0], &read_fds));

    assert(pptp_select_fd_include(&max_fd, STDIN_FILENO) == 0);
    assert(max_fd == pipe_fds[0]);
    errno = 0;
    assert(pptp_select_fd_include(&max_fd, -1) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(pptp_select_fd_include(&max_fd, FD_SETSIZE) == -1);
    assert(errno == EINVAL);
    assert(pptp_select_fd_include(NULL, STDIN_FILENO) == -1);
    assert(max_fd == pipe_fds[0]);

    close(pipe_fds[0]);
    close(pipe_fds[1]);
    puts("PoPToP signal-pipe select monitoring and FD_SETSIZE regression: PASS");
    return 0;
}
