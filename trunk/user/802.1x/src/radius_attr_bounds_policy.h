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

/*
 * Message-Authenticator (Type 80) contains exactly a 16-byte value after its
 * two-byte attribute header. Require an exact payload size before hashing
 * code copies or clears that value in place.
 */
static inline int
radius_attr_payload_length_is_exact(size_t attribute_length,
                                     size_t header_length,
                                     size_t expected_payload_length)
{
	return header_length > 0 &&
		attribute_length >= header_length &&
		attribute_length - header_length == expected_payload_length;
}

#endif /* RADIUS_ATTR_BOUNDS_POLICY_H */
