/* GNU89 regression tests for DHCP server DECLINE/RELEASE fields. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "udhcp_server_message_policy.h"

static void
test_ethernet_chaddr_must_be_six_bytes_and_nonzero(void)
{
    const uint8_t zero_mac[6] = { 0, 0, 0, 0, 0, 0 };
    const uint8_t client_mac[6] = { 0x02, 0x11, 0x22, 0x33, 0x44, 0x55 };

    assert(!udhcp_server_ethernet_chaddr_valid(5U, client_mac));
    assert(!udhcp_server_ethernet_chaddr_valid(6U, zero_mac));
    assert(!udhcp_server_ethernet_chaddr_valid(6U, NULL));
    assert(udhcp_server_ethernet_chaddr_valid(6U, client_mac));
}

static void
test_empty_lease_slot_cannot_match_its_zeroed_mac(void)
{
    const uint8_t client_mac[6] = { 0x02, 0x11, 0x22, 0x33, 0x44, 0x55 };
    const uint8_t other_mac[6] = { 0x02, 0xaa, 0xbb, 0xcc, 0xdd, 0xee };

    assert(!udhcp_server_lease_mac_matches(0U, client_mac, client_mac));
    assert(udhcp_server_lease_mac_matches(0xc0a80164U, client_mac, client_mac));
    assert(!udhcp_server_lease_mac_matches(0xc0a80164U, client_mac, other_mac));
}

static void
test_decline_requires_zero_ciaddr(void)
{
    assert(udhcp_server_decline_ciaddr_valid(0U));
    assert(!udhcp_server_decline_ciaddr_valid(1U));
    assert(!udhcp_server_decline_ciaddr_valid(0xffffffffU));
}

static void
test_release_rejects_requested_ip_option(void)
{
    assert(udhcp_server_release_has_no_requested_ip(0));
    assert(!udhcp_server_release_has_no_requested_ip(1));
}

static void
test_inform_requires_nonzero_ciaddr(void)
{
    assert(!udhcp_server_inform_ciaddr_valid(0U));
    assert(udhcp_server_inform_ciaddr_valid(1U));
    assert(udhcp_server_inform_ciaddr_valid(0xffffffffU));
}

static void
test_request_requires_valid_state_field_combinations(void)
{
    /* SELECTING: server-id and requested IP, with ciaddr zero. */
    assert(udhcp_server_request_fields_valid(1, 1, 0U));
    /* INIT-REBOOT: requested IP only, with ciaddr zero. */
    assert(udhcp_server_request_fields_valid(0, 1, 0U));
    /* RENEWING/REBINDING: ciaddr only. */
    assert(udhcp_server_request_fields_valid(0, 0, 1U));
    assert(udhcp_server_request_fields_valid(0, 0, 0xffffffffU));

    /* Reject malformed combinations before the server can renew a lease. */
    assert(!udhcp_server_request_fields_valid(1, 0, 0U));
    assert(!udhcp_server_request_fields_valid(1, 1, 1U));
    assert(!udhcp_server_request_fields_valid(1, 0, 1U));
    assert(!udhcp_server_request_fields_valid(0, 1, 1U));
    assert(!udhcp_server_request_fields_valid(0, 0, 0U));
}

static void
test_request_nak_requires_record_for_init_reboot(void)
{
    /* SELECTING may be NAKed whether or not a local lease exists. */
    assert(udhcp_server_request_should_nak(1, 1, 0));
    assert(udhcp_server_request_should_nak(1, 1, 1));
    /* INIT-REBOOT with a local record but a mismatched IP gets a NAK. */
    assert(udhcp_server_request_should_nak(0, 1, 1));
    /* An unknown INIT-REBOOT client must remain silent. */
    assert(!udhcp_server_request_should_nak(0, 1, 0));
    /* RENEWING/REBINDING must not be NAKed by this path. */
    assert(!udhcp_server_request_should_nak(0, 0, 0));
    assert(!udhcp_server_request_should_nak(0, 0, 1));
}

static void
test_ipv4_address_options_distinguish_malformed_from_absent(void)
{
    /* A genuinely absent option is valid. */
    assert(udhcp_server_ipv4_option_length_valid(0, 0U));

    /* Present IPv4 address options require exactly four bytes. */
    assert(udhcp_server_ipv4_option_length_valid(1, 4U));
    assert(!udhcp_server_ipv4_option_length_valid(1, 0U));
    assert(!udhcp_server_ipv4_option_length_valid(1, 1U));
    assert(!udhcp_server_ipv4_option_length_valid(1, 3U));
    assert(!udhcp_server_ipv4_option_length_valid(1, 5U));

    /* Parser errors and contradictory status/length pairs fail closed. */
    assert(!udhcp_server_ipv4_option_length_valid(-1, 0U));
    assert(!udhcp_server_ipv4_option_length_valid(-1, 4U));
    assert(!udhcp_server_ipv4_option_length_valid(0, 4U));
    assert(!udhcp_server_ipv4_option_length_valid(2, 4U));
}

static void
test_message_type_option_requires_exactly_one_byte(void)
{
    assert(!udhcp_server_message_type_length_valid(0, 0U));
    assert(udhcp_server_message_type_length_valid(1, 1U));
    assert(!udhcp_server_message_type_length_valid(1, 0U));
    assert(!udhcp_server_message_type_length_valid(1, 2U));
    assert(!udhcp_server_message_type_length_valid(-1, 0U));
    assert(!udhcp_server_message_type_length_valid(-1, 1U));
    assert(!udhcp_server_message_type_length_valid(2, 1U));
}

static void
test_dynamic_pool_rejects_server_network_and_broadcast_addresses(void)
{
    assert(udhcp_server_ip_in_dynamic_pool(0xc0a80164U, 0xc0a80164U,
                                           0xc0a801c8U, 0xc0a80101U));
    assert(!udhcp_server_ip_in_dynamic_pool(0xc0a80163U, 0xc0a80164U,
                                            0xc0a801c8U, 0xc0a80101U));
    assert(!udhcp_server_ip_in_dynamic_pool(0xc0a80101U, 0xc0a80101U,
                                            0xc0a801c8U, 0xc0a80101U));
    assert(!udhcp_server_ip_in_dynamic_pool(0xc0a80100U, 0xc0a80100U,
                                            0xc0a801ffU, 0xc0a80101U));
    assert(!udhcp_server_ip_in_dynamic_pool(0xc0a801ffU, 0xc0a80100U,
                                            0xc0a801ffU, 0xc0a80101U));
}

static void
test_dynamic_lease_reuse_rejects_out_of_pool_and_reserved_addresses(void)
{
    assert(udhcp_server_ip_is_dynamic_candidate(1, 0));
    assert(!udhcp_server_ip_is_dynamic_candidate(0, 0));
    assert(!udhcp_server_ip_is_dynamic_candidate(1, 1));
}

static void
test_requested_ip_rejects_static_reservations_and_active_leases(void)
{
    assert(udhcp_server_requested_ip_eligible(1, 0, 0, 0));
    assert(udhcp_server_requested_ip_eligible(1, 0, 1, 1));
    assert(!udhcp_server_requested_ip_eligible(0, 0, 0, 0));
    assert(!udhcp_server_requested_ip_eligible(1, 1, 0, 0));
    assert(!udhcp_server_requested_ip_eligible(1, 1, 1, 1));
    assert(!udhcp_server_requested_ip_eligible(1, 0, 1, 0));
}

int
main(void)
{
    test_ethernet_chaddr_must_be_six_bytes_and_nonzero();
    test_empty_lease_slot_cannot_match_its_zeroed_mac();
    test_decline_requires_zero_ciaddr();
    test_release_rejects_requested_ip_option();
    test_inform_requires_nonzero_ciaddr();
    test_request_requires_valid_state_field_combinations();
    test_request_nak_requires_record_for_init_reboot();
    test_ipv4_address_options_distinguish_malformed_from_absent();
    test_message_type_option_requires_exactly_one_byte();
    test_dynamic_pool_rejects_server_network_and_broadcast_addresses();
    test_dynamic_lease_reuse_rejects_out_of_pool_and_reserved_addresses();
    test_requested_ip_rejects_static_reservations_and_active_leases();
    puts("DHCP server message field policy regression: PASS");
    return 0;
}
