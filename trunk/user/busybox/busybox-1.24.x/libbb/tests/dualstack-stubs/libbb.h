#ifndef PADAVAN_UDP_IO_DUALSTACK_TEST_LIBBB_H
#define PADAVAN_UDP_IO_DUALSTACK_TEST_LIBBB_H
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
#if !defined(IP_PKTINFO) || !defined(IPV6_PKTINFO)
#error "dual-stack test requires IPv4 and IPv6 packet-info support"
#endif
#endif
