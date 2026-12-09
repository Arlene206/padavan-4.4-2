#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../radius_mppe_keys_lifecycle.h"

static struct radius_ms_mppe_keys *make_keys(int with_send, int with_recv)
{
	struct radius_ms_mppe_keys *keys;

	keys = malloc(sizeof(*keys));
	assert(keys != NULL);
	keys->send = with_send ? malloc(32) : NULL;
	keys->recv = with_recv ? malloc(32) : NULL;
	assert(!with_send || keys->send != NULL);
	assert(!with_recv || keys->recv != NULL);
	keys->send_len = with_send ? 32 : 0;
	keys->recv_len = with_recv ? 32 : 0;
	return keys;
}

int
main(void)
{
	{
		u8 key[64];

		assert(radius_ms_mppe_recv_key_valid(key, 1, sizeof(key)));
		assert(radius_ms_mppe_recv_key_valid(key, 5, sizeof(key)));
		assert(radius_ms_mppe_recv_key_valid(key, 13, sizeof(key)));
		assert(radius_ms_mppe_recv_key_valid(key, 32, sizeof(key)));
		assert(radius_ms_mppe_recv_key_valid(key, 64, sizeof(key)));
		assert(!radius_ms_mppe_recv_key_valid(key, 0, sizeof(key)));
		assert(!radius_ms_mppe_recv_key_valid(key, 65, sizeof(key)));
		assert(!radius_ms_mppe_recv_key_valid(NULL, 5, sizeof(key)));
		assert(!radius_ms_mppe_recv_key_valid(key, 1, 0));
	}

	radius_ms_mppe_keys_free(NULL);
	radius_ms_mppe_keys_free(make_keys(0, 0));
	radius_ms_mppe_keys_free(make_keys(1, 0));
	radius_ms_mppe_keys_free(make_keys(0, 1));
	{
		struct radius_ms_mppe_keys *keys = make_keys(1, 1);

		assert(radius_ms_mppe_pair_valid(keys));
		keys->send_len = 16;
		assert(!radius_ms_mppe_pair_valid(keys));
		keys->send_len = 32;
		keys->recv_len = 31;
		assert(!radius_ms_mppe_pair_valid(keys));
		radius_ms_mppe_keys_free(keys);
	}
	{
		struct radius_ms_mppe_keys keys;
		u8 key[32];

		memset(&keys, 0, sizeof(keys));
		keys.send = key;
		keys.recv = key;
		keys.send_len = 32;
		keys.recv_len = 32;
		assert(radius_ms_mppe_pair_valid(&keys));
		keys.send = NULL;
		assert(!radius_ms_mppe_pair_valid(&keys));
	}

	puts("802.1x partial Microsoft MPPE key ownership cleanup: PASS");
	return 0;
}
