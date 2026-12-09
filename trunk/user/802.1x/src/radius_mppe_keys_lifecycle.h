#ifndef RADIUS_MPPE_KEYS_LIFECYCLE_H
#define RADIUS_MPPE_KEYS_LIFECYCLE_H

#include <arpa/inet.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "radius.h"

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
