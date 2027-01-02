#ifndef USB_MODEM_WAN_POLICY_H
#define USB_MODEM_WAN_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Resolve an interface probe as present, conclusively absent, or unknown.
 * Only ENODEV proves that the selected interface is absent; permission,
 * socket, and other ioctl failures must not be collapsed into "not present".
 */
static inline int
usb_modem_wan_interface_presence_status(int interface_flags,
                                        int probe_errno, int absent_errno,
                                        int *interface_present)
{
	if (!interface_present)
		return EINVAL;
	*interface_present = 0;
	if (absent_errno <= 0)
		return EINVAL;
	if (interface_flags >= 0) {
		*interface_present = 1;
		return 0;
	}
	if (probe_errno == absent_errno)
		return 0;
	return probe_errno > 0 ? probe_errno : EIO;
}

/*
 * Preserve nvram_get_int()/atoi() compatibility while reporting backend
 * errors that the legacy getter silently converts into a zero value.
 */
static inline int
usb_modem_wan_parse_devnum_status(int api_result, int saved_errno,
                                  const char *value, int *devnum)
{
	char *end;
	long parsed;

	if (!devnum)
		return EINVAL;
	*devnum = 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !value)
		return EIO;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (end == value)
		return 0;
	if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
		return ERANGE;

	/* atoi() accepts a numeric prefix; retain that legacy behavior. */
	*devnum = (int)parsed;
	return 0;
}

/*
 * A WAN teardown may stop an NDIS transport only when the runtime node still
 * belongs to the physical device and interface captured by the WAN snapshot.
 * ENOENT remains distinct so callers can treat a removed device as an
 * idempotent no-op without touching a possibly recycled interface name.
 */
static inline int
usb_modem_wan_ndis_stop_target_status(int expected_devnum,
                                      const char *expected_ifname,
                                      int node_status, int node_devnum,
                                      const char *node_ifname)
{
	if (expected_devnum < 1 || !expected_ifname || !expected_ifname[0])
		return EINVAL;
	if (node_status != 0)
		return node_status > 0 ? node_status : EIO;
	if (!node_ifname || !node_ifname[0])
		return EIO;
	if (node_devnum != expected_devnum ||
	    strcmp(node_ifname, expected_ifname) != 0)
		return EXDEV;
	return 0;
}

/*
 * Resolve whether a specific USB device is the modem currently assigned to
 * WAN. A failed NVRAM read is not the same as an absent key or a mismatch.
 */
static inline int
usb_modem_wan_devnum_matches_status(int api_result, int saved_errno,
                                    const char *value, int expected_devnum,
                                    int *matches)
{
	int configured_devnum = 0;
	int status;

	if (!matches)
		return EINVAL;
	*matches = 0;

	status = usb_modem_wan_parse_devnum_status(
		api_result, saved_errno, value, &configured_devnum);
	if (status != 0)
		return status;

	*matches = configured_devnum == expected_devnum;
	return 0;
}


enum usb_modem_wan_identity_snapshot_mode {
	USB_MODEM_WAN_IDENTITY_ONLY = 0,
	USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK = 1,
	USB_MODEM_WAN_IDENTITY_RUNTIME = 2
};

/*
 * Decide whether the caller needs wanN_proto from the same transaction as
 * modem identity. DHCP callbacks validate protocol even for modem devices;
 * ordinary WAN-up needs it only when the snapshot says "not a modem".
 */
static inline int
usb_modem_wan_protocol_snapshot_required(int snapshot_mode, int modem_unit_id,
					 int *required)
{
	if (!required)
		return EINVAL;
	*required = 0;
	if (snapshot_mode < USB_MODEM_WAN_IDENTITY_ONLY ||
	    snapshot_mode > USB_MODEM_WAN_IDENTITY_RUNTIME ||
	    modem_unit_id < 0 || modem_unit_id > 2)
		return EINVAL;
	if (snapshot_mode == USB_MODEM_WAN_IDENTITY_DHCP_CALLBACK ||
	    (snapshot_mode == USB_MODEM_WAN_IDENTITY_RUNTIME && modem_unit_id == 0))
		*required = 1;
	return 0;
}

/*
 * Resolve DHCP callback ownership from values captured in one WAN
 * configuration generation. A confirmed modem PPP/NDIS interface takes
 * precedence over WAN protocol; only a non-modem interface may select MAN.
 */
static inline int
usb_modem_wan_callback_identity_resolve(
	const char *wan_ifname, int modem_devnum,
	int ifname_status, const char *configured_ifname,
	int is_usbnet, int ppp_ifindex, int ras_ppp_unit,
	int protocol_status, int configured_proto,
	int pppoe_proto, int pptp_proto, int l2tp_proto,
	int dhcp_proto, int static_proto, int require_protocol,
	int *modem_unit_id, int *wan_proto, int *is_manual)
{
	if (!wan_ifname || !wan_ifname[0] ||
	    (is_usbnet != 0 && is_usbnet != 1) || ras_ppp_unit <= 0 ||
	    (require_protocol != 0 && require_protocol != 1) ||
	    !modem_unit_id || !wan_proto || !is_manual)
		return EINVAL;

	*modem_unit_id = 0;
	*wan_proto = 0;
	*is_manual = 0;
	if (modem_devnum != 0) {
		if (ppp_ifindex >= ras_ppp_unit) {
			*modem_unit_id = 1;
		} else if (is_usbnet) {
			if (ifname_status != 0)
				return ifname_status > 0 ? ifname_status : EIO;
			if (!configured_ifname)
				return EIO;
			if (strcmp(wan_ifname, configured_ifname) == 0)
				*modem_unit_id = 2;
		}
	}
	if (*modem_unit_id != 0 || !require_protocol)
		return 0;
	if (protocol_status != 0)
		return protocol_status > 0 ? protocol_status : EIO;
	if (configured_proto != pppoe_proto &&
	    configured_proto != pptp_proto &&
	    configured_proto != l2tp_proto &&
	    configured_proto != dhcp_proto &&
	    configured_proto != static_proto)
		return EINVAL;
	*wan_proto = configured_proto;
	*is_manual = !is_usbnet &&
		(configured_proto == pppoe_proto ||
		 configured_proto == pptp_proto ||
		 configured_proto == l2tp_proto);
	return 0;
}


/*
 * Compatibility callers only have a boolean result. On an identity read
 * failure, choose the conservative modem branch instead of misclassifying
 * an unknown WAN as non-modem. Status-aware callers must use the API result.
 */
static inline int
usb_modem_wan_legacy_boolean(int status, int is_modem)
{
	return status != 0 ? 1 : (is_modem != 0);
}

typedef int (*usb_modem_wan_nvram_set_int_fn)(void *context,
                                              const char *name,
                                              int value);

static inline int
usb_modem_wan_format_nvram_key(int unit, char *key, size_t key_size)
{
	int length;

	if (unit < 0 || !key || key_size == 0)
		return EINVAL;

	key[0] = '\0';
	length = snprintf(key, key_size, "wan%d_modem_dev", unit);
	if (length < 0) {
		key[0] = '\0';
		return errno > 0 ? errno : EIO;
	}
	if ((size_t)length >= key_size) {
		key[0] = '\0';
		return ENAMETOOLONG;
	}
	return 0;
}

/* Return an errno-style status instead of discarding a failed temp write. */
static inline int
usb_modem_wan_publish_nvram(int unit, int devnum,
                            usb_modem_wan_nvram_set_int_fn set_value,
                            void *context)
{
	char key[32];
	int status, api_result, saved_errno;

	if (devnum < 0 || !set_value)
		return EINVAL;

	status = usb_modem_wan_format_nvram_key(unit, key, sizeof(key));
	if (status != 0)
		return status;

	errno = 0;
	api_result = set_value(context, key, devnum);
	saved_errno = errno;
	if (api_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/* Optional pppd diagnostics are enabled only by a valid checked value of 1.
 * Any malformed or overflowing NVRAM setting must fail closed to no debug. */
static inline int
usb_modem_wan_debug_option_is_enabled(int parse_status, int debug_value)
{
	return parse_status == 0 && debug_value == 1;
}

#endif /* USB_MODEM_WAN_POLICY_H */
