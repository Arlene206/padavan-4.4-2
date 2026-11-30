#ifndef UQMI_NAS_MODE_POLICY_H
#define UQMI_NAS_MODE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct uqmi_nas_mode_entry {
	const char *name;
	uint32_t mask;
};

/*
 * Parse comma-separated RAT names without strtok()'s global continuation
 * state. Empty arguments/tokens are invalid; accepting an empty list would
 * silently send a zero RAT mask and could make a modem unable to register.
 */
static inline int
uqmi_parse_nas_mode_mask(const char *text,
                         const struct uqmi_nas_mode_entry *entries,
                         size_t entry_count, uint32_t *mask)
{
	const char *cursor, *separator;
	uint32_t result = 0, all_modes = 0;
	size_t i;

	if (!text || !entries || entry_count == 0 || !mask || !text[0])
		return EINVAL;

	for (i = 0; i < entry_count; ++i) {
		if (!entries[i].name || !entries[i].name[0])
			return EINVAL;
		all_modes |= entries[i].mask;
	}

	cursor = text;
	while (*cursor) {
		size_t token_length;
		int found = 0;

		separator = strchr(cursor, ',');
		token_length = separator ? (size_t)(separator - cursor) :
		                           strlen(cursor);
		if (token_length == 0)
			return EINVAL;

		if (token_length == 3 && strncmp(cursor, "all", 3) == 0) {
			result |= all_modes;
		} else {
			for (i = 0; i < entry_count; ++i) {
				if (strlen(entries[i].name) != token_length ||
				    strncmp(cursor, entries[i].name, token_length) != 0)
					continue;
				result |= entries[i].mask;
				found = 1;
				break;
			}
			if (!found)
				return EINVAL;
		}

		if (!separator)
			break;
		cursor = separator + 1;
		if (!*cursor)
			return EINVAL;
	}

	*mask = result;
	return 0;
}

/*
 * Only the documented acquisition-order spellings are accepted. The old
 * caller initialized to automatic and treated every unrecognized value as
 * "auto", masking invalid command-line input as a modem configuration write.
 */
static inline int
uqmi_parse_nas_acquisition_preference(const char *text,
                                      uint32_t *preference)
{
	if (!text || !preference)
		return EINVAL;

	if (strcmp(text, "auto") == 0)
		*preference = 0U;
	else if (strcmp(text, "gsm") == 0)
		*preference = 1U;
	else if (strcmp(text, "wcdma") == 0)
		*preference = 2U;
	else
		return EINVAL;

	return 0;
}

#endif /* UQMI_NAS_MODE_POLICY_H */
