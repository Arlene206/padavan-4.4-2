#ifndef UQMI_WMS_INDEX_POLICY_H
#define UQMI_WMS_INDEX_POLICY_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * WMS message memory indexes are 32-bit unsigned values. Reject empty,
 * negative, overflowing and partially parsed command arguments instead of
 * allowing strtoul() to truncate or select an unintended stored message.
 */
static inline int
uqmi_parse_wms_message_index(const char *text, uint32_t *message_index)
{
	char *end;
	unsigned long long value;

	if (!text || !message_index || !text[0] || text[0] == '-')
		return EINVAL;

	errno = 0;
	value = strtoull(text, &end, 10);
	if (end == text || errno == ERANGE || *end != '\0' ||
	    value > UINT32_MAX)
		return EINVAL;

	*message_index = (uint32_t)value;
	return 0;
}

#endif /* UQMI_WMS_INDEX_POLICY_H */
