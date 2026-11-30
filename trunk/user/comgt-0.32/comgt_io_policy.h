#ifndef COMGT_IO_POLICY_H
#define COMGT_IO_POLICY_H

#include <errno.h>
#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>

/*
 * Return 1 for one byte, 0 for timeout/transient interruption, and -1 for
 * descriptor or I/O errors. Copy timeout because select() may modify it.
 */
static int
comgt_select_read_byte(int fd, const struct timeval *timeout,
                       unsigned char *value)
{
    fd_set read_fds;
    struct timeval wait;
    int selected;
    ssize_t received;

    if (fd < 0 || fd >= FD_SETSIZE || timeout == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }

    wait = *timeout;
    FD_ZERO(&read_fds);
    FD_SET(fd, &read_fds);

    selected = select(fd + 1, &read_fds, NULL, NULL, &wait);
    if (selected == 0)
        return 0;
    if (selected < 0) {
        if (errno == EINTR)
            return 0;
        return -1;
    }
    if (!FD_ISSET(fd, &read_fds))
        return 0;

    received = read(fd, value, 1);
    if (received == 1)
        return 1;
    if (received == 0) {
        errno = EIO;
        return -1;
    }
    if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
        return 0;
    return -1;
}

#endif /* COMGT_IO_POLICY_H */
