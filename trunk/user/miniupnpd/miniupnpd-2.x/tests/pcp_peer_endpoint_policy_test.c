#include <assert.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#include "../pcp_peer_endpoint_policy.h"

static void
test_peer_external_address_suggestion_implies_prefer_failure(void)
{
	assert(miniupnpd_pcp_external_address_mismatch_requires_failure(0, 0) == 0);
	assert(miniupnpd_pcp_external_address_mismatch_requires_failure(1, 0) == 1);
	assert(miniupnpd_pcp_external_address_mismatch_requires_failure(0, 1) == 1);
	assert(miniupnpd_pcp_external_address_mismatch_requires_failure(1, 1) == 1);
}

static void
test_peer_external_port_suggestion_must_match_conntrack(void)
{
	assert(miniupnpd_pcp_peer_external_port_mismatch(0, 45678) == 0);
	assert(miniupnpd_pcp_peer_external_port_mismatch(45678, 45678) == 0);
	assert(miniupnpd_pcp_peer_external_port_mismatch(32000, 45678) == 1);
}

static void
test_ipv4_conntrack_endpoint_is_mapped_for_pcp(void)
{
	struct sockaddr_storage source;
	struct sockaddr_in *source4 = (struct sockaddr_in *)&source;
	struct in6_addr external_address;
	uint16_t external_port = 0;

	memset(&source, 0, sizeof(source));
	source4->sin_family = AF_INET;
	assert(inet_pton(AF_INET, "198.51.100.27", &source4->sin_addr) == 1);
	source4->sin_port = htons(45678);

	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == 0);
	assert(IN6_IS_ADDR_V4MAPPED(&external_address));
	assert(external_address.s6_addr[10] == 0xff);
	assert(external_address.s6_addr[11] == 0xff);
	assert(memcmp(&external_address.s6_addr[12], &source4->sin_addr,
	              sizeof(source4->sin_addr)) == 0);
	assert(external_port == 45678);
}

static void
test_ipv6_conntrack_endpoint_is_preserved(void)
{
	struct sockaddr_storage source;
	struct sockaddr_in6 *source6 = (struct sockaddr_in6 *)&source;
	struct in6_addr expected_address;
	struct in6_addr external_address;
	uint16_t external_port = 0;

	memset(&source, 0, sizeof(source));
	source6->sin6_family = AF_INET6;
	assert(inet_pton(AF_INET6, "2001:db8::1234", &expected_address) == 1);
	source6->sin6_addr = expected_address;
	source6->sin6_port = htons(54321);

	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == 0);
	assert(memcmp(&external_address, &expected_address,
	              sizeof(expected_address)) == 0);
	assert(external_port == 54321);
}

static void
test_zero_conntrack_ports_fail_without_output_changes(void)
{
	struct sockaddr_storage source;
	struct sockaddr_in *source4 = (struct sockaddr_in *)&source;
	struct sockaddr_in6 *source6 = (struct sockaddr_in6 *)&source;
	struct in6_addr external_address;
	uint16_t external_port = 1234;

	memset(&source, 0, sizeof(source));
	source4->sin_family = AF_INET;
	assert(inet_pton(AF_INET, "198.51.100.27", &source4->sin_addr) == 1);
	memset(&external_address, 0x5a, sizeof(external_address));
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == -1);
	assert(errno == EINVAL);
	assert(external_address.s6_addr[0] == 0x5a);
	assert(external_port == 1234);

	memset(&source, 0, sizeof(source));
	source6->sin6_family = AF_INET6;
	assert(inet_pton(AF_INET6, "2001:db8::1234", &source6->sin6_addr) == 1);
	memset(&external_address, 0x6b, sizeof(external_address));
	external_port = 4321;
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == -1);
	assert(errno == EINVAL);
	assert(external_address.s6_addr[0] == 0x6b);
	assert(external_port == 4321);
}

static void
test_unspecified_conntrack_addresses_fail_without_output_changes(void)
{
	struct sockaddr_storage source;
	struct sockaddr_in *source4 = (struct sockaddr_in *)&source;
	struct sockaddr_in6 *source6 = (struct sockaddr_in6 *)&source;
	struct in6_addr external_address;
	uint16_t external_port = 1234;

	memset(&source, 0, sizeof(source));
	source4->sin_family = AF_INET;
	assert(inet_pton(AF_INET, "0.0.0.0", &source4->sin_addr) == 1);
	source4->sin_port = htons(45678);
	memset(&external_address, 0x5a, sizeof(external_address));
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == -1);
	assert(errno == EADDRNOTAVAIL);
	assert(external_address.s6_addr[0] == 0x5a);
	assert(external_port == 1234);

	memset(&source, 0, sizeof(source));
	source6->sin6_family = AF_INET6;
	assert(inet_pton(AF_INET6, "::", &source6->sin6_addr) == 1);
	source6->sin6_port = htons(54321);
	memset(&external_address, 0x6b, sizeof(external_address));
	external_port = 4321;
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == -1);
	assert(errno == EADDRNOTAVAIL);
	assert(external_address.s6_addr[0] == 0x6b);
	assert(external_port == 4321);
}

static void
test_invalid_family_and_null_arguments_fail_without_output_changes(void)
{
	struct sockaddr_storage source;
	struct in6_addr external_address;
	uint16_t external_port = 1234;

	memset(&source, 0, sizeof(source));
	source.ss_family = AF_UNIX;
	memset(&external_address, 0x5a, sizeof(external_address));

	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, &external_port) == -1);
	assert(errno == EAFNOSUPPORT);
	assert(external_address.s6_addr[0] == 0x5a);
	assert(external_port == 1234);

	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		NULL, &external_address, &external_port) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, NULL, &external_port) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_pcp_peer_copy_external_endpoint(
		&source, &external_address, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_pcp_peer_ipv4_remote_address_validation(void)
{
	struct in_addr address;

	assert(inet_pton(AF_INET, "198.51.100.20", &address) == 1);
	assert(miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "192.168.1.20", &address) == 1);
	assert(miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "169.254.1.20", &address) == 1);
	assert(miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));

	assert(inet_pton(AF_INET, "0.0.0.0", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "0.1.2.3", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "127.0.0.1", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "224.0.0.1", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "255.255.255.255", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
	assert(inet_pton(AF_INET, "240.0.0.1", &address) == 1);
	assert(!miniupnpd_pcp_peer_ipv4_address_is_usable(address.s_addr));
}

int
main(void)
{
	test_pcp_peer_ipv4_remote_address_validation();
	test_peer_external_address_suggestion_implies_prefer_failure();
	test_peer_external_port_suggestion_must_match_conntrack();
	test_ipv4_conntrack_endpoint_is_mapped_for_pcp();
	test_ipv6_conntrack_endpoint_is_preserved();
	test_zero_conntrack_ports_fail_without_output_changes();
	test_unspecified_conntrack_addresses_fail_without_output_changes();
	test_invalid_family_and_null_arguments_fail_without_output_changes();
	puts("MiniUPnP PCP PEER conntrack endpoint projection: PASS");
	return 0;
}
