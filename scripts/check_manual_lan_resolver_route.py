#!/usr/bin/env python3
"""Verify that manual LAN resolver publication follows successful route setup."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/rc/src/net_lan.c").read_text()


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
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:

    stop = function_body(
        SOURCE,
        "stop_lan_with_teardown_state(int is_ap_mode, int *interface_teardown_started)",
    )
    stop_compact = "".join(stop.split())
    strict_gateway_parse = (
        "gateway_status=manual_lan_gateway_parse_status(ap_gateway,&ap_gateway_valid);"
    )
    strict_parse_at = stop_compact.index(strict_gateway_parse)
    parse_error_gate = stop_compact.index("if(gateway_status!=0)", strict_parse_at)
    parse_error_return = stop_compact.index("returngateway_status;", parse_error_gate)
    pause_monitor = stop_compact.index("notify_pause_detect_internet();", parse_error_return)
    gateway_route_gate = stop_compact.index("if(ap_gateway_valid)", pause_monitor)
    gateway_route_delete = stop_compact.index(
        'route_del(IFNAME_BR,0,"0.0.0.0",ap_gateway,"0.0.0.0")',
        gateway_route_gate,
    )
    assert strict_parse_at < parse_error_gate < parse_error_return < pause_monitor
    assert pause_monitor < gateway_route_gate < gateway_route_delete
    assert "if(is_valid_ipv4(ap_gateway))" not in stop_compact

    manual = function_body(
        SOURCE,
        "static int\nlan_up_manual_with_snapshot(char *lan_ifname, char *lan_dname,",
    )
    manual_wrapper = function_body(
        SOURCE,
        "int\nlan_up_manual(char *lan_ifname, char *lan_dname)\n{",
    )
    manual_wrapper_compact = "".join(manual_wrapper.split())
    compact = "".join(manual.split())
    assert "rc_wan_nvram_copy_snapshot" not in compact
    assert "snapshot_status = rc_wan_nvram_copy_snapshot(" in manual_wrapper
    assert "return lan_up_manual_with_snapshot(" in manual_wrapper
    assert (
        manual_wrapper_compact.index("rc_wan_nvram_copy_snapshot(")
        < manual_wrapper_compact.index("returnlan_up_manual_with_snapshot(")
    )
    gateway_parse = compact.index(
        "manual_lan_gateway_parse_status(gateway_ip,&gateway_valid)"
    )
    gateway_gate = compact.index("if(gateway_status!=0)", gateway_parse)
    lock = compact.index('file_lock("resolv")', gateway_gate)
    route_valid_gate = compact.index("if(gateway_valid)", lock)
    assert gateway_parse < gateway_gate < lock < route_valid_gate
    gateway_policy = (
        ROOT / "trunk/user/rc/src/manual_lan_resolver_policy.h"
    ).read_text()
    assert "wan_ipv4_literal_is_usable_unicast(text)" in gateway_policy
    assert "dns_count,gateway_valid" in compact

    route_add = compact.index("route_status=route_add(")
    route_idempotent = compact.index(
        "route_status=route_status_idempotent_add(route_status)", route_add
    )
    route_gate = compact.index("if(route_status!=0)", route_idempotent)
    normalize = compact.index(
        "manual_lan_resolver_route_failure_errno(route_status,errno)", route_gate
    )
    unlock = compact.index("file_unlock(lock);", route_gate)
    return_route_failure = compact.index(
        "returnrc_first_service_start_status(status,route_status);", unlock
    )
    stage_resolver = compact.index("dnsmasq_file_open(resolv_temp)")
    publish_resolver = compact.index(
        "dnsmasq_file_publish_with_rollback(fp,resolv_temp,DNS_RESOLV_CONF,resolv_backup,0644,&recovery_status)"
    )
    assert route_add < route_idempotent < route_gate < normalize < unlock
    assert unlock < return_route_failure < stage_resolver < publish_resolver
    failure_path = compact[route_gate:stage_resolver]
    assert "preservingpreviousresolver" in failure_path
    assert "errno=saved_errno;" in failure_path
    assert "returnrc_first_service_start_status(status,route_status);" in failure_path
    # A late directory-fsync failure happens after rename has exposed the new
    # resolver. Keep the previous destination available for a compensating restore.
    assert 'char resolv_backup[] = "/etc/resolv.conf.rollback.XXXXXX";' in manual
    assert "int recovery_status = 0;" in manual
    rollback_publish = compact.index(
        "dnsmasq_file_publish_with_rollback(fp,resolv_temp,DNS_RESOLV_CONF,resolv_backup,0644,&recovery_status)"
    )
    assert "dnsmasq_file_publish(fp,resolv_temp,DNS_RESOLV_CONF,0644)" not in compact
    rollback_failure_log = manual.index(
        "manual LAN resolver rollback/durability confirmation incomplete"
    )
    committed_cleanup_log = manual.index(
        "manual LAN resolver committed but rollback snapshot cleanup failed"
    )
    rollback_publish_source = manual.index("dnsmasq_file_publish_with_rollback(")
    assert rollback_publish == publish_resolver
    assert rollback_publish_source < rollback_failure_log < committed_cleanup_log
    assert compact.count("if(recovery_status!=0)") == 2
    assert manual.rindex("file_unlock(lock);") > committed_cleanup_log

    file_test = (ROOT / "trunk/user/rc/src/tests/dnsmasq_file.c").read_text()
    file_workflow = (ROOT / ".github/workflows/dnsmasq-lifecycle.yml").read_text()
    assert "test_publish_failure_after_rename_restores_destination" in file_test
    assert "Compile and run DNSMasq staged-file cleanup regression" in file_workflow
    for token in (
        "resolver_ipv4_nameserver_is_usable(dns1_ip)",
        "resolver_ipv4_nameserver_is_usable(dns2_ip)",
    ):
        assert token in manual, "manual LAN DNS input lacks strict IPv4 validation: " + token
    print("Manual LAN resolver validates gateway and DNS unicast before publication: PASS")


if __name__ == "__main__":
    main()
