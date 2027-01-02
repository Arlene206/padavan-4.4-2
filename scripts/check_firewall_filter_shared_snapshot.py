from pathlib import Path
ROOT = Path("trunk/user/rc/src")
source = (ROOT / "firewall_ex.c").read_text()
policy = (ROOT / "firewall_filter_shared_snapshot_policy.h").read_text()
entry_policy = (ROOT / "firewall_filter_entry_policy.h").read_text()
filter_policy = (ROOT / "firewall_filter_policy.h").read_text()
test = (ROOT / "tests/firewall_filter_shared_snapshot_policy.c").read_text()

def body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for pos in range(brace, len(text)):
        if text[pos] == "{":
            depth += 1
        elif text[pos] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:pos]
    raise AssertionError(f"unterminated function: {signature}")

startup = body(source, "start_firewall_ex_locked(void)")
nat = body(source, "ipt_nat_rules(char *man_if")
filter4 = body(source, "ipt_filter_rules(char *man_if")
filter6 = body(source, "ip6t_filter_rules(char *man_if")
mangle = body(source, "ipt_mangle_rules(")
compact = " ".join(source.split())

assert "struct firewall_filter_shared_snapshot filter_shared_snapshot;" in startup
assert "firewall_filter_shared_snapshot_read(" in startup
snapshot = startup.index("firewall_filter_shared_snapshot_read(")
rp_filter = startup.index('set_interface_conf_int("ipv4", man_if, "rp_filter", i_rp)')
mangle_call = startup.index("ipt_mangle_rules(man_if")
nat_call = startup.index("ipt_nat_rules(man_if")
filter4_call = startup.index("ipt_filter_rules(man_if")
filter6_call = startup.index("ip6t_filter_rules(man_if")
assert snapshot < rp_filter < mangle_call < nat_call < filter4_call < filter6_call
assert "is_multicast_enabled = filter_shared_snapshot.multicast_enabled;" in startup
assert "is_xupnpd_disabled = !filter_shared_snapshot.xupnpd_enabled;" in startup
assert 'status = firewall_read_match_setting("mr_enable_x"' not in startup
assert 'status = firewall_read_match_setting("xupnpd_enable_x"' not in startup

fields = (
    "url_enabled", "url_inverse", "url_entry_count",
    "mac_filter_mode", "mac_filter_drop", "mac_filter_entry_count",
    "ping_enabled", "upnp_enabled", "multicast_enabled", "xupnpd_enabled",
)
for label, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4),
                       ("IPv6 filter", filter6)):
    if label == "IPv4 NAT":
        assert "shared_snapshot->upnp_enabled" in builder
        continue
    for field in fields:
        if label == "IPv6 filter" and field == "xupnpd_enabled":
            continue
        assert f"shared_snapshot->{field}" in builder, (label, field)

for key in (
    "url_enable_x", "url_num_x", "url_inv_x", "macfilter_enable_x",
    "fw_mac_drop", "macfilter_num_x", "misc_ping_x", "upnp_enable_x",
    "mr_enable_x", "xupnpd_enable_x",
):
    for label, builder in (("IPv4 NAT", nat), ("IPv4 filter", filter4),
                           ("IPv6 filter", filter6), ("mangle", mangle)):
        assert f'"{key}"' not in builder, (label, key)

assert '#include "firewall_filter_entry_policy.h"' in policy
assert '#include "firewall_filter_entry_policy.h"' in filter_policy
assert '#include "firewall_filter_policy.h"' not in policy
for marker in (
    "firewall_url_entry_count_is_safe(int count)",
    "return count >= 0 && count <= 128;",
    "firewall_mac_filter_mode_is_safe(int mode)",
    "return mode >= 0 && mode <= 2;",
    "firewall_mac_filter_entry_count_is_safe(int count)",
    "return count >= 0 && count <= 64;",
):
    assert marker in entry_policy, marker
mangle_signature_start = source.index("ipt_mangle_rules(")
mangle_signature_end = source.index("{", mangle_signature_start)
mangle_signature = source[mangle_signature_start:mangle_signature_end]
assert "const struct firewall_filter_shared_snapshot *shared_snapshot" in mangle_signature
assert "shared_snapshot->multicast_enabled" in mangle
for helper in (
    "firewall_filter_shared_snapshot_read(",
    "firewall_nvram_match_status(",
    "firewall_nvram_not_zero_status(",
    "firewall_nvram_int_status(",
    "firewall_url_entry_count_is_safe(",
    "firewall_mac_filter_mode_is_safe(",
    "firewall_mac_filter_entry_count_is_safe(",
    "end_transaction(context)",
    "saved_errno = errno;",
    "memset(snapshot, 0, sizeof(*snapshot));",
):
    assert helper in policy, helper
for case in (
    "test_all_tables_share_one_generation",
    "test_legacy_defaults_and_conditional_reads",
    "test_invalid_counts_and_mode_are_rejected",
    "test_all_read_failures_close_and_clear",
    "test_begin_end_and_first_error_status",
    "test_invalid_arguments_do_not_begin",
):
    assert case in test, case
print("Firewall shared filter snapshot source contract: PASS")
