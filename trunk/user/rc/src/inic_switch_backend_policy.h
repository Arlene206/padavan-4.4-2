#ifndef INIC_SWITCH_BACKEND_POLICY_H
#define INIC_SWITCH_BACKEND_POLICY_H

#include <errno.h>

/*
 * This switch backend has no iNIC isolation/RGMII controls. Keep the
 * unsupported capability explicit: callers must not mistake a no-op for
 * successful isolation or port enable/disable.
 *
 * Match mtk_esw_ioctl()'s positive-errno status convention.
 */
static inline int inic_switch_backend_unsupported(void)
{
	errno = EOPNOTSUPP;
	return EOPNOTSUPP;
}

#endif
