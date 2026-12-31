#include <assert.h>
#include <stdio.h>

#include "../radius_ms_mppe_decrypt_policy.h"

int
main(void)
{
	unsigned char key[34] = { 0 };
	unsigned char secret[8] = { 0 };

	key[0] = 0x80;
	assert(radius_ms_mppe_decrypt_inputs_valid(key, 18, 1, secret,
	                                           sizeof(secret)));
	assert(radius_ms_mppe_decrypt_inputs_valid(key, 34, 1, NULL, 0));
	assert(!radius_ms_mppe_decrypt_inputs_valid(NULL, 18, 1, secret,
	                                            sizeof(secret)));
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 17, 1, secret,
	                                            sizeof(secret)));
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 19, 1, secret,
	                                            sizeof(secret)));
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 33, 1, secret,
	                                            sizeof(secret)));
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 18, 0, secret,
	                                            sizeof(secret)));
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 18, 1, NULL, 1));
	key[0] = 0x00;
	assert(!radius_ms_mppe_decrypt_inputs_valid(key, 18, 1, secret,
	                                            sizeof(secret)));
	key[0] = 0x80;

	assert(radius_ms_mppe_plaintext_length_valid(15, 16));
	assert(radius_ms_mppe_plaintext_length_valid(14, 16));
	assert(radius_ms_mppe_plaintext_length_valid(1, 16));
	assert(!radius_ms_mppe_plaintext_length_valid(0, 16));
	assert(!radius_ms_mppe_plaintext_length_valid(16, 16));
	assert(radius_ms_mppe_plaintext_length_valid(31, 32));
	assert(radius_ms_mppe_plaintext_length_valid(30, 32));
	assert(radius_ms_mppe_plaintext_length_valid(16, 32));
	assert(!radius_ms_mppe_plaintext_length_valid(15, 32));
	assert(!radius_ms_mppe_plaintext_length_valid(255, 32));

	puts("802.1x MPPE decrypt input, salt and padding policy: PASS");
	return 0;
}
