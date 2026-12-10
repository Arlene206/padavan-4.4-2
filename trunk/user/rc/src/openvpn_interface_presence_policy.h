#ifndef OPENVPN_INTERFACE_PRESENCE_POLICY_H
#define OPENVPN_INTERFACE_PRESENCE_POLICY_H

#include <errno.h>

/*
 * A failed interface-index probe is not proof that a device is absent.
 * Only the kernel's ENODEV/ENXIO responses authorize OpenVPN to create or
 * skip removal of a TUN/TAP device. Permission and other probe errors fail
 * closed, and an unexplained zero index is treated as an I/O error.
 */
static inline int
openvpn_interface_presence_status(int ifindex, int probe_errno, int *present)
{
	if (!present)
		return EINVAL;

	*present = 0;
	if (ifindex > 0) {
		*present = 1;
		return 0;
	}
	if (ifindex == 0)
		return EIO;
	if (probe_errno == ENODEV || probe_errno == ENXIO)
		return 0;

	return probe_errno > 0 ? probe_errno : EIO;
}

#endif /* OPENVPN_INTERFACE_PRESENCE_POLICY_H */
