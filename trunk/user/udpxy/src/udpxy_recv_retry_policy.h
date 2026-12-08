/* Bounded EINTR retry for nonblocking UDPXY HTTP request reads. */
#ifndef UDPXY_RECV_RETRY_POLICY_H
#define UDPXY_RECV_RETRY_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>

#include "udpxy_io_retry_policy.h"

static inline ssize_t
udpxy_recv_with_retry(int sockfd, void *buffer, size_t length, int flags)
{
    unsigned int retries = 0;

    for (;;) {
        ssize_t received = recv(sockfd, buffer, length, flags);
        if (received >= 0) {
            udpxy_io_retry_progress(&retries);
            return received;
        }

        {
            int err = errno;
            if (udpxy_io_retry_on_error(err, &retries))
                continue;
            errno = err ? err : EIO;
        }
        return -1;
    }
}

#endif /* UDPXY_RECV_RETRY_POLICY_H */
