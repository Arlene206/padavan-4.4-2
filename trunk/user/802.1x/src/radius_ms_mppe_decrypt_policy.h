#ifndef RADIUS_MS_MPPE_DECRYPT_POLICY_H
#define RADIUS_MS_MPPE_DECRYPT_POLICY_H

#include <stddef.h>

/*
 * RFC 2548 encodes a 16-bit salt followed by one or more encrypted
 * 16-octet blocks. The high bit of the salt's first octet MUST be set.
 * A zero-length shared secret is supported, but a missing non-empty secret
 * and a missing request authenticator are not valid decrypt inputs.
 */
static inline int
radius_ms_mppe_decrypt_inputs_valid(const unsigned char *key,
                                    size_t key_length,
                                    int request_authenticator_present,
                                    const unsigned char *secret,
                                    size_t secret_length)
{
	return key != NULL && key_length >= 18 &&
		(key_length - 2) % 16 == 0 &&
		(key[0] & 0x80) != 0 &&
		request_authenticator_present &&
		(secret != NULL || secret_length == 0);
}

/*
 * The decrypted payload contains a one-octet key length, the key, and
 * optional 0..15 octets of padding to reach a 16-octet boundary.
 */
static inline int
radius_ms_mppe_plaintext_length_valid(size_t key_length,
                                      size_t plaintext_length)
{
	return plaintext_length > 0 && key_length > 0 &&
		key_length <= plaintext_length - 1 &&
		plaintext_length - 1 - key_length <= 15;
}

#endif /* RADIUS_MS_MPPE_DECRYPT_POLICY_H */
