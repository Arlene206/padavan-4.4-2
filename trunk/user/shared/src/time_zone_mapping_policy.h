#ifndef SHUTILS_TIME_ZONE_MAPPING_POLICY_H
#define SHUTILS_TIME_ZONE_MAPPING_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Preserve legacy timezone aliases without allowing failed NVRAM reads or
 * silently truncated values to overwrite time_zone_x.
 * read_result follows nvram_get_checked(): 1=present, 0=missing, -1=error.
 */
static inline int
shutils_time_zone_x_map(int read_result, int read_errno,
                       const char *time_zone, char *destination,
                       size_t destination_size)
{
	char normalized[32];
	const char *mapped;
	char *ptr;
	size_t length;

	if (!destination || destination_size == 0U)
		return EINVAL;
	if (read_result < 0)
		return read_errno > 0 ? read_errno : EIO;
	if (read_result > 1)
		return EIO;

	if (read_result == 0) {
		normalized[0] = '\0';
	} else {
		if (!time_zone)
			return EIO;
		length = strlen(time_zone);
		if (length >= sizeof(normalized))
			return ENAMETOOLONG;
		memcpy(normalized, time_zone, length + 1U);
	}

	/* Keep the legacy dot-to-colon and underscore-suffix normalization. */
	ptr = strchr(normalized, '.');
	if (ptr)
		*ptr = ':';
	ptr = strchr(normalized, '_');
	if (ptr)
		*ptr = '\0';

	mapped = normalized;
	if (strcmp(normalized, "JST") == 0)
		mapped = "UCT-9";
	else if (strcmp(normalized, "EST-10EDT") == 0)
		mapped = "EST-10EDT,M10.5.0,M3.5.0/3";
	else if (strcmp(normalized, "TST-10TDT") == 0)
		mapped = "UCT-10";
	else if (strcmp(normalized, "CST-9:30CDT") == 0)
		mapped = "UCT-9:30";
	else if (strcmp(normalized, "EET-2EETDST") == 0)
		mapped = "EET-2EETDST,M3.5.0/3,M10.5.0/4";
	else if (strcmp(normalized, "MET-1METDST") == 0 ||
	         strcmp(normalized, "MEZ-1MESZ") == 0 ||
	         strcmp(normalized, "CET-1CEST") == 0)
		mapped = "CET-1CEST,M3.5.0,M10.5.0/3";
	else if (strcmp(normalized, "GMT0BST") == 0)
		mapped = "GMT0BST,M3.5.0/1,M10.5.0";
	else if (strcmp(normalized, "EUT1EUTDST") == 0)
		mapped = "AZOT1AZOST,M3.5.0/0,M10.5.0/1";
	else if (strcmp(normalized, "BRT3BRST") == 0)
		mapped = "BRT3BRST,M10.3.0/0,M2.3.0/0";
	else if (strcmp(normalized, "AST4ADT") == 0)
		mapped = "AST4ADT,M3.2.0,M11.1.0";
	else if (strcmp(normalized, "EST5EDT") == 0)
		mapped = "EST5EDT,M3.2.0,M11.1.0";
	else if (strcmp(normalized, "CST6CDT") == 0)
		mapped = "CST6CDT,M3.2.0,M11.1.0";
	else if (strcmp(normalized, "MST7MDT") == 0)
		mapped = "MST7MDT,M3.2.0,M11.1.0";
	else if (strcmp(normalized, "PST8PDT") == 0)
		mapped = "PST8PDT,M3.2.0,M11.1.0";
	else if (strcmp(normalized, "NAST9NADT") == 0)
		mapped = "AKST9AKDT,M3.2.0,M11.1.0";

	length = strlen(mapped);
	if (length >= destination_size)
		return ENAMETOOLONG;
	memcpy(destination, mapped, length + 1U);
	return 0;
}

#endif /* SHUTILS_TIME_ZONE_MAPPING_POLICY_H */
