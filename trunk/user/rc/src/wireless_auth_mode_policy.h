#ifndef WIRELESS_AUTH_MODE_POLICY_H
#define WIRELESS_AUTH_MODE_POLICY_H

#include <errno.h>
#include <string.h>

/*
 * An unknown authentication selector must not disable the 802.1X daemon.
 * Missing NVRAM keys are represented by the caller as an empty string and
 * retain the legacy "no 802.1X" default; backend errors and NULL snapshots
 * fail closed so callers can defer radio startup and retry.
 */
static inline int
wireless_auth_mode_resolve_status(int read_status, const char *auth_mode,
				  int *requires_8021x)
{
	if (!requires_8021x)
		return EINVAL;
	*requires_8021x = 0;
	if (read_status != 0)
		return read_status;
	if (!auth_mode)
		return EIO;

	*requires_8021x = !strcmp(auth_mode, "wpa") ||
			  !strcmp(auth_mode, "wpa2") ||
			  !strcmp(auth_mode, "radius");
	return 0;
}

#endif /* WIRELESS_AUTH_MODE_POLICY_H */
