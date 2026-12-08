#ifndef UDPXY_HTTP_REQUEST_BUFFER_POLICY_H
#define UDPXY_HTTP_REQUEST_BUFFER_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

/*
 * Make a received HTTP request safe for diagnostic string consumers.
 * recv() returns a byte count, not a C string; reserve one byte and reject
 * lengths that cannot be terminated inside the caller's buffer.
 */
static inline int
udpxy_http_request_terminate(char *buffer, size_t capacity, ssize_t received)
{
    if (!buffer || capacity == 0U || received < 0 ||
        (size_t)received >= capacity) {
        errno = EINVAL;
        return -1;
    }

    buffer[(size_t)received] = '\0';
    return 0;
}

#endif /* UDPXY_HTTP_REQUEST_BUFFER_POLICY_H */
