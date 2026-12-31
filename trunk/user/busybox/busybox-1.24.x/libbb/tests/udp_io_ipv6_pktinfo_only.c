#include "../udp_io.c"
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
	if (!(condition)) { \
		fprintf(stderr, "%s:%d: check failed: %s (errno=%d)\\n", \
			__FILE__, __LINE__, #condition, errno); \
		return 1; \
	} \
} while (0)

#if defined(IP_PKTINFO)
#error "test stub must hide IPv4 IP_PKTINFO"
#endif
#if !defined(IPV6_PKTINFO) || !defined(ENABLE_FEATURE_IPV6) || !ENABLE_FEATURE_IPV6
#error "test requires IPv6 packet-info support"
#endif

static int recvmsg_calls, recvfrom_calls, sendmsg_calls, sendto_calls;
static struct in6_addr sent_source_address;
static unsigned int option_calls;
static int last_option_level, last_option;

int setsockopt_1(int fd, int level, int option)
{
	(void)fd;
	++option_calls;
	last_option_level = level;
	last_option = option;
	return 0;
}

ssize_t recvmsg(int fd, struct msghdr *message, int flags)
{
	struct sockaddr_in6 peer;
	struct in6_pktinfo packet_info;
	struct cmsghdr *control;

	(void)fd;
	(void)flags;
	++recvmsg_calls;
	if (!message || message->msg_namelen < sizeof(peer) ||
	    message->msg_controllen < CMSG_SPACE(sizeof(packet_info)) ||
	    !message->msg_iov || message->msg_iovlen < 1) {
		errno = EINVAL;
		return -1;
	}
	memset(&peer, 0, sizeof(peer));
	peer.sin6_family = AF_INET6;
	peer.sin6_addr.s6_addr[15] = 2;
	memcpy(message->msg_name, &peer, sizeof(peer));
	message->msg_namelen = sizeof(peer);
	memset(&packet_info, 0, sizeof(packet_info));
	packet_info.ipi6_addr.s6_addr[15] = 1;
	packet_info.ipi6_ifindex = 17;
	control = CMSG_FIRSTHDR(message);
	if (!control) {
		errno = EINVAL;
		return -1;
	}
	control->cmsg_level = IPPROTO_IPV6;
	control->cmsg_type = IPV6_PKTINFO;
	control->cmsg_len = CMSG_LEN(sizeof(packet_info));
	memcpy(CMSG_DATA(control), &packet_info, sizeof(packet_info));
	message->msg_controllen = CMSG_SPACE(sizeof(packet_info));
	message->msg_flags = 0;
	memset(message->msg_iov[0].iov_base, 0x5a, 4U);
	return 4;
}

ssize_t recvfrom(int fd, void *buffer, size_t length, int flags,
		 struct sockaddr *from, socklen_t *from_length)
{
	struct sockaddr_in6 peer;
	(void)fd; (void)buffer; (void)length; (void)flags;
	++recvfrom_calls;
	memset(&peer, 0, sizeof(peer));
	peer.sin6_family = AF_INET6;
	if (from && from_length && *from_length >= sizeof(peer)) {
		memcpy(from, &peer, sizeof(peer));
		*from_length = sizeof(peer);
	}
	return 4;
}

ssize_t sendmsg(int fd, const struct msghdr *message, int flags)
{
	const struct cmsghdr *control;
	struct in6_pktinfo packet_info;
	(void)fd; (void)flags;
	++sendmsg_calls;
	if (!message || !message->msg_control ||
	    message->msg_controllen < CMSG_LEN(sizeof(packet_info))) {
		errno = EINVAL;
		return -1;
	}
	control = CMSG_FIRSTHDR((struct msghdr *)message);
	if (!control || control->cmsg_level != IPPROTO_IPV6 ||
	    control->cmsg_type != IPV6_PKTINFO ||
	    control->cmsg_len < CMSG_LEN(sizeof(packet_info))) {
		errno = EINVAL;
		return -1;
	}
	memcpy(&packet_info, CMSG_DATA(control), sizeof(packet_info));
	sent_source_address = packet_info.ipi6_addr;
	return (ssize_t)message->msg_iov[0].iov_len;
}

ssize_t sendto(int fd, const void *buffer, size_t length, int flags,
	       const struct sockaddr *to, socklen_t to_length)
{
	(void)fd; (void)buffer; (void)flags; (void)to; (void)to_length;
	++sendto_calls;
	return (ssize_t)length;
}

static int test_ipv6_receive_keeps_packet_info_without_ipv4_macro(void)
{
	struct sockaddr_storage from;
	struct sockaddr_in6 to;
	char payload[16];
	ssize_t received;
	memset(&from, 0, sizeof(from));
	memset(&to, 0, sizeof(to));
	received = recv_from_to(4, payload, sizeof(payload), 0,
				(struct sockaddr *)&from,
				(struct sockaddr *)&to, sizeof(to));
	CHECK(received == 4);
	CHECK(recvmsg_calls == 1);
	CHECK(recvfrom_calls == 0);
	CHECK(from.ss_family == AF_INET6);
	CHECK(to.sin6_family == AF_INET6);
	CHECK(to.sin6_scope_id == 17U);
	CHECK(to.sin6_addr.s6_addr[15] == 1U);
	CHECK((unsigned char)payload[0] == 0x5aU);
	return 0;
}

static int test_ipv6_send_keeps_source_packet_info_without_ipv4_macro(void)
{
	struct sockaddr_in6 peer, source;
	char payload[] = "test";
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
	CHECK(sendmsg_calls == 1);
	CHECK(sendto_calls == 0);
	CHECK(sent_source_address.s6_addr[15] == 9U);
	return 0;
}

static int test_ipv6_packet_info_socket_option_is_requested(void)
{
	option_calls = 0;
	socket_want_pktinfo(4);
	CHECK(option_calls > 0U);
	CHECK(last_option_level == IPPROTO_IPV6);
	CHECK(last_option != 0);
	return 0;
}

int main(void)
{
	CHECK(test_ipv6_receive_keeps_packet_info_without_ipv4_macro() == 0);
	CHECK(test_ipv6_send_keeps_source_packet_info_without_ipv4_macro() == 0);
	CHECK(test_ipv6_packet_info_socket_option_is_requested() == 0);
	puts("libbb IPv6-only packet-info transport regression: PASS");
	return 0;
}
