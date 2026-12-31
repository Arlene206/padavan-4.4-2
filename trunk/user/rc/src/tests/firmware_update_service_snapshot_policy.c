#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "firmware_update_service_snapshot_policy.h"
#include "firmware_update_vpn_service.h"
#include "service_start_status.h"

static void
record_all_absent(struct firmware_update_service_snapshot *snapshot)
{
	memset(snapshot, 0, sizeof(*snapshot));
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_TTYD,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_LLTD,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_RSTATS,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_INFOSVR,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_8021X_RT,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_8021X_WL,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_LANAUTH,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_IPTV,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SCUTCLIENT,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_MENTOHUST,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_VLMCSD,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_IPERF3,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SMARTDNS,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ZEROTIER,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ADBYBY,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_UPNP,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_ABSENT) == 0);
	assert(firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_ABSENT) == 0);
}

static void
test_only_previously_running_services_are_restored(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_RSTATS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_UPNP,
		PROCESS_PRESENCE_RUNNING) == 0);

	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP));
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_LLTD));
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_INFOSVR));

	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 5);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_CROND);
	assert(order[1] == FIRMWARE_UPDATE_SERVICE_RSTATS);
	assert(order[2] == FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET);
	assert(order[3] == FIRMWARE_UPDATE_SERVICE_NETWORKMAP);
	assert(order[4] == FIRMWARE_UPDATE_SERVICE_UPNP);
}



static void
test_wan_authentication_restore_reverse_teardown_order(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_8021X_RT,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_8021X_WL,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_LANAUTH,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL,
		PROCESS_PRESENCE_RUNNING) == 0);

	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 5);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY);
	assert(order[1] == FIRMWARE_UPDATE_SERVICE_8021X_RT);
	assert(order[2] == FIRMWARE_UPDATE_SERVICE_8021X_WL);
	assert(order[3] == FIRMWARE_UPDATE_SERVICE_LANAUTH);
	assert(order[4] == FIRMWARE_UPDATE_SERVICE_EAPOL);
}

static void
test_optional_apps_restore_in_reverse_teardown_order(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SCUTCLIENT,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VLMCSD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_MENTOHUST,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IPERF3,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SMARTDNS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ZEROTIER,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ADBYBY,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_TTYD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
		PROCESS_PRESENCE_RUNNING) == 0);

	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 20);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_FRP);
	assert(order[1] == FIRMWARE_UPDATE_SERVICE_TTYD);
	assert(order[2] == FIRMWARE_UPDATE_SERVICE_ALIDDNS);
	assert(order[3] == FIRMWARE_UPDATE_SERVICE_SMARTDNS);
	assert(order[4] == FIRMWARE_UPDATE_SERVICE_ZEROTIER);
	assert(order[5] == FIRMWARE_UPDATE_SERVICE_WIREGUARD);
	assert(order[6] == FIRMWARE_UPDATE_SERVICE_ALDRIVER);
	assert(order[7] == FIRMWARE_UPDATE_SERVICE_SQM);
	assert(order[8] == FIRMWARE_UPDATE_SERVICE_DDNSTO);
	assert(order[9] == FIRMWARE_UPDATE_SERVICE_ADBYBY);
	assert(order[10] == FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL);
	assert(order[11] == FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS);
	assert(order[12] == FIRMWARE_UPDATE_SERVICE_ADGUARDHOME);
	assert(order[13] == FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER);
	assert(order[14] == FIRMWARE_UPDATE_SERVICE_IPERF3);
	assert(order[15] == FIRMWARE_UPDATE_SERVICE_VLMCSD);
	assert(order[16] == FIRMWARE_UPDATE_SERVICE_IAPPD);
	assert(order[17] == FIRMWARE_UPDATE_SERVICE_MENTOHUST);
	assert(order[18] == FIRMWARE_UPDATE_SERVICE_SCUTCLIENT);
	assert(order[19] == FIRMWARE_UPDATE_SERVICE_USB_PRINTER);
}



static void
test_frp_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_FRP,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_wireguard_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_iappd_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_iptv_restore_rebuilds_only_an_originally_active_proxy_group(void)
{
	struct firmware_update_service_snapshot snapshot;
	const enum process_presence complete[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence partial[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence absent[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT
	};
	const enum process_presence unknown[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING
	};

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_IPTV,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_iptv_restore_action(
		&snapshot, complete, sizeof(complete) / sizeof(complete[0])) ==
		FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_iptv_restore_action(
		&snapshot, partial, sizeof(partial) / sizeof(partial[0])) ==
		FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_iptv_restore_action(
		&snapshot, unknown, sizeof(unknown) / sizeof(unknown[0])) ==
		FIRMWARE_UPDATE_RESTORE_UNKNOWN);
	assert(firmware_update_iptv_restore_action(
		&snapshot, NULL, 4) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);
	assert(firmware_update_iptv_restore_action(
		&snapshot, absent, 0) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(firmware_update_iptv_restore_action(
		&snapshot, unknown, sizeof(unknown) / sizeof(unknown[0])) ==
		FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_ddnsto_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}


static void
test_sqm_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SQM,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_aliddns_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_aldriver_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}


static void
test_shadowsocks_restore_requires_original_activity_and_confirmed_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}




static void
test_eapol_snapshot_requires_both_daemons_to_agree(void)
{
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT) == PROCESS_PRESENCE_ABSENT);
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING) == PROCESS_PRESENCE_RUNNING);
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT) == PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING) == PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_ABSENT) == PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_eapol_snapshot_presence(
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN) == PROCESS_PRESENCE_UNKNOWN);
}

static void
test_eapol_restore_rebuilds_only_an_originally_active_pair(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	record_all_absent(&snapshot);
	assert(firmware_update_eapol_restore_action(
		&snapshot, PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_SKIP);
}


static void
test_service_group_snapshot_reports_any_running_member(void)
{
	const enum process_presence none[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_ABSENT
	};
	const enum process_presence active[] = {
		PROCESS_PRESENCE_ABSENT,
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT
	};
	const enum process_presence uncertain[] = {
		PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_UNKNOWN
	};
	const enum process_presence invalid[] = {
		PROCESS_PRESENCE_ABSENT,
		(enum process_presence)99
	};

	assert(firmware_update_service_group_snapshot_presence(
		none, sizeof(none) / sizeof(none[0])) == PROCESS_PRESENCE_ABSENT);
	assert(firmware_update_service_group_snapshot_presence(
		active, sizeof(active) / sizeof(active[0])) == PROCESS_PRESENCE_RUNNING);
	assert(firmware_update_service_group_snapshot_presence(
		uncertain, sizeof(uncertain) / sizeof(uncertain[0])) == PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_service_group_snapshot_presence(NULL, 1) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_service_group_snapshot_presence(none, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_service_group_snapshot_presence(
		invalid, sizeof(invalid) / sizeof(invalid[0])) == PROCESS_PRESENCE_UNKNOWN);
}

static void
test_unknown_optional_app_observation_poisons_snapshot(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SCUTCLIENT,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_MENTOHUST,
		PROCESS_PRESENCE_UNKNOWN) != 0);
	assert(!firmware_update_service_snapshot_complete(&snapshot));
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SCUTCLIENT));
	assert(firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT) == 0);
}

static void
test_repeated_upnp_observations_use_latest_state(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_UPNP,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_UPNP,
		PROCESS_PRESENCE_ABSENT) == 0);
	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 0);

	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_UPNP,
		PROCESS_PRESENCE_RUNNING) == 0);
	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 1);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_UPNP);
}


static void
test_restore_action_requires_original_running_and_current_absence(void)
{
	struct firmware_update_service_snapshot snapshot;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);

	memset(&snapshot, 0, sizeof(snapshot));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);
}

static void
test_unknown_state_invalidates_the_complete_snapshot(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	/* A later UNKNOWN observation must poison even a formerly complete snapshot. */
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP,
		PROCESS_PRESENCE_UNKNOWN) != 0);
	assert(!firmware_update_service_snapshot_complete(&snapshot));
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_NETWORKMAP));
	assert(firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT) == 0);
}

static void
test_partial_snapshot_cannot_authorize_restore(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];

	memset(&snapshot, 0, sizeof(snapshot));
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(!firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT) == 0);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];

	memset(&snapshot, 0, sizeof(snapshot));
	assert(firmware_update_service_snapshot_record(
		&snapshot, (enum firmware_update_service_slot)-1,
		PROCESS_PRESENCE_RUNNING) != 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_COUNT,
		PROCESS_PRESENCE_ABSENT) != 0);
	assert(firmware_update_service_snapshot_record(
		NULL, FIRMWARE_UPDATE_SERVICE_CROND,
		PROCESS_PRESENCE_RUNNING) != 0);
	assert(firmware_update_service_restore_order(
		&snapshot, NULL, FIRMWARE_UPDATE_SERVICE_COUNT) == 0);
	assert(firmware_update_service_restore_order(
		&snapshot, order, 1) == 0);
}

static void
test_vpn_restore_requires_original_running_and_confirmed_current_absence(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));

	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 2);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_VPN_SERVER);
	assert(order[1] == FIRMWARE_UPDATE_SERVICE_VPN_CLIENT);

	record_all_absent(&snapshot);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_SKIP);
}

static void
test_vpn_l2tp_snapshot_ignores_unrelated_shared_xl2tpd(void)
{
	/* VPNC is not running merely because WAN/server keeps xl2tpd alive. */
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 0, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_ABSENT);
	assert(firmware_update_vpn_client_l2tp_presence(
		0, 1, 0, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_ABSENT);

	/* An ownership marker without a confirmed up callback is ambiguous. */
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 1, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 1, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_RUNNING);
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 0, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
	/* A stale PPP state on a non-L2TP profile must not affect its snapshot. */
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 0, 0, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 1, 0, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 1, 1, 1, PROCESS_PRESENCE_UNKNOWN) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_client_l2tp_presence(
		1, 0, 1, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_client_l2tp_presence(
		2, 1, 1, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);

	/* l2tp_srv_t owns the server endpoint, not the shared daemon. */
	assert(firmware_update_vpn_server_l2tp_presence(
		1, 1, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_ABSENT);
	assert(firmware_update_vpn_server_l2tp_presence(
		0, 1, 0, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_ABSENT);
	assert(firmware_update_vpn_server_l2tp_presence(
		1, 1, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_RUNNING);
	assert(firmware_update_vpn_server_l2tp_presence(
		1, 1, 1, PROCESS_PRESENCE_ABSENT) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_server_l2tp_presence(
		1, 1, 1, PROCESS_PRESENCE_UNKNOWN) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_server_l2tp_presence(
		0, 1, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
	assert(firmware_update_vpn_server_l2tp_presence(
		1, 0, 1, PROCESS_PRESENCE_RUNNING) ==
		PROCESS_PRESENCE_UNKNOWN);
}

static void
test_restore_postcondition_requires_confirmed_running_state(void)
{
	assert(firmware_update_service_restore_postcondition_status(
		0, PROCESS_PRESENCE_RUNNING, 0) == 0);

	/* A concurrent recovery may make the process live despite start failure. */
	assert(firmware_update_service_restore_postcondition_status(
		EIO, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(firmware_update_service_restore_postcondition_status(
		-1, PROCESS_PRESENCE_RUNNING, 0) == 0);

	/* A zero launcher result must not hide a daemon that never appeared. */
	assert(firmware_update_service_restore_postcondition_status(
		0, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(firmware_update_service_restore_postcondition_status(
		EBUSY, PROCESS_PRESENCE_ABSENT, 0) == EBUSY);
	assert(firmware_update_service_restore_postcondition_status(
		-1, PROCESS_PRESENCE_ABSENT, 0) == -1);

	/* Unknown inventory is an error even when the launcher reports success. */
	assert(firmware_update_service_restore_postcondition_status(
		0, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(firmware_update_service_restore_postcondition_status(
		0, PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(firmware_update_service_restore_postcondition_status(
		EBUSY, PROCESS_PRESENCE_UNKNOWN, ENOENT) == EBUSY);
	assert(firmware_update_service_restore_postcondition_status(
		0, (enum process_presence)99, 0) == EIO);
}

static void
test_firmware_update_shell_wait_status_is_normalized(void)
{
	const int child_wait_statuses[] = { 256, 32512, 9 };
	int normalized_status;
	int i;

	/* exit(1), exit(127), and signal termination are wait statuses, not errno. */
	for (i = 0; i < (int)(sizeof(child_wait_statuses) /
				 sizeof(child_wait_statuses[0])); i++) {
		normalized_status = rc_service_system_command_status(
			child_wait_statuses[i], 0);
		assert(normalized_status == EIO);
		assert(firmware_update_service_restore_postcondition_status(
			normalized_status, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	}

	/* system() execution/wait failure retains its actual errno. */
	normalized_status = rc_service_system_command_status(-1, ENOENT);
	assert(normalized_status == ENOENT);
	assert(firmware_update_service_restore_postcondition_status(
		normalized_status, PROCESS_PRESENCE_ABSENT, 0) == ENOENT);
}

static void
test_usb_printer_restore_postcondition_handles_device_removal(void)
{
	/* A detached printer needs no daemon, but a failed stop remains visible. */
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		EBUSY, PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT, 0) == EBUSY);

	/* When a printer is present, at least one managed spooler must be live. */
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		EBUSY, PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING, 0) == EBUSY);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);

	/* Failed device inspection must not be interpreted as no attached printer. */
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT, ENODEV) == ENODEV);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, (enum process_presence)99, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(firmware_update_usb_printer_restore_postcondition_status(
		0, (enum process_presence)99, PROCESS_PRESENCE_RUNNING, 0) == EIO);
}

static void
test_group_restore_postcondition_preserves_launcher_failure(void)
{
	assert(firmware_update_service_restore_group_postcondition_status(
		0, PROCESS_PRESENCE_RUNNING, 0) == 0);
	/* A partially-live group must not conceal a failed orchestration step. */
	assert(firmware_update_service_restore_group_postcondition_status(
		EBUSY, PROCESS_PRESENCE_RUNNING, 0) == EBUSY);
	assert(firmware_update_service_restore_group_postcondition_status(
		-1, PROCESS_PRESENCE_RUNNING, 0) == -1);
	assert(firmware_update_service_restore_group_postcondition_status(
		0, PROCESS_PRESENCE_ABSENT, 0) == EIO);
	assert(firmware_update_service_restore_group_postcondition_status(
		0, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(firmware_update_service_restore_group_postcondition_status(
		EBUSY, PROCESS_PRESENCE_UNKNOWN, EIO) == EBUSY);
	assert(firmware_update_service_restore_group_postcondition_status(
		0, (enum process_presence)99, 0) == EIO);
}

static void
test_ss_tunnel_restore_requires_original_activity(void)
{
	struct firmware_update_service_snapshot snapshot;
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	size_t count;

	record_all_absent(&snapshot);
	assert(firmware_update_service_snapshot_record(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_RUNNING) == 0);
	assert(firmware_update_service_snapshot_complete(&snapshot));
	assert(firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL));
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_ABSENT) == FIRMWARE_UPDATE_RESTORE_START);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_RUNNING) == FIRMWARE_UPDATE_RESTORE_SKIP);
	assert(firmware_update_service_restore_action(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
		PROCESS_PRESENCE_UNKNOWN) == FIRMWARE_UPDATE_RESTORE_UNKNOWN);

	count = firmware_update_service_restore_order(
		&snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	assert(count == 1);
	assert(order[0] == FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL);

	record_all_absent(&snapshot);
	assert(!firmware_update_service_should_restore(
		&snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL));
}

int
main(void)
{
	test_only_previously_running_services_are_restored();
	test_restore_postcondition_requires_confirmed_running_state();
	test_firmware_update_shell_wait_status_is_normalized();
	test_group_restore_postcondition_preserves_launcher_failure();
	test_usb_printer_restore_postcondition_handles_device_removal();
	test_vpn_l2tp_snapshot_ignores_unrelated_shared_xl2tpd();
	test_vpn_restore_requires_original_running_and_confirmed_current_absence();
	test_optional_apps_restore_in_reverse_teardown_order();
	test_frp_restore_requires_original_activity_and_confirmed_absence();
	test_iappd_restore_requires_original_activity_and_confirmed_absence();
	test_wireguard_restore_requires_original_activity_and_confirmed_absence();
	test_ddnsto_restore_requires_original_activity_and_confirmed_absence();
	test_aliddns_restore_requires_original_activity_and_confirmed_absence();
	test_sqm_restore_requires_original_activity_and_confirmed_absence();
	test_aldriver_restore_requires_original_activity_and_confirmed_absence();
	test_shadowsocks_restore_requires_original_activity_and_confirmed_absence();
	test_ss_tunnel_restore_requires_original_activity();
	test_eapol_snapshot_requires_both_daemons_to_agree();
	test_iptv_restore_rebuilds_only_an_originally_active_proxy_group();
	test_eapol_restore_rebuilds_only_an_originally_active_pair();
	test_service_group_snapshot_reports_any_running_member();
	test_unknown_optional_app_observation_poisons_snapshot();
	test_repeated_upnp_observations_use_latest_state();
	test_wan_authentication_restore_reverse_teardown_order();
	test_restore_action_requires_original_running_and_current_absence();
	test_unknown_state_invalidates_the_complete_snapshot();
	test_partial_snapshot_cannot_authorize_restore();
	test_invalid_arguments_fail_closed();
	puts("Firmware-update background service snapshot and selective rollback: PASS");
	return 0;
}
