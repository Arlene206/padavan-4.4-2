#ifndef PADAVAN_MODEM_NODE_IDENTITY_POLICY_H
#define PADAVAN_MODEM_NODE_IDENTITY_POLICY_H

#include <errno.h>
#include <string.h>

/*
 * A missing or non-positive legacy setting means automatic selection. A
 * failed checked read is distinct: leave the output unpinned but propagate it
 * so callers cannot silently substitute another modem control node.
 */
static inline int
modem_node_manual_index_status(int read_status, int configured_index,
                               int *manual_index_out)
{
    if (!manual_index_out)
        return EINVAL;
    *manual_index_out = -1;
    if (read_status != 0)
        return read_status > 0 ? read_status : EIO;
    if (configured_index > 0)
        *manual_index_out = configured_index - 1;
    return 0;
}

/*
 * Metadata ENOENT is the only status that allows automatic node-selection
 * fallback. Malformed, unsafe and unreadable metadata must remain distinct.
 */
static inline int
modem_node_file_read_status_error(int status)
{
	if (status == 0 || status == ENOENT)
		return 0;
	return status > 0 ? status : EIO;
}

/* A configured manual node is exact; never substitute another index. */
static inline int
modem_node_manual_index_matches(int manual_index, int candidate_index)
{
	return manual_index < 0 || manual_index == candidate_index;
}

/* USB devnum is meaningful only when bound to its physical port identity. */
static inline int
modem_node_usb_identity_is_valid(const char *port_id, int devnum)
{
	const unsigned char *cursor;
	size_t length;

	if (!port_id || devnum < 1 || devnum > 127)
		return 0;
	length = strlen(port_id);
	if (length == 0 || length >= 64)
		return 0;
	for (cursor = (const unsigned char *)port_id; *cursor; ++cursor) {
		if (!((*cursor >= 'a' && *cursor <= 'z') ||
		      (*cursor >= 'A' && *cursor <= 'Z') ||
		      (*cursor >= '0' && *cursor <= '9') ||
		      *cursor == '-' || *cursor == '.' || *cursor == '_'))
			return 0;
	}
	return 1;
}

static inline int
modem_node_usb_identity_matches(const char *expected_port_id,
                                int expected_devnum,
                                const char *candidate_port_id,
                                int candidate_devnum)
{
	if (!modem_node_usb_identity_is_valid(expected_port_id, expected_devnum) ||
	    !modem_node_usb_identity_is_valid(candidate_port_id, candidate_devnum))
		return 0;

	return expected_devnum == candidate_devnum &&
	       strcmp(expected_port_id, candidate_port_id) == 0;
}

/*
 * Select only nodes belonging to the target USB device. Manual selection is
 * a hard index pin; automatic selection may require a preferred port first.
 */
static inline int
modem_node_usb_identity_node_is_eligible(const char *expected_port_id,
                                         int expected_devnum,
                                         const char *candidate_port_id,
                                         int candidate_devnum,
                                         int candidate_index,
                                         int candidate_pref,
                                         int manual_index,
                                         int require_preferred)
{
	if (!modem_node_usb_identity_matches(expected_port_id, expected_devnum,
					     candidate_port_id, candidate_devnum))
		return 0;

	if (manual_index >= 0)
		return candidate_index == manual_index;

	return !require_preferred || candidate_pref > 0;
}

#endif /* PADAVAN_MODEM_NODE_IDENTITY_POLICY_H */
