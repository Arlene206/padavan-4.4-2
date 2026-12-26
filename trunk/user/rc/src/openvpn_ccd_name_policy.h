#ifndef __OPENVPN_CCD_NAME_POLICY_H__
#define __OPENVPN_CCD_NAME_POLICY_H__

#include <string.h>

/*
 * OpenVPN's client-config-dir reserves the exact filename "DEFAULT" as a
 * fallback for authenticated clients without a matching per-client file.
 * An ACL username must never be allowed to publish that global fallback.
 */
static int
openvpn_ccd_name_valid(const char *name)
{
	const unsigned char *p = (const unsigned char *)name;

	if (!p || !*p || strcmp(name, ".") == 0 || strcmp(name, "..") == 0 ||
	    strcmp(name, "DEFAULT") == 0)
		return 0;

	for (; *p; p++) {
		if (*p < 32 || *p == 127 || *p == '/' || *p == '\\')
			return 0;
	}

	return 1;
}

#endif
