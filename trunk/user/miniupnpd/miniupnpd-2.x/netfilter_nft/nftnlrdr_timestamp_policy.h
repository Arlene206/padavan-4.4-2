#ifndef MINIUPNPD_NFTNL_TIMESTAMP_POLICY_H
#define MINIUPNPD_NFTNL_TIMESTAMP_POLICY_H

#include <stdlib.h>

struct miniupnpd_nft_redirect_timestamp {
	struct miniupnpd_nft_redirect_timestamp *next;
	unsigned short eport;
	int proto;
	unsigned int timestamp;
};

static inline struct miniupnpd_nft_redirect_timestamp *
miniupnpd_nft_timestamp_prepare(unsigned short eport, int proto,
                                unsigned int timestamp)
{
	struct miniupnpd_nft_redirect_timestamp *entry;

	entry = malloc(sizeof(*entry));
	if (entry == NULL)
		return NULL;
	entry->next = NULL;
	entry->eport = eport;
	entry->proto = proto;
	entry->timestamp = timestamp;
	return entry;
}

static inline unsigned int
miniupnpd_nft_timestamp_get(
        const struct miniupnpd_nft_redirect_timestamp *head,
        unsigned short eport, int proto)
{
	while (head != NULL) {
		if (head->eport == eport && head->proto == proto)
			return head->timestamp;
		head = head->next;
	}
	return 0;
}

static inline void
miniupnpd_nft_timestamp_remove(
        struct miniupnpd_nft_redirect_timestamp **head,
        unsigned short eport, int proto)
{
	struct miniupnpd_nft_redirect_timestamp *entry, *previous = NULL;

	if (head == NULL)
		return;
	for (entry = *head; entry != NULL; entry = entry->next) {
		if (entry->eport == eport && entry->proto == proto) {
			if (previous == NULL)
				*head = entry->next;
			else
				previous->next = entry->next;
			free(entry);
			return;
		}
		previous = entry;
	}
}

static inline void
miniupnpd_nft_timestamp_publish(
        struct miniupnpd_nft_redirect_timestamp **head,
        struct miniupnpd_nft_redirect_timestamp *entry)
{
	if (head == NULL || entry == NULL)
		return;
	miniupnpd_nft_timestamp_remove(head, entry->eport, entry->proto);
	entry->next = *head;
	*head = entry;
}

static inline void
miniupnpd_nft_timestamp_clear(
        struct miniupnpd_nft_redirect_timestamp **head)
{
	struct miniupnpd_nft_redirect_timestamp *entry, *next;

	if (head == NULL)
		return;
	for (entry = *head; entry != NULL; entry = next) {
		next = entry->next;
		free(entry);
	}
	*head = NULL;
}

#endif
