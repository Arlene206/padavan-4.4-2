#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <unistd.h>

#define NTP_MSGSIZE_NOAUTH 48U
#define NTP_MSGSIZE (NTP_MSGSIZE_NOAUTH + 4U + 16U)

static void send_datagram(int fd, size_t length)
{
    unsigned char packet[256];
    ssize_t sent;

    assert(length <= sizeof(packet));
    memset(packet, 0x5a, length);
    sent = send(fd, packet, length, 0);
    assert(sent == (ssize_t)length);
}

static void test_unflagged_recvmsg_hides_oversize_length(void)
{
    int sockets[2];
    unsigned char buffer[NTP_MSGSIZE];
    struct iovec iov;
    struct msghdr message;
    ssize_t received;

    assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
    send_datagram(sockets[0], NTP_MSGSIZE + 1U);
    memset(&message, 0, sizeof(message));
    iov.iov_base = buffer;
    iov.iov_len = sizeof(buffer);
    message.msg_iov = &iov;
    message.msg_iovlen = 1;
    received = recvmsg(sockets[1], &message, MSG_DONTWAIT);
    assert(received == (ssize_t)sizeof(buffer));
    assert((message.msg_flags & MSG_TRUNC) != 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void test_recvmsg_reports_original_oversize_length(void)
{
    int sockets[2];
    unsigned char buffer[NTP_MSGSIZE];
    struct iovec iov;
    struct msghdr message;
    ssize_t received;

    assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
    send_datagram(sockets[0], NTP_MSGSIZE + 1U);
    memset(&message, 0, sizeof(message));
    iov.iov_base = buffer;
    iov.iov_len = sizeof(buffer);
    message.msg_iov = &iov;
    message.msg_iovlen = 1;
    received = recvmsg(sockets[1], &message, MSG_DONTWAIT | MSG_TRUNC);
    assert(received == (ssize_t)(NTP_MSGSIZE + 1U));
    assert((message.msg_flags & MSG_TRUNC) != 0);
    close(sockets[0]);
    close(sockets[1]);
}

static void test_recv_reports_original_oversize_length(void)
{
    int sockets[2];
    unsigned char buffer[NTP_MSGSIZE];
    ssize_t received;

    assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
    send_datagram(sockets[0], NTP_MSGSIZE + 1U);
    received = recv(sockets[1], buffer, sizeof(buffer), MSG_DONTWAIT | MSG_TRUNC);
    assert(received == (ssize_t)(NTP_MSGSIZE + 1U));
    close(sockets[0]);
    close(sockets[1]);
}

static void test_valid_ntp_packet_lengths_are_unchanged(void)
{
    const size_t lengths[] = { NTP_MSGSIZE_NOAUTH, NTP_MSGSIZE };
    unsigned int i;

    for (i = 0; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
        int sockets[2];
        unsigned char buffer[NTP_MSGSIZE];
        ssize_t received;

        assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
        send_datagram(sockets[0], lengths[i]);
        received = recv(sockets[1], buffer, sizeof(buffer), MSG_DONTWAIT | MSG_TRUNC);
        assert(received == (ssize_t)lengths[i]);
        close(sockets[0]);
        close(sockets[1]);
    }
}

int main(void)
{
    test_unflagged_recvmsg_hides_oversize_length();
    test_recvmsg_reports_original_oversize_length();
    test_recv_reports_original_oversize_length();
    test_valid_ntp_packet_lengths_are_unchanged();
    puts("NTP datagram truncation and exact-length regression: PASS");
    return 0;
}
