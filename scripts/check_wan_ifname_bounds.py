#!/usr/bin/env python3
"""Check bounded WAN interface-name handling at every RC call site."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RC = ROOT / "trunk/user/rc/src"

policy = (RC / "wan_ifname_policy.h").read_text()
net_wan = (RC / "net_wan.c").read_text()
services = (RC / "services_ex.c").read_text()
firewall = (RC / "firewall_ex.c").read_text()
network = (RC / "net.c").read_text()
ppp = (RC / "net_ppp.c").read_text()
rc_header = (RC / "rc.h").read_text()

assert "wan_ifname_copy(char *destination, size_t destination_size" in policy
assert "length == destination_size" in policy
assert "c == '_' || c == '-' || c == '.'" in policy
# These are virtual /proc/sys/net/*/conf selectors, never WAN devices.
assert 'strcmp(source, "all") == 0' in policy
assert 'strcmp(source, "default") == 0' in policy
test_source = (RC / "tests/wan_ifname_policy.c").read_text()
assert '"all"' in test_source and '"default"' in test_source

wan_start_at = net_wan.index("\nstart_wan_internal(int *remote_service_status_out)\n{")
wan_start_end = net_wan.index("\nint\nstart_wan_with_remote_service_status", wan_start_at)
wan_start = net_wan[wan_start_at:wan_start_end]
wan_start_compact = " ".join(wan_start.split())
assert "char wan_ifname[16], wan_ifname_nvram[16];" in wan_start
assert "struct wan_ipv4_startup_snapshot startup_snapshot;" in wan_start
snapshot_read = wan_start_compact.index("wan_ipv4_startup_snapshot_read(0, &startup_snapshot)")
snapshot_copy = wan_start_compact.index("rc_wan_nvram_copy_text( startup_snapshot.ifname, wan_ifname_nvram, sizeof(wan_ifname_nvram))")
empty_interface = wan_start_compact.index("if (!wan_ifname_nvram[0])")
validated_ifname = wan_start_compact.index("wan_ifname_copy( wan_ifname, sizeof(wan_ifname), wan_ifname_nvram)")
first_ifup = wan_start_compact.index("ifconfig(wan_ifname, IFUP")
assert snapshot_read < snapshot_copy < empty_interface < validated_ifname < first_ifup
assert "wan_ifname_copy( wan_ifname, sizeof(wan_ifname), wan_ifname_nvram)" in wan_start_compact
assert "wan_start_status = rc_first_service_start_status( wan_start_status, ifname_status);" in wan_start_compact
assert "cannot read configured interface name" in wan_start
assert "invalid configured interface name" in wan_start
assert '"aborting WAN setup for unit %d: invalid configured interface name (status=%d)", unit, ifname_status)' in wan_start_compact
assert "if (!wan_ifname_nvram[0]) continue;" in wan_start_compact
assert wan_start.index('wan_ipv4_startup_snapshot_read(') < wan_start.index('rc_wan_nvram_copy_text(') < wan_start.index('if (!wan_ifname_nvram[0])') < wan_start.index('wan_ifname_copy(') < wan_start.index('ifconfig(wan_ifname, IFUP')
assert "get_man_ifname(unit)" not in wan_start

wan_start = net_wan.index("get_wan_ifname(char wan_ifname[16])")
wan_end = net_wan.index("\n}\n", wan_start)
wan_get = net_wan[wan_start:wan_end]
assert "wan_ifname_copy(wan_ifname, 16, selected_ifname)" in wan_get
assert "strcpy(wan_ifname" not in wan_get
wan_get_compact = " ".join(wan_get.split())
assert "wan_ifname_source_resolve(" in wan_get
assert "wan_nvram_transaction_begin_callback(&transaction)" in wan_get
assert "wan_nvram_transaction_end_callback(&transaction)" in wan_get
assert "get_wan_unit_value_copy_status(" not in wan_get
assert "get_usb_modem_wan_status(" not in wan_get
assert "get_wan_modem_is_ndis_status(" not in wan_get
assert "get_wan_unit_proto_checked_status(" not in wan_get
assert "strcpy(wan_ifname" not in wan_get
identity_begin = wan_get_compact.index("wan_nvram_transaction_begin_callback(&transaction)")
ifname_t_read = wan_get_compact.index('"wan0_ifname_t"')
modem_read = wan_get_compact.index("modem_key, modem_dev_text")
modem_type_read = wan_get_compact.index('"modem_type"')
proto_read = wan_get_compact.index('"wan0_proto"')
transaction_end = wan_get_compact.index("wan_nvram_transaction_end_callback(&transaction)")
selected_name_copy = wan_get_compact.index("wan_ifname_copy(wan_ifname, 16, selected_ifname)")
assert transaction_end < selected_name_copy
assert identity_begin < ifname_t_read < modem_read < modem_type_read < transaction_end
assert identity_begin < ifname_t_read < modem_read < proto_read < transaction_end
assert "if (status == 0 && is_usb_modem)" in wan_get
assert "else if (status == 0)" in wan_get
assert 'rc_wan_nvram_copy_value( wan_nvram_transaction_get_callback, &transaction, "wan0_ifname"' in wan_get_compact
assert "wan_ifname_copy(wan_ifname, 16, selected_ifname)" in wan_get_compact
assert "wan_ifname[0] = '\\0';" in wan_get
assert "errno = status;" in wan_get
assert "int get_wan_ifname(char wan_ifname[16]);" in rc_header

assert "ret = get_wan_ifname(wan_ifname);" in services
assert "miniupnpd start aborted: invalid WAN interface name" in services
assert "config.wan_ifname = wan_ifname;" in services
assert "interface_status = get_wan_ifname(wan_ifname);" in services
services_compact = " ".join(services.split())
assert "wan_ifname_copy(wan_ifname, sizeof(wan_ifname), management_ifname)" in services_compact
assert "strcpy(wan_ifname, get_man_ifname(0))" not in services
assert services.count("if (interface_status != 0)") >= 2

assert "status = get_wan_ifname(wan_if);" in firewall
assert "No safe WAN interface token; refusing firewall rebuild (status=%d)" in firewall
assert "if (status != 0)" in firewall

assert '#include "wan_ifname_policy.h"' in ppp
ppp_option_policy = (RC / "ppp_wan_option_policy.h").read_text()
ppp_start = ppp.index("launch_wan_pppd_locked(int unit, int wan_proto,")
ppp_launch = ppp[ppp_start:]
ppp_compact = " ".join(ppp_launch.split())
assert "char pppoe_ifname[16];" in ppp_launch
assert "pppoe_ifname_nvram" not in ppp_launch
snapshot_read = ppp_compact.index("ppp_wan_option_config_snapshot_read(")
ppp_validate = ppp_compact.index('saved_errno = wan_ifname_snapshot_status( 0, text_values.interface_name, pppoe_ifname, sizeof(pppoe_ifname));')
ppp_error = ppp_compact.index("if (saved_errno != 0)", ppp_validate)
ppp_generation = ppp_compact.index("ppp_wan_session_generation_change(")
ppp_options_open = ppp_compact.index("ppp_options_file_open(options)")
assert snapshot_read < ppp_validate < ppp_error < ppp_generation < ppp_options_open
assert "get_man_ifname(unit)" not in ppp_compact
assert 'fprintf(fp, "nic-%s\\n", pppoe_ifname);' in ppp_launch
assert 'fprintf(fp, "nic-%s\\n", get_man_ifname(unit));' not in ppp_launch
assert 'char interface_name[16];' in ppp_option_policy
text_start = ppp_option_policy.index("ppp_wan_option_text_values_read(")
text_end = ppp_option_policy.index("typedef int (*ppp_wan_option_transaction_fn)", text_start)
text_policy = ppp_option_policy[text_start:text_end]
pppoe_gate = text_policy.index("if (is_pppoe)")
ifname_read = text_policy.index('PPP_WAN_READ_TEXT("ifname", interface_name)')
assert pppoe_gate < ifname_read
assert "test_checked_snapshot_preserves_read_failures" in (RC / "tests/wan_ifname_policy.c").read_text()

assert '#include "wan_ifname_policy.h"' in network
relay_start = network.index("set_passthrough_pppoe(int is_on)")
relay_end = network.index("\n}\n", relay_start)
relay = network[relay_start:relay_end]
relay_compact = " ".join(relay.split())
assert "int interface_read_status;" in relay
assert "char relay_ifname[16], relay_ifname_nvram[16];" in relay
relay_read = relay_compact.index('interface_read_status = get_wan_unit_value_copy_status( 0, "ifname", relay_ifname_nvram, sizeof(relay_ifname_nvram));')
relay_validate = relay_compact.index('interface_status = pppoe_relay_interface_snapshot_status( interface_read_status, relay_ifname_nvram, relay_ifname, sizeof(relay_ifname));')
relay_error = relay_compact.index("if (interface_status != 0)", relay_validate)
relay_launch = relay_compact.index('eval("/usr/sbin/pppoe-relay"')
assert relay_read < relay_validate < relay_error < relay_launch
assert "get_man_ifname(0)" not in relay_compact
assert 'eval("/usr/sbin/pppoe-relay", "-C", IFNAME_BR, "-S", relay_ifname)' in relay_compact
assert 'eval("/usr/sbin/pppoe-relay", "-C", IFNAME_BR, "-S", get_man_ifname(0))' not in relay_compact

relay_policy = (RC / "pppoe_relay_policy.h").read_text()
relay_policy_compact = " ".join(relay_policy.split())
assert "return wan_ifname_snapshot_status(read_status, value, destination, destination_size);" in relay_policy_compact
snapshot_start = policy.index("wan_ifname_snapshot_status(")
snapshot_end = policy.index("\n}", snapshot_start)
snapshot = policy[snapshot_start:snapshot_end]
assert "read_status > 0 ? read_status : EIO" in snapshot
# WAN DHCP renewal and release must be bound to the same configured
# interface used by start_udhcpc_wan(), not just a PID-file path/name.
signal_start = net_wan.index("\nstatic int\nsignal_udhcpc_wan(")
signal_end = net_wan.index("\nint renew_udhcpc_wan(int unit)", signal_start)
signal_helper = net_wan[signal_start:signal_end]
signal_compact = "".join(signal_helper.split())
assert "wan_udhcpc_read_expected_ifname(unit,wan_ifname)" in signal_compact
assert "signal_services_with_pidfiles_argv2(" in signal_compact
assert 'pidfiles,"udhcpc",wan_ifname,signal_number' in signal_compact
assert 'signal_number!=SIGUSR1&&signal_number!=SIGUSR2' in signal_compact
assert "process_pidfile_signal(" not in signal_helper
renew_start = net_wan.index("\nint renew_udhcpc_wan(int unit)")
release_start = net_wan.index("\nint release_udhcpc_wan(int unit)", renew_start)
stop_start = net_wan.index("\nint stop_udhcpc_wan(int unit)", release_start)
renew_body = net_wan[renew_start:release_start]
release_body = net_wan[release_start:stop_start]
assert "signal_udhcpc_wan(unit,SIGUSR1)" in "".join(renew_body.split())
assert "signal_udhcpc_wan(unit,SIGUSR2)" in "".join(release_body.split())
assert "process_pidfile_signal(" not in renew_body + release_body

# A stale udhcpc process must not use get_wan_unit()'s unit-0 fallback to
# publish routes or lease metadata after the configured WAN interface changes.
callback_policy = (RC / "dhcp_wan_interface_policy.h").read_text()
callback_test = (RC / "tests/dhcp_wan_interface_policy.c").read_text()
assert "dhcp_wan_callback_mode_matches(" in callback_policy
assert "dhcp_wan_callback_manual_selector_required(" in callback_policy
assert "test_wan_manual_selector_is_pppoe_only" in callback_test
assert "test_wan_manual_selector_is_pppoe_only();" in callback_test

manual_selector_helper = callback_policy[
    callback_policy.index("dhcp_wan_callback_manual_selector_required("):
    callback_policy.index("\n}", callback_policy.index("dhcp_wan_callback_manual_selector_required("))
]
assert 'strcmp(configured_proto, "pppoe") == 0' in manual_selector_helper
assert 'strcmp(proto_text, "pptp")' not in manual_selector_helper
assert 'strcmp(proto_text, "l2tp")' not in manual_selector_helper

assert "test_wan_callback_mode_tracks_current_protocol_and_manual_state" in callback_test
assert "test_wan_callback_mode_tracks_current_protocol_and_manual_state();" in callback_test
assert "dhcp_wan_callback_interface_matches(" in callback_policy
assert "test_dhcp_callback_requires_current_wan_interface_identity" in callback_test
assert "test_dhcp_callback_requires_current_wan_interface_identity();" in callback_test

# A forward declaration precedes this helper; inspect the implementation.
identity_start = net_wan.index(
    "\\nstatic int\\nwan_interface_callback_status("
) + 1
identity_end = net_wan.index("\n}\n", identity_start) + 2
identity_body = " ".join(net_wan[identity_start:identity_end].split())
assert "dhcp_wan_callback_manual_selector_required(proto_text)" in identity_body
assert "wan_callback_nvram_key(" in identity_body
assert '"ifname"' in identity_body
assert '"ifname_t"' in identity_body
assert '"proto"' in identity_body
assert '"pppoe_man"' in identity_body
assert '"man_ipaddr"' in identity_body
assert "rc_wan_nvram_copy_snapshot(" in identity_body
assert "dhcp_wan_callback_mode_matches(" in identity_body
assert "dhcp_wan_callback_interface_matches(" in identity_body
assert "wan_ifname_copy(" in identity_body
assert "status = ENODEV;" in identity_body
assert (
    "manual_address_valid = dhcp_wan_manual_endpoint_address_is_valid(manual_address)"
    in identity_body
)

assert "dhcp_wan_manual_endpoint_address_is_valid" in callback_policy
assert (
    "return wan_ipv4_literal_is_usable_unicast(address);"
    in callback_policy
)
assert "test_wan_manual_endpoint_address_requires_usable_unicast" in callback_test
assert "test_wan_manual_endpoint_address_requires_usable_unicast();" in callback_test

launch_start = net_wan.index(
    "launch_wanx(char *man_ifname, int unit, int wait_dhcpc, int use_zcip,\n\t    const struct wan_ipv4_startup_snapshot *startup_snapshot)"
)
launch_end = net_wan.index("\n}\n", launch_start) + 2
launch_body = " ".join(net_wan[launch_start:launch_end].split())
# The basic literal check remains for callback-mode selection, while
# static MAN configuration must validate the complete host/netmask tuple
# before any MTU, address or route operation.
assert "dhcp_wan_manual_endpoint_address_is_valid(man_addr)" in launch_body
static_man_validation = "if (!dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask))"
assert static_man_validation in launch_body
assert launch_body.index(static_man_validation) < launch_body.index(
    "address_status = ifconfig(man_ifname, IFUP, man_addr, man_mask);"
)
assert "dhcp_lease_netmask_is_valid(man_mask)" in launch_body
assert "is_valid_ipv4(man_addr)" not in launch_body
assert "is_valid_ipv4(man_mask)" not in launch_body

reset_start = net_wan.index("reset_wan_vars_status(void)")
reset_end = net_wan.index("\n}\n", reset_start) + 2
reset_body = " ".join(net_wan[reset_start:reset_end].split())
assert (
    'set_nvram_value_status( "wanx_ipaddr", manual_address_valid ? man_addr : "0.0.0.0")'
    in reset_body
)
assert "dhcp_lease_netmask_is_valid(man_mask)" in reset_body
assert "dhcp_lease_ipv4_gateway_is_valid(man_gate)" in reset_body
assert "is_valid_ipv4(man_addr)" not in reset_body


callback_start = net_wan.index("udhcpc_main(int argc, char **argv)")
callback_end = net_wan.index("\n}\n", callback_start) + 2
callback_body = " ".join(net_wan[callback_start:callback_end].split())
identity_gate = callback_body.index(
    "wan_interface_callback_status(wan_ifname, 0)"
)
assert identity_gate < callback_body.index("umask(0000)") < callback_body.index(
    '!strcmp(argv[1], "deconfig")'
)
assert "refusing WAN DHCP callback" in callback_body

# IPTV DHCP/ZeroConf callbacks require the currently selected dynamic
# mode and the published VLAN identity from one coherent NVRAM transaction.
assert "dhcp_viptv_callback_mode_matches(" in callback_policy
assert "test_iptv_callback_requires_published_interface_identity" in callback_test
assert "test_iptv_callback_requires_published_interface_identity();" in callback_test
assert "test_iptv_callback_requires_current_dynamic_mode" in callback_test
assert "test_iptv_callback_requires_current_dynamic_mode();" in callback_test
# The helper has a forward declaration near the top of net_wan.c.
# Select its definition, not the earlier prototype, before inspecting its body.
iptv_identity_start = net_wan.index(
    "\\nstatic int\\nwan_viptv_callback_interface_status("
) + 1
iptv_identity_end = net_wan.index("\n}\n", iptv_identity_start) + 2
iptv_identity_body = " ".join(net_wan[iptv_identity_start:iptv_identity_end].split())
assert '"viptv_mode"' in iptv_identity_body
assert '"viptv_ifname"' in iptv_identity_body
assert "wan_vlan_nvram_snapshot_begin(&transaction)" in iptv_identity_body
assert "wan_vlan_nvram_snapshot_get" in iptv_identity_body
assert "wan_vlan_nvram_snapshot_end(&transaction)" in iptv_identity_body
assert "dhcp_viptv_callback_mode_matches(configured_mode, required_mode)" in iptv_identity_body
assert "dhcp_viptv_callback_interface_matches(" in iptv_identity_body
assert "status = ENODEV;" in iptv_identity_body

iptv_callback_start = net_wan.index("udhcpc_viptv_main(int argc, char **argv)")
iptv_callback_end = net_wan.index("\n}\n", iptv_callback_start) + 2
iptv_callback_body = " ".join(net_wan[iptv_callback_start:iptv_callback_end].split())
iptv_identity_gate = iptv_callback_body.index(
    "wan_viptv_callback_interface_status(man_ifname, 0)"
)
assert iptv_identity_gate < iptv_callback_body.index("umask(0000)") < iptv_callback_body.index(
    '!strcmp(argv[1], "deconfig")'
)

# ZeroConf shares the same callback scripts' mutable WAN/IPTV state:
# stale zcip callbacks must be identity-fenced before deconfig/config dispatch.
for entrypoint, guard_name in (
    ("zcip_main(int argc, char **argv)", "wan_interface_callback_status(man_ifname, 1)"),
    ("zcip_viptv_main(int argc, char **argv)", "wan_viptv_callback_interface_status(man_ifname, 1)"),
):
    start = net_wan.index(entrypoint)
    end = net_wan.index("\n}\n", start) + 2
    body = " ".join(net_wan[start:end].split())
    gate = body.index(guard_name)
    assert gate < body.index("umask(0000)")
    assert body.index("umask(0000)") < body.index('!strcmp(argv[1], "deconfig")')
    assert "identity_status != 0" in body
    assert "errno = identity_status;" in body

print("WAN interface-name bounds and PPPoE configuration/argv contracts: PASS")
