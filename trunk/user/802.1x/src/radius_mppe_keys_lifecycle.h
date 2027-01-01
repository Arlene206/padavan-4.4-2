#ifndef RADIUS_MPPE_KEYS_LIFECYCLE_H
#define RADIUS_MPPE_KEYS_LIFECYCLE_H

#include <arpa/inet.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "radius.h"

#define RADIUS_MS_MPPE_SESSION_KEY_LEN 32

/*
 * The driver ioctl's NDIS_802_11_KEY.KeyMaterial field is 64 bytes. Keep
 * legacy dynamic-WEP MPPE keys (for example 5- and 13-byte keys) intact, but
 * never advertise or copy a receive key that cannot fit that field.
 */
static inline int
radius_ms_mppe_recv_key_valid(const u8 *key, size_t key_len,
                              size_t key_capacity)
{
	return key != NULL && key_len > 0 && key_len <= key_capacity;
}

/* WPA pair installation uses the two 32-byte MSK halves together. */
static inline int
radius_ms_mppe_pair_valid(const struct radius_ms_mppe_keys *keys)
{
	return keys != NULL && keys->send != NULL && keys->recv != NULL &&
		keys->send_len == RADIUS_MS_MPPE_SESSION_KEY_LEN &&
		keys->recv_len == RADIUS_MS_MPPE_SESSION_KEY_LEN;
}

/*
 * Radius_msg_get_ms_keys() may return a partially populated object when one
 * MPPE attribute is absent or fails to decrypt. Always release each key
 * buffer independently of whether the pair can be installed in the station.
 */
static inline void
radius_ms_mppe_keys_free(struct radius_ms_mppe_keys *keys)
{
	if (keys == NULL)
		return;

	free(keys->send);
	free(keys->recv);
	free(keys);
}

#endif /* RADIUS_MPPE_KEYS_LIFECYCLE_H */
