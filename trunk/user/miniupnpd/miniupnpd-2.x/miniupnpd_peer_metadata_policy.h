#ifndef MINIUPNPD_PEER_METADATA_POLICY_H
#define MINIUPNPD_PEER_METADATA_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "miniupnpd_peer_rule_policy.h"

struct miniupnpd_peer_metadata {
	struct miniupnpd_peer_metadata *next;
	struct miniupnpd_peer_rule_key key;
	unsigned int timestamp;
	char description[];
};

static inline struct miniupnpd_peer_metadata *
miniupnpd_peer_metadata_prepare(
	const struct miniupnpd_peer_rule_key *key,
	const char *description, unsigned int timestamp)
{
	struct miniupnpd_peer_metadata *entry;
	size_t description_size;

	if (key == NULL) {
		errno = EINVAL;
		return NULL;
	}
	if (description == NULL)
		description = "miniupnpd";
	description_size = strlen(description) + 1;
	if (description_size > (size_t)-1 - sizeof(*entry)) {
		errno = EOVERFLOW;
		return NULL;
	}
	entry = malloc(sizeof(*entry) + description_size);
	if (entry == NULL) {
		if (errno == 0)
			errno = ENOMEM;
		return NULL;
	}
	entry->next = NULL;
	entry->key = *key;
	entry->timestamp = timestamp;
	memcpy(entry->description, description, description_size);
	return entry;
}

static inline const struct miniupnpd_peer_metadata *
miniupnpd_peer_metadata_find(
	const struct miniupnpd_peer_metadata *head,
	const struct miniupnpd_peer_rule_key *key)
{
	if (key == NULL)
		return NULL;
	while (head != NULL) {
		if (miniupnpd_peer_rule_key_equal(&head->key, key))
			return head;
		head = head->next;
	}
	return NULL;
}

static inline void
miniupnpd_peer_metadata_remove(
	struct miniupnpd_peer_metadata **head,
	const struct miniupnpd_peer_rule_key *key)
{
	struct miniupnpd_peer_metadata *entry, *previous = NULL;

	if (head == NULL || key == NULL)
		return;
	for (entry = *head; entry != NULL; entry = entry->next) {
		if (miniupnpd_peer_rule_key_equal(&entry->key, key)) {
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
miniupnpd_peer_metadata_publish(
	struct miniupnpd_peer_metadata **head,
	struct miniupnpd_peer_metadata *entry)
{
	if (entry == NULL)
		return;
	if (head == NULL) {
		free(entry);
		return;
	}
	miniupnpd_peer_metadata_remove(head, &entry->key);
	entry->next = *head;
	*head = entry;
}

static inline void
miniupnpd_peer_metadata_clear(struct miniupnpd_peer_metadata **head)
{
	struct miniupnpd_peer_metadata *entry, *next;

	if (head == NULL)
		return;
	for (entry = *head; entry != NULL; entry = next) {
		next = entry->next;
		free(entry);
	}
	*head = NULL;
}

#endif
