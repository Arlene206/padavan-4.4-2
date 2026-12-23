#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "../netfilter_nft/nftnlrdr_cache_policy.h"

static void
test_empty_cache_still_has_a_sentinel_slot(void)
{
	size_t slots = 99;
	void **cache;

	assert(miniupnpd_nft_cache_slots(0, sizeof(*cache), &slots) == 0);
	assert(slots == 1);
	cache = calloc(slots, sizeof(*cache));
	assert(cache != NULL);
	assert(cache[0] == NULL);
	free(cache);
}

static void
test_nonempty_cache_has_a_sentinel_after_all_entries(void)
{
	size_t slots = 0;
	size_t i;
	void **cache;
	const size_t entries = 3;

	assert(miniupnpd_nft_cache_slots(entries, sizeof(*cache), &slots) == 0);
	assert(slots == entries + 1);
	cache = calloc(slots, sizeof(*cache));
	assert(cache != NULL);
	for (i = 0; i < entries; ++i)
		cache[i] = (void *)(uintptr_t)(i + 1);
	assert(cache[entries] == NULL);
	free(cache);
}

static void
test_slot_count_overflow_and_invalid_output(void)
{
	size_t slots = 17;
	const size_t element_size = sizeof(void *);
	size_t maximum_slots = ((size_t)-1) / element_size;

	errno = 0;
	assert(miniupnpd_nft_cache_slots(maximum_slots - 1,
	                                element_size, &slots) == 0);
	assert(slots == maximum_slots);

	slots = 17;
	errno = 0;
	assert(miniupnpd_nft_cache_slots(maximum_slots,
	                                element_size, &slots) == -1);
	assert(errno == EOVERFLOW);
	assert(slots == 17);

	errno = 0;
	assert(miniupnpd_nft_cache_slots(1, element_size, NULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(miniupnpd_nft_cache_slots(1, 0, &slots) == -1);
	assert(errno == EINVAL);
}

static void
test_cache_refresh_requires_both_views_to_succeed(void)
{
	assert(miniupnpd_nft_cache_refresh_ready(0, 0) == 1);
	assert(miniupnpd_nft_cache_refresh_ready(-1, 0) == 0);
	assert(miniupnpd_nft_cache_refresh_ready(0, -1) == 0);
	assert(miniupnpd_nft_cache_refresh_ready(-1, -1) == 0);
}

static void
test_interrupted_dump_retries_with_a_bounded_budget(void)
{
	assert(miniupnpd_nft_dump_should_retry(EINTR, 0, 3) == 1);
	assert(miniupnpd_nft_dump_should_retry(EINTR, 2, 3) == 1);
	assert(miniupnpd_nft_dump_should_retry(EINTR, 3, 3) == 0);
	assert(miniupnpd_nft_dump_should_retry(EIO, 0, 3) == 0);
	assert(miniupnpd_nft_dump_should_retry(EINVAL, 0, 3) == 0);
	assert(miniupnpd_nft_dump_should_retry(EINTR, 0, 0) == 0);
}

static void
test_refresh_error_code_preserves_specific_errno(void)
{
	assert(miniupnpd_nft_refresh_error_code(ENOMEM, EIO) == ENOMEM);
	assert(miniupnpd_nft_refresh_error_code(EINVAL, ENOMEM) == EINVAL);
	assert(miniupnpd_nft_refresh_error_code(0, ENOMEM) == ENOMEM);
	assert(miniupnpd_nft_refresh_error_code(0, EIO) == EIO);
	assert(miniupnpd_nft_refresh_error_code(0, 0) == EIO);
}

int
main(void)
{
	test_empty_cache_still_has_a_sentinel_slot();
	test_nonempty_cache_has_a_sentinel_after_all_entries();
	test_slot_count_overflow_and_invalid_output();
	test_cache_refresh_requires_both_views_to_succeed();
	test_interrupted_dump_retries_with_a_bounded_budget();
	test_refresh_error_code_preserves_specific_errno();
	puts("MiniUPnP nftables cache sentinel allocation policy: PASS");
	return 0;
}
