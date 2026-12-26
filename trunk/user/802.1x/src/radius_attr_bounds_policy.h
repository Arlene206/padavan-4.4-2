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

/*
 * RFC 2865 limits the User-Password plaintext to 1..128 octets. A zero-byte
 * value cannot produce the required minimum 16-byte ciphertext block.
 */
static inline int
radius_user_password_length_valid(size_t password_length,
                                  size_t maximum_length)
{
	return maximum_length > 0 &&
		password_length > 0 &&
		password_length <= maximum_length;
}

/*
 * Validate every object that the User-Password encoder reads before it
 * copies plaintext or dereferences the message authenticator. A NULL secret
 * is accepted only for the explicit zero-length-secret case.
 */
static inline int
radius_user_password_inputs_valid(int message_valid, int password_present,
                                  size_t password_length, int secret_present,
                                  size_t secret_length, size_t maximum_length)
{
	return message_valid && password_present &&
		(secret_length == 0 || secret_present) &&
		radius_user_password_length_valid(password_length, maximum_length);
}

#endif /* RADIUS_ATTR_BOUNDS_POLICY_H */
