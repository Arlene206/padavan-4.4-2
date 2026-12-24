#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "../mgr/daemonize_ready_policy.h"

struct fake_channel {
    unsigned char bytes[sizeof(struct skipd_daemon_message) + 8];
    size_t length;
    size_t position;
    size_t max_send;
    size_t max_recv;
    int send_eintr_once;
    int recv_eintr_once;
    int send_zero;
};

static struct fake_channel channel;

static void
reset_channel(void)
{
    memset(&channel, 0, sizeof(channel));
    channel.max_send = 3;
    channel.max_recv = 2;
}

static ssize_t
fake_send(int fd, const void *buffer, size_t length, int flags)
{
    size_t count;

    (void)flags;
    assert(fd == 7);
    if (channel.send_eintr_once) {
        channel.send_eintr_once = 0;
        errno = EINTR;
        return -1;
    }
    if (channel.send_zero)
        return 0;
    count = length < channel.max_send ? length : channel.max_send;
    assert(channel.length + count <= sizeof(channel.bytes));
    memcpy(channel.bytes + channel.length, buffer, count);
    channel.length += count;
    return (ssize_t)count;
}

static ssize_t
fake_recv(int fd, void *buffer, size_t length, int flags)
{
    size_t available;
    size_t count;

    (void)flags;
    assert(fd == 7);
    if (channel.recv_eintr_once) {
        channel.recv_eintr_once = 0;
        errno = EINTR;
        return -1;
    }
    /*
     * Drain buffered bytes even when EOF is scheduled. This lets the
     * partial-message test observe a truncated frame followed by EOF.
     */
    available = channel.length - channel.position;
    if (available == 0)
        return 0;
    count = length < available ? length : available;
    if (count > channel.max_recv)
        count = channel.max_recv;
    memcpy(buffer, channel.bytes + channel.position, count);
    channel.position += count;
    return (ssize_t)count;
}

static void
test_short_io_and_eintr_round_trip(void)
{
    int status = -2;
    int error_number = -2;

    reset_channel();
    channel.send_eintr_once = 1;
    assert(skipd_daemon_send_message(7, 0, 0, fake_send) == 0);
    channel.recv_eintr_once = 1;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == 0);
    assert(status == 0);
    assert(error_number == 0);
    assert(channel.position == sizeof(struct skipd_daemon_message));
}

static void
test_child_setup_error_is_preserved(void)
{
    int status = 0;
    int error_number = 0;

    reset_channel();
    assert(skipd_daemon_send_message(7, -1, EPERM, fake_send) == 0);
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == 0);
    assert(status == -1);
    assert(error_number == EPERM);
}

static void
test_eof_and_partial_eof_fail_closed(void)
{
    int status = 0;
    int error_number = 0;

    reset_channel();
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == -1);
    assert(errno == ECONNRESET);

    reset_channel();
    assert(skipd_daemon_send_message(7, 0, 0, fake_send) == 0);
    channel.length = sizeof(struct skipd_daemon_message) - 1U;
    channel.recv_eof = 1;
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == -1);
    assert(errno == EPROTO);
}

static void
test_invalid_wire_message_is_rejected(void)
{
    struct skipd_daemon_message message;
    int status = 0;
    int error_number = 0;

    reset_channel();
    memset(&message, 0, sizeof(message));
    message.status = 0;
    memcpy(channel.bytes, &message, sizeof(message));
    channel.length = sizeof(message);
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == -1);
    assert(errno == EPROTO);

    reset_channel();
    message.magic = SKIPD_DAEMON_MESSAGE_MAGIC;
    message.status = -1;
    message.error_number = 0;
    memcpy(channel.bytes, &message, sizeof(message));
    channel.length = sizeof(message);
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, fake_recv) == -1);
    assert(errno == EPROTO);
}

static void
test_send_failure_is_reported(void)
{
    reset_channel();
    channel.send_zero = 1;
    errno = 0;
    assert(skipd_daemon_send_message(7, 0, 0, fake_send) == -1);
    assert(errno == EPIPE);
}

static void
test_invalid_arguments_fail_closed(void)
{
    int status = 0;
    int error_number = 0;

    errno = 0;
    assert(skipd_daemon_send_message(-1, 0, 0, fake_send) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(skipd_daemon_send_message(7, 1, 0, fake_send) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, NULL, &error_number, fake_recv) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(skipd_daemon_receive_message(
        7, &status, &error_number, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_short_io_and_eintr_round_trip();
    test_child_setup_error_is_preserved();
    test_eof_and_partial_eof_fail_closed();
    test_invalid_wire_message_is_rejected();
    test_send_failure_is_reported();
    test_invalid_arguments_fail_closed();
    puts("skipd daemon startup readiness protocol: PASS");
    return 0;
}
