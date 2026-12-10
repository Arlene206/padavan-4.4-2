#ifndef RTDOT1X_FRAME_BOUNDS_POLICY_H
#define RTDOT1X_FRAME_BOUNDS_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * priv_rec is a packed 14-byte Ethernet header followed by xframe[1].
 * recv() returns a signed length. Reject zero/short datagrams before
 * converting it to size_t, otherwise len - header_offset wraps to a huge
 * positive payload length and lets truncated frames reach packet parsing.
 */
static inline int
rtdot1x_frame_payload_length(int received_length, size_t payload_offset,
                              size_t *payload_length)
{
	if (!payload_length)
		return EINVAL;
	*payload_length = 0;
	if (received_length < 0 ||
	    (size_t)received_length <= payload_offset)
		return EMSGSIZE;
	*payload_length = (size_t)received_length - payload_offset;
	return 0;
}

/*
 * Normalize the optional 802.1H SNAP envelope and validate that a complete
 * EAPOL header remains before callers dereference it. Return the byte offset
 * to the EAPOL header and the exact number of bytes available after it.
 */
static inline int
rtdot1x_eapol_frame_layout(size_t received_length, int has_snap_header,
                           size_t snap_header_length,
                           size_t eapol_header_length,
                           size_t *header_offset,
                           size_t *available_payload_length)
{
	if (!header_offset || !available_payload_length ||
	    (has_snap_header != 0 && has_snap_header != 1) ||
	    eapol_header_length == 0 ||
	    (has_snap_header && snap_header_length == 0))
		return EINVAL;
	*header_offset = 0;
	*available_payload_length = 0;
	if (has_snap_header) {
		if (received_length < snap_header_length)
			return EMSGSIZE;
		received_length -= snap_header_length;
	}
	if (received_length < eapol_header_length)
		return EMSGSIZE;
	*header_offset = has_snap_header ? snap_header_length : 0;
	*available_payload_length = received_length - eapol_header_length;
	return 0;
}

/*
 * The legacy authenticator only implements these EAPOL message types. Ignore
 * other types before Ap_get_sta() allocates station state for a new source.
 */
static inline int
rtdot1x_eapol_type_is_handled(unsigned int type,
                              unsigned int eap_packet,
                              unsigned int eapol_start,
                              unsigned int eapol_logoff,
                              unsigned int encapsulated_asf_alert)
{
	return type == eap_packet || type == eapol_start ||
		type == eapol_logoff || type == encapsulated_asf_alert;
}

/*
 * EAP-Response, EAPOL-Logoff and the legacy ASF-alert branch cannot start
 * an authentication exchange. Require an existing supplicant context so
 * these packets cannot allocate station state from unaffiliated MAC addresses.
 */
static inline int
rtdot1x_eapol_type_requires_existing_station(unsigned int type,
                                              unsigned int eap_packet,
                                              unsigned int eapol_logoff,
                                              unsigned int encapsulated_asf_alert)
{
	return type == eap_packet || type == eapol_logoff ||
		type == encapsulated_asf_alert;
}

/*
 * The authenticator receives EAP-Response packets from a supplicant. Other
 * EAP codes are server-to-peer traffic and the legacy receive path ignores
 * them; reject them before they can allocate station state. A Response also
 * requires its one-octet EAP Type field after the fixed header.
 */
static inline int
rtdot1x_eap_response_payload_valid(unsigned int code,
                                   unsigned int response_code,
                                   size_t available_length,
                                   size_t declared_length,
                                   size_t eap_header_length)
{
	return code == response_code &&
		eap_header_length != 0 &&
		declared_length > eap_header_length &&
		declared_length <= available_length;
}

/*
 * EAPOL-Start and EAPOL-Logoff have no body. Reject malformed control frames
 * before Ap_get_sta() can consume a station slot.
 */
static inline int
rtdot1x_eapol_control_payload_valid(unsigned int type,
                                    unsigned int eapol_start,
                                    unsigned int eapol_logoff,
                                    size_t payload_length)
{
	return (type != eapol_start && type != eapol_logoff) ||
		payload_length == 0;
}

#endif /* RTDOT1X_FRAME_BOUNDS_POLICY_H */
