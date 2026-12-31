#ifndef MINIUPNPD_NFTNL_OUTPUT_POLICY_H
#define MINIUPNPD_NFTNL_OUTPUT_POLICY_H

#include <stddef.h>
#include <string.h>

/* Copy optional API output without writing through another output buffer. */
static inline void
miniupnpd_nft_copy_output_text(char *destination, int destination_length,
                               const char *source)
{
	if (destination == NULL || source == NULL || destination_length <= 0)
		return;
	strncpy(destination, source, (size_t)destination_length);
	destination[destination_length - 1] = '\0';
}

#endif /* MINIUPNPD_NFTNL_OUTPUT_POLICY_H */
