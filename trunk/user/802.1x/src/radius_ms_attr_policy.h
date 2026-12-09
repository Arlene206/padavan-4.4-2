#ifndef RADIUS_MS_ATTR_POLICY_H
#define RADIUS_MS_ATTR_POLICY_H

#include <stddef.h>

/*
 * Microsoft Vendor-Specific Attribute subattributes carry their own length.
 * Reject undersized headers (which can otherwise underflow payload lengths
 * or leave a parser loop without progress) and lengths beyond the VSA bytes.
 */
static inline int
radius_ms_vendor_subattr_length_valid(size_t remaining,
                                      size_t vendor_length,
                                      size_t header_length)
{
	return header_length > 0 &&
		vendor_length >= header_length &&
		vendor_length <= remaining;
}

#endif /* RADIUS_MS_ATTR_POLICY_H */
