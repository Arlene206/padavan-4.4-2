#ifndef FIRMWARE_UPDATE_VPN_SERVICE_H
#define FIRMWARE_UPDATE_VPN_SERVICE_H

#include <process_inventory.h>

/*
 * Distinguish an endpoint from the shared xl2tpd transport. The client marker
 * is published before connecting and cleared synchronously during stop;
 * vpnc_state_t catches a contradictory/late PPP callback rather than allowing
 * a shared daemon to masquerade as an active VPNC tunnel.
 */
static inline enum process_presence
firmware_update_vpn_client_l2tp_presence(
    int enabled, int type, int ownership_marker, int connected,
    enum process_presence xl2tpd_presence)
{
	if ((enabled != 0 && enabled != 1) ||
	    (type < 0 || type > 2) ||
	    (ownership_marker != 0 && ownership_marker != 1) ||
	    (connected != 0 && connected != 1))
		return PROCESS_PRESENCE_UNKNOWN;
	if (ownership_marker && type != 1)
		return PROCESS_PRESENCE_UNKNOWN;
	if (connected && type != 1)
		return PROCESS_PRESENCE_UNKNOWN;
	if (!ownership_marker && !connected)
		return PROCESS_PRESENCE_ABSENT;
	/* A published connection marker must agree with the up callback state. */
	if (!enabled || type != 1 || !ownership_marker || !connected)
		return PROCESS_PRESENCE_UNKNOWN;
	return xl2tpd_presence == PROCESS_PRESENCE_RUNNING ?
		PROCESS_PRESENCE_RUNNING : PROCESS_PRESENCE_UNKNOWN;
}

/*
 * l2tp_srv_t is the endpoint ownership marker; xl2tpd may remain alive for
 * WAN L2TP or the VPN client after the server endpoint has been stopped.
 */
static inline enum process_presence
firmware_update_vpn_server_l2tp_presence(
    int enabled, int type, int ownership_marker,
    enum process_presence xl2tpd_presence)
{
	if ((enabled != 0 && enabled != 1) ||
	    (type < 0 || type > 2) ||
	    (ownership_marker != 0 && ownership_marker != 1))
		return PROCESS_PRESENCE_UNKNOWN;
	if (!ownership_marker)
		return PROCESS_PRESENCE_ABSENT;
	if (!enabled || type != 1)
		return PROCESS_PRESENCE_UNKNOWN;
	return xl2tpd_presence == PROCESS_PRESENCE_RUNNING ?
		PROCESS_PRESENCE_RUNNING : PROCESS_PRESENCE_UNKNOWN;
}

/* Firmware rollback snapshots use checked, configuration-aware identities. */
enum process_presence firmware_update_vpn_client_presence(int *scan_error);
enum process_presence firmware_update_vpn_server_presence(int *scan_error);

#if defined(APP_OPENVPN)
enum process_presence firmware_update_openvpn_client_presence(int *scan_error);
enum process_presence firmware_update_openvpn_server_presence(int *scan_error);
#endif

#endif /* FIRMWARE_UPDATE_VPN_SERVICE_H */
