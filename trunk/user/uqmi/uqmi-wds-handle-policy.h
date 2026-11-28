#ifndef UQMI_WDS_HANDLE_POLICY_H
#define UQMI_WDS_HANDLE_POLICY_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

/*
 * WDS packet-data handles are 32-bit values. Do not let strtoul() silently
 * truncate an oversized value or accept a valid prefix followed by junk:
 * either can direct stop-network at a different live session. The all-handles
 * sentinel remains available as the explicit 0xffffffff value.
 */
static inline int
uqmi_parse_wds_packet_data_handle(const char *text, uint32_t *handle)
{
	char *end;
	unsigned long long value;

	if (!text || !handle || !text[0] || text[0] == '-')
		return EINVAL;

	errno = 0;
	value = strtoull(text, &end, 0);
	if (end == text || errno == ERANGE || *end != '\0' ||
	    value > UINT32_MAX)
		return EINVAL;

	*handle = (uint32_t)value;
	return 0;
}

#endif /* UQMI_WDS_HANDLE_POLICY_H */
