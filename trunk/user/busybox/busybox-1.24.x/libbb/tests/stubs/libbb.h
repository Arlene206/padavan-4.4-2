#ifndef PADAVAN_UDP_IO_IPV6_ONLY_TEST_LIBBB_H
#define PADAVAN_UDP_IO_IPV6_ONLY_TEST_LIBBB_H
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#define ENABLE_FEATURE_IPV6 1
#define FAST_FUNC
#define UNUSED_PARAM __attribute__((unused))
#define move_from_unaligned_int(value, source) \
	memcpy(&(value), (source), sizeof(value))
int setsockopt_1(int fd, int level, int option);
/* Emulate IPv6 packet-info support without the IPv4-only IP_PKTINFO extension. */
#undef IP_PKTINFO
#endif
