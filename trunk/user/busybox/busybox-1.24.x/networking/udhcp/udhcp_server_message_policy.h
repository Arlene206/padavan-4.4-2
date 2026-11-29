/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_SERVER_MESSAGE_POLICY_H
#define UDHCP_SERVER_MESSAGE_POLICY_H

#include <stdint.h>
#include <string.h>

/* Ethernet clients require a six-byte, nonzero BOOTP chaddr. */
static inline int
udhcp_server_ethernet_chaddr_valid(unsigned int hlen, const uint8_t *chaddr)
{
    unsigned int i;
    uint8_t nonzero = 0;
    if (hlen != 6U || !chaddr)
        return 0;
    for (i = 0; i < 6U; i++)
        nonzero |= chaddr[i];
    return nonzero != 0U;
}

/* A zero yiaddr marks an unused slot; its zeroed MAC is not a lease. */
static inline int
udhcp_server_lease_mac_matches(uint32_t lease_nip, const uint8_t *lease_mac,
                               const uint8_t *mac)
{
    return lease_nip != 0U && lease_mac && mac &&
           memcmp(lease_mac, mac, 6U) == 0;
}

/* RFC 2131: DHCPDECLINE requires ciaddr to be zero. */
static inline int
udhcp_server_decline_ciaddr_valid(uint32_t ciaddr)
{
    return ciaddr == 0U;
}

/* RFC 2131: DHCPRELEASE must not carry the requested-IP option. */
static inline int
udhcp_server_release_has_no_requested_ip(int requested_ip_present)
{
    return requested_ip_present == 0;
}

/* RFC 2131: DHCPINFORM requires the client's already configured address. */
static inline int
udhcp_server_inform_ciaddr_valid(uint32_t ciaddr)
{
    return ciaddr != 0U;
}

/*
 * DHCPREQUEST field combinations from RFC 2131:
 * SELECTING: server-id + requested IP, ciaddr zero.
 * INIT-REBOOT: requested IP only, ciaddr zero.
 * RENEWING/REBINDING: ciaddr nonzero, neither option present.
 */
static inline int
udhcp_server_request_fields_valid(int server_id_present,
                                  int requested_ip_present,
                                  uint32_t ciaddr)
{
    if (ciaddr == 0U)
        return requested_ip_present != 0;
    return server_id_present == 0 && requested_ip_present == 0;
}

/*
 * SELECTING may be NAKed if this server cannot honor the request.
 * INIT-REBOOT must remain silent when this server has no client record;
 * RENEWING/REBINDING are not NAKed by this request path.
 * The field-combination validator has already rejected invalid tuples.
 */
static inline int
udhcp_server_request_should_nak(int server_id_present,
                                int requested_ip_present,
                                int lease_known)
{
    return server_id_present != 0 ||
           (requested_ip_present != 0 && lease_known != 0);
}

/*
 * udhcp_get_option32() maps a malformed present option to NULL, the same
 * result as an absent option. Address-valued DHCP options must be absent
 * (status 0, length 0) or present with exactly four bytes (status 1).
 */
static inline int
udhcp_server_ipv4_option_length_valid(int lookup_status,
                                      unsigned int option_length)
{
    return (lookup_status == 0 && option_length == 0U) ||
           (lookup_status == 1 && option_length == 4U);
}

/* RFC 2132: DHCP_MESSAGE_TYPE is a required, exactly one-byte option. */
static inline int
udhcp_server_message_type_length_valid(int lookup_status,
                                       unsigned int option_length)
{
    return lookup_status == 1 && option_length == 1U;
}


/*
 * The free-address allocator excludes the server address and the .0/.255
 * host octets in addition to enforcing the configured dynamic range. Apply
 * that same definition when reusing leases or honoring requested addresses.
 */
static inline int
udhcp_server_ip_in_dynamic_pool(uint32_t address, uint32_t start_ip,
                                uint32_t end_ip, uint32_t server_ip)
{
    uint32_t host_octet = address & 0xffU;

    return address >= start_ip && address <= end_ip &&
           address != server_ip && host_octet != 0U && host_octet != 0xffU;
}

/*
 * A dynamic lease is reusable only while it remains a valid pool address and
 * is not occupied by a static mapping.
 */
static inline int
udhcp_server_ip_is_dynamic_candidate(int in_pool, int statically_reserved)
{
    return in_pool && !statically_reserved;
}

static inline int
udhcp_server_requested_ip_eligible(int in_pool, int statically_reserved,
                                   int lease_found, int lease_expired)
{
    if (!udhcp_server_ip_is_dynamic_candidate(in_pool, statically_reserved))
        return 0;
    return !lease_found || lease_expired;
}

#endif /* UDHCP_SERVER_MESSAGE_POLICY_H */
