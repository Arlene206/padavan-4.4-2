/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_SCRIPT_POLICY_H
#define UDHCP_SCRIPT_POLICY_H

#include <stddef.h>
#include <stdint.h>

/*
 * This udhcpc instance sends Ethernet BOOTREQUESTs with a six-byte chaddr.
 * RFC 2131 requires every server DHCPOFFER/DHCPACK/DHCPNAK to use BOOTREPLY.
 * Reject mismatched BOOTP operation or hardware identity before parsing
 * options, even when xid and chaddr happen to match.
 */
/* Bound a DHCPv6 option TLV before reading its payload or advancing. */
static inline int
udhcpc6_option_tlv_size(size_t remaining, size_t payload_length,
			size_t *total_size)
{
	if (!total_size)
		return 0;
	*total_size = 0;
	if (remaining < 4U || payload_length > remaining - 4U)
		return 0;
	*total_size = payload_length + 4U;
	return 1;
}

/* RFC 8415 section 21.1: option code and payload length are 16-bit fields. */
static inline unsigned int
udhcpc6_option_code_value(const uint8_t *option)
{
	return ((unsigned int)option[0] << 8) | (unsigned int)option[1];
}

static inline size_t
udhcpc6_option_payload_length(const uint8_t *option)
{
	return ((size_t)option[2] << 8) | (size_t)option[3];
}

/* A TLV list must consume the complete span; 1-3 trailing bytes are malformed. */
static inline int
udhcpc6_option_list_is_well_formed(const uint8_t *options, size_t length)
{
	if (!options)
		return length == 0U;
	while (length != 0U) {
		size_t option_size, payload_length;

		if (length < 4U)
			return 0;
		payload_length = udhcpc6_option_payload_length(options);
		if (!udhcpc6_option_tlv_size(length, payload_length, &option_size))
			return 0;
		options += option_size;
		length -= option_size;
	}
	return 1;
}

/* RFC 8415 §11.1: a 16-bit DUID type plus 1..128 identifier octets. */
static inline int
udhcpc6_duid_payload_is_valid(size_t payload_length)
{
	return payload_length >= 3U && payload_length <= 130U;
}

/*
 * A server must echo this client's DUID in Advertise and Reply messages.
 * Compare the complete Client Identifier option payload, not only its
 * DUID type, and reject absent, malformed, or differently sized options.
 */
static inline int
udhcpc6_client_id_option_matches(const uint8_t *expected_option,
				 const uint8_t *received_option)
{
	size_t expected_length, received_length, i;

	if (!expected_option || !received_option ||
	    udhcpc6_option_code_value(expected_option) != 1U ||
	    udhcpc6_option_code_value(received_option) != 1U)
		return 0;

	expected_length = udhcpc6_option_payload_length(expected_option);
	received_length = udhcpc6_option_payload_length(received_option);
	if (!udhcpc6_duid_payload_is_valid(expected_length) ||
	    !udhcpc6_duid_payload_is_valid(received_length) ||
	    expected_length != received_length)
		return 0;

	for (i = 0; i < expected_length; ++i) {
		if (expected_option[4U + i] != received_option[4U + i])
			return 0;
	}
	return 1;
}

/*
 * Advertise and Reply must carry one Server Identifier and exactly one
 * Client Identifier matching the DUID sent by this client. Reject duplicate
 * identity options rather than silently accepting the first occurrence.
 */
static inline int
udhcpc6_message_identity_is_valid(const uint8_t *options, size_t length,
				  const uint8_t *expected_client_id)
{
	const uint8_t *client_id = NULL, *server_id = NULL;

	if (!udhcpc6_option_list_is_well_formed(options, length) ||
	    !expected_client_id)
		return 0;

	while (length != 0U) {
		size_t option_size, payload_length;
		unsigned int code;

		if (length < 4U)
			return 0;
		payload_length = udhcpc6_option_payload_length(options);
		if (!udhcpc6_option_tlv_size(length, payload_length, &option_size))
			return 0;
		code = udhcpc6_option_code_value(options);
		if (code == 1U) {
			if (client_id)
				return 0;
			client_id = options;
		} else if (code == 2U) {
			if (server_id ||
			    !udhcpc6_duid_payload_is_valid(payload_length))
				return 0;
			server_id = options;
		}
		options += option_size;
		length -= option_size;
	}

	return server_id != NULL &&
	       udhcpc6_client_id_option_matches(expected_client_id, client_id);
}


static inline int
udhcpc6_status_code_payload_is_valid(size_t payload_length)
{
	return payload_length >= 2U;
}

/* RFC 9915: discard zero-lifetime leases and preferred > valid addresses. */
static inline int
udhcpc6_address_lifetimes_usable(uint32_t preferred_lifetime,
				 uint32_t valid_lifetime)
{
	return valid_lifetime != 0U && preferred_lifetime <= valid_lifetime;
}

/* Keep timers in the signed-safe interval without extending short leases. */
static inline uint32_t
udhcpc6_valid_lifetime_normalize(uint32_t valid_lifetime)
{
	if (valid_lifetime >= 0x10000000U)
		return 0x0fffffffU;
	return valid_lifetime;
}

#define UDHCP_BOOTP_OP_REPLY 2U
#define UDHCP_BOOTP_HTYPE_ETHERNET 1U
#define UDHCP_BOOTP_HLEN_ETHERNET 6U

static inline int
udhcpc_bootp_reply_header_valid(uint8_t op, uint8_t htype, uint8_t hlen)
{
	return op == UDHCP_BOOTP_OP_REPLY &&
	       htype == UDHCP_BOOTP_HTYPE_ETHERNET &&
	       hlen == UDHCP_BOOTP_HLEN_ETHERNET;
}

/*
 * EINTR can consume the full timeout. Saturate before subtracting because
 * timeout is signed while already_waited_sec is unsigned.
 */
static inline unsigned int
udhcpc_wait_remaining_seconds(int timeout, unsigned int already_waited_sec)
{
	if (timeout <= 0 || already_waited_sec >= (unsigned int)timeout)
		return 0U;
	return (unsigned int)timeout - already_waited_sec;
}

/* A missing active receive socket must be retried without expiring the lease. */
#define UDHCP_LISTEN_SOCKET_RETRY_INTERVAL_SECONDS 3U

static inline int
udhcpc_listen_socket_reopen_required(int listen_mode, int listen_none,
				     int socket_fd)
{
	return listen_mode != listen_none && socket_fd < 0;
}

static inline unsigned int
udhcpc_listen_socket_wait_seconds(int timeout, unsigned int already_waited_sec,
				  int listen_mode, int listen_none,
				  int socket_fd)
{
	unsigned int remaining = udhcpc_wait_remaining_seconds(
		timeout, already_waited_sec);

	if (udhcpc_listen_socket_reopen_required(
		    listen_mode, listen_none, socket_fd) &&
	    remaining > UDHCP_LISTEN_SOCKET_RETRY_INTERVAL_SECONDS)
		return UDHCP_LISTEN_SOCKET_RETRY_INTERVAL_SECONDS;
	return remaining;
}

/* The IPv4 subnet mask must be contiguous, in host byte order. */
static inline int
udhcpc_subnet_mask_prefix_length(uint32_t mask, unsigned int *prefix_length)
{
	unsigned int prefix = 0;
	int bit, saw_zero = 0;

	if (!prefix_length)
		return -1;
	*prefix_length = 0;
	for (bit = 31; bit >= 0; --bit) {
		if (mask & (1U << bit)) {
			if (saw_zero)
				return -1;
			++prefix;
		} else {
			saw_zero = 1;
		}
	}
	*prefix_length = prefix;
	return 0;
}

/* Fixed-width DHCP address lists must not contain a partial final
 * tuple; the generic formatter otherwise silently drops trailing bytes. */
static inline int
udhcpc_fixed_width_option_list_is_well_formed(const uint8_t *option,
					      unsigned int length,
					      unsigned int tuple_length)
{
	if (tuple_length == 0U || (!option && length != 0U))
		return 0;
	return length % tuple_length == 0U;
}

/* A non-list DHCP scalar must contain exactly one value of its encoded width.
 * The generic formatter otherwise accepts repeated values and may discard a
 * malformed trailing fragment. */
static inline int
udhcpc_fixed_width_scalar_option_is_well_formed(const uint8_t *option,
						unsigned int length,
						unsigned int value_width)
{
	return option != NULL && value_width != 0U && length == value_width;
}

/* DHCP classless-route options are a sequence of prefix + router tuples.
 * A truncated or invalid trailing tuple must not be silently discarded by
 * xmalloc_optname_optval(), which otherwise returns the valid prefix. */
static inline int
udhcpc_static_routes_option_is_well_formed(const uint8_t *option,
					   unsigned int length)
{
	unsigned int mask, address_bytes;

	if (!option && length != 0U)
		return 0;

	while (length != 0U) {
		if (length < 5U)
			return 0;

		mask = *option++;
		if (mask > 32U)
			return 0;
		--length;

		address_bytes = (mask + 7U) / 8U;
		if (length < address_bytes + 4U)
			return 0;

		option += address_bytes + 4U;
		length -= address_bytes + 4U;
	}

	return 1;
}

/* RFC 5969 option 0x96/0xd4: two length bytes, a 16-byte prefix,
 * and one or more four-byte border-relay IPv4 addresses. */
static inline int
udhcpc_6rd_option_is_well_formed(const uint8_t *option,
				unsigned int length)
{
	unsigned int ipv4_mask_length, prefix_length;

	if (!option || length < 22U)
		return 0;

	ipv4_mask_length = option[0];
	prefix_length = option[1];
	if (ipv4_mask_length > 32U || prefix_length > 128U ||
	    prefix_length + (32U - ipv4_mask_length) > 128U)
		return 0;

	return ((length - 22U) % 4U) == 0U;
}

/* Use an unsigned left operand: option codes can select the top bitmap bit. */
static inline unsigned int
udhcpc_option_bitmap_mask(unsigned int option_code)
{
	return 1U << (option_code % (sizeof(unsigned int) * 8U));
}

/* Keep the exported DHCP lease value identical to the client's lease timer. */
#define UDHCP_LEASE_TIME_DEFAULT_SECONDS 3600U
#define UDHCP_LEASE_TIME_MIN_SECONDS 0x10U
#define UDHCP_LEASE_TIME_MAX_SECONDS 0x0fffffffU

static inline uint32_t
udhcpc_lease_time_effective(uint32_t lease_seconds, int option_valid)
{
	if (!option_valid)
		return UDHCP_LEASE_TIME_DEFAULT_SECONDS;
	if (lease_seconds < UDHCP_LEASE_TIME_MIN_SECONDS)
		return UDHCP_LEASE_TIME_MIN_SECONDS;
	if (lease_seconds >= 0x10000000U)
		return UDHCP_LEASE_TIME_MAX_SECONDS;
	return lease_seconds;
}

/*
 * An absent lease-time option keeps the legacy one-hour default. A present
 * option is valid only when it contains exactly one network-order uint32;
 * malformed presence must never be mistaken for an omitted option.
 * Lookup status: -1 malformed, 0 absent, 1 present.
 */
static inline int
udhcpc_uint32_option_status_valid(int lookup_status,
				  unsigned int option_length)
{
	return lookup_status == 0 ? option_length == 0U :
		lookup_status == 1 && option_length == sizeof(uint32_t);
}

static inline int
udhcpc_lease_time_option_status_valid(int lookup_status,
				      unsigned int option_length)
{
	return udhcpc_uint32_option_status_valid(lookup_status, option_length);
}

/* The subnet mask option is optional, but RFC 2132 requires a
 * present value to contain exactly four octets. */
static inline int
udhcpc_subnet_mask_option_status_valid(int lookup_status,
				       unsigned int option_length)
{
	return udhcpc_uint32_option_status_valid(lookup_status, option_length);
}


/* RFC 2131 defaults: T1=0.5*lease and T2=0.875*lease. */
static inline int
udhcpc_lease_times_resolve(uint32_t lease_seconds,
			   int has_renewal_time, uint32_t renewal_time,
			   int has_rebinding_time, uint32_t rebinding_time,
			   uint32_t *renewal_seconds,
			   uint32_t *rebinding_seconds)
{
	uint32_t renewal, rebinding;

	if (!renewal_seconds || !rebinding_seconds || lease_seconds == 0U)
		return -1;
	renewal = has_renewal_time ? renewal_time : lease_seconds / 2U;
	rebinding = has_rebinding_time ? rebinding_time :
		(lease_seconds * 7U) / 8U;
	if (renewal == 0U || renewal >= rebinding ||
	    rebinding >= lease_seconds)
		return -1;
	*renewal_seconds = renewal;
	*rebinding_seconds = rebinding;
	return 0;
}

/* Lease durations are bounded below INT32_MAX, so signed deltas safely
 * compare monotonic deadlines across unsigned counter wraparound. */
static inline unsigned int
udhcpc_deadline_remaining_seconds(unsigned int now, unsigned int deadline)
{
	int32_t remaining = (int32_t)(deadline - now);
	return remaining > 0 ? (unsigned int)remaining : 0U;
}

/* Retry halfway to T2/expiry (minimum 60s), capped at the deadline. */
static inline unsigned int
udhcpc_deadline_retry_delay(unsigned int now, unsigned int deadline)
{
	unsigned int remaining, delay;
	remaining = udhcpc_deadline_remaining_seconds(now, deadline);
	if (remaining == 0U)
		return 0U;
	delay = remaining / 2U;
	if (delay < 60U)
		delay = 60U;
	if (delay > remaining)
		delay = remaining;
	return delay;
}

/*
 * A failed renewal hook cannot keep an old address configured after lease
 * expiry. Deadline arithmetic remains safe across the monotonic counter wrap.
 */
static inline int
udhcpc_active_lease_expired(unsigned int now,
			    unsigned int expiry_deadline,
			    int lease_deadlines_valid)
{
	return lease_deadlines_valid &&
		udhcpc_deadline_remaining_seconds(now, expiry_deadline) == 0U;
}

/*
 * Select the retry deadline for an existing lease. The client must switch
 * from unicast renewal to broadcast rebinding at T2 and stop at expiry.
 */
static inline int
udhcpc_active_lease_retry_plan(unsigned int now,
			       unsigned int t2_deadline,
			       unsigned int expiry_deadline,
			       int lease_deadlines_valid,
			       int *use_rebinding,
			       int *timeout,
			       unsigned *already_waited_sec)
{
	unsigned int deadline;

	if (!lease_deadlines_valid || !use_rebinding || !timeout ||
	    !already_waited_sec)
		return -1;

	if (udhcpc_deadline_remaining_seconds(now, t2_deadline) == 0U) {
		*use_rebinding = 1;
		deadline = expiry_deadline;
	} else {
		*use_rebinding = 0;
		deadline = t2_deadline;
	}
	*timeout = (int)udhcpc_deadline_retry_delay(now, deadline);
	*already_waited_sec = 0;
	return 0;
}

/*
 * The bound/renew script runs after a DHCPACK but consumes lease time. Before
 * T1, charge its runtime against the initial wait. At/after T1, begin renewal
 * immediately but retain only the actual lease time left for retries. Never
 * treat "script took longer than T1" as proof that the full lease expired.
 *
 * Return 1 when the lease has expired before the callback completed, 0 when
 * it remains valid, and -1 for invalid output pointers.
 */
static inline int
udhcpc_lease_script_plan(uint32_t lease_seconds, uint32_t renewal_seconds,
			 unsigned script_elapsed, int *timeout,
			 unsigned *already_waited_sec)
{
	unsigned int renew_at;

	if (!timeout || !already_waited_sec)
		return -1;
	*timeout = 0;
	*already_waited_sec = 0;
	if (lease_seconds == 0U || script_elapsed >= lease_seconds)
		return 1;
	if (renewal_seconds == 0U || renewal_seconds >= lease_seconds)
		return -1;
	renew_at = renewal_seconds;
	if (script_elapsed < renew_at)
		*timeout = (int)(renew_at - script_elapsed);
	return 0;
}

/*
 * Renewal/rebinding uses an exponential retry sequence: timeout, timeout/2,
 * timeout/4, ... . Exhausting one retransmit interval does not expire the
 * lease; only consuming the complete remaining sequence does.
 */
static inline unsigned int
udhcpc_retry_timer_remaining(int timeout, unsigned int already_waited_sec)
{
	unsigned int remaining = 0;
	unsigned int overrun = 0;
	unsigned int next;

	if (timeout <= 0)
		return 0;

	if (already_waited_sec < (unsigned int)timeout)
		remaining = (unsigned int)timeout - already_waited_sec;
	else
		overrun = already_waited_sec - (unsigned int)timeout;

	for (next = (unsigned int)timeout >> 1; next > 0; next >>= 1)
		remaining += next;

	return overrun >= remaining ? 0 : remaining - overrun;
}

/* Time already spent beyond the current retransmit interval. */
static inline unsigned int
udhcpc_retry_timer_overrun(int timeout, unsigned int already_waited_sec)
{
	if (timeout <= 0 || already_waited_sec <= (unsigned int)timeout)
		return 0;

	return already_waited_sec - (unsigned int)timeout;
}

/*
 * A failed lease event must not be published as a successful DHCP bind.
 * During initial acquisition, retry the same selected request after the
 * configured retry interval. During renewal, charge callback runtime against
 * the complete remaining retry schedule and preserve any later intervals.
 */
static inline void udhcpc_script_failure_prepare_retry(
	int acquiring,
	int retry_timeout,
	unsigned script_elapsed,
	int *timeout,
	unsigned *already_waited_sec,
	int *packet_num)
{
	unsigned remaining;

	if (acquiring) {
		/* A zero -A value must not turn repeated callback failures into a
		 * tight DHCPREQUEST loop. Match deconfig retry's one-second floor. */
		*timeout = retry_timeout > 0 ? retry_timeout : 1;
		*already_waited_sec = 0;
		*packet_num = 0;
		return;
	}

	if (*timeout <= 0) {
		*already_waited_sec = 0;
		return;
	}

	remaining = udhcpc_retry_timer_remaining(*timeout, *already_waited_sec);
	if (remaining == 0 || script_elapsed >= remaining) {
		*timeout = 0;
		*already_waited_sec = 0;
		return;
	}

	/* Saturate rather than wrapping a very long callback runtime. */
	if (script_elapsed > (~0U - *already_waited_sec))
		*already_waited_sec = ~0U;
	else
		*already_waited_sec += script_elapsed;
}

/* arpping(): zero means conflict, one means clear, negative means I/O failure. */
static inline int udhcpc_arp_probe_failed(int probe_status)
{
	return probe_status < 0;
}

/*
 * A failed initial bound callback may have partially configured the interface.
 * Renew/rebind callback failure must retain the currently active lease.
 */
static inline int
udhcpc_bound_script_failure_requires_deconfig(int acquiring)
{
	return acquiring != 0;
}

/* A nonzero event-script status means that lease cleanup is incomplete. */
static inline int udhcpc_deconfig_retry_required(int script_status)
{
	return script_status != 0;
}

/* A pending deconfig must still honor SIGUSR2 for a previously held lease. */
static inline int
udhcpc_deconfig_pending_release_required(int lease_was_active,
					 int release_requested)
{
	return lease_was_active != 0 && release_requested != 0;
}


/* sendto()/safe_write() return a byte count on success and -1 on failure. */
static inline int
udhcpc_packet_send_failed(int send_status)
{
	return send_status < 0;
}

/* Shared one-second floor for DHCP retry timers, including discovery. */
static inline int
udhcpc_retry_delay(int retry_timeout)
{
	return retry_timeout > 0 ? retry_timeout : 1;
}

/*
 * Prepare one DECONFIG_PENDING transition before publishing it to the event
 * loop. Keeping the state and timer fields together makes the retry contract
 * host-testable without emulating BusyBox sockets or signals.
 */
struct udhcpc_deconfig_retry_plan {
	int resume_state;
	int release_on_usr2;
	int timeout;
	int packet_num;
	unsigned already_waited_sec;
};

static inline void
udhcpc_deconfig_retry_plan_init(struct udhcpc_deconfig_retry_plan *plan,
				int resume_state, int release_on_usr2,
				int retry_timeout)
{
	plan->resume_state = resume_state;
	plan->release_on_usr2 = release_on_usr2 != 0;
	plan->timeout = udhcpc_retry_delay(retry_timeout);
	plan->packet_num = 0;
	plan->already_waited_sec = 0;
}

/* Keep retries bounded away from a busy loop when -A is zero or negative. */
static inline int
udhcpc_decline_retry_delay(int retry_timeout)
{
	return udhcpc_retry_delay(retry_timeout);
}


/* A DHCPNAK during initial REQUESTING does not invalidate a held lease. */
static inline int
udhcpc_nak_requires_deconfig(int requesting)
{
	return requesting == 0;
}

/*
 * Outside REBINDING, accept an ACK or NAK only from the server selected for
 * the request. REBINDING DHCPREQUESTs are broadcast to any server, so another
 * server may legitimately renew or invalidate the current address. RFC 2131
 * requires the server to identify itself in the server-ID option. Preserve
 * the legacy address-less mode when no server address was selected: an
 * explicit 0.0.0.0 then behaves like a missing option. Once a server is pinned
 * or while REBINDING, zero is invalid. Limited-broadcast
 * (255.255.255.255) is never a usable server endpoint.
 */
static inline int
udhcpc_server_id_rejected(int rebinding,
			  uint32_t expected_server_id,
			  int server_id_present,
			  uint32_t received_server_id)
{
	if (server_id_present &&
	    (received_server_id == 0xffffffffU ||
	     (received_server_id == 0U &&
	      (rebinding || expected_server_id != 0U))))
		return 1;
	if (rebinding)
		return !server_id_present;

	return expected_server_id != 0 &&
	       (!server_id_present || received_server_id != expected_server_id);
}

/*
 * A server identifier is exactly one IPv4 address. A true absence remains
 * compatible with address-less DHCP servers; a present empty/short/long
 * value, or an option-parser error, must not be treated as absence.
 * Lookup status: -1 malformed, 0 absent, 1 present.
 */
static inline int
udhcpc_server_id_option_status_valid(int lookup_status,
                                     unsigned int option_length)
{
	return lookup_status == 0 ? option_length == 0U :
		lookup_status == 1 && option_length == sizeof(uint32_t);
}

/* Keep the existing NAK-specific callsite name while sharing the policy. */
static inline int
udhcpc_nak_server_id_rejected(int rebinding,
			      uint32_t expected_server_id,
			      int server_id_present,
			      uint32_t received_server_id)
{
	return udhcpc_server_id_rejected(rebinding, expected_server_id,
					 server_id_present, received_server_id);
}

/*
 * A REBINDING ACK may be issued by any server. Resolve its effective server
 * identifier before either committing the lease or sending DHCPDECLINE for
 * an ARP-conflicted address. The same identity is retained for future unicast
 * renewals/releases, and is learned when an address-less offer had no ID.
 */
static inline uint32_t
udhcpc_server_addr_after_ack(uint32_t current_server_addr, int rebinding,
			     int server_id_present, uint32_t received_server_id)
{
	if (server_id_present && (rebinding || current_server_addr == 0U))
		return received_server_id;
	return current_server_addr;
}

/*
 * Validate IPv4/UDP lengths before subtracting headers or copying a DHCP
 * payload. In particular, a small IPv4 total length must not underflow the
 * signed receive length when the IP/UDP headers are removed.
 */
static inline int
udhcp_raw_packet_length_is_valid(size_t received_length,
				  size_t ip_total_length,
				  size_t udp_length,
				  size_t ip_header_length,
				  size_t udp_header_length,
				  size_t minimum_dhcp_payload_length)
{
	size_t maximum = (size_t)-1;
	size_t minimum_udp_length, minimum_ip_length;

	if (udp_header_length > maximum - minimum_dhcp_payload_length)
		return 0;
	minimum_udp_length = udp_header_length + minimum_dhcp_payload_length;
	if (ip_header_length > maximum - minimum_udp_length)
		return 0;
	minimum_ip_length = ip_header_length + minimum_udp_length;

	if (ip_total_length < minimum_ip_length ||
	    received_length < ip_total_length ||
	    udp_length < minimum_udp_length)
		return 0;

	/* UDP must cover exactly the payload carried by this IPv4 datagram. */
	return udp_length == ip_total_length - ip_header_length;
}

/* RFC 2132 defines DHCP_MESSAGE_TYPE as a required one-byte option. */
static inline int
udhcpc_message_type_option_length_valid(int lookup_status,
                                        unsigned int option_length)
{
	return lookup_status == 1 && option_length == 1U;
}


/*
 * A post-bind daemonization failure leaves the address active but the daemon
 * unmanageable unless the lease is removed before the child exits.
 */
static inline int
udhcpc_background_failure_requires_deconfig(int lease_active)
{
	return lease_active != 0;
}

/*
 * A fatal select error ends the event loop. Do not leave a successfully
 * configured lease behind without a running renewal client.
 */
static inline int
udhcpc_select_error_requires_deconfig(int lease_active)
{
	return lease_active != 0;
}

#endif /* UDHCP_SCRIPT_POLICY_H */

