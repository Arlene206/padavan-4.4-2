#!/usr/bin/env python3
"""Guard AP-client WISP identity across a persisted radio transition."""

from pathlib import Path


RC = Path("trunk/user/rc/src")
source = (RC / "net_wifi.c").read_text()
policy = (RC / "wireless_radio_policy.h").read_text()
tests = (RC / "tests/wireless_radio_policy.c").read_text()
restart_tests = (RC / "tests/wireless_restart_policy.c").read_text()
restart_policy = (RC / "wireless_restart_policy.h").read_text()


def function_body(text: str, signature: str) -> str:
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
    raise AssertionError("unterminated function: " + signature)


identity_reader = function_body(
    source,
    "wireless_apcli_wisp_band_status(struct nvram_transaction *transaction,",
)
identity_compact = "".join(identity_reader.split())
assert "radio_key" not in identity_reader
assert "radio_status" not in identity_reader
assert "radio_enabled" not in identity_reader
assert 'mode_key=is_5g?"wl_mode_x":"rt_mode_x";' in identity_compact
assert 'wisp_key=is_5g?"wl_sta_wisp":"rt_sta_wisp";' in identity_compact
assert "wireless_apcli_snapshot_binary_flag(transaction,wisp_key,&wisp_enabled)" in identity_compact
assert "wireless_apcli_snapshot_text(transaction,ssid_key,ssid,sizeof(ssid))" in identity_compact
assert "wireless_apcli_wisp_config_resolve(" in identity_reader

identity_policy = function_body(
    policy,
    "wireless_apcli_wisp_config_resolve(int mode_status, int mode_x,",
)
assert "radio_status" not in identity_policy
assert "radio_enabled" not in identity_policy
assert "wireless_radio_mode_x_status(mode_x)" in identity_policy
assert "if (mode_x != 3 && mode_x != 4)" in identity_policy
assert "if (wisp_status != 0)" in identity_policy
assert "*is_wisp = ssid_present;" in identity_policy

active_band = function_body(
    source,
    "wireless_apcli_wisp_active_band_status(struct nvram_transaction *transaction,",
)
active_band_compact = "".join(active_band.split())
assert "wireless_apcli_snapshot_binary_flag(transaction,wisp_key,&wisp_enabled)" in active_band_compact
assert "wireless_apcli_snapshot_int(transaction,wisp_key,&wisp_enabled)" not in active_band_compact
for key in ("rt_mode_x", "rt_radio_x", "rt_sta_wisp", "rt_sta_ssid",
            "wl_mode_x", "wl_radio_x", "wl_sta_wisp", "wl_sta_ssid"):
    assert key in active_band
for earlier, later in (
    ("mode_status==0&&(mode_x==3||mode_x==4)", "radio_key"),
    ("radio_status==0&&radio_enabled", "wisp_key"),
    ("wisp_status==0&&wisp_enabled", "ssid_key"),
):
    assert earlier in active_band_compact and later in active_band_compact
assert "wireless_apcli_wisp_active_resolve(" in active_band
active_snapshot = function_body(
    source,
    "wireless_apcli_wisp_active_snapshot_status(struct nvram_transaction *transaction,",
)
assert "wireless_apcli_wisp_active_band_status(" in active_snapshot
active_getter = function_body(
    source, "get_apcli_wisp_ifname_status(const char **p_wisp_ifname)"
)
assert "wireless_apcli_wisp_active_snapshot_status(&transaction,p_wisp_ifname)" in "".join(active_getter.split())
assert "wireless_apcli_wisp_snapshot_status(&transaction,p_wisp_ifname)" not in "".join(active_getter.split())
assert "test_apcli_wisp_active_resolve_preserves_radio_gate" in tests

# Legacy snapshot callers keep their ABI; the AP-client restart reconciler
# gets mode, WISP band and MAN identity from one transaction generation.
legacy_snapshot = "".join(function_body(
    source,
    "get_apcli_wan_snapshot_status(int include_man_without_wisp,",
).split())
assert "get_apcli_wan_snapshot_status_internal(" in legacy_snapshot
assert "p_wisp_ifname,NULL" in legacy_snapshot

snapshot_internal = "".join(function_body(
    source,
    "get_apcli_wan_snapshot_status_internal(int include_man_without_wisp,",
).split())
assert "wireless_restart_apcli_wan_snapshot_read(" in snapshot_internal
assert "wireless_apcli_wan_snapshot_ops" in snapshot_internal

snapshot_policy = "".join(function_body(
    restart_policy, "wireless_restart_apcli_wan_snapshot_read("
).split())
snapshot_order = (
    "operations->begin(context)",
    "operations->read_ap_mode(context,is_ap_mode)",
    "operations->read_wisp(context,p_wisp_ifname)",
    "operations->read_man(context,man_ifname,man_ifname_size)",
    "operations->end(context)",
)
assert all(token in snapshot_policy for token in snapshot_order)
assert [snapshot_policy.index(token) for token in snapshot_order] == sorted(
    snapshot_policy.index(token) for token in snapshot_order
)
assert "if(!is_ap_mode||!*is_ap_mode)" in snapshot_policy
assert "if(status==0)status=end_status;" in snapshot_policy
assert "errno=status;" in snapshot_policy

mode_reader = "".join(function_body(
    source,
    "wireless_apcli_wan_snapshot_read_mode(void *context, int *is_ap_mode)",
).split())
assert 'nvram_transaction_get(transaction,"wan_route_x",&mode_value)' in mode_reader
assert "rc_ap_mode_read_status(api_result,saved_errno,mode_value,is_ap_mode)" in mode_reader

mode_snapshot_api = "".join(function_body(
    source,
    "get_apcli_wan_snapshot_with_mode_status(int include_man_without_wisp,",
).split())
assert "get_apcli_wan_snapshot_status_internal(" in mode_snapshot_api
assert "if(!is_ap_mode)returnEINVAL;" in mode_snapshot_api

for test_name in (
    "test_apcli_snapshot_reads_mode_wisp_and_man_in_one_transaction",
    "test_apcli_snapshot_skips_router_only_reads_in_ap_mode",
    "test_apcli_snapshot_preserves_read_error_when_release_also_fails",
    "test_apcli_snapshot_invalidates_values_on_close_failure",
    "test_apcli_snapshot_begin_failure_does_not_read_or_release",
    "test_apcli_snapshot_rejects_invalid_mode_before_wisp_reads",
):
    assert test_name in restart_tests

manual_change = function_body(
    source,
    "manual_change_radio_status(int is_5g, int radio_on, int *was_enabled)",
)
manual_compact = "".join(manual_change.split())
persist = manual_compact.index("nvram_set_int(nvram_key,radio_on)")
apply = min(
    manual_compact.index("control_radio_wl(radio_on,1)"),
    manual_compact.index("control_radio_rt(radio_on,1)"),
)
assert persist < apply

reconcile = function_body(
    source,
    "check_apcli_wan_reconcile(int is_5g, int radio_on, int peer_restarted,",
)
reconcile_compact = "".join(reconcile.split())
transition = reconcile_compact.index("wireless_restart_apcli_wan_transition_action(")
stop = reconcile_compact.index("status=stop_wan();")
full_restart = reconcile_compact.index("status=full_restart_wan();")
reconnect = reconcile_compact.index("status=try_wan_reconnect(1,0);")
assert "get_apcli_wan_snapshot_with_mode_status(1,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname,&is_ap_mode)" in reconcile_compact
assert "get_ap_mode_status(" not in reconcile_compact
assert "if(ifname_status!=0)" in reconcile_compact
assert "if(is_ap_mode)return0;" in reconcile_compact
assert "operation_errno=wireless_restart_failure_errno(ifname_status,operation_errno);" in reconcile_compact
assert "rc_service_lifecycle_restore_errno(operation_errno);" in reconcile_compact
assert "get_wan_unit_value_copy_status(" not in reconcile_compact
assert "get_apcli_wisp_ifname_status(" not in reconcile_compact
wan_source = (RC / "net_wan.c").read_text()
config_wisp = function_body(
    wan_source,
    "static int\nconfig_apcli_wisp(void)",
)
config_wisp_compact = "".join(config_wisp.split())
assert "get_apcli_wan_snapshot_status(0,man_ifname_nvram,sizeof(man_ifname_nvram),&wisp_ifname)" in config_wisp_compact
assert "get_apcli_wisp_ifname_status(" not in config_wisp_compact
assert "get_wan_unit_value_copy_status(" not in config_wisp_compact
assert transition < stop < full_restart < reconnect
assert "if(man_id==wisp_id&&wan_action==WIRELESS_RESTART_APCLI_WAN_STOP)" in reconcile_compact
assert "wireless_restart_apcli_wan_transition_action(is_5g,radio_on,wisp_id" in reconcile_compact

assert "test_apcli_wisp_config_resolve_preserves_staged_read_errors" in tests
assert "resolver deliberately has no radio_x argument" in tests
assert "test_apcli_wan_action_stops_unavailable_selected_radio" in restart_tests

# WDS mode/apply/count must come from one closed NVRAM snapshot. Independent
# checked getters can still combine fields from different concurrent applies.
wds_snapshot = function_body(
    source, "wireless_wds_start_snapshot_status(int is_5g, int radio_on,"
)
wds_snapshot_compact = "".join(wds_snapshot.split())
wds_begin = wds_snapshot_compact.index("nvram_transaction_begin(&transaction)")
wds_mode = wds_snapshot_compact.index(
    "if(!mode_snapshot_valid)mode_status=wireless_apcli_snapshot_int(&transaction,mode_key,&mode_value)"
)
wds_mode_snapshot = wds_snapshot_compact.index(
    "wireless_radio_mode_x_resolve(0,mode_snapshot,&mode_value)"
)
wds_apply_gate = wds_snapshot_compact.index(
    "if(mode_status==0&&radio_on&&(mode_value==1||mode_value==2))"
)
wds_apply = wds_snapshot_compact.index(
    "apply_status=wireless_apcli_snapshot_int(&transaction,apply_key,&apply_value)"
)
wds_count_gate = wds_snapshot_compact.index(
    "if(apply_status==0&&apply_value==1)"
)
wds_count = wds_snapshot_compact.index(
    "count_status=wireless_apcli_snapshot_int(&transaction,count_key,&count_value)"
)
wds_end = wds_snapshot_compact.index("nvram_transaction_end(&transaction)")
wds_resolve = wds_snapshot_compact.index(
    "wireless_radio_wds_start_snapshot_resolve("
)
assert wds_begin < wds_mode < wds_apply_gate < wds_apply < wds_count_gate < wds_count < wds_end < wds_resolve
assert wds_mode_snapshot < wds_begin
assert "if(mode_snapshot_valid)" in wds_snapshot_compact
assert "if(status==0&&end_status!=0)status=end_status;" in wds_snapshot_compact
assert "mode_key=is_5g?\"wl_mode_x\":\"rt_mode_x\";" in wds_snapshot_compact
assert "apply_key=is_5g?\"wl_wdsapply_x\":\"rt_wdsapply_x\";" in wds_snapshot_compact
assert "count_key=is_5g?\"wl_wdsnum_x\":\"rt_wdsnum_x\";" in wds_snapshot_compact
assert "wireless_nvram_get_int_status(" not in wds_snapshot_compact
assert "test_wds_start_snapshot_resolve_uses_one_coherent_active_configuration" in tests
for public_name, internal_name, band, array_name in (
    ("start_wifi_wds_wl", "start_wifi_wds_wl_internal", 1, "wireless_wl_wds_ifnames"),
    ("start_wifi_wds_rt", "start_wifi_wds_rt_internal", 0, "wireless_rt_wds_ifnames"),
):
    signature = internal_name + "(int radio_on, int mode_snapshot_valid,"
    wds_start = function_body(source, signature)
    wds_start_compact = "".join(wds_start.split())
    snapshot_call = (
        f"wireless_wds_start_snapshot_status({band},radio_on,mode_snapshot_valid,mode_snapshot,&i_mode_x,&wds_count)"
    )
    assert snapshot_call in wds_start_compact
    assert "if(snapshot_status!=0)" in wds_start_compact
    assert "first_status=-snapshot_status;" in wds_start_compact
    assert (
        "result=wireless_radio_shutdown_result_with_status(all_started,first_status);"
    ) in wds_start_compact
    assert (
        "first_status=wireless_radio_shutdown_error_status(first_status,operation_status,0);"
    ) in wds_start_compact
    assert (
        "first_status=wireless_radio_shutdown_error_status(first_status,bridge_status,0);"
    ) in wds_start_compact
    assert (
        "rc_service_lifecycle_restore_errno("
        "wireless_radio_startup_failure_errno(snapshot_status,result));"
    ) in wds_start_compact
    assert "returnresult;" in wds_start_compact
    assert "wireless_nvram_get_int_status(" not in wds_start_compact
    assert "wif_control_success(" not in wds_start_compact
    assert wds_start_compact.index(snapshot_call) < wds_start_compact.index("operation_status=wif_control(")
    assert "cleanup_status=wireless_startup_disable_interfaces(" in wds_start_compact
    assert f"&all_started,{array_name}," in wds_start_compact
    assert "*cleanup_failure_status_out=wireless_radio_status_merge(*cleanup_failure_status_out,cleanup_status);" in wds_start_compact

    public_body = "".join(function_body(
        source, public_name + "(int radio_on)"
    ).split())
    assert f"return{internal_name}(radio_on,0,0,NULL);" in public_body
    status_body = "".join(function_body(
        source,
        public_name + "_with_cleanup_status(int radio_on,",
    ).split())
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in status_body
    assert "*cleanup_failure_status_out=0;" in status_body
    assert f"return{internal_name}(radio_on,0,0,cleanup_failure_status_out);" in status_body
    snapshot_body = "".join(function_body(
        source,
        public_name + "_with_mode_snapshot_and_cleanup_status(",
    ).split())
    assert "if(!cleanup_failure_status_out)return-EINVAL;" in snapshot_body
    assert "*cleanup_failure_status_out=0;" in snapshot_body
    assert f"return{internal_name}(radio_on,1,mode_x,cleanup_failure_status_out);" in snapshot_body

print("AP-client WISP identity, radio-disable WAN teardown, and coherent WDS startup snapshot contract: PASS")
