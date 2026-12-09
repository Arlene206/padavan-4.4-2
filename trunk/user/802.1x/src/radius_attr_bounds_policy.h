#ifndef RADIUS_ATTR_BOUNDS_POLICY_H
#define RADIUS_ATTR_BOUNDS_POLICY_H

#include <stddef.h>

/*
 * Validate an on-wire attribute length against the bytes remaining in its
 * containing packet before advancing or forming an end pointer. This avoids
 * out-of-object pointer arithmetic on truncated or oversized attributes.
 */
static inline int
radius_attr_wire_length_valid(size_t remaining, size_t attribute_length,
                              size_t header_length)
{
	return header_length > 0 &&
		attribute_length >= header_length &&
		attribute_length <= remaining;
}

#endif /* RADIUS_ATTR_BOUNDS_POLICY_H */
