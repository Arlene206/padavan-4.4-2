/* GNU89 regression tests for bounded DHCP relay transaction state. */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>

#include "udhcp_relay_xid_policy.h"

static void
test_reservation_limit(void)
{
    struct udhcp_relay_xid_budget budget = { 0U };
    unsigned int i;

    for (i = 0; i < UDHCP_RELAY_MAX_PENDING_XIDS; ++i)
        assert(udhcp_relay_xid_reserve(&budget));
    assert(budget.pending == UDHCP_RELAY_MAX_PENDING_XIDS);
    assert(!udhcp_relay_xid_reserve(&budget));
    assert(budget.pending == UDHCP_RELAY_MAX_PENDING_XIDS);
}

static void
test_release_allows_next_transaction(void)
{
    struct udhcp_relay_xid_budget budget = { 0U };
    unsigned int i;

    for (i = 0; i < UDHCP_RELAY_MAX_PENDING_XIDS; ++i)
        assert(udhcp_relay_xid_reserve(&budget));
    assert(!udhcp_relay_xid_reserve(&budget));

    udhcp_relay_xid_release(&budget);
    assert(budget.pending == UDHCP_RELAY_MAX_PENDING_XIDS - 1U);
    assert(udhcp_relay_xid_reserve(&budget));
    assert(budget.pending == UDHCP_RELAY_MAX_PENDING_XIDS);

    for (i = 0; i < UDHCP_RELAY_MAX_PENDING_XIDS; ++i)
        udhcp_relay_xid_release(&budget);
    assert(budget.pending == 0U);
    udhcp_relay_xid_release(&budget); /* underflow is prevented */
    assert(budget.pending == 0U);
}

static void
test_one_way_messages_do_not_require_xid_entries(void)
{
    const int decline_type = 4;
    const int release_type = 7;

    assert(!udhcp_relay_xid_response_expected(decline_type, decline_type, release_type));
    assert(!udhcp_relay_xid_response_expected(release_type, decline_type, release_type));
    assert(udhcp_relay_xid_response_expected(1, decline_type, release_type));
    assert(udhcp_relay_xid_response_expected(3, decline_type, release_type));
    assert(udhcp_relay_xid_response_expected(8, decline_type, release_type));
}

static void
test_send_result_status(void)
{
    assert(udhcp_relay_send_result_ok(0));
    assert(udhcp_relay_send_result_ok(1));
    assert(udhcp_relay_send_result_ok(548));
    assert(!udhcp_relay_send_result_ok(-1));
    assert(!udhcp_relay_send_result_ok(-11));
}

static void
test_reply_key_ambiguity(void)
{
    uint8_t chaddr_a[UDHCP_RELAY_XID_CHADDR_SIZE] = {
        0x02U, 0x11U, 0x22U, 0x33U, 0x44U, 0x55U
    };
    uint8_t chaddr_b[UDHCP_RELAY_XID_CHADDR_SIZE] = {
        0x02U, 0x11U, 0x22U, 0x33U, 0x44U, 0x55U
    };
    int matches;

    matches = udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b);
    assert(matches);
    assert(udhcp_relay_xid_reply_key_ambiguous(1, 2, matches));
    assert(!udhcp_relay_xid_reply_key_ambiguous(1, 1, matches));

    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345679U, 0x0a000001U, 1U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b));
    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000002U, 1U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b));
    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000001U, 2U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b));
    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000001U, 1U, 5U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b));

    chaddr_b[UDHCP_RELAY_XID_CHADDR_SIZE - 1U] = 1U;
    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_b));
    assert(!udhcp_relay_xid_reply_key_matches(
        0x12345678U, 0x0a000001U, 1U, 6U, chaddr_a,
        0x12345678U, 0x0a000001U, 1U, 6U, NULL));
}

int
main(void)
{
    test_reservation_limit();
    test_release_allows_next_transaction();
    test_one_way_messages_do_not_require_xid_entries();
    test_send_result_status();
    test_reply_key_ambiguity();
    puts("DHCP relay bounded XID transaction regression: PASS");
    return 0;
}
