#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "networkmap_arp_policy.h"
#include "networkmap_arp_nvram_snapshot_policy.h"

static unsigned int networkmap_test_sendto_eintr;
static unsigned int networkmap_test_sendto_calls;
static int networkmap_test_sendto_short;
static int networkmap_test_sendto_error;

static ssize_t
networkmap_test_sendto(int fd, const void *buffer, size_t length, int flags,
                       const struct sockaddr *address,
                       socklen_t address_length)
{
	++networkmap_test_sendto_calls;
	if (networkmap_test_sendto_eintr != 0U) {
		--networkmap_test_sendto_eintr;
		errno = EINTR;
		return -1;
	}
	if (networkmap_test_sendto_error != 0) {
		errno = networkmap_test_sendto_error;
		return -1;
	}
	if (networkmap_test_sendto_short)
		return length > 0U ? (ssize_t)(length - 1U) : 0;
	return sendto(fd, buffer, length, flags, address, address_length);
}


struct networkmap_nvram_snapshot_fake {
	const char *values[3];
	int begin_result;
	int begin_errno;
	int fail_get_index;
	int get_result;
	int get_errno;
	int end_result;
	int end_errno;
	unsigned int begin_calls;
	unsigned int get_calls;
	unsigned int end_calls;
};

static const char *const networkmap_nvram_snapshot_names[3] = {
	"lan_hwaddr", "lan_ipaddr_t", "lan_netmask_t"
};

static int
networkmap_nvram_snapshot_fake_begin(void *context)
{
	struct networkmap_nvram_snapshot_fake *fake =
		(struct networkmap_nvram_snapshot_fake *)context;

	++fake->begin_calls;
	if (fake->begin_result != 0) {
		errno = fake->begin_errno;
		return fake->begin_result;
	}
	return 0;
}

static int
networkmap_nvram_snapshot_fake_get(void *context, const char *name,
				   char **value)
{
	struct networkmap_nvram_snapshot_fake *fake =
		(struct networkmap_nvram_snapshot_fake *)context;
	unsigned int index = fake->get_calls++;

	assert(index < 3U);
	assert(strcmp(name, networkmap_nvram_snapshot_names[index]) == 0);
	if ((int)index == fake->fail_get_index) {
		*value = NULL;
		errno = fake->get_errno;
		return fake->get_result;
	}
	*value = (char *)fake->values[index];
	return fake->values[index] ? 1 : 0;
}

static int
networkmap_nvram_snapshot_fake_end(void *context)
{
	struct networkmap_nvram_snapshot_fake *fake =
		(struct networkmap_nvram_snapshot_fake *)context;

	++fake->end_calls;
	if (fake->end_result != 0) {
		errno = fake->end_errno;
		return fake->end_result;
	}
	return 0;
}

static const struct networkmap_arp_nvram_snapshot_ops
networkmap_nvram_snapshot_fake_ops = {
	networkmap_nvram_snapshot_fake_begin,
	networkmap_nvram_snapshot_fake_get,
	networkmap_nvram_snapshot_fake_end
};

static void
networkmap_nvram_snapshot_fake_init(
	struct networkmap_nvram_snapshot_fake *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->values[0] = "02:11:22:33:44:55";
	fake->values[1] = "192.168.1.1";
	fake->values[2] = "255.255.255.0";
	fake->fail_get_index = -1;
}

static void
test_networkmap_arp_nvram_snapshot_is_one_checked_transaction(void)
{
	struct networkmap_nvram_snapshot_fake fake;
	struct networkmap_arp_nvram_snapshot snapshot;

	networkmap_nvram_snapshot_fake_init(&fake);
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == 0);
	assert(fake.begin_calls == 1U && fake.get_calls == 3U &&
	       fake.end_calls == 1U);
	assert(strcmp(snapshot.hardware_address, fake.values[0]) == 0);
	assert(strcmp(snapshot.ipv4_address, fake.values[1]) == 0);
	assert(strcmp(snapshot.netmask, fake.values[2]) == 0);

	/* A failed begin performs no read and cannot publish partial state. */
	networkmap_nvram_snapshot_fake_init(&fake);
	fake.begin_result = -1;
	fake.begin_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == EACCES);
	assert(errno == EACCES && fake.get_calls == 0U && fake.end_calls == 0U);
	assert(snapshot.hardware_address[0] == '\0');

	/* Read errors remain primary when transaction release also fails. */
	networkmap_nvram_snapshot_fake_init(&fake);
	fake.fail_get_index = 1;
	fake.get_result = -1;
	fake.get_errno = ENOMEM;
	fake.end_result = -1;
	fake.end_errno = EPERM;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == ENOMEM);
	assert(errno == ENOMEM && fake.get_calls == 2U && fake.end_calls == 1U);
	assert(snapshot.hardware_address[0] == '\0' &&
	       snapshot.ipv4_address[0] == '\0');

	/* Missing required keys do not become empty/default scan addresses. */
	networkmap_nvram_snapshot_fake_init(&fake);
	fake.values[1] = NULL;
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == EINVAL);
	assert(errno == EINVAL && fake.end_calls == 1U);
	assert(snapshot.hardware_address[0] == '\0' &&
	       snapshot.ipv4_address[0] == '\0');

	/* Oversized values are rejected instead of silently truncated. */
	networkmap_nvram_snapshot_fake_init(&fake);
	fake.values[0] = "012345678901234567890123";
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == ENAMETOOLONG);
	assert(errno == ENAMETOOLONG && fake.end_calls == 1U);
	assert(snapshot.hardware_address[0] == '\0');

	/* A release failure invalidates an otherwise complete snapshot. */
	networkmap_nvram_snapshot_fake_init(&fake);
	fake.end_result = -1;
	fake.end_errno = EIO;
	assert(networkmap_arp_nvram_snapshot_read(
		&networkmap_nvram_snapshot_fake_ops, &fake, &snapshot) == EIO);
	assert(errno == EIO && fake.get_calls == 3U && fake.end_calls == 1U);
	assert(snapshot.hardware_address[0] == '\0' &&
	       snapshot.ipv4_address[0] == '\0' &&
	       snapshot.netmask[0] == '\0');
}

static void
test_arp_proc_table_failures_are_not_treated_as_empty_inventory(void)
{
	assert(networkmap_arp_proc_table_result(-1, 0, 0, 0, EACCES) == EACCES);
	assert(networkmap_arp_proc_table_result(-1, 0, 0, 0, 0) == EIO);
	assert(networkmap_arp_proc_table_result(0, 0, 0, 0, 0) == EPROTO);
	assert(networkmap_arp_proc_table_result(0, -1, 0, 0, EINTR) == EINTR);
	assert(networkmap_arp_proc_table_result(0, 1, -1, -1, ENOMEM) == ENOMEM);
	assert(networkmap_arp_proc_table_result(0, 1, 0, -1, EBADF) == EBADF);
	assert(networkmap_arp_proc_table_result(0, 1, 0, 0, 0) == 0);
}

static void
test_fullscan_send_failure_preserves_errno(void)
{
	assert(networkmap_arp_scan_send_status(0, EACCES) == 0);
	assert(networkmap_arp_scan_send_status(1, ENOBUFS) == ENOBUFS);
	assert(networkmap_arp_scan_send_status(-1, EHOSTUNREACH) == EHOSTUNREACH);
	assert(networkmap_arp_scan_send_status(1, 0) == EIO);
	assert(networkmap_arp_scan_send_status(1, -1) == EIO);
	puts("networkmap fullscan failed-send status preservation: PASS");
}

static void
test_arp_sendto_retries_eintr_and_requires_full_frames(void)
{
	int sockets[2];
	unsigned char packet[46U];
	unsigned char received[46U];
	ssize_t received_length;

	assert(socketpair(AF_UNIX, SOCK_DGRAM, 0, sockets) == 0);
	memset(packet, 0x5a, sizeof(packet));

	/* An interrupted probe is retried and delivered exactly once. */
	networkmap_test_sendto_eintr = 2U;
	networkmap_test_sendto_calls = 0U;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, sockets[0], packet, sizeof(packet),
		NULL, 0U) == 0);
	assert(networkmap_test_sendto_calls == 3U);
	received_length = recv(sockets[1], received, sizeof(received), 0);
	assert(received_length == (ssize_t)sizeof(packet));
	assert(memcmp(received, packet, sizeof(packet)) == 0);

	/* Eight retries plus the initial attempt are the complete retry budget. */
	networkmap_test_sendto_eintr =
		NETWORKMAP_ARP_SEND_MAX_EINTR_RETRIES + 1U;
	networkmap_test_sendto_calls = 0U;
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, sockets[0], packet, sizeof(packet),
		NULL, 0U) == -1);
	assert(errno == EINTR);
	assert(networkmap_test_sendto_calls ==
	       NETWORKMAP_ARP_SEND_MAX_EINTR_RETRIES + 1U);
	errno = 0;
	assert(recv(sockets[1], received, sizeof(received), MSG_DONTWAIT) == -1);
	assert(errno == EAGAIN || errno == EWOULDBLOCK);

	/* A partial datagram is not counted as a successful ARP probe. */
	networkmap_test_sendto_eintr = 0U;
	networkmap_test_sendto_short = 1;
	networkmap_test_sendto_calls = 0U;
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, sockets[0], packet, sizeof(packet),
		NULL, 0U) == -1);
	assert(errno == EIO);
	assert(networkmap_test_sendto_calls == 1U);
	errno = 0;
	assert(recv(sockets[1], received, sizeof(received), MSG_DONTWAIT) == -1);
	assert(errno == EAGAIN || errno == EWOULDBLOCK);

	/* Non-EINTR errors are returned immediately and preserved. */
	networkmap_test_sendto_short = 0;
	networkmap_test_sendto_error = EACCES;
	networkmap_test_sendto_calls = 0U;
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, sockets[0], packet, sizeof(packet),
		NULL, 0U) == -1);
	assert(errno == EACCES);
	assert(networkmap_test_sendto_calls == 1U);
	networkmap_test_sendto_error = 0;

	/* Invalid descriptors, missing callbacks and mismatched address arguments fail. */
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, -1, packet, sizeof(packet), NULL, 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		NULL, sockets[0], packet, sizeof(packet), NULL, 0U) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_arp_sendto_exact_with(
		networkmap_test_sendto, sockets[0], packet, sizeof(packet),
		NULL, (socklen_t)sizeof(struct sockaddr)) == -1);
	assert(errno == EINVAL);

	assert(close(sockets[0]) == 0);
	assert(close(sockets[1]) == 0);
}


static void
test_interface_name_must_fit_the_ifreq_field(void)
{
	assert(networkmap_arp_interface_name_is_valid("br0", 16U));
	assert(networkmap_arp_interface_name_is_valid("123456789012345", 16U));
	assert(!networkmap_arp_interface_name_is_valid("1234567890123456", 16U));
	assert(!networkmap_arp_interface_name_is_valid("", 16U));
	assert(!networkmap_arp_interface_name_is_valid(NULL, 16U));
	assert(!networkmap_arp_interface_name_is_valid("br0", 0U));
}

static void
test_invalid_interface_indices_are_rejected_before_binding(void)
{
	assert(networkmap_arp_interface_index_is_valid(1));
	assert(networkmap_arp_interface_index_is_valid(4096));
	assert(!networkmap_arp_interface_index_is_valid(0));
	assert(!networkmap_arp_interface_index_is_valid(-1));
}

static void
test_truncated_arp_datagrams_are_rejected(void)
{
	assert(networkmap_arp_datagram_fits(28U, 64U));
	assert(networkmap_arp_datagram_fits(46U, 64U));
	assert(networkmap_arp_datagram_fits(64U, 64U));
	assert(!networkmap_arp_datagram_fits(65U, 64U));
	assert(!networkmap_arp_datagram_fits(1500U, 64U));
	assert(!networkmap_arp_datagram_fits(0U, 0U));
	assert(!networkmap_arp_datagram_fits(1U, 0U));
}


static void
test_failed_local_probe_does_not_age_client(void)
{
	unsigned char pending = 2;
	unsigned char skip_ping = 0;

	assert(networkmap_probe_record_send_result(
		1, 2U, &pending, &skip_ping) == 0);
	assert(pending == 2U);
	assert(skip_ping == NETWORKMAP_PROBE_RETRY_DELAY);
}

static void
test_successful_probe_increments_pending_and_sets_normal_delay(void)
{
	unsigned char pending = 0;
	unsigned char skip_ping = 0;

	assert(networkmap_probe_record_send_result(
		0, 0U, &pending, &skip_ping) == 1);
	assert(pending == 1U);
	assert(skip_ping == NETWORKMAP_PROBE_SUCCESS_DELAY);
}

static void
test_probe_pending_saturates_without_four_bit_wraparound(void)
{
	unsigned char pending = NETWORKMAP_PROBE_PENDING_MAX;
	unsigned char skip_ping = 0;

	assert(networkmap_probe_record_send_result(
		0, NETWORKMAP_PROBE_PENDING_MAX, &pending, &skip_ping) == 1);
	assert(pending == NETWORKMAP_PROBE_PENDING_MAX);
	assert(skip_ping == NETWORKMAP_PROBE_SUCCESS_DELAY);
}

static void
test_probe_result_rejects_invalid_output_or_pending_state(void)
{
	unsigned char pending = 1;
	unsigned char skip_ping = 1;

	errno = 0;
	assert(networkmap_probe_record_send_result(
		0, 0U, NULL, &skip_ping) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_probe_record_send_result(
		0, 0U, &pending, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(networkmap_probe_record_send_result(
		0, NETWORKMAP_PROBE_PENDING_MAX + 1U,
		&pending, &skip_ping) == -1);
	assert(errno == EINVAL);
}

static void
test_socket_so_error_is_propagated_through_errno(void)
{
	errno = EINTR;
	assert(networkmap_arp_socket_error_status(
		0, sizeof(int), sizeof(int)) == 0);
	/* A successful query must not invent or clear an unrelated errno. */
	assert(errno == EINTR);

	errno = 0;
	assert(networkmap_arp_socket_error_status(
		ENETDOWN, sizeof(int), sizeof(int)) == -1);
	assert(errno == ENETDOWN);

	errno = 0;
	assert(networkmap_arp_socket_error_status(
		ENODEV, sizeof(int), sizeof(int)) == -1);
	assert(errno == ENODEV);

	errno = 0;
	assert(networkmap_arp_socket_error_status(
		-1, sizeof(int), sizeof(int)) == -1);
	assert(errno == EIO);
}

static void
test_socket_so_error_rejects_malformed_option_lengths(void)
{
	errno = 0;
	assert(networkmap_arp_socket_error_status(
		0, sizeof(int) - 1U, sizeof(int)) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(networkmap_arp_socket_error_status(
		0, sizeof(int) + 1U, sizeof(int)) == -1);
	assert(errno == EPROTO);

	errno = 0;
	assert(networkmap_arp_socket_error_status(0, 0U, 0U) == -1);
	assert(errno == EPROTO);
}

static void
test_non_arpable_interface_reports_address_family_error(void)
{
	errno = 0;
	assert(networkmap_arp_socket_link_address_status(0U) == -1);
	assert(errno == EAFNOSUPPORT);

	errno = 0;
	assert(networkmap_arp_socket_link_address_status(6U) == 0);
	assert(errno == 0);
}

static void
test_rfc3021_scan_selects_the_other_endpoint(void)
{
	uint32_t peer = 0xdeadbeefU;

	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 1U, 0xc0a80100U, &peer) == 1);
	assert(peer == 0xc0a80101U);

	peer = 0xdeadbeefU;
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 1U, 0xc0a80101U, &peer) == 1);
	assert(peer == 0xc0a80100U);

	peer = 0xdeadbeefU;
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 3U, 0xc0a80101U, &peer) == 0);
	assert(peer == 0xdeadbeefU);
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 0U, 0xc0a80100U, &peer) == 0);
	assert(peer == 0xdeadbeefU);

	errno = 0;
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 1U, 0xc0a80102U, &peer) == -1);
	assert(errno == EINVAL);
	assert(peer == 0xdeadbeefU);

	errno = 0;
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80101U, 1U, 0xc0a80101U, &peer) == -1);
	assert(errno == EINVAL);
	assert(peer == 0xdeadbeefU);

	errno = 0;
	assert(networkmap_arp_scan_rfc3021_peer(
		0xc0a80100U, 1U, 0xc0a80100U, NULL) == -1);
	assert(errno == EINVAL);
	puts("networkmap RFC 3021 /31 peer scan selection: PASS");
}

static void
test_sender_ipv4_rejects_network_and_broadcast_addresses(void)
{
	const uint32_t local = 0xc0a80101U;
	const uint32_t mask = 0xffffff00U;

	assert(networkmap_arp_sender_ipv4_is_usable(
		0xc0a80102U, local, mask));
	assert(!networkmap_arp_sender_ipv4_is_usable(
		0xc0a80100U, local, mask));
	assert(!networkmap_arp_sender_ipv4_is_usable(
		0xc0a801ffU, local, mask));
	assert(!networkmap_arp_sender_ipv4_is_usable(
		0U, local, mask));
	assert(!networkmap_arp_sender_ipv4_is_usable(
		~(uint32_t)0, local, mask));
	assert(!networkmap_arp_sender_ipv4_is_usable(
		local, local, mask));

	/* RFC 3021 /31 links have two usable endpoint addresses. */
	assert(networkmap_arp_sender_ipv4_is_usable(
		0xc0a80100U, 0xc0a80101U, 0xfffffffeU));
	assert(networkmap_arp_sender_ipv4_is_usable(
		0xc0a80101U, 0xc0a80100U, 0xfffffffeU));

	assert(!networkmap_arp_sender_ipv4_is_usable(
		0xc0a80102U, local, 0xff00ff00U));
	puts("networkmap ARP sender IPv4 host-address validation: PASS");
}

int
main(void)
{
	test_networkmap_arp_nvram_snapshot_is_one_checked_transaction();
	test_interface_name_must_fit_the_ifreq_field();
	test_invalid_interface_indices_are_rejected_before_binding();
	test_truncated_arp_datagrams_are_rejected();
	test_arp_sendto_retries_eintr_and_requires_full_frames();
	test_fullscan_send_failure_preserves_errno();
	test_failed_local_probe_does_not_age_client();
	test_successful_probe_increments_pending_and_sets_normal_delay();
	test_probe_pending_saturates_without_four_bit_wraparound();
	test_probe_result_rejects_invalid_output_or_pending_state();
	static const unsigned char valid_mac[6] = {
		0x02, 0x11, 0x22, 0x33, 0x44, 0x55
	};
	static const unsigned char zero_mac[6] = { 0, 0, 0, 0, 0, 0 };
	static const unsigned char multicast_mac[6] = {
		0x01, 0x00, 0x5e, 0x00, 0x00, 0x01
	};
	static const unsigned char broadcast_mac[6] = {
		0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};

	assert(networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IP), 6, 4,
		htons(ARPOP_REQUEST)));
	assert(networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IP), 6, 4,
		htons(ARPOP_REPLY)));

	assert(!networkmap_arp_frame_is_supported(
		htons(ARPHRD_IEEE802), htons(ETH_P_IP), 6, 4,
		htons(ARPOP_REPLY)));
	assert(!networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IPV6), 6, 4,
		htons(ARPOP_REPLY)));
	assert(!networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IP), 8, 4,
		htons(ARPOP_REPLY)));
	assert(!networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IP), 6, 16,
		htons(ARPOP_REPLY)));
	assert(!networkmap_arp_frame_is_supported(
		htons(ARPHRD_ETHER), htons(ETH_P_IP), 6, 4, htons(3)));

	assert(networkmap_arp_sender_mac_is_valid(valid_mac));
	assert(!networkmap_arp_sender_mac_is_valid(NULL));
	assert(!networkmap_arp_sender_mac_is_valid(zero_mac));
	assert(!networkmap_arp_sender_mac_is_valid(multicast_mac));
	assert(!networkmap_arp_sender_mac_is_valid(broadcast_mac));

	assert(networkmap_arp_receive_error_is_retryable(EINTR));
	assert(networkmap_arp_receive_error_is_retryable(EAGAIN));
	assert(networkmap_arp_receive_error_is_retryable(EWOULDBLOCK));

	assert(!networkmap_arp_receive_error_is_retryable(0));
	assert(!networkmap_arp_receive_error_is_retryable(EIO));
	assert(!networkmap_arp_receive_error_is_retryable(EBADF));
	assert(!networkmap_arp_receive_error_is_retryable(ENODEV));
	assert(!networkmap_arp_receive_error_is_retryable(ENETDOWN));

	assert(networkmap_arp_netmask_is_contiguous(0xffffff00U));
	assert(networkmap_arp_netmask_is_contiguous(0xffff0000U));
	assert(networkmap_arp_netmask_is_contiguous(0xfffffffeU));
	assert(networkmap_arp_netmask_is_contiguous(0xffffffffU));
	assert(networkmap_arp_netmask_is_contiguous(0x00000000U));
	assert(!networkmap_arp_netmask_is_contiguous(0xff00ff00U));
	assert(!networkmap_arp_netmask_is_contiguous(0xffffff01U));
	assert(!networkmap_arp_netmask_is_contiguous(0xf0ffffffU));

	assert(networkmap_arp_init_config_status(1, 1, 1) == 0);
	assert(networkmap_arp_init_config_status(0, 1, 1) == EINVAL);
	assert(networkmap_arp_init_config_status(1, 0, 1) == EINVAL);
	assert(networkmap_arp_init_config_status(1, 1, 0) == EINVAL);
	assert(networkmap_arp_init_config_status(-1, 1, 1) == EINVAL);
	assert(networkmap_arp_init_config_status(1, -1, 1) == EINVAL);
	assert(networkmap_arp_init_config_status(1, 1, -1) == EINVAL);

	assert(networkmap_arp_receive_timeout_error(0, 0) == 0);
	assert(networkmap_arp_receive_timeout_error(0, EINTR) == 0);
	assert(networkmap_arp_receive_timeout_error(-1, EACCES) == EACCES);
	assert(networkmap_arp_receive_timeout_error(-1, 0) == EIO);
	assert(networkmap_arp_receive_timeout_error(-1, -1) == EIO);

	assert(!networkmap_arp_socket_fd_is_valid(-1));
	assert(networkmap_arp_socket_fd_is_valid(0));
	assert(networkmap_arp_socket_fd_is_valid(1));
	assert(networkmap_arp_socket_fd_is_valid(2));
	assert(networkmap_arp_socket_fd_is_valid(3));
	assert(!networkmap_arp_socket_fd_needs_duplication(-1));
	assert(networkmap_arp_socket_fd_needs_duplication(0));
	assert(networkmap_arp_socket_fd_needs_duplication(1));
	assert(networkmap_arp_socket_fd_needs_duplication(2));
	assert(!networkmap_arp_socket_fd_needs_duplication(3));

	test_arp_proc_table_failures_are_not_treated_as_empty_inventory();
	test_socket_so_error_is_propagated_through_errno();
	test_socket_so_error_rejects_malformed_option_lengths();
	test_non_arpable_interface_reports_address_family_error();
	test_rfc3021_scan_selects_the_other_endpoint();
	test_sender_ipv4_rejects_network_and_broadcast_addresses();
	puts("networkmap ARP frame, receive and socket error policy: PASS");
	return 0;
}
