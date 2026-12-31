#!/usr/bin/env python3
"""Check DNSMasq split-DNS content change detection and retryable reload wiring."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    state = "code"
    i = opening
    while i < len(source):
        ch = source[i]
        nxt = source[i + 1] if i + 1 < len(source) else ""
        if state == "code":
            if ch == "/" and nxt == "/":
                state = "line"
                i += 2
                continue
            if ch == "/" and nxt == "*":
                state = "block"
                i += 2
                continue
            if ch == '"':
                state = "string"
            elif ch == "'":
                state = "char"
            elif ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return source[opening + 1:i]
        elif state == "line":
            if ch == "\n":
                state = "code"
        elif state == "block":
            if ch == "*" and nxt == "/":
                state = "code"
                i += 2
                continue
        else:
            if ch == "\\":
                i += 2
                continue
            if (state == "string" and ch == '"') or (
                state == "char" and ch == "'"
            ):
                state = "code"
        i += 1
    raise AssertionError(f"unterminated function: {signature}")


def require(ok: bool, message: str) -> None:
    if not ok:
        raise AssertionError(message)


services = (ROOT / "trunk/user/rc/src/services_ex.c").read_text()
wan = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
rc_header = (ROOT / "trunk/user/rc/src/rc.h").read_text()
rc_main = (ROOT / "trunk/user/rc/src/rc.c").read_text()
policy = (ROOT / "trunk/user/rc/src/wan_resolver_refresh_policy.h").read_text()
tests = (ROOT / "trunk/user/rc/src/tests/wan_resolver_refresh_policy.c").read_text()

generate = body(services, "fill_dnsmasq_servers_status(int *changed)")
legacy = body(services, "fill_dnsmasq_servers(void)")
update = body(wan, "update_resolvconf(int is_first_run, int do_not_notify)")
pending_store = body(wan, "dnsmasq_reload_pending_store(int pending)")

flush = generate.index("fflush(fp)")
compare = generate.index("dnsmasq_file_contents_equal(DNS_SERVERS_FILE, servers_path)")
publish = generate.index("dnsmasq_file_publish(fp, servers_path, DNS_SERVERS_FILE, 0644)")
changed = generate.index("*changed = 1;")
require("*changed = 0;" in generate and "ferror(fp)" in generate,
        "generator must initialize its result and reject failed staged writes")
require(flush < compare < publish < changed,
        "flush and compare before atomic publish; report a change only after publication")
require("fclose(fp)" in generate[compare:publish] and
        "dnsmasq_file_discard(servers_path)" in generate[compare:publish],
        "identical snapshots must discard their stage without replacing the live file")
server_mark = generate.index("nvram_set_int_temp(DNSMASQ_RELOAD_PENDING, 1)")
require(server_mark < publish and "if (changed)" in generate[server_mark - 120:server_mark],
        "changed split-DNS bytes must set the shared marker before publication")
require("return fill_dnsmasq_servers_status(NULL);" in legacy,
        "existing start_dnsmasq caller must keep the original API")
require("int fill_dnsmasq_servers_status(int *changed);" in rc_header,
        "status-returning generator must be declared in rc.h")

require("static int dns_servers_reload_pending;" not in update and
        "int dns_servers_reload_pending = 0;" in update and
        "get_nvram_int_checked_status(" in update and
        "DNSMASQ_RELOAD_PENDING, &dns_servers_reload_pending" in update,
        "resolver applet must read the shared pending marker through checked NVRAM; its local integer is only an output buffer")
require("fill_dnsmasq_servers_status(&dns_servers_changed)" in update,
        "resolver update must regenerate the independent split-DNS snapshot")
require("DNSMASQ_RELOAD_PENDING" in update and
        "get_nvram_int_checked_status(" in update,
        "resolver update must read the shared reload marker through checked NVRAM")
require("wan_resolver_refresh_policy_dnsmasq_pending_value(" in update,
        "stored pending marker must be validated as a strict 0/1 value")
require("wan_resolver_refresh_policy_dnsmasq_reload_required(" in update,
        "split-DNS changes must independently trigger DNSMasq reload")
require('#define DNSMASQ_RELOAD_PENDING' in rc_header,
        "shared reload marker key must be declared once in rc.h")
require("!do_not_notify && dns_servers_ready" in update,
        "do_not_notify and unsafe server state must suppress reload")
resolver_mark = update.index("wan_nvram_int_temp_status(")
resolver_publish = update.index("dnsmasq_file_publish(fp, resolv_temp, DNS_RESOLV_CONF, 0644)")
pending_read = update.index("get_nvram_int_checked_status(")
scan = update.index("dnsmasq_process_status(&dnsmasq_scan_error)")
restart = update.index("dns_restart_status = restart_dns();")
clear_running = update.index("dnsmasq_reload_pending_store(0)", scan)
rearm = update.index("dnsmasq_reload_pending_store(1)", restart)
clear_absent = update.index("dnsmasq_reload_pending_store(0)", restart)
require(resolver_mark < resolver_publish < pending_read < scan,
        "resolver changes must be marked before publish and read after publication")
require(scan < clear_running < restart < rearm,
        "running daemon reload must clear before restart and re-arm after restart failure")
require("if (dnsmasq_status < 0)" in update[scan:clear_running] and
        "if (dns_restart_status != 0)" in update[restart:rearm],
        "unknown process state and restart failures must preserve/re-arm the marker")
require("else if (dns_servers_reload_pending)" in update[restart:clear_absent],
        "confirmed-absent daemon may clear a pending request after file publication")
require('file_lock("resolv")' in pending_store and
        'file_lock("dservers")' in pending_store and
        pending_store.index('file_lock("resolv")') < pending_store.index('file_lock("dservers")'),
        "marker clear/re-arm must serialize against both publishers in fixed lock order")
require("wan_nvram_int_temp_status(DNSMASQ_RELOAD_PENDING, pending)" in pending_store,
        "shared marker writes must use checked volatile NVRAM status")
require("wan_resolver_refresh_policy_dnsmasq_reload_required" in policy and
        "wan_resolver_refresh_policy_dnsmasq_pending_value" in policy,
        "shared marker validation/reload policy helpers are missing")
require("wan_resolver_refresh_policy_dnsmasq_reload_required(0, 1)" in tests,
        "test must cover split-DNS-only changes")
require("wan_resolver_refresh_policy_dnsmasq_pending_value(" in tests and
        "EACCES" in tests and "EINVAL" in tests,
        "test must cover backend errors and malformed persisted marker values")

applet_table = rc_main[rc_main.index("static const applet_rc_t applets_rc[]"):
                       rc_main.index("{ NULL, NULL }")]
require('"udhcpc.script"' in applet_table and "udhcpc_main" in applet_table,
        "the WAN DHCP callback must be verified as an independent RC applet")
renew = body(wan, "udhcpc_renew(char *wan_ifname)")
require('refresh_resolvconf_nonfatal("WAN DHCP renewal", 0);' in renew,
        "unchanged DHCP renewals must re-enter resolver reconciliation")

print("DNSMasq split-DNS cross-process pending marker and retry contract: PASS")
