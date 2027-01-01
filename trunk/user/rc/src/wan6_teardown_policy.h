#ifndef WAN6_TEARDOWN_POLICY_H
#define WAN6_TEARDOWN_POLICY_H

#include <errno.h>
#include <string.h>

/*
 * Select the interface that actually owns the IPv6 state being torn down.
 * The saved runtime interface is authoritative while it still exists because
 * NVRAM may already describe the next configuration. A disabled configuration
 * with no surviving saved interface has no interface state to flush; a live
 * SIT device is still cleaned as a defensive fallback.
 */
static inline char *
wan6_teardown_select_ifname(char *previous_ifname,
			    int previous_if_exists,
			    int ipv6_disabled,
			    int ipv6_sit,
			    int sit_if_exists,
			    char *wan_ifname,
			    char *sit_ifname)
{
	if (previous_ifname && previous_ifname[0] && previous_if_exists)
		return previous_ifname;

	if (ipv6_disabled)
		return sit_if_exists ? sit_ifname : (char *)0;

	if (ipv6_sit)
		return sit_ifname;

	/* stop_wan_locked() may pass an empty optional MAN interface name. */
	if (wan_ifname && wan_ifname[0])
		return wan_ifname;

	return (char *)0;
}


/*
 * The saved live interface may still need cleanup when the caller has no
 * current request interface (NULL or empty). Keep SIT teardown separate.
 */
static inline int
wan6_teardown_needs_previous_interface_cleanup(const char *selected_ifname,
                                               const char *requested_ifname,
                                               const char *sit_ifname)
{
	if (!selected_ifname || !selected_ifname[0] ||
	    !sit_ifname || !sit_ifname[0] ||
	    strcmp(selected_ifname, sit_ifname) == 0)
		return 0;

	return !requested_ifname ||
		strcmp(selected_ifname, requested_ifname) != 0;
}

/*
 * Native WAN startup may enable temporary IPv6 addresses with use_tempaddr.
 * Teardown must clear that per-interface kernel setting as well as addresses
 * and autoconfiguration; do not apply the native privacy reset to SIT.
 */
static inline int
wan6_teardown_needs_native_privacy_cleanup(const char *ifname,
                                           const char *sit_ifname)
{
	if (!ifname || !ifname[0] || !sit_ifname || !sit_ifname[0])
		return 0;
	return strcmp(ifname, sit_ifname) != 0;
}

/*
 * Resolve an interface-index probe without treating permission or ioctl
 * failures as proof that the interface disappeared. Only ENODEV/ENXIO
 * are accepted as an absent-interface result.
 */
static inline int
wan6_interface_presence_status(int ifindex, int probe_errno, int *present)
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


/* Preserve the service's pre-stop restore intent when IPv6 is toggled. */
static inline int
wan6_lltd_restart_config_status(int read_status, int configured_enabled,
                                int *restart_enabled)
{
	if (!restart_enabled)
		return EINVAL;
	*restart_enabled = 0;
	if (read_status != 0)
		return read_status;
	if (configured_enabled != 0 && configured_enabled != 1)
		return EINVAL;
	*restart_enabled = configured_enabled;
	return 0;
}

static inline int
wan6_lltd_restart_after_stop(int restart_enabled, int stop_status)
{
	return restart_enabled == 1 && stop_status == 0;
}

#endif /* WAN6_TEARDOWN_POLICY_H */
