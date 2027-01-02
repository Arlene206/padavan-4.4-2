#ifndef PADAVAN_WAN_IPV4_STARTUP_SNAPSHOT_POLICY_H
#define PADAVAN_WAN_IPV4_STARTUP_SNAPSHOT_POLICY_H
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "wan_nvram_status_policy.h"
#include <ap_mode_read_policy.h>
#if defined (USE_USB_SUPPORT)
#include <usb_modem_wan_policy.h>
#endif

#define WAN_IPV4_STARTUP_PROTO_SIZE 32
#define WAN_IPV4_STARTUP_IFNAME_SIZE 16

struct wan_ipv4_startup_snapshot {
	char proto[WAN_IPV4_STARTUP_PROTO_SIZE];
	char ifname[WAN_IPV4_STARTUP_IFNAME_SIZE];
	int is_ap_mode;
	int mtu;
	int pppoe_manual_mode;
	int pppoe_idle_time;
	int auth_mode;
	/* USB modem ownership and transport belong to this WAN generation. */
	int modem_devnum;
	int modem_type;
};

/* Values which select the manual WAN disconnect path must share one generation. */
struct wan_manual_disconnect_snapshot {
	int is_ap_mode;
	int modem_devnum;
	int modem_type;
	int wan_proto;
};

/* Inputs for the Ethernet-link-restored DHCP renew decision. */
struct wan_ether_link_restore_snapshot {
	int wan_proto;
	int manual_dhcp_disabled;
	char transport_ifname[WAN_IPV4_STARTUP_IFNAME_SIZE];
};

/* Capture the selector, interface and mode-dependent values as one NVRAM generation. */
static inline int
wan_ipv4_startup_snapshot_read_with(
	int unit,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	struct wan_ipv4_startup_snapshot *snapshot)
{
	struct wan_ipv4_startup_snapshot candidate;
	char proto_name[64], ifname_name[64], mtu_name[64], manual_name[64];
	char pppoe_idle_name[64], auth_mode_name[64];
	char route_mode[32] = {0};
#if defined (USE_USB_SUPPORT)
	char modem_key[32], modem_dev_text[32], modem_type_text[32];
#endif
	char mtu_text[16], manual_text[16], pppoe_idle_text[16], auth_mode_text[16];
	int length, api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	if (unit < 0 || !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
	length = snprintf(ifname_name, sizeof(ifname_name), "wan%d_ifname", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(ifname_name))
		return ENAMETOOLONG;
	length = snprintf(mtu_name, sizeof(mtu_name), "wan%d_mtu", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(mtu_name))
		return ENAMETOOLONG;
	length = snprintf(manual_name, sizeof(manual_name), "wan%d_pppoe_man", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(manual_name))
		return ENAMETOOLONG;
	length = snprintf(pppoe_idle_name, sizeof(pppoe_idle_name), "wan%d_pppoe_idletime", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(pppoe_idle_name))
		return ENAMETOOLONG;
	length = snprintf(auth_mode_name, sizeof(auth_mode_name), "wan%d_auth_mode", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(auth_mode_name))
		return ENAMETOOLONG;

#if defined (USE_USB_SUPPORT)
	length = usb_modem_wan_format_nvram_key(unit, modem_key, sizeof(modem_key));
	if (length != 0)
		return length;
#endif

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	/* Reject a stale router-mode caller before loading any WAN-only values. */
	status = rc_wan_nvram_copy_value(
		get_value, context, "wan_route_x", route_mode, sizeof(route_mode));
	if (status == 0)
		status = rc_ap_mode_read_status(1, 0, route_mode, &candidate.is_ap_mode);
	if (status == 0 && !candidate.is_ap_mode)
		status = rc_wan_nvram_copy_value(
			get_value, context, proto_name, candidate.proto, sizeof(candidate.proto));
	if (status == 0 && !candidate.is_ap_mode)
		status = rc_wan_nvram_copy_value(
			get_value, context, ifname_name, candidate.ifname, sizeof(candidate.ifname));
	if (status == 0 && candidate.ifname[0]) {
		status = rc_wan_nvram_copy_value(
			get_value, context, mtu_name, mtu_text, sizeof(mtu_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(mtu_text, &candidate.mtu);
	}
	/* Preserve the caller's empty-interface no-op before reading mode-only inputs. */
	if (status == 0 && candidate.ifname[0] &&
	    (strcmp(candidate.proto, "pppoe") == 0 ||
	     strcmp(candidate.proto, "pptp") == 0 ||
	     strcmp(candidate.proto, "l2tp") == 0)) {
		status = rc_wan_nvram_copy_value(
			get_value, context, manual_name, manual_text, sizeof(manual_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				manual_text, &candidate.pppoe_manual_mode);
	}
	/* PPPoE demand timing is consumed later to publish pppd's start option. */
	if (status == 0 && candidate.ifname[0] &&
	    strcmp(candidate.proto, "pppoe") == 0) {
		status = rc_wan_nvram_copy_value(
			get_value, context, pppoe_idle_name,
			pppoe_idle_text, sizeof(pppoe_idle_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				pppoe_idle_text, &candidate.pppoe_idle_time);
	}
	/* IPoE authentication belongs to the same protocol/interface generation. */
	if (status == 0 && candidate.ifname[0] &&
	    (strcmp(candidate.proto, "dhcp") == 0 ||
	     strcmp(candidate.proto, "static") == 0)) {
		status = rc_wan_nvram_copy_value(
			get_value, context, auth_mode_name,
			auth_mode_text, sizeof(auth_mode_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				auth_mode_text, &candidate.auth_mode);
	}
#if defined (USE_USB_SUPPORT)
	/*
	 * Modem ownership and transport select the WAN setup branch. Capture both
	 * with the interface/protocol above so a concurrent modem reassignment
	 * cannot combine a stale WAN tuple with a newer USB device type.
	 */
	if (status == 0 && candidate.ifname[0]) {
		status = rc_wan_nvram_copy_value(
			get_value, context, modem_key, modem_dev_text,
			sizeof(modem_dev_text));
		if (status == 0)
			status = usb_modem_wan_parse_devnum_status(
				1, 0, modem_dev_text, &candidate.modem_devnum);
		if (status == 0 && candidate.modem_devnum != 0) {
			status = rc_wan_nvram_copy_value(
				get_value, context, "modem_type", modem_type_text,
				sizeof(modem_type_text));
			if (status == 0)
				status = rc_wan_nvram_legacy_int_range_status(
					1, 0, modem_type_text, INT_MIN, INT_MAX, 0,
					&candidate.modem_type);
		}
	}
#endif

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = candidate;
	else
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

static inline int
wan_ipv4_startup_identity_matches(
	const struct wan_ipv4_startup_snapshot *expected,
	const char *observed_route_mode,
	const char *observed_proto, const char *observed_ifname)
{
	int observed_is_ap_mode, status;

	if (!expected || !expected->proto[0] || !expected->ifname[0] ||
	    (expected->is_ap_mode != 0 && expected->is_ap_mode != 1) ||
	    !observed_route_mode || !observed_route_mode[0] ||
	    !observed_proto || !observed_ifname)
		return EINVAL;

	status = rc_ap_mode_read_status(1, 0, observed_route_mode, &observed_is_ap_mode);
	if (status != 0)
		return status;
	if (expected->is_ap_mode != observed_is_ap_mode)
		return EAGAIN;
	if (!observed_proto[0] || !observed_ifname[0] ||
	    strcmp(expected->proto, observed_proto) != 0 ||
	    strcmp(expected->ifname, observed_ifname) != 0)
		return EAGAIN;
	return 0;
}


static inline int
wan_ipv4_startup_protocol_parse(
	const char *proto_text,
	int pppoe_proto, int pptp_proto, int l2tp_proto,
	int dhcp_proto, int static_proto, int *wan_proto)
{
	if (!wan_proto)
		return EINVAL;
	*wan_proto = 0;
	if (!proto_text)
		return EINVAL;
	if (strcmp(proto_text, "pppoe") == 0)
		*wan_proto = pppoe_proto;
	else if (strcmp(proto_text, "pptp") == 0)
		*wan_proto = pptp_proto;
	else if (strcmp(proto_text, "l2tp") == 0)
		*wan_proto = l2tp_proto;
	else if (strcmp(proto_text, "dhcp") == 0)
		*wan_proto = dhcp_proto;
	else if (strcmp(proto_text, "static") == 0)
		*wan_proto = static_proto;
	else
		return EINVAL;
	return 0;
}

/*
 * Manual disconnect chooses between PPP and NDIS teardown. Read AP mode,
 * modem selection/transport and (only for a wired WAN) protocol together so
 * a concurrent WebUI configuration update cannot mix three generations.
 */
static inline int
wan_manual_disconnect_snapshot_read_with(
	int unit,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	int pppoe_proto, int pptp_proto, int l2tp_proto,
	int dhcp_proto, int static_proto,
	struct wan_manual_disconnect_snapshot *snapshot)
{
	struct wan_manual_disconnect_snapshot candidate;
	char route_mode[32] = {0};
	char proto_name[64], proto_text[WAN_IPV4_STARTUP_PROTO_SIZE];
#if defined (USE_USB_SUPPORT)
	char modem_key[32], modem_dev_text[32], modem_type_text[32];
#endif
	int length, api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	if (unit < 0 || !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
#if defined (USE_USB_SUPPORT)
	length = usb_modem_wan_format_nvram_key(
		unit, modem_key, sizeof(modem_key));
	if (length != 0)
		return length;
#endif

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = rc_wan_nvram_copy_value(
		get_value, context, "wan_route_x", route_mode, sizeof(route_mode));
	if (status == 0)
		status = rc_ap_mode_read_status(1, 0, route_mode, &candidate.is_ap_mode);
	if (status == 0 && !candidate.is_ap_mode) {
#if defined (USE_USB_SUPPORT)
		status = rc_wan_nvram_copy_value(
			get_value, context, modem_key, modem_dev_text,
			sizeof(modem_dev_text));
		if (status == 0)
			status = usb_modem_wan_parse_devnum_status(
				1, 0, modem_dev_text, &candidate.modem_devnum);
		if (status == 0 && candidate.modem_devnum != 0) {
			status = rc_wan_nvram_copy_value(
				get_value, context, "modem_type", modem_type_text,
				sizeof(modem_type_text));
			if (status == 0)
				status = rc_wan_nvram_legacy_int_range_status(
					1, 0, modem_type_text, INT_MIN, INT_MAX, 0,
					&candidate.modem_type);
		} else if (status == 0) {
			status = rc_wan_nvram_copy_value(
				get_value, context, proto_name, proto_text,
				sizeof(proto_text));
			if (status == 0)
				status = wan_ipv4_startup_protocol_parse(
					proto_text, pppoe_proto, pptp_proto, l2tp_proto,
					dhcp_proto, static_proto, &candidate.wan_proto);
		}
#else
		status = rc_wan_nvram_copy_value(
			get_value, context, proto_name, proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, pppoe_proto, pptp_proto, l2tp_proto,
				dhcp_proto, static_proto, &candidate.wan_proto);
#endif
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = candidate;
	else
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

/*
 * Decide whether an Ethernet link-restored event may signal udhcpc. Keep the
 * protocol, global manual-DHCP override and transport identity in one NVRAM
 * generation. Static/manual modes deliberately skip selectors they do not use.
 */
static inline int
wan_ether_link_restore_snapshot_read_with(
	int unit,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	int pppoe_proto, int pptp_proto, int l2tp_proto,
	int dhcp_proto, int static_proto,
	struct wan_ether_link_restore_snapshot *snapshot)
{
	struct wan_ether_link_restore_snapshot candidate;
	char proto_name[64], proto_text[WAN_IPV4_STARTUP_PROTO_SIZE];
	char manual_dhcp_text[16];
	char ifname_name[64];
	int length, api_result, saved_errno, status, end_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&candidate, 0, sizeof(candidate));
	if (unit < 0 || !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
	length = snprintf(ifname_name, sizeof(ifname_name), "wan%d_ifname_t", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(ifname_name))
		return ENAMETOOLONG;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = rc_wan_nvram_copy_value(
		get_value, context, proto_name, proto_text, sizeof(proto_text));
	if (status == 0)
		status = wan_ipv4_startup_protocol_parse(
			proto_text, pppoe_proto, pptp_proto, l2tp_proto,
			dhcp_proto, static_proto, &candidate.wan_proto);
	if (status == 0 && candidate.wan_proto != static_proto) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "x_DHCPClient", manual_dhcp_text,
			sizeof(manual_dhcp_text));
		if (status == 0)
			status = rc_wan_nvram_match_status(
				0, manual_dhcp_text, "0",
				&candidate.manual_dhcp_disabled);
	}
	if (status == 0 && candidate.wan_proto != static_proto &&
	    !candidate.manual_dhcp_disabled) {
		status = rc_wan_nvram_copy_value(
			get_value, context, ifname_name, candidate.transport_ifname,
			sizeof(candidate.transport_ifname));
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = candidate;
	else
		memset(snapshot, 0, sizeof(*snapshot));
	return status;
}

#endif
