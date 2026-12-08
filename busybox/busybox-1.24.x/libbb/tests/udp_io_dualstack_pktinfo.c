#include "../udp_io.c"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s (errno=%d)\n", \
                __FILE__, __LINE__, #condition, errno); \
        return 1; \
    } \
} while (0)

static int sendmsg_calls;
static int sendto_calls;
static int captured_level;
static int captured_type;
static struct in_addr captured_v4_source;
static struct in6_addr captured_v6_source;

int
setsockopt_1(int fd, int level, int option)
{
    (void)fd;
    (void)level;
    (void)option;
    return 0;
}

ssize_t
sendmsg(int fd, const struct msghdr *message, int flags)
{
    const struct cmsghdr *control;
    (void)fd;
    (void)flags;
    ++sendmsg_calls;
    if (!message || !message->msg_control || !message->msg_iov ||
        message->msg_iovlen < 1) {
        errno = EINVAL;
        return -1;
    }
    control = CMSG_FIRSTHDR((struct msghdr *)message);
    if (!control) {
        errno = EINVAL;
        return -1;
    }
    captured_level = control->cmsg_level;
    captured_type = control->cmsg_type;
    if (captured_level == IPPROTO_IP && captured_type == IP_PKTINFO) {
        struct in_pktinfo packet_info;
        if (control->cmsg_len < CMSG_LEN(sizeof(packet_info))) {
            errno = EINVAL;
            return -1;
        }
        memcpy(&packet_info, CMSG_DATA(control), sizeof(packet_info));
        captured_v4_source = packet_info.ipi_spec_dst;
    } else if (captured_level == IPPROTO_IPV6 &&
               captured_type == IPV6_PKTINFO) {
        struct in6_pktinfo packet_info;
        if (control->cmsg_len < CMSG_LEN(sizeof(packet_info))) {
            errno = EINVAL;
            return -1;
        }
        memcpy(&packet_info, CMSG_DATA(control), sizeof(packet_info));
        captured_v6_source = packet_info.ipi6_addr;
    } else {
        errno = EPROTO;
        return -1;
    }
    return (ssize_t)message->msg_iov[0].iov_len;
}

ssize_t
sendto(int fd, const void *buffer, size_t length, int flags,
       const struct sockaddr *to, socklen_t to_length)
{
    (void)fd;
    (void)buffer;
    (void)flags;
    (void)to;
    (void)to_length;
    ++sendto_calls;
    return (ssize_t)length;
}

ssize_t
recvmsg(int fd, struct msghdr *message, int flags)
{
    (void)fd;
    (void)message;
    (void)flags;
    errno = EAGAIN;
    return -1;
}

ssize_t
recvfrom(int fd, void *buffer, size_t length, int flags,
         struct sockaddr *from, socklen_t *from_length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    (void)flags;
    (void)from;
    (void)from_length;
    errno = EAGAIN;
    return -1;
}

static int
test_ipv4_source_to_ipv6_destination_keeps_ipv4_packet_info(void)
{
    struct sockaddr_in6 peer;
    struct sockaddr_in source;
    char payload[] = "mixed-family";
    ssize_t sent;

    memset(&peer, 0, sizeof(peer));
    memset(&source, 0, sizeof(source));
    peer.sin6_family = AF_INET6;
    peer.sin6_addr.s6_addr[15] = 2;
    source.sin_family = AF_INET;
    source.sin_addr.s_addr = htonl(0xc0000201U);

    sent = send_to_from(4, payload, sizeof(payload), 0,
                        (const struct sockaddr *)&peer,
                        (const struct sockaddr *)&source, sizeof(peer));
    CHECK(sent == (ssize_t)sizeof(payload));
    CHECK(sendmsg_calls == 1);
    CHECK(sendto_calls == 0);
    CHECK(captured_level == IPPROTO_IP);
    CHECK(captured_type == IP_PKTINFO);
    CHECK(captured_v4_source.s_addr == source.sin_addr.s_addr);
    return 0;
}

static int
test_ipv6_source_to_ipv6_destination_keeps_ipv6_packet_info(void)
{
    struct sockaddr_in6 peer;
    struct sockaddr_in6 source;
    char payload[] = "ipv6";
    ssize_t sent;

    memset(&peer, 0, sizeof(peer));
    memset(&source, 0, sizeof(source));
    peer.sin6_family = AF_INET6;
    peer.sin6_addr.s6_addr[15] = 2;
    source.sin6_family = AF_INET6;
    source.sin6_addr.s6_addr[15] = 9;

    sent = send_to_from(4, payload, sizeof(payload), 0,
                        (const struct sockaddr *)&peer,
                        (const struct sockaddr *)&source, sizeof(peer));
    CHECK(sent == (ssize_t)sizeof(payload));
    CHECK(sendmsg_calls == 2);
    CHECK(sendto_calls == 0);
    CHECK(captured_level == IPPROTO_IPV6);
    CHECK(captured_type == IPV6_PKTINFO);
    CHECK(captured_v6_source.s6_addr[15] == 9U);
    return 0;
}

int
main(void)
{
    CHECK(test_ipv4_source_to_ipv6_destination_keeps_ipv4_packet_info() == 0);
    CHECK(test_ipv6_source_to_ipv6_destination_keeps_ipv6_packet_info() == 0);
    puts("libbb dual-stack UDP packet-info source-selection regression: PASS");
    return 0;
}
