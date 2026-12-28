#!/usr/bin/env python3
"""Keep the DHCP restart applet on PID 1's checked AP/router dispatch path."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
RC = (ROOT / "trunk/user/rc/src/rc.c").read_text()


def block_body(source: str, opening_brace: int) -> tuple[str, int]:
    """Return a C block body and the position of its matching closing brace."""
    depth = 0
    state = "code"
    escaped = False
    pos = opening_brace
    while pos < len(source):
        char = source[pos]
        following = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and following == "/":
                state = "code"
                pos += 1
        elif state in ("string", "character"):
            if escaped:
                escaped = False
            elif char == "\\":
                escaped = True
            elif (state == "string" and char == '"') or (
                state == "character" and char == "'"
            ):
                state = "code"
        elif char == "/" and following == "/":
            state = "line"
            pos += 1
        elif char == "/" and following == "*":
            state = "block"
            pos += 1
        elif char == '"':
            state = "string"
        elif char == "'":
            state = "character"
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[opening_brace + 1 : pos], pos
        pos += 1
    raise AssertionError("unterminated C block")


def body_after(source: str, marker: str) -> tuple[str, int]:
    if source.count(marker) != 1:
        raise AssertionError(f"expected one source marker: {marker}")
    start = source.index(marker)
    opening = source.index("{", start)
    return block_body(source, opening)


def compact(source: str) -> str:
    return re.sub(r"\s+", "", source)


# A short-lived RC applet does not own PID 1's checked AP/router mode context.
alias, _ = body_after(RC, 'else if (!strcmp(base, "restart_dhcpd"))')
alias_compact = compact(alias)
assert "notify_rc_status(RCN_RESTART_DHCPD)" in alias_compact
assert "restart_dhcpd(" not in alias_compact
assert "update_hosts_ap(" not in alias_compact

# PID 1 is the only place that performs the AP-mode host refresh and
# conditionally restarts DNSMasq after a successful refresh.
dispatch, _ = body_after(
    RC, "else if (strcmp(entry->d_name, RCN_RESTART_DHCPD) == 0)"
)
dispatch_compact = compact(dispatch)
assert dispatch_compact.count("restart_dhcpd()") == 2
assert "get_ap_mode_status(&is_ap_mode)" in dispatch

mode_error, mode_error_end = body_after(dispatch, "if (ap_mode_status != 0)")
assert "restart_dhcpd()" not in mode_error
assert "rc_notify_merge_action_result" in mode_error
assert "action_result, ap_mode_status" in mode_error

ap_body, ap_close = body_after(dispatch, "else if (is_ap_mode)")
assert dispatch.index("else if (is_ap_mode)") > mode_error_end
ap_compact = compact(ap_body)
assert "update_hosts_ap()" in ap_compact
assert "action_result, hosts_status" in ap_body
assert "if(hosts_status==0)" in ap_compact
assert ap_compact.count("restart_dhcpd()") == 1
assert ap_compact.index("if(hosts_status==0)") < ap_compact.index("restart_dhcpd()")

after_ap = dispatch[ap_close + 1 :]
router_match = re.match(r"\s*else\s*\{", after_ap)
assert router_match, "router-mode branch must remain paired with the AP-mode branch"
router_open = ap_close + 1 + router_match.end() - 1
router_body, _ = block_body(dispatch, router_open)
assert router_body.count("restart_dhcpd()") == 1

print("RC DHCP restart alias PID 1 mode gate and AP host refresh contract: PASS")
