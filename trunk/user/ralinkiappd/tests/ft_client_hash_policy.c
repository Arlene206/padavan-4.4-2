#include <assert.h>
#include <stddef.h>
#include <stdio.h>

typedef struct FT_CLIENT_INFO {
	int used;
	struct FT_CLIENT_INFO *next;
} FT_CLIENT_INFO;

#include "../src/ft_client_hash_policy.h"

static void
test_full_table_is_not_reusable(void)
{
	FT_CLIENT_INFO entries[2] = {
		{ 1, NULL },
		{ 1, NULL }
	};

	assert(ft_client_hash_find_free_slot(entries, 2) == NULL);
	assert(ft_client_hash_find_free_slot(NULL, 2) == NULL);
	assert(ft_client_hash_find_free_slot(entries, 0) == NULL);
}

static void
test_reused_slot_loses_stale_chain_link(void)
{
	FT_CLIENT_INFO entries[2] = {
		{ 1, NULL },
		{ 0, NULL }
	};
	FT_CLIENT_INFO *slot;

	entries[1].next = &entries[0];
	slot = ft_client_hash_find_free_slot(entries, 2);
	assert(slot == &entries[1]);
	assert(slot->next == NULL);
}

static void
test_chain_operations_are_bounded_and_reversible(void)
{
	FT_CLIENT_INFO entries[4] = {
		{ 1, NULL },
		{ 1, NULL },
		{ 1, NULL },
		{ 0, NULL }
	};
	FT_CLIENT_INFO *head = NULL;

	assert(ft_client_hash_append(&head, &entries[0], 3));
	assert(ft_client_hash_append(&head, &entries[1], 3));
	assert(ft_client_hash_append(&head, &entries[2], 3));
	assert(!ft_client_hash_append(&head, &entries[0], 3));
	assert(!ft_client_hash_append(&head, &entries[3], 3));
	assert(head == &entries[0] && entries[0].next == &entries[1]);
	assert(entries[1].next == &entries[2] && entries[2].next == NULL);

	assert(ft_client_hash_unlink(&head, &entries[1], 3));
	assert(head == &entries[0] && entries[0].next == &entries[2]);
	assert(entries[1].next == NULL);
	assert(ft_client_hash_unlink(&head, &entries[0], 3));
	assert(head == &entries[2]);
	assert(ft_client_hash_unlink(&head, &entries[2], 3));
	assert(head == NULL);
	assert(!ft_client_hash_unlink(&head, &entries[2], 3));
	assert(!ft_client_hash_append(NULL, &entries[0], 3));
	assert(!ft_client_hash_unlink(&head, NULL, 3));
}


static void
test_cyclic_chain_is_bounded(void)
{
	FT_CLIENT_INFO entries[3] = {
		{ 1, NULL },
		{ 1, NULL },
		{ 0, NULL }
	};
	FT_CLIENT_INFO *head = &entries[0];

	/* A corrupted bucket must not make append/unlink spin forever. */
	entries[0].next = &entries[1];
	entries[1].next = &entries[0];
	assert(!ft_client_hash_append(&head, &entries[2], 2));
	assert(!ft_client_hash_unlink(&head, &entries[2], 2));
	assert(head == &entries[0]);
	assert(entries[0].next == &entries[1]);
	assert(entries[1].next == &entries[0]);
	assert(entries[2].next == NULL);
}


int
main(void)
{
	test_full_table_is_not_reusable();
	test_reused_slot_loses_stale_chain_link();
	test_chain_operations_are_bounded_and_reversible();
	test_cyclic_chain_is_bounded();
	puts("Ralink IAPP FT client hash slot policy: PASS");
	return 0;
}
