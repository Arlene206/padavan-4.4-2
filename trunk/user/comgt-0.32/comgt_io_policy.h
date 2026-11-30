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


/*
 * A one-byte modem write is atomic with respect to its payload, but it can
 * still be interrupted before transfer. Retry EINTR instead of terminating
 * an otherwise healthy modem session.
 */
static inline int
comgt_write_byte_with(int fd, unsigned char value,
                      ssize_t (*writer)(int, const void *, size_t))
{
    ssize_t written;

    if (fd < 0 || writer == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        written = writer(fd, &value, 1);
    } while (written < 0 && errno == EINTR);

    if (written == 1)
        return 1;
    if (written == 0)
        errno = EIO;
    else if (written > 1)
        errno = EIO;
    return -1;
}

static inline int
comgt_write_byte(int fd, unsigned char value)
{
    return comgt_write_byte_with(fd, value, write);
}

#endif /* COMGT_IO_POLICY_H */
