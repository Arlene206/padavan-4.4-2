#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../radius_mppe_keys_lifecycle.h"

static struct radius_ms_mppe_keys *make_keys(int with_send, int with_recv)
{
	struct radius_ms_mppe_keys *keys;

	keys = malloc(sizeof(*keys));
	assert(keys != NULL);
	keys->send = with_send ? malloc(16) : NULL;
	keys->recv = with_recv ? malloc(32) : NULL;
	assert(!with_send || keys->send != NULL);
	assert(!with_recv || keys->recv != NULL);
	keys->send_len = with_send ? 16 : 0;
	keys->recv_len = with_recv ? 32 : 0;
	return keys;
}

int
main(void)
{
	radius_ms_mppe_keys_free(NULL);
	radius_ms_mppe_keys_free(make_keys(0, 0));
	radius_ms_mppe_keys_free(make_keys(1, 0));
	radius_ms_mppe_keys_free(make_keys(0, 1));
	radius_ms_mppe_keys_free(make_keys(1, 1));

	puts("802.1x partial Microsoft MPPE key ownership cleanup: PASS");
	return 0;
}
