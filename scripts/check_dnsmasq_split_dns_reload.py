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
policy = (ROOT / "trunk/user/rc/src/wan_resolver_refresh_policy.h").read_text()
tests = (ROOT / "trunk/user/rc/src/tests/wan_resolver_refresh_policy.c").read_text()

generate = body(services, "fill_dnsmasq_servers_status(int *changed)")
legacy = body(services, "fill_dnsmasq_servers(void)")
update = body(wan, "update_resolvconf(int is_first_run, int do_not_notify)")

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
require("return fill_dnsmasq_servers_status(NULL);" in legacy,
        "existing start_dnsmasq caller must keep the original API")
require("int fill_dnsmasq_servers_status(int *changed);" in rc_header,
        "status-returning generator must be declared in rc.h")

require("static int dns_servers_reload_pending;" in update,
        "reload request must survive later failures in the same rc process")
require("fill_dnsmasq_servers_status(&dns_servers_changed)" in update,
        "resolver update must collect the independent split-DNS change result")
require("wan_resolver_refresh_policy_dnsmasq_reload_pending(" in update,
        "pending reload bit must be sticky across unchanged retries")
require("wan_resolver_refresh_policy_dnsmasq_reload_required(" in update,
        "split-DNS changes must independently trigger DNSMasq reload")
require("!do_not_notify && dns_servers_ready" in update,
        "do_not_notify and unsafe server state must suppress reload")
scan = update.index("dnsmasq_process_status(&dnsmasq_scan_error)")
restart = update.index("dns_restart_status = restart_dns();")
clear = update.index("dns_servers_reload_pending = 0;")
require(scan < restart < clear,
        "pending bit may be cleared only after daemon inspection and restart handling")
require("if (dnsmasq_status < 0)" in update[scan:clear] and
        "if (dns_restart_status != 0)" in update[restart:clear],
        "scan/restart failures must return while the pending bit is still set")

require("wan_resolver_refresh_policy_dnsmasq_reload_required" in policy and
        "wan_resolver_refresh_policy_dnsmasq_reload_pending" in policy,
        "pure DNSMasq reload policy helpers are missing")
require("wan_resolver_refresh_policy_dnsmasq_reload_required(0, 1)" in tests,
        "test must cover split-DNS-only changes")
require("wan_resolver_refresh_policy_dnsmasq_reload_pending(1, 0)" in tests,
        "test must cover retry with an unchanged regenerated file")

print("DNSMasq split-DNS change detection and sticky reload retry contract: PASS")
