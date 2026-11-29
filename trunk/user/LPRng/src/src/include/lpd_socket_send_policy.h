#ifndef LPD_SOCKET_SEND_POLICY_H
#define LPD_SOCKET_SEND_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>

#include <process_io_retry_policy.h>

/* Suppress SIGPIPE per call; callers receive EPIPE for normal cleanup. */
static inline ssize_t
lpd_socket_send_no_sigpipe(int fd, const void *buffer, size_t length)
{
    return send(fd, buffer, length, MSG_NOSIGNAL);
}

typedef ssize_t (*lpd_send_callback)(int fd, const void *buffer,
                                     size_t length, void *context);

/* Deliver a complete stream payload or return an explicit bounded error. */
static inline int
lpd_send_all_with_retry(int fd, const void *buffer, size_t length,
                        lpd_send_callback send_fn, void *context)
{
    size_t offset = 0;
    unsigned int interruptions = 0;

    if (fd < 0 || !send_fn || (length > 0 && !buffer)) {
        errno = EINVAL;
        return -1;
    }

    while (offset < length) {
        size_t remaining = length - offset;
        ssize_t sent;

        errno = 0;
        sent = send_fn(fd, (const char *)buffer + offset, remaining, context);
        if (sent > 0) {
            if ((size_t)sent > remaining) {
                errno = EIO;
                return -1;
            }
            offset += (size_t)sent;
            interruptions = 0;
            continue;
        }
        if (sent < 0 && errno == EINTR) {
            if (process_io_retry_interrupted(&interruptions) == 0)
                continue;
            return -1;
        }
        if (sent == 0 || errno == 0)
            errno = EIO;
        return -1;
    }

    return 0;
}

#endif /* LPD_SOCKET_SEND_POLICY_H */
