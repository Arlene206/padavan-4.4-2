#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <arpa/inet.h>

#include "../miniupnpd_procfs_port_policy.h"

static void
test_ipv4_tcp_endpoint(void)
{
	struct in_addr addr;
	unsigned int port;

	assert(miniupnpd_procfs_parse_socket_line(
		"  0: 0100007F:1F90 00000000:0000 0A 00000000:00000000 00:00000000 00000000 1000 0 123\n",
		&addr, &port) == 0);
	assert(port == 8080);
	assert(addr.s_addr == inet_addr("127.0.0.1"));
}

static void
test_wildcard_udp_endpoint(void)
{
	struct in_addr addr;
	unsigned int port;

	assert(miniupnpd_procfs_parse_socket_line(
		" 12: 00000000:0035 00000000:0000 07 00000000:00000000 00:00000000 00000000 0 0 987",
		&addr, &port) == 0);
	assert(port == 53);
	assert(addr.s_addr == INADDR_ANY);
}

static void
test_malformed_and_truncated_rows_fail_closed(void)
{
	struct in_addr addr;
	unsigned int port;
	const char *bad_rows[] = {
		"not a procfs row\n",
		"  0: 0100007:1F90 00000000:0000 0A\n",
		"  0: 0100007F:1F9 00000000:0000 0A\n",
		"  0: 0100007F:1F900 00000000:0000 0A\n",
		"  0: 0100007F:GGGG 00000000:0000 0A\n",
		"  0: 0100007F:FFFFZ 00000000:0000 0A\n"
	};
	size_t i;

	for (i = 0; i < sizeof(bad_rows) / sizeof(bad_rows[0]); i++) {
		errno = 0;
		assert(miniupnpd_procfs_parse_socket_line(bad_rows[i],
			&addr, &port) == -1);
		assert(errno == EIO);
	}
}

static void
test_only_tcp_and_udp_protocols_are_supported(void)
{
	assert(miniupnpd_procfs_protocol_is_supported(IPPROTO_TCP));
	assert(miniupnpd_procfs_protocol_is_supported(IPPROTO_UDP));
	assert(!miniupnpd_procfs_protocol_is_supported(IPPROTO_ICMP));
	assert(!miniupnpd_procfs_protocol_is_supported(0));
	assert(!miniupnpd_procfs_protocol_is_supported(-1));
}

static void
test_null_arguments_are_rejected(void)
{
	struct in_addr addr;
	unsigned int port;

	errno = 0;
	assert(miniupnpd_procfs_parse_socket_line(NULL, &addr, &port) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_procfs_parse_socket_line("0: 0100007F:1F90",
		NULL, &port) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	test_ipv4_tcp_endpoint();
	test_wildcard_udp_endpoint();
	test_malformed_and_truncated_rows_fail_closed();
	test_only_tcp_and_udp_protocols_are_supported();
	test_null_arguments_are_rejected();
	puts("MiniUPnP procfs local-socket parser: PASS");
	return 0;
}
