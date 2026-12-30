#ifndef NETWORKMAP_ARP_POLICY_H
#define NETWORKMAP_ARP_POLICY_H

#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>

#include <errno.h>
#include <arpa/inet.h>
#include <net/if_arp.h>
#include <netinet/if_ether.h>

/*
 * The bridge scanner only consumes Ethernet/IPv4 ARP. Reject other protocol
 * shapes and operations before interpreting sender/target fields.
 * Header fields are passed in their on-wire byte order.
 */
static inline int
networkmap_arp_frame_is_supported(unsigned short hardware_type,
				  unsigned short protocol_type,
				  unsigned int hardware_address_length,
				  unsigned int protocol_address_length,
				  unsigned short operation)
{
	unsigned short host_operation = ntohs(operation);

	return ntohs(hardware_type) == ARPHRD_ETHER &&
	       ntohs(protocol_type) == ETH_P_IP &&
	       hardware_address_length == 6U &&
	       protocol_address_length == 4U &&
	       (host_operation == ARPOP_REQUEST ||
		host_operation == ARPOP_REPLY);
}

/*
 * ifreq.ifr_name is fixed-width. Require a nonempty name terminated inside
 * the field before copying it to the interface-index ioctl request.
 */
static inline int
networkmap_arp_interface_name_is_valid(const char *device, size_t capacity)
{
	size_t length = 0;

	if (!device || capacity == 0U)
		return 0;
	while (length < capacity && device[length] != '\0')
		++length;
	return length > 0U && length < capacity;
}

/* Linux interface indices are positive; zero and negative values are invalid. */
static inline int
networkmap_arp_interface_index_is_valid(int ifindex)
{
	return ifindex > 0;
}

/* ARP sender addresses must be nonzero, individual (not multicast) MACs. */
static inline int
networkmap_arp_sender_mac_is_valid(const unsigned char *sender_mac)
{
	unsigned int i;
	unsigned char nonzero = 0;

	if (!sender_mac || (sender_mac[0] & 0x01U))
		return 0;

	for (i = 0; i < 6U; i++)
		nonzero |= sender_mac[i];

	return nonzero != 0;
}

/*
 * inet_aton() accepts non-contiguous masks such as 255.0.255.0. The scanner
 * derives a host range from the inverse mask, so only contiguous CIDR masks
 * are safe to use for subnet and broadcast calculations.
 */
static inline int
networkmap_arp_netmask_is_contiguous(uint32_t host_mask)
{
	uint32_t inverted = ~host_mask;

	return (inverted & (inverted + 1U)) == 0U;
}

/*
 * A subnet's network and directed-broadcast addresses are not client hosts.
 * Keep both valid endpoints for /31 links; /32 has no other on-link host.
 * Addresses and mask are supplied in host byte order.
 */
static inline int
networkmap_arp_sender_ipv4_is_usable(uint32_t sender_address,
                                     uint32_t local_address,
                                     uint32_t network_mask)
{
	uint32_t host_mask, network_address, broadcast_address;

	if (!networkmap_arp_netmask_is_contiguous(network_mask))
		return 0;
	if (sender_address == 0U || sender_address == ~(uint32_t)0 ||
	    sender_address == local_address)
		return 0;

	host_mask = ~network_mask;
	if (host_mask > 1U) {
		network_address = local_address & network_mask;
		broadcast_address = network_address | host_mask;
		if (sender_address == network_address ||
		    sender_address == broadcast_address)
			return 0;
	}

	return 1;
}

/*
 * RFC 3021 assigns both addresses in a /31 to the two link endpoints. The
 * traditional host-index loop (1 <= index < host_mask) is empty for /31, so
 * explicitly select the endpoint opposite the local address.
 *
 * Return 1 with the peer address for /31, 0 for all other prefixes, and -1
 * for malformed /31 arguments. Addresses and mask are in host byte order.
 * Leave the output untouched on 0 or -1.
 */
static inline int
networkmap_arp_scan_rfc3021_peer(uint32_t network_address,
                                 uint32_t host_mask,
                                 uint32_t local_address,
                                 uint32_t *peer_address)
{
	uint32_t peer;

	if (!peer_address) {
		errno = EINVAL;
		return -1;
	}
	if (host_mask != 1U)
		return 0;
	if ((network_address & 1U) != 0U ||
	    network_address == ~(uint32_t)0) {
		errno = EINVAL;
		return -1;
	}

	if (local_address == network_address)
		peer = network_address + 1U;
	else if (local_address == network_address + 1U)
		peer = network_address;
	else {
		errno = EINVAL;
		return -1;
	}

	*peer_address = peer;
	return 1;
}

/*
 * Do not start a LAN scan until all address inputs are parsed. A malformed or
 * missing NVRAM value must not be mistaken for successful receive-timeout setup.
 */
static inline int
networkmap_arp_init_config_status(int hardware_address_valid,
				  int ipv4_address_valid,
				  int netmask_valid)
{
	if (hardware_address_valid != 1 ||
	    ipv4_address_valid != 1 ||
	    netmask_valid != 1)
		return EINVAL;
	return 0;
}

/*
 * A valid /proc/net/arp inventory must have a header and complete without
 * read or close errors. This is the only discovery source for scan-blocked
 * large subnets, so failures must not be mistaken for an empty table.
 */
static inline int
networkmap_arp_proc_table_result(int open_status, int header_status,
				 int read_status, int close_status,
				 int saved_errno)
{
	if (open_status != 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (header_status == 0)
		return EPROTO;
	if (header_status < 0 || read_status != 0 || close_status != 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return 0;
}

/*
 * recvfrom() may be interrupted by the daemon's flag-only signal handlers or
 * time out after the full scan. Those conditions end this drain pass; other
 * errors are propagated so main can clean up and let the supervisor restart.
 */
static inline int
networkmap_arp_receive_error_is_retryable(int error)
{
	return error == EINTR || error == EAGAIN || error == EWOULDBLOCK;
}

/* SO_RCVTIMEO is required to keep the ARP receive loop bounded. */
static inline int
networkmap_arp_receive_timeout_error(int option_status, int saved_errno)
{
	if (option_status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * SO_ERROR is returned through optval; getsockopt() itself can succeed while
 * the socket reports a pending network error. Propagate that value through
 * errno so create_socket() does not retain an unrelated earlier errno.
 */
static inline int
networkmap_arp_socket_error_status(int socket_error, size_t returned_length,
                                   size_t expected_length)
{
	if (expected_length == 0U || returned_length != expected_length) {
		errno = EPROTO;
		return -1;
	}
	if (socket_error < 0) {
		errno = EIO;
		return -1;
	}
	if (socket_error > 0) {
		errno = socket_error;
		return -1;
	}
	return 0;
}

/* A packet socket without a link-layer address cannot send Ethernet ARP. */
static inline int
networkmap_arp_socket_link_address_status(unsigned int address_length)
{
	if (address_length == 0U) {
		errno = EAFNOSUPPORT;
		return -1;
	}
	return 0;
}

/* Descriptors 0-2 are redirected by daemon(0, 0); keep the socket above them. */
static inline int
networkmap_arp_socket_fd_is_valid(int fd)
{
	return fd >= 0;
}

static inline int
networkmap_arp_socket_fd_needs_duplication(int fd)
{
	return fd >= 0 && fd <= 2;
}

/*
 * With MSG_TRUNC, Linux reports the original datagram length. Reject any
 * frame whose tail did not fit in the fixed receive buffer.
 */
static inline int
networkmap_arp_datagram_fits(size_t received_length, size_t buffer_capacity)
{
	return buffer_capacity != 0U && received_length <= buffer_capacity;
}

/*
 * ARP probes are independent link-layer datagrams. Retry a transient EINTR
 * without aging the peer, and accept only an atomic full-frame send.
 */
#define NETWORKMAP_ARP_SEND_MAX_EINTR_RETRIES 8U

typedef ssize_t (*networkmap_arp_sendto_function)(
	int, const void *, size_t, int, const struct sockaddr *, socklen_t);

static inline int
networkmap_arp_sendto_exact_with(networkmap_arp_sendto_function sender,
				 int socket_fd, const void *buffer, size_t length,
				 const struct sockaddr *destination,
				 socklen_t destination_length)
{
	unsigned int retries = 0;

	if (!sender || socket_fd < 0 || !buffer || length == 0U ||
	    ((destination == NULL) != (destination_length == 0U))) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		ssize_t sent = sender(socket_fd, buffer, length, 0,
				     destination, destination_length);

		if (sent >= 0) {
			if ((size_t)sent == length)
				return 0;
			errno = EIO;
			return -1;
		}
		if (errno == EINTR &&
		    retries < NETWORKMAP_ARP_SEND_MAX_EINTR_RETRIES) {
			++retries;
			continue;
		}
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
}

static inline int
networkmap_arp_sendto_exact(int socket_fd, const void *buffer, size_t length,
			    const struct sockaddr *destination,
			    socklen_t destination_length)
{
	return networkmap_arp_sendto_exact_with(
		sendto, socket_fd, buffer, length,
		destination, destination_length);
}

/*
 * Full-scan progress is authoritative: a failed local send must stop the
 * scan instead of silently marking an unprobed address as completed.
 */
static inline int
networkmap_arp_scan_send_status(int send_status, int saved_errno)
{
	if (send_status == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

#define NETWORKMAP_PROBE_PENDING_MAX 15U
#define NETWORKMAP_PROBE_SUCCESS_DELAY 224U
#define NETWORKMAP_PROBE_RETRY_DELAY 240U

/*
 * Keep local transmit failures separate from missing peer responses. Only a
 * successfully sent ARP request is eligible to increment the 4-bit pending
 * counter; failed sends get a shorter retry delay without aging the client.
 */
static inline int
networkmap_probe_record_send_result(int send_status,
				    unsigned int current_pending,
				    unsigned char *next_pending,
				    unsigned char *next_skip_ping)
{
	if (!next_pending || !next_skip_ping ||
	    current_pending > NETWORKMAP_PROBE_PENDING_MAX) {
		errno = EINVAL;
		return -1;
	}

	*next_pending = (unsigned char)current_pending;
	if (send_status == 0) {
		if (current_pending < NETWORKMAP_PROBE_PENDING_MAX)
			++*next_pending;
		*next_skip_ping = NETWORKMAP_PROBE_SUCCESS_DELAY;
		return 1;
	}

	*next_skip_ping = NETWORKMAP_PROBE_RETRY_DELAY;
	return 0;
}

#endif
