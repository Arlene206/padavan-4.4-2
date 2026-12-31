#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../miniupnpd_peer_metadata_policy.h"

int
main(void)
{
	struct miniupnpd_peer_metadata *metadata = NULL;
	struct miniupnpd_peer_metadata *entry;
	struct miniupnpd_peer_rule_key first = { 0 };
	struct miniupnpd_peer_rule_key second;
	const struct miniupnpd_peer_metadata *found;

	first.eaddr = 0xcb007109U;
	first.iaddr = 0xc000020aU;
	first.rhost = 0xc6336414U;
	first.eport = 45678;
	first.iport = 8080;
	first.rport = 443;
	first.proto = 6;
	second = first;
	second.rhost++;
	second.rport++;

	entry = miniupnpd_peer_metadata_prepare(&first, "peer-one", 1001);
	assert(entry != NULL);
	miniupnpd_peer_metadata_publish(&metadata, entry);
	entry = miniupnpd_peer_metadata_prepare(&second, "peer-two", 2002);
	assert(entry != NULL);
	miniupnpd_peer_metadata_publish(&metadata, entry);

	found = miniupnpd_peer_metadata_find(metadata, &first);
	assert(found != NULL && found->timestamp == 1001);
	assert(strcmp(found->description, "peer-one") == 0);
	found = miniupnpd_peer_metadata_find(metadata, &second);
	assert(found != NULL && found->timestamp == 2002);
	assert(strcmp(found->description, "peer-two") == 0);

	/* Replacing one exact flow cannot overwrite a peer sharing its endpoint. */
	entry = miniupnpd_peer_metadata_prepare(&first, "peer-one-renewed", 3003);
	assert(entry != NULL);
	miniupnpd_peer_metadata_publish(&metadata, entry);
	found = miniupnpd_peer_metadata_find(metadata, &first);
	assert(found != NULL && found->timestamp == 3003);
	assert(strcmp(found->description, "peer-one-renewed") == 0);
	found = miniupnpd_peer_metadata_find(metadata, &second);
	assert(found != NULL && found->timestamp == 2002);
	assert(strcmp(found->description, "peer-two") == 0);

	miniupnpd_peer_metadata_remove(&metadata, &first);
	assert(miniupnpd_peer_metadata_find(metadata, &first) == NULL);
	found = miniupnpd_peer_metadata_find(metadata, &second);
	assert(found != NULL && found->timestamp == 2002);

	/* Missing descriptions preserve the backend's legacy default. */
	entry = miniupnpd_peer_metadata_prepare(&first, NULL, 0);
	assert(entry != NULL);
	assert(strcmp(entry->description, "miniupnpd") == 0);
	miniupnpd_peer_metadata_publish(&metadata, entry);
	miniupnpd_peer_metadata_remove(&metadata, &second);
	assert(miniupnpd_peer_metadata_find(metadata, &second) == NULL);
	assert(miniupnpd_peer_metadata_find(metadata, &first) != NULL);

	miniupnpd_peer_metadata_clear(&metadata);
	assert(metadata == NULL);
	miniupnpd_peer_metadata_clear(&metadata);
	errno = 0;
	assert(miniupnpd_peer_metadata_prepare(NULL, "invalid", 1) == NULL);
	assert(errno == EINVAL);
	puts("MiniUPnP PCP PEER full-tuple metadata isolation: PASS");
	return 0;
}
