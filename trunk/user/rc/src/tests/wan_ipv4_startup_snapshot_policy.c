#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "wan_ipv4_startup_snapshot_policy.h"

#ifdef USE_USB_SUPPORT
#define STARTUP_MODEM_READS 1
#else
#define STARTUP_MODEM_READS 0
#endif

struct fake_nvram {
	int active, begin_calls, end_calls, read_calls, fail_read_at;
	int read_errno, begin_errno, end_errno;
	const char *route_mode, *proto, *ifname, *mtu, *pppoe_manual_mode, *pppoe_idle_time, *auth_mode;
	const char *dhcp_client, *transport_ifname;
#ifdef USE_USB_SUPPORT
	const char *modem_dev, *modem_type;
#endif
	char names[8][64];
};

static int fake_begin(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	++fake->begin_calls;
	if (fake->begin_errno) {
		errno = fake->begin_errno;
		return -1;
	}
	if (fake->active) {
		errno = EBUSY;
		return -1;
	}
	fake->active = 1;
	return 0;
}

static int fake_get(void *opaque, const char *name, char **value)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	const char *stored = NULL;
	int index = fake->read_calls++;
	assert(fake->active);
	assert(index < 8);
	snprintf(fake->names[index], sizeof(fake->names[index]), "%s", name);
	if (index == fake->fail_read_at) {
		errno = fake->read_errno ? fake->read_errno : EIO;
		return -1;
	}
	if (strcmp(name, "wan_route_x") == 0)
		stored = fake->route_mode;
	else if (strcmp(name, "wan0_proto") == 0)
		stored = fake->proto;
	else if (strcmp(name, "x_DHCPClient") == 0)
		stored = fake->dhcp_client;
	else if (strcmp(name, "wan0_ifname_t") == 0)
		stored = fake->transport_ifname;
	else if (strcmp(name, "wan0_ifname") == 0)
		stored = fake->ifname;
	else if (strcmp(name, "wan0_mtu") == 0)
		stored = fake->mtu;
	else if (strcmp(name, "wan0_pppoe_man") == 0)
		stored = fake->pppoe_manual_mode;
	else if (strcmp(name, "wan0_pppoe_idletime") == 0)
		stored = fake->pppoe_idle_time;
	else if (strcmp(name, "wan0_auth_mode") == 0)
		stored = fake->auth_mode;
#ifdef USE_USB_SUPPORT
	else if (strcmp(name, "wan0_modem_dev") == 0)
		stored = fake->modem_dev;
	else if (strcmp(name, "modem_type") == 0)
		stored = fake->modem_type;
#endif
	else
		return 2;
	if (!stored) {
		*value = NULL;
		return 0;
	}
	*value = (char *)stored;
	return 1;
}

static int fake_end(void *opaque)
{
	struct fake_nvram *fake = (struct fake_nvram *)opaque;
	++fake->end_calls;
	assert(fake->active);
	fake->active = 0;
	if (fake->end_errno) {
		errno = fake->end_errno;
		return -1;
	}
	return 0;
}

static void init_fake(struct fake_nvram *fake)
{
	memset(fake, 0, sizeof(*fake));
	fake->fail_read_at = -1;
	fake->route_mode = "IP_Routed";
	fake->proto = "pppoe";
	fake->ifname = "eth2";
	fake->dhcp_client = "1";
	fake->transport_ifname = "eth2";
	fake->mtu = "1492";
	fake->pppoe_manual_mode = "1";
	fake->pppoe_idle_time = "35";
	fake->auth_mode = "0";
#ifdef USE_USB_SUPPORT
	fake->modem_dev = "0";
	fake->modem_type = "3";
#endif
}

static int read_snapshot(struct fake_nvram *fake,
			 struct wan_ipv4_startup_snapshot *snapshot)
{
	return wan_ipv4_startup_snapshot_read_with(
		0, fake_begin, fake_get, fake_end, fake, snapshot);
}

static int read_manual_disconnect_snapshot(
	struct fake_nvram *fake,
	struct wan_manual_disconnect_snapshot *snapshot)
{
	return wan_manual_disconnect_snapshot_read_with(
		0, fake_begin, fake_get, fake_end, fake,
		10, 11, 12, 13, 14, snapshot);
}

static void test_manual_disconnect_modem_transport_uses_one_transaction(void)
{
	struct fake_nvram fake;
	struct wan_manual_disconnect_snapshot snapshot;
	init_fake(&fake);
#ifdef USE_USB_SUPPORT
	fake.modem_dev = "2";
	fake.modem_type = "3";
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 3);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(strcmp(fake.names[1], "wan0_modem_dev") == 0);
	assert(strcmp(fake.names[2], "modem_type") == 0);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.modem_devnum == 2 && snapshot.modem_type == 3);
	assert(snapshot.wan_proto == 0);
#else
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(snapshot.wan_proto == 10);
#endif
}

static void test_manual_disconnect_wired_protocol_uses_one_transaction(void)
{
	struct fake_nvram fake;
	struct wan_manual_disconnect_snapshot snapshot;
	init_fake(&fake);
#ifdef USE_USB_SUPPORT
	fake.modem_dev = "0";
#endif
	fake.proto = "pptp";
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
#ifdef USE_USB_SUPPORT
	assert(fake.read_calls == 3);
	assert(strcmp(fake.names[1], "wan0_modem_dev") == 0);
	assert(strcmp(fake.names[2], "wan0_proto") == 0);
#else
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
#endif
	assert(snapshot.modem_devnum == 0);
	assert(snapshot.wan_proto == 11);
}

static void test_manual_disconnect_ap_mode_skips_selectors(void)
{
	struct fake_nvram fake;
	struct wan_manual_disconnect_snapshot snapshot;
	init_fake(&fake);
	fake.route_mode = "IP_Bridged";
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 1);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(snapshot.is_ap_mode == 1);
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
	assert(snapshot.wan_proto == 0);
}

static void test_manual_disconnect_snapshot_read_failure_closes_and_discards(void)
{
	struct fake_nvram fake;
	struct wan_manual_disconnect_snapshot snapshot;
	init_fake(&fake);
#ifdef USE_USB_SUPPORT
	fake.modem_dev = "2";
	fake.fail_read_at = 2;
#else
	fake.fail_read_at = 1;
#endif
	fake.read_errno = EACCES;
	fake.end_errno = ENOSPC;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
	assert(snapshot.wan_proto == 0);
}

static void test_manual_disconnect_snapshot_close_failure_discards(void)
{
	struct fake_nvram fake;
	struct wan_manual_disconnect_snapshot snapshot;
	init_fake(&fake);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_manual_disconnect_snapshot(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
	assert(snapshot.wan_proto == 0);
}


static int read_ether_link_restore_snapshot(
	struct fake_nvram *fake,
	struct wan_ether_link_restore_snapshot *snapshot)
{
	return wan_ether_link_restore_snapshot_read_with(
		0, fake_begin, fake_get, fake_end, fake,
		10, 11, 12, 13, 14, snapshot);
}

static void test_link_restore_dhcp_snapshot_uses_one_transaction(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 3);
	assert(strcmp(fake.names[0], "wan0_proto") == 0);
	assert(strcmp(fake.names[1], "x_DHCPClient") == 0);
	assert(strcmp(fake.names[2], "wan0_ifname_t") == 0);
	assert(snapshot.wan_proto == 13 && snapshot.manual_dhcp_disabled == 0);
	assert(strcmp(snapshot.transport_ifname, "eth2") == 0);
}

static void test_link_restore_manual_dhcp_disabled_skips_interface(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.dhcp_client = "0";
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 2);
	assert(strcmp(fake.names[0], "wan0_proto") == 0);
	assert(strcmp(fake.names[1], "x_DHCPClient") == 0);
	assert(snapshot.wan_proto == 13 && snapshot.manual_dhcp_disabled == 1);
	assert(snapshot.transport_ifname[0] == '\0');
}


static void test_link_restore_missing_manual_selector_preserves_default(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.dhcp_client = NULL;
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 3);
	assert(snapshot.manual_dhcp_disabled == 0);
	assert(strcmp(snapshot.transport_ifname, "eth2") == 0);
}

static void test_link_restore_static_protocol_skips_dhcp_selectors(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "static";
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 1);
	assert(strcmp(fake.names[0], "wan0_proto") == 0);
	assert(snapshot.wan_proto == 14 && snapshot.manual_dhcp_disabled == 0);
	assert(snapshot.transport_ifname[0] == '\0');
}

static void test_link_restore_selector_read_failure_closes_and_discards(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.fail_read_at = 1;
	fake.read_errno = EACCES;
	fake.end_errno = ENOSPC;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.wan_proto == 0 && snapshot.manual_dhcp_disabled == 0);
	assert(snapshot.transport_ifname[0] == '\0');
}

static void test_link_restore_snapshot_close_failure_discards(void)
{
	struct fake_nvram fake;
	struct wan_ether_link_restore_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_ether_link_restore_snapshot(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.wan_proto == 0 && snapshot.manual_dhcp_disabled == 0);
	assert(snapshot.transport_ifname[0] == '\0');
}

static void test_startup_tuple_uses_one_transaction(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 6 + STARTUP_MODEM_READS);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(strcmp(fake.names[2], "wan0_ifname") == 0);
	assert(strcmp(fake.names[3], "wan0_mtu") == 0);
	assert(strcmp(fake.names[4], "wan0_pppoe_man") == 0);
	assert(strcmp(fake.names[5], "wan0_pppoe_idletime") == 0);
#ifdef USE_USB_SUPPORT
	assert(strcmp(fake.names[6], "wan0_modem_dev") == 0);
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
#endif
	assert(snapshot.is_ap_mode == 0);
	assert(strcmp(snapshot.proto, "pppoe") == 0);
	assert(strcmp(snapshot.ifname, "eth2") == 0);
	assert(snapshot.mtu == 1492 && snapshot.pppoe_manual_mode == 1);
	assert(snapshot.pppoe_idle_time == 35);
}

static void test_empty_interface_skips_unused_mode_values(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.ifname = "";
	fake.mtu = NULL;
	fake.pppoe_manual_mode = NULL;
	fake.auth_mode = NULL;
	fake.fail_read_at = 3;
	fake.read_errno = EACCES;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.read_calls == 3);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(snapshot.ifname[0] == '\0');
	assert(snapshot.mtu == 0 && snapshot.pppoe_manual_mode == 0);
	assert(snapshot.pppoe_idle_time == 0 && snapshot.auth_mode == 0);
}

static void test_read_failure_closes_and_discards_partial_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.fail_read_at = 1;
	fake.read_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.mtu == 0 && snapshot.pppoe_manual_mode == 0);
}

static void test_ppp_mode_failure_closes_and_discards_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.fail_read_at = 4;
	fake.read_errno = EACCES;
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0');
}

static void test_close_failure_invalidates_complete_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.end_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.mtu == 0 && snapshot.pppoe_manual_mode == 0);
	assert(snapshot.pppoe_idle_time == 0 && snapshot.auth_mode == 0);
}

static void test_begin_failure_does_not_read_or_end(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.begin_errno = EBUSY;
	assert(read_snapshot(&fake, &snapshot) == EBUSY);
	assert(fake.read_calls == 0 && fake.end_calls == 0);
	assert(snapshot.proto[0] == '\0');
}

static void test_oversized_interface_invalidates_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.ifname = "abcdefghijklmnop";
	assert(read_snapshot(&fake, &snapshot) == ENAMETOOLONG);
	assert(fake.end_calls == 1);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
}

static void test_ipoe_auth_mode_uses_startup_transaction(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "static";
	fake.auth_mode = "7";
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 5 + STARTUP_MODEM_READS);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(strcmp(fake.names[1], "wan0_proto") == 0);
	assert(strcmp(fake.names[2], "wan0_ifname") == 0);
	assert(strcmp(fake.names[3], "wan0_mtu") == 0);
	assert(strcmp(fake.names[4], "wan0_auth_mode") == 0);
	assert(snapshot.auth_mode == 7);
}

static void test_ipoe_auth_mode_failure_invalidates_startup_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.fail_read_at = 4;
	fake.read_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.mtu == 0 && snapshot.pppoe_manual_mode == 0);
	assert(snapshot.auth_mode == 0);
}

static void test_pppoe_idle_time_failure_invalidates_startup_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.fail_read_at = 5;
	fake.read_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.mtu == 0 && snapshot.pppoe_manual_mode == 0);
	assert(snapshot.pppoe_idle_time == 0 && snapshot.auth_mode == 0);
}

static void test_missing_optional_mode_values_preserve_zero_default(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;

	/* Missing PPPoE demand time historically means on-demand is disabled. */
	init_fake(&fake);
	fake.pppoe_idle_time = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.read_calls == 6 + STARTUP_MODEM_READS);
	assert(snapshot.pppoe_manual_mode == 1);
	assert(snapshot.pppoe_idle_time == 0);

	/* Missing IPoE authentication selector retains the default mode zero. */
	init_fake(&fake);
	fake.proto = "dhcp";
	fake.auth_mode = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.read_calls == 5 + STARTUP_MODEM_READS);
	assert(snapshot.auth_mode == 0);
}

static void test_ap_mode_snapshot_skips_wan_only_values(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;

	init_fake(&fake);
	fake.route_mode = "IP_Bridged";
	fake.proto = NULL;
	fake.ifname = NULL;
	fake.mtu = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(snapshot.is_ap_mode == 1);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(fake.read_calls == 1);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
}

static void test_missing_route_selector_preserves_router_default(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;

	init_fake(&fake);
	fake.route_mode = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(snapshot.is_ap_mode == 0);
	assert(fake.read_calls == 6 + STARTUP_MODEM_READS);
	assert(strcmp(fake.names[0], "wan_route_x") == 0);
}

static void test_route_selector_read_failure_closes_and_clears(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;

	init_fake(&fake);
	fake.fail_read_at = 0;
	fake.read_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(snapshot.is_ap_mode == 0);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(fake.read_calls == 1);
}

#ifdef USE_USB_SUPPORT
static void test_usb_modem_identity_uses_startup_transaction(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.modem_dev = "2";
	fake.modem_type = "3";
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.begin_calls == 1 && fake.end_calls == 1 && !fake.active);
	assert(fake.read_calls == 8);
	assert(strcmp(fake.names[6], "wan0_modem_dev") == 0);
	assert(strcmp(fake.names[7], "modem_type") == 0);
	assert(snapshot.modem_devnum == 2 && snapshot.modem_type == 3);
}

static void test_wired_startup_skips_unused_modem_type(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.modem_dev = "0";
	fake.modem_type = "3";
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.read_calls == 7);
	assert(strcmp(fake.names[6], "wan0_modem_dev") == 0);
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
}

static void test_modem_identity_read_failure_discards_startup_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.fail_read_at = 6;
	fake.read_errno = EACCES;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EACCES);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
}

static void test_modem_type_read_failure_discards_startup_tuple(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.modem_dev = "2";
	fake.fail_read_at = 7;
	fake.read_errno = EIO;
	memset(&snapshot, 0x5a, sizeof(snapshot));
	assert(read_snapshot(&fake, &snapshot) == EIO);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.proto[0] == '\0' && snapshot.ifname[0] == '\0');
	assert(snapshot.modem_devnum == 0 && snapshot.modem_type == 0);
}

static void test_modem_type_keeps_legacy_numeric_prefix(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.modem_dev = "2";
	fake.modem_type = "3legacy";
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(fake.end_calls == 1 && !fake.active);
	assert(snapshot.modem_devnum == 2 && snapshot.modem_type == 3);
}

static void test_missing_modem_type_defaults_to_zero(void)
{
	struct fake_nvram fake;
	struct wan_ipv4_startup_snapshot snapshot;
	init_fake(&fake);
	fake.modem_dev = "2";
	fake.modem_type = NULL;
	assert(read_snapshot(&fake, &snapshot) == 0);
	assert(snapshot.modem_devnum == 2 && snapshot.modem_type == 0);
}
#endif

static void test_protocol_parser_rejects_unknown_values(void)
{
	int protocol = -1;
	assert(wan_ipv4_startup_protocol_parse("pppoe", 10, 11, 12, 13, 14, &protocol) == 0);
	assert(protocol == 10);
	assert(wan_ipv4_startup_protocol_parse("pptp", 10, 11, 12, 13, 14, &protocol) == 0);
	assert(protocol == 11);
	assert(wan_ipv4_startup_protocol_parse("l2tp", 10, 11, 12, 13, 14, &protocol) == 0);
	assert(protocol == 12);
	assert(wan_ipv4_startup_protocol_parse("dhcp", 10, 11, 12, 13, 14, &protocol) == 0);
	assert(protocol == 13);
	assert(wan_ipv4_startup_protocol_parse("static", 10, 11, 12, 13, 14, &protocol) == 0);
	assert(protocol == 14);
	assert(wan_ipv4_startup_protocol_parse("DHCP", 10, 11, 12, 13, 14, &protocol) == EINVAL);
	assert(protocol == 0);
	assert(wan_ipv4_startup_protocol_parse(NULL, 10, 11, 12, 13, 14, &protocol) == EINVAL);
	assert(protocol == 0);
	assert(wan_ipv4_startup_protocol_parse("dhcp", 10, 11, 12, 13, 14, NULL) == EINVAL);
}

static void test_ap_mode_read_policy_and_snapshot_matching(void)
{
	int is_ap_mode = -1;

	assert(rc_ap_mode_read_status(1, 0, "IP_Bridged", &is_ap_mode) == 0);
	assert(is_ap_mode == 1);
	assert(rc_ap_mode_read_status(1, 0, "IP_Routed", &is_ap_mode) == 0);
	assert(is_ap_mode == 0);

	is_ap_mode = -1;
	assert(rc_ap_mode_read_status(0, 0, NULL, &is_ap_mode) == 0);
	assert(is_ap_mode == 0);

	is_ap_mode = 7;
	assert(rc_ap_mode_read_status(-1, EACCES, "IP_Routed", &is_ap_mode) == EACCES);
	assert(is_ap_mode == 7);
	assert(rc_ap_mode_read_status(0, 0, "IP_Routed", &is_ap_mode) == EIO);
	assert(rc_ap_mode_read_status(1, 0, NULL, &is_ap_mode) == EIO);
	assert(rc_ap_mode_read_status(2, 0, "IP_Routed", &is_ap_mode) == EIO);
	assert(rc_ap_mode_read_status(1, 0, "IP_Routed", NULL) == EINVAL);

	assert(rc_ap_mode_snapshot_matches(1, 1) == 0);
	assert(rc_ap_mode_snapshot_matches(0, 0) == 0);
	assert(rc_ap_mode_snapshot_matches(1, 0) == EAGAIN);
	assert(rc_ap_mode_snapshot_matches(0, 1) == EAGAIN);
}

static void init_expected_startup_identity(struct wan_ipv4_startup_snapshot *expected)
{
	memset(expected, 0, sizeof(*expected));
	expected->is_ap_mode = 0;
	snprintf(expected->proto, sizeof(expected->proto), "%s", "static");
	snprintf(expected->ifname, sizeof(expected->ifname), "%s", "eth2");
}

static void test_startup_identity_matches_same_generation(void)
{
	struct wan_ipv4_startup_snapshot expected;
	init_expected_startup_identity(&expected);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Routed", "static", "eth2") == 0);
}

static void test_startup_identity_rejects_changed_route_protocol_or_interface(void)
{
	struct wan_ipv4_startup_snapshot expected;
	init_expected_startup_identity(&expected);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Bridged", "static", "eth2") == EAGAIN);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Routed", "dhcp", "eth2") == EAGAIN);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Routed", "static", "eth3") == EAGAIN);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Routed", "", "eth2") == EAGAIN);
	assert(wan_ipv4_startup_identity_matches(
		&expected, "IP_Routed", "static", "") == EAGAIN);
}

static void test_startup_identity_rejects_invalid_arguments(void)
{
	struct wan_ipv4_startup_snapshot expected;
	init_expected_startup_identity(&expected);
	assert(wan_ipv4_startup_identity_matches(NULL, "IP_Routed", "static", "eth2") == EINVAL);
	assert(wan_ipv4_startup_identity_matches(&expected, NULL, "static", "eth2") == EINVAL);
	assert(wan_ipv4_startup_identity_matches(&expected, "", "static", "eth2") == EINVAL);
	assert(wan_ipv4_startup_identity_matches(&expected, "IP_Routed", NULL, "eth2") == EINVAL);
	assert(wan_ipv4_startup_identity_matches(&expected, "IP_Routed", "static", NULL) == EINVAL);
	expected.is_ap_mode = 2;
	assert(wan_ipv4_startup_identity_matches(&expected, "IP_Routed", "static", "eth2") == EINVAL);
	init_expected_startup_identity(&expected);
	expected.proto[0] = '\0';
	assert(wan_ipv4_startup_identity_matches(&expected, "IP_Routed", "static", "eth2") == EINVAL);
}

int main(void)
{
	test_startup_tuple_uses_one_transaction();
	test_empty_interface_skips_unused_mode_values();
	test_read_failure_closes_and_discards_partial_tuple();
	test_ppp_mode_failure_closes_and_discards_tuple();
	test_close_failure_invalidates_complete_tuple();
	test_begin_failure_does_not_read_or_end();
	test_oversized_interface_invalidates_tuple();
	test_ipoe_auth_mode_uses_startup_transaction();
	test_ipoe_auth_mode_failure_invalidates_startup_tuple();
	test_pppoe_idle_time_failure_invalidates_startup_tuple();
	test_missing_optional_mode_values_preserve_zero_default();
	test_ap_mode_snapshot_skips_wan_only_values();
	test_missing_route_selector_preserves_router_default();
	test_route_selector_read_failure_closes_and_clears();
#ifdef USE_USB_SUPPORT
	test_usb_modem_identity_uses_startup_transaction();
	test_wired_startup_skips_unused_modem_type();
	test_modem_identity_read_failure_discards_startup_tuple();
	test_modem_type_read_failure_discards_startup_tuple();
	test_modem_type_keeps_legacy_numeric_prefix();
	test_missing_modem_type_defaults_to_zero();
#endif
	test_ap_mode_read_policy_and_snapshot_matching();
	test_protocol_parser_rejects_unknown_values();
	test_startup_identity_matches_same_generation();
	test_startup_identity_rejects_changed_route_protocol_or_interface();
	test_startup_identity_rejects_invalid_arguments();
	test_manual_disconnect_modem_transport_uses_one_transaction();
	test_manual_disconnect_wired_protocol_uses_one_transaction();
	test_manual_disconnect_ap_mode_skips_selectors();
	test_manual_disconnect_snapshot_read_failure_closes_and_discards();
	test_manual_disconnect_snapshot_close_failure_discards();
	test_link_restore_dhcp_snapshot_uses_one_transaction();
	test_link_restore_manual_dhcp_disabled_skips_interface();
	test_link_restore_missing_manual_selector_preserves_default();
	test_link_restore_static_protocol_skips_dhcp_selectors();
	test_link_restore_selector_read_failure_closes_and_discards();
	test_link_restore_snapshot_close_failure_discards();
	puts("WAN IPv4 startup snapshot policy: PASS");
	return 0;
}
