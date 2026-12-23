#include <assert.h>
#include <stdio.h>

#include "../netfilter_nft/nftnlrdr_timestamp_policy.h"

static unsigned int
count_entries(const struct miniupnpd_nft_redirect_timestamp *entry)
{
	unsigned int count = 0;

	while (entry != NULL) {
		count++;
		entry = entry->next;
	}
	return count;
}

static void
test_missing_timestamp_defaults_to_permanent(void)
{
	struct miniupnpd_nft_redirect_timestamp *head = NULL;

	assert(miniupnpd_nft_timestamp_get(head, 8080, 6) == 0);
	assert(miniupnpd_nft_timestamp_get(head, 8080, 17) == 0);
}

static void
test_timestamp_keys_include_protocol(void)
{
	struct miniupnpd_nft_redirect_timestamp *head = NULL;

	miniupnpd_nft_timestamp_publish(&head,
		miniupnpd_nft_timestamp_prepare(8080, 6, 1700000100U));
	miniupnpd_nft_timestamp_publish(&head,
		miniupnpd_nft_timestamp_prepare(8080, 17, 1700000200U));

	assert(miniupnpd_nft_timestamp_get(head, 8080, 6) == 1700000100U);
	assert(miniupnpd_nft_timestamp_get(head, 8080, 17) == 1700000200U);
	assert(count_entries(head) == 2);

	miniupnpd_nft_timestamp_remove(&head, 8080, 6);
	assert(miniupnpd_nft_timestamp_get(head, 8080, 6) == 0);
	assert(miniupnpd_nft_timestamp_get(head, 8080, 17) == 1700000200U);
	assert(count_entries(head) == 1);
	miniupnpd_nft_timestamp_clear(&head);
	assert(head == NULL);
}

static void
test_publish_replaces_only_matching_mapping(void)
{
	struct miniupnpd_nft_redirect_timestamp *head = NULL;

	miniupnpd_nft_timestamp_publish(&head,
		miniupnpd_nft_timestamp_prepare(80, 6, 100U));
	miniupnpd_nft_timestamp_publish(&head,
		miniupnpd_nft_timestamp_prepare(443, 6, 200U));
	miniupnpd_nft_timestamp_publish(&head,
		miniupnpd_nft_timestamp_prepare(80, 6, 300U));

	assert(miniupnpd_nft_timestamp_get(head, 80, 6) == 300U);
	assert(miniupnpd_nft_timestamp_get(head, 443, 6) == 200U);
	assert(count_entries(head) == 2);
	miniupnpd_nft_timestamp_clear(&head);
}

int
main(void)
{
	test_missing_timestamp_defaults_to_permanent();
	test_timestamp_keys_include_protocol();
	test_publish_replaces_only_matching_mapping();
	puts("MiniUPnP nft lease timestamp policy: PASS");
	return 0;
}
