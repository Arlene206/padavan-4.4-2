/* SPDX-License-Identifier: GPL-2.0 */
#include <stdint.h>

#ifndef UDHCP_RELAY_XID_POLICY_H
#define UDHCP_RELAY_XID_POLICY_H

#define UDHCP_RELAY_MAX_PENDING_XIDS 1024U
#define UDHCP_RELAY_XID_CHADDR_SIZE 16U

/*
 * Server replies do not carry the relay's local client-interface index.
 * Their routable transaction key is xid + giaddr + hardware identity.
 */
static inline int
udhcp_relay_xid_reply_key_matches(uint32_t xid_a, uint32_t giaddr_a,
                                  uint8_t htype_a, uint8_t hlen_a,
                                  const uint8_t *chaddr_a,
                                  uint32_t xid_b, uint32_t giaddr_b,
                                  uint8_t htype_b, uint8_t hlen_b,
                                  const uint8_t *chaddr_b)
{
    unsigned int i;

    if (xid_a != xid_b || giaddr_a != giaddr_b ||
        htype_a != htype_b || hlen_a != hlen_b ||
        chaddr_a == 0 || chaddr_b == 0)
        return 0;

    for (i = 0; i < UDHCP_RELAY_XID_CHADDR_SIZE; ++i) {
        if (chaddr_a[i] != chaddr_b[i])
            return 0;
    }
    return 1;
}

/* A matching wire key cannot identify two different client-side sockets. */
static inline int
udhcp_relay_xid_reply_key_ambiguous(int existing_client, int incoming_client,
                                    int reply_key_matches)
{
    return reply_key_matches && existing_client != incoming_client;
}

struct udhcp_relay_xid_budget {
    unsigned int pending;
};

static inline int
udhcp_relay_xid_reserve(struct udhcp_relay_xid_budget *budget)
{
    if (NULL == budget || budget->pending >= UDHCP_RELAY_MAX_PENDING_XIDS)
        return 0;
    ++budget->pending;
    return 1;
}

static inline void
udhcp_relay_xid_release(struct udhcp_relay_xid_budget *budget)
{
    if (NULL != budget && budget->pending > 0U)
        --budget->pending;
}

/* DHCPDECLINE and DHCPRELEASE are one-way operations without a reply. */
static inline int
udhcp_relay_xid_response_expected(int type, int decline_type, int release_type)
{
    return type != decline_type && type != release_type;
}

static inline int
udhcp_relay_send_result_ok(int send_result)
{
    /* sendto() returns the byte count on success and -1 on failure. */
    return send_result >= 0;
}

#endif /* UDHCP_RELAY_XID_POLICY_H */
