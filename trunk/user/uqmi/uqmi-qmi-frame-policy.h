#ifndef UQMI_QMI_FRAME_POLICY_H
#define UQMI_QMI_FRAME_POLICY_H

#include <stddef.h>

#define UQMI_QMUX_MARKER 0x01U

/*
 * The outer QMUX length frames the complete message; the service-specific
 * TLV length must describe exactly the bytes remaining after the fixed
 * message header. Validate this before passing a modem response to parsers.
 */
static inline int
uqmi_qmi_frame_payload_is_bounded(unsigned int marker, size_t frame_length,
                                  size_t tlv_offset, unsigned int tlv_length)
{
	return marker == UQMI_QMUX_MARKER &&
	       tlv_offset <= frame_length &&
	       (size_t)tlv_length == frame_length - tlv_offset;
}

#endif /* UQMI_QMI_FRAME_POLICY_H */
