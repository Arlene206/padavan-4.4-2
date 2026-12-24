#ifndef SKIPD_DAEMONIZE_READY_POLICY_H
#define SKIPD_DAEMONIZE_READY_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>

#define SKIPD_DAEMON_MESSAGE_MAGIC 0x534b4452U

struct skipd_daemon_message {
    unsigned int magic;
    int status;
    int error_number;
};

typedef ssize_t (*skipd_daemon_send_fn)(int fd, const void *buffer,
                                        size_t length, int flags);
typedef ssize_t (*skipd_daemon_recv_fn)(int fd, void *buffer,
                                        size_t length, int flags);

static inline int
skipd_daemon_message_valid(const struct skipd_daemon_message *message)
{
    if (message == NULL || message->magic != SKIPD_DAEMON_MESSAGE_MAGIC)
        return 0;
    if (message->status == 0)
        return message->error_number == 0;
    if (message->status == -1)
        return message->error_number > 0;
    return 0;
}

static inline int
skipd_daemon_send_message(int fd, int status, int error_number,
                          skipd_daemon_send_fn send_fn)
{
    struct skipd_daemon_message message;
    const unsigned char *bytes;
    size_t offset = 0;
    int flags = 0;

    if (fd < 0 || send_fn == NULL ||
        !((status == 0 && error_number == 0) ||
          (status == -1 && error_number > 0))) {
        errno = EINVAL;
        return -1;
    }

    memset(&message, 0, sizeof(message));
    message.magic = SKIPD_DAEMON_MESSAGE_MAGIC;
    message.status = status;
    message.error_number = error_number;
    bytes = (const unsigned char *)&message;
#ifdef MSG_NOSIGNAL
    flags = MSG_NOSIGNAL;
#endif
    while (offset < sizeof(message)) {
        ssize_t count = send_fn(fd, bytes + offset,
                                sizeof(message) - offset, flags);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (count == 0) {
            errno = EPIPE;
            return -1;
        }
        if ((size_t)count > sizeof(message) - offset) {
            errno = EIO;
            return -1;
        }
        offset += (size_t)count;
    }
    return 0;
}

static inline int
skipd_daemon_receive_message(int fd, int *status, int *error_number,
                             skipd_daemon_recv_fn recv_fn)
{
    struct skipd_daemon_message message;
    unsigned char *bytes = (unsigned char *)&message;
    size_t offset = 0;

    if (fd < 0 || status == NULL || error_number == NULL ||
        recv_fn == NULL) {
        errno = EINVAL;
        return -1;
    }
    while (offset < sizeof(message)) {
        ssize_t count = recv_fn(fd, bytes + offset,
                                sizeof(message) - offset, 0);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (count == 0) {
            errno = offset == 0 ? ECONNRESET : EPROTO;
            return -1;
        }
        if ((size_t)count > sizeof(message) - offset) {
            errno = EIO;
            return -1;
        }
        offset += (size_t)count;
    }

    if (!skipd_daemon_message_valid(&message)) {
        errno = EPROTO;
        return -1;
    }
    *status = message.status;
    *error_number = message.error_number;
    return 0;
}

#endif /* SKIPD_DAEMONIZE_READY_POLICY_H */
