#ifndef OPENVPN_INTERFACE_PRESENCE_POLICY_H
#define OPENVPN_INTERFACE_PRESENCE_POLICY_H
#include <errno.h>
/* Only ENODEV/ENXIO prove absence; permission and other probe errors fail closed. */
static inline int
openvpn_interface_presence_status(int ifindex, int probe_errno, int *present)
{
	if (!present) return EINVAL;
	*present = 0;
	if (ifindex > 0) { *present = 1; return 0; }
	if (ifindex == 0) return EIO;
	if (probe_errno == ENODEV || probe_errno == ENXIO) return 0;
	return probe_errno > 0 ? probe_errno : EIO;
}
#endif
