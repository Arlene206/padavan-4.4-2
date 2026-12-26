#ifndef PADAVAN_INTERFACE_FLAGS_POLICY_H
#define PADAVAN_INTERFACE_FLAGS_POLICY_H

/*
 * struct ifreq.ifr_flags is a signed short for ABI compatibility, while
 * interface flags are a bitmask. IFF_DYNAMIC occupies bit 15 (0x8000), so
 * sign-extending ifr_flags incorrectly turns a valid mask into a negative
 * error-looking result.
 */
static inline int
interface_flags_policy_value(short kernel_flags)
{
	return (int)(unsigned short)kernel_flags;
}

#endif /* PADAVAN_INTERFACE_FLAGS_POLICY_H */
