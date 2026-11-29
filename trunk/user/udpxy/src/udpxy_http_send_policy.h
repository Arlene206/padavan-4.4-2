#ifndef UDPXY_HTTP_SEND_POLICY_H
#define UDPXY_HTTP_SEND_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

typedef ssize_t (*udpxy_http_send_fn)(int, const void *, size_t, void *);

/* Complete a TCP response despite short writes and interruptible send calls. */
static inline int
udpxy_http_send_all_with(int fd, const void *buffer, size_t length,
                         udpxy_http_send_fn sender, void *context)
{
    const unsigned char *bytes = (const unsigned char *)buffer;
    size_t offset = 0U;

    if ((!buffer && length != 0U) || !sender) {
        errno = EINVAL;
        return -1;
    }

    while (offset < length) {
        size_t remaining = length - offset;
        ssize_t sent = sender(fd, bytes + offset, remaining, context);

        if (sent < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (sent == 0) {
            errno = EPIPE;
            return -1;
        }
        if ((size_t)sent > remaining) {
            errno = EIO;
            return -1;
        }

        offset += (size_t)sent;
    }

    return 0;
}

#endif /* UDPXY_HTTP_SEND_POLICY_H */
