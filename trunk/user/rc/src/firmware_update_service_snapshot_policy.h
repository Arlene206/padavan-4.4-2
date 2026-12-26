#ifndef FIRMWARE_UPDATE_SERVICE_SNAPSHOT_POLICY_H
#define FIRMWARE_UPDATE_SERVICE_SNAPSHOT_POLICY_H

#include <stddef.h>
#include <errno.h>
#include <process_inventory.h>

/*
 * A firmware-update abort must restore only background daemons that were
 * actually running before teardown. UNKNOWN is not ABSENT and invalidates the
 * entire snapshot before any service is stopped.
 */
enum firmware_update_service_slot {
	FIRMWARE_UPDATE_SERVICE_NETWORKMAP = 0,
	FIRMWARE_UPDATE_SERVICE_TTYD,
	FIRMWARE_UPDATE_SERVICE_ALIDDNS,
	FIRMWARE_UPDATE_SERVICE_FRP,
	FIRMWARE_UPDATE_SERVICE_LLTD,
	FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET,
	FIRMWARE_UPDATE_SERVICE_RSTATS,
	FIRMWARE_UPDATE_SERVICE_INFOSVR,
	FIRMWARE_UPDATE_SERVICE_CROND,
	FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY,
	FIRMWARE_UPDATE_SERVICE_8021X_RT,
	FIRMWARE_UPDATE_SERVICE_8021X_WL,
	FIRMWARE_UPDATE_SERVICE_LANAUTH,
	FIRMWARE_UPDATE_SERVICE_EAPOL,
	FIRMWARE_UPDATE_SERVICE_IPTV,
	FIRMWARE_UPDATE_SERVICE_SCUTCLIENT,
	FIRMWARE_UPDATE_SERVICE_MENTOHUST,
	FIRMWARE_UPDATE_SERVICE_VLMCSD,
	FIRMWARE_UPDATE_SERVICE_IAPPD,
	FIRMWARE_UPDATE_SERVICE_IPERF3,
	FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
	FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
	FIRMWARE_UPDATE_SERVICE_SMARTDNS,
	FIRMWARE_UPDATE_SERVICE_ZEROTIER,
	FIRMWARE_UPDATE_SERVICE_WIREGUARD,
	FIRMWARE_UPDATE_SERVICE_ALDRIVER,
	FIRMWARE_UPDATE_SERVICE_SQM,
	FIRMWARE_UPDATE_SERVICE_DDNSTO,
	FIRMWARE_UPDATE_SERVICE_ADBYBY,
	FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
	FIRMWARE_UPDATE_SERVICE_UPNP,
	FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
	FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
	FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
	FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
	FIRMWARE_UPDATE_SERVICE_COUNT
};

#define FIRMWARE_UPDATE_SERVICE_ALL_MASK \
	((1ULL << FIRMWARE_UPDATE_SERVICE_COUNT) - 1ULL)

struct firmware_update_service_snapshot {
	unsigned long long observed_mask;
	unsigned long long running_mask;
};

static inline unsigned long long
firmware_update_service_slot_mask(enum firmware_update_service_slot slot)
{
	if (slot < FIRMWARE_UPDATE_SERVICE_NETWORKMAP ||
	    slot >= FIRMWARE_UPDATE_SERVICE_COUNT)
		return 0;
	return 1ULL << (unsigned int)slot;
}

static inline int
firmware_update_service_snapshot_record(
	struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot,
	enum process_presence presence)
{
	unsigned long long mask;

	if (!snapshot)
		return -1;
	mask = firmware_update_service_slot_mask(slot);
	if (!mask || (presence != PROCESS_PRESENCE_ABSENT &&
		      presence != PROCESS_PRESENCE_RUNNING)) {
		/* Any invalid observation poisons the transaction snapshot. */
		snapshot->observed_mask = 0;
		snapshot->running_mask = 0;
		return -1;
	}

	snapshot->observed_mask |= mask;
	if (presence == PROCESS_PRESENCE_RUNNING)
		snapshot->running_mask |= mask;
	else
		snapshot->running_mask &= ~mask;
	return 0;
}

static inline int
firmware_update_service_snapshot_complete(
	const struct firmware_update_service_snapshot *snapshot)
{
	return snapshot &&
	       snapshot->observed_mask == FIRMWARE_UPDATE_SERVICE_ALL_MASK;
}

static inline int
firmware_update_service_should_restore(
	const struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot)
{
	unsigned long long mask;

	if (!firmware_update_service_snapshot_complete(snapshot))
		return 0;
	mask = firmware_update_service_slot_mask(slot);
	return mask && (snapshot->running_mask & mask) != 0;
}


enum firmware_update_service_restore_action {
	FIRMWARE_UPDATE_RESTORE_SKIP = 0,
	FIRMWARE_UPDATE_RESTORE_START,
	FIRMWARE_UPDATE_RESTORE_UNKNOWN
};

/*
 * Re-evaluate the current process after an abort. A service which was not
 * originally running is never started; a still-running service is left
 * alone; UNKNOWN never authorizes another daemon launch.
 */
static inline enum firmware_update_service_restore_action
firmware_update_service_restore_action(
	const struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot,
	enum process_presence current_presence)
{
	if (!firmware_update_service_snapshot_complete(snapshot))
		return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
	if (!firmware_update_service_should_restore(snapshot, slot))
		return FIRMWARE_UPDATE_RESTORE_SKIP;
	if (current_presence == PROCESS_PRESENCE_RUNNING)
		return FIRMWARE_UPDATE_RESTORE_SKIP;
	if (current_presence == PROCESS_PRESENCE_ABSENT)
		return FIRMWARE_UPDATE_RESTORE_START;
	return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
}

/*
 * A rollback is complete only when the previously-running daemon is observed
 * again. A concurrent successful recovery wins over a launcher error; an
 * absent or unobservable daemon must never be reported as restored.
 */
static inline int
firmware_update_service_restore_postcondition_status(
	int start_status, enum process_presence presence, int scan_error)
{
	if (presence == PROCESS_PRESENCE_RUNNING)
		return 0;
	if (start_status != 0)
		return start_status;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	if (presence == PROCESS_PRESENCE_ABSENT)
		return EIO;
	return EIO;
}

/*
 * Some service slots represent a group, where RUNNING only proves that at
 * least one member survived. Do not let a partial group mask a failed
 * orchestration command; the launcher must succeed before group presence
 * can satisfy the rollback postcondition.
 */
static inline int
firmware_update_service_restore_group_postcondition_status(
	int start_status, enum process_presence presence, int scan_error)
{
	if (start_status != 0)
		return start_status;
	return firmware_update_service_restore_postcondition_status(
		0, presence, scan_error);
}

/*
 * USB printer workers are device-dependent: after rollback the user may have
 * unplugged the printer. Absence is acceptable only when device inspection
 * succeeds and the launch/stop operation itself did not fail.
 */
static inline int
firmware_update_usb_printer_restore_postcondition_status(
	int start_status, enum process_presence device_presence,
	enum process_presence daemon_presence, int scan_error)
{
	if (start_status != 0)
		return start_status;
	if (device_presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (device_presence == PROCESS_PRESENCE_UNKNOWN)
		return scan_error > 0 ? scan_error : EIO;
	if (device_presence != PROCESS_PRESENCE_RUNNING)
		return EIO;
	return firmware_update_service_restore_postcondition_status(
		0, daemon_presence, scan_error);
}

/* A service group is active when any member is running; UNKNOWN poisons it. */
static inline enum process_presence
firmware_update_service_group_snapshot_presence(
	const enum process_presence *members, size_t member_count)
{
	size_t i;
	int any_running = 0;

	if (!members || member_count == 0)
		return PROCESS_PRESENCE_UNKNOWN;
	for (i = 0; i < member_count; i++) {
		if (members[i] == PROCESS_PRESENCE_RUNNING)
			any_running = 1;
		else if (members[i] != PROCESS_PRESENCE_ABSENT)
			return PROCESS_PRESENCE_UNKNOWN;
	}
	return any_running ? PROCESS_PRESENCE_RUNNING : PROCESS_PRESENCE_ABSENT;
}


/*
 * stop_igmpproxy() removes the whole proxy group. Restart it only when the
 * snapshot says at least one member was live; rebuild a partial current
 * group as one transaction, while UNKNOWN refuses to trigger a restart.
 */
static inline enum firmware_update_service_restore_action
firmware_update_iptv_restore_action(
	const struct firmware_update_service_snapshot *snapshot,
	const enum process_presence *members, size_t member_count)
{
	size_t i;
	int all_running = 1;

	if (!firmware_update_service_snapshot_complete(snapshot))
		return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
	if (!firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_IPTV))
		return FIRMWARE_UPDATE_RESTORE_SKIP;
	if (!members || member_count == 0)
		return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
	for (i = 0; i < member_count; i++) {
		if (members[i] != PROCESS_PRESENCE_RUNNING &&
		    members[i] != PROCESS_PRESENCE_ABSENT)
			return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
		if (members[i] != PROCESS_PRESENCE_RUNNING)
			all_running = 0;
	}
	return all_running ? FIRMWARE_UPDATE_RESTORE_SKIP :
		FIRMWARE_UPDATE_RESTORE_START;
}

/* Both daemons must agree before the pair can be snapshotted as stable. */
static inline enum process_presence
firmware_update_eapol_snapshot_presence(
	enum process_presence supplicant_presence,
	enum process_presence cli_presence)
{
	if (supplicant_presence == PROCESS_PRESENCE_ABSENT &&
	    cli_presence == PROCESS_PRESENCE_ABSENT)
		return PROCESS_PRESENCE_ABSENT;
	if (supplicant_presence == PROCESS_PRESENCE_RUNNING &&
	    cli_presence == PROCESS_PRESENCE_RUNNING)
		return PROCESS_PRESENCE_RUNNING;
	return PROCESS_PRESENCE_UNKNOWN;
}

/* A mixed live pair can be safely rebuilt through start_auth_eapol(). */
static inline enum firmware_update_service_restore_action
firmware_update_eapol_restore_action(
	const struct firmware_update_service_snapshot *snapshot,
	enum process_presence supplicant_presence,
	enum process_presence cli_presence)
{
	if (!firmware_update_service_snapshot_complete(snapshot))
		return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
	if (!firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL))
		return FIRMWARE_UPDATE_RESTORE_SKIP;
	if ((supplicant_presence != PROCESS_PRESENCE_ABSENT &&
	     supplicant_presence != PROCESS_PRESENCE_RUNNING) ||
	    (cli_presence != PROCESS_PRESENCE_ABSENT &&
	     cli_presence != PROCESS_PRESENCE_RUNNING))
		return FIRMWARE_UPDATE_RESTORE_UNKNOWN;
	if (supplicant_presence == PROCESS_PRESENCE_RUNNING &&
	    cli_presence == PROCESS_PRESENCE_RUNNING)
		return FIRMWARE_UPDATE_RESTORE_SKIP;
	return FIRMWARE_UPDATE_RESTORE_START;
}

/* Undo the background-daemon stop order in reverse dependency order. */
static inline size_t
firmware_update_service_restore_order(
	const struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot *order, size_t capacity)
{
	static const enum firmware_update_service_slot reverse_order[] = {
		/* Reverse the checked PPPoE relay and 802.1X teardown sequence. */
		FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY,
		FIRMWARE_UPDATE_SERVICE_8021X_RT,
		FIRMWARE_UPDATE_SERVICE_8021X_WL,
		FIRMWARE_UPDATE_SERVICE_LANAUTH,
		FIRMWARE_UPDATE_SERVICE_EAPOL,
		/* Reverse stop_services(): IPTV proxies are the last service group stopped. */
		FIRMWARE_UPDATE_SERVICE_IPTV,
		FIRMWARE_UPDATE_SERVICE_CROND,
		FIRMWARE_UPDATE_SERVICE_INFOSVR,
		FIRMWARE_UPDATE_SERVICE_RSTATS,
		FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET,
		FIRMWARE_UPDATE_SERVICE_LLTD,
		FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		/* FRP is stopped after TTYD and must be restored before it. */
		FIRMWARE_UPDATE_SERVICE_FRP,
		FIRMWARE_UPDATE_SERVICE_TTYD,
		/* AliDDNS is stopped after SmartDNS and before TTYD. */
		FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		/* Reverse optional-app stop order: iperf3, vlmcsd, MentoHUST, SCUT. */
		/* stop_services() stops DNS Forwarder before AdGuardHome. */
		/* SmartDNS is stopped after ZeroTier and before AliDDNS. */
		FIRMWARE_UPDATE_SERVICE_SMARTDNS,
		/* ZeroTier is stopped after WireGuard; restore it before AliyunDrive. */
		FIRMWARE_UPDATE_SERVICE_ZEROTIER,
		/* WireGuard is stopped after AliyunDrive and before ZeroTier. */
		FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		/* AliyunDrive is stopped after WireGuard and before SQM. */
		FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		/* stop_services() stops DDNSTO, SQM, then AliyunDrive. */
		FIRMWARE_UPDATE_SERVICE_SQM,
		FIRMWARE_UPDATE_SERVICE_DDNSTO,
		/* Adbyby and Shadowsocks are stopped before AdGuardHome. */
		FIRMWARE_UPDATE_SERVICE_ADBYBY,
		/* stop_services() stops the optional tunnel after the main proxy. */
		FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
		FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
		FIRMWARE_UPDATE_SERVICE_IPERF3,
		FIRMWARE_UPDATE_SERVICE_VLMCSD,
		/* Ralink IAPP is stopped between vlmcsd and MentoHUST. */
		FIRMWARE_UPDATE_SERVICE_IAPPD,
		FIRMWARE_UPDATE_SERVICE_MENTOHUST,
		FIRMWARE_UPDATE_SERVICE_SCUTCLIENT,
		/* Printer spoolers are stopped first inside stop_services(0). */
		FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
		/* UPnP is stopped before stop_services(0); VPN endpoints are stopped first. */
		FIRMWARE_UPDATE_SERVICE_UPNP,
		/* Reverse the VPN teardown: restore server transport before client tunnel. */
		FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		FIRMWARE_UPDATE_SERVICE_VPN_CLIENT
	};
	size_t i, count = 0;

	if (!firmware_update_service_snapshot_complete(snapshot) || !order ||
	    capacity < FIRMWARE_UPDATE_SERVICE_COUNT)
		return 0;

	for (i = 0; i < sizeof(reverse_order) / sizeof(reverse_order[0]); i++) {
		if (firmware_update_service_should_restore(snapshot,
							   reverse_order[i]))
			order[count++] = reverse_order[i];
	}
	return count;
}

#endif /* FIRMWARE_UPDATE_SERVICE_SNAPSHOT_POLICY_H */
