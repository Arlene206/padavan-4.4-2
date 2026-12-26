#!/bin/sh
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
T=$(mktemp -d "${TMPDIR:-/tmp}/smartdns-firewall-status.XXXXXX")
trap 'rm -rf "$T"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "SmartDNS firewall regression: FAIL: $*" >&2; exit 1; }
pass() { echo "SmartDNS firewall regression: PASS: $*"; }
SOURCE="$HERE/../smartdns.sh"
FUNCTIONS="$T/functions.sh"
LOG="$T/firewall.log"
: > "$FUNCTIONS"
sed -n '/^smartdns_firewall_add () {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^smartdns_firewall_delete () {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^Change_iptable () {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^smartdns_reconcile_previous_redirect()/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
[ -s "$FUNCTIONS" ] || fail "firewall policy functions were not found"
. "$FUNCTIONS"
logger() { :; }
CHECK_STATUS=0
ADD_STATUS=0
DELETE_STATUS=0
mock_firewall()
{
    mock_tool=$1
    shift
    printf '%s\t' "$mock_tool" >> "$LOG"
    printf '%s ' "$@" >> "$LOG"
    printf '\n' >> "$LOG"
    case " $* " in
        *" -C "*) return "$CHECK_STATUS" ;;
        *" -A "*) return "$ADD_STATUS" ;;
        *" -D "*) return "$DELETE_STATUS" ;;
        *) return 90 ;;
    esac
}
iptables() { mock_firewall iptables "$@"; }
ip6tables() { mock_firewall ip6tables "$@"; }
reset_mock()
{
    : > "$LOG"
    CHECK_STATUS=0; ADD_STATUS=0; DELETE_STATUS=0
    sdns_enable=0; IPS4=192.0.2.1; IPS6=2001:db8::1
    sdns_port=5353; sdns_ported=5353
    sdns_redirected=2; sdns_redirect=2
    sdns_tcp_server=1; sdns_ipv6_server=1; sdnse_enable=0
    smartdns_previous_redirected=0; action=stop
}
run_change()
{
    if Change_iptable "$1"; then RUN_STATUS=0; else RUN_STATUS=$?; fi
}

reset_mock
CHECK_STATUS=1
run_change stop
[ "$RUN_STATUS" -eq 0 ] || fail "absent rules should make stop idempotent (status=$RUN_STATUS)"
[ "$(wc -l < "$LOG" | tr -d ' ')" -eq 4 ] || fail "IPv4/IPv6 absent rules were not all checked"
if grep -q ' -D ' "$LOG"; then fail "absent redirect was needlessly deleted"; fi
pass "absent IPv4/IPv6 redirects are harmless during repeated stop"

reset_mock
DELETE_STATUS=19
run_change stop
[ "$RUN_STATUS" -eq 19 ] || fail "delete failure status was lost ($RUN_STATUS)"
[ "$(grep -c ' -C ' "$LOG")" -eq 4 ] || fail "cleanup stopped checking after first error"
[ "$(grep -c ' -D ' "$LOG")" -eq 4 ] || fail "cleanup did not continue best-effort deletes"
pass "delete failures propagate while remaining redirect rules are cleaned"

reset_mock
CHECK_STATUS=4
run_change stop
[ "$RUN_STATUS" -eq 4 ] || fail "check failure status was lost ($RUN_STATUS)"
[ "$(grep -c ' -C ' "$LOG")" -eq 4 ] || fail "check errors stopped remaining cleanup attempts"
if grep -q ' -D ' "$LOG"; then fail "delete ran after check could not verify rule ownership"; fi
pass "iptables check errors fail closed and preserve first status"

reset_mock
sdns_redirected=0; sdns_redirect=2; ADD_STATUS=23
run_change start
[ "$RUN_STATUS" -eq 23 ] || fail "add failure status was lost ($RUN_STATUS)"
[ "$(wc -l < "$LOG" | tr -d ' ')" -eq 1 ] || fail "new redirect setup continued after an add failure"
grep -q '^iptables[[:space:]].*-A ' "$LOG" || fail "IPv4 TCP redirect was not the first add"
pass "partial start redirect installation reports first add failure"

reset_mock
sdns_redirected=0; sdns_redirect=2
run_change start
[ "$RUN_STATUS" -eq 0 ] || fail "successful redirect setup returned $RUN_STATUS"
[ "$(grep -c ' -A ' "$LOG")" -eq 4 ] || fail "IPv4/IPv6 TCP/UDP redirect rules were not all installed"
pass "IPv4/IPv6 TCP/UDP redirects install through checked command wrapper"

# A restart must remove the saved mode-2 rule set before replacing its saved
# port and installing the desired rules. The former code skipped this when
# both old and new modes were 2, leaving traffic redirected to the stale port.
reset_mock
smartdns_state_saved=1
smartdns_previous_redirected=2
sdns_redirected=2
sdns_redirect=2
sdns_ported=6053
sdns_port=5353
action=restart
smartdns_reconcile_previous_redirect || fail "mode-2 prior rule cleanup failed"
[ "$smartdns_previous_redirected" = 0 ] || fail "successful old-rule cleanup did not enable desired mode-2 installation"
[ "$(grep -c ' -D ' "$LOG")" -eq 4 ] || fail "mode-2 transition did not remove all possible old rules"
grep -q -- '--to-ports 6053' "$LOG" || fail "old mode-2 port was not used for cleanup"
: > "$LOG"
sdns_ported=5353
run_change restart
[ "$RUN_STATUS" -eq 0 ] || fail "new mode-2 rule installation failed after reconciliation"
[ "$(grep -c ' -A ' "$LOG")" -eq 4 ] || fail "new mode-2 TCP/UDP IPv4/IPv6 rule set was incomplete"
grep -q -- '--to-ports 5353' "$LOG" || fail "new mode-2 port was not installed"
if grep ' -A ' "$LOG" | grep -q -- '--to-ports 6053'; then fail "stale mode-2 port was reinstalled"; fi
pass "mode-2 restart replaces the saved port and refreshes its complete listener rule set"

# Leaving mode 2 must remove its old redirect rules rather than carry them
# into a newly persisted DNSMasq ownership mode.
reset_mock
smartdns_state_saved=1
smartdns_previous_redirected=2
sdns_redirected=2
sdns_redirect=1
sdns_ported=6053
smartdns_reconcile_previous_redirect || fail "mode-2 to mode-1 cleanup failed"
[ "$(grep -c ' -D ' "$LOG")" -eq 4 ] || fail "mode-2 to mode-1 did not delete all old redirects"
: > "$LOG"
run_change restart
[ ! -s "$LOG" ] || fail "mode-2 to mode-1 transition unexpectedly installed new redirects"
pass "mode-2 to DNSMasq upstream mode removes stale client redirects"

# Entering mode 2 from mode 1 first removes the legacy port-53 redirect so
# the two ownership modes cannot coexist.
reset_mock
smartdns_state_saved=1
smartdns_previous_redirected=1
sdns_redirected=1
sdns_redirect=2
sdns_ported=53
smartdns_reconcile_previous_redirect || fail "mode-1 to mode-2 cleanup failed"
[ "$(grep -c ' -D ' "$LOG")" -eq 1 ] || fail "mode-1 cleanup did not remove its legacy UDP redirect"
grep -q -- '--to-ports 53' "$LOG" || fail "mode-1 cleanup did not target port 53"
[ "$smartdns_previous_redirected" = 0 ] || fail "mode-1 cleanup did not allow new mode-2 rules"
pass "mode-1 to mode-2 transition removes legacy DNS ownership before takeover"

# If old-rule deletion cannot be verified, leave its saved ownership tuple
# intact and fail before any new rules or daemon state can be published.
reset_mock
smartdns_state_saved=1
smartdns_previous_redirected=2
sdns_redirected=2
sdns_redirect=2
sdns_ported=6053
DELETE_STATUS=19
if smartdns_reconcile_previous_redirect; then
    fail "prior redirect deletion failure was accepted"
else
    RUN_STATUS=$?
fi
[ "$RUN_STATUS" -eq 19 ] || fail "prior redirect deletion status was lost ($RUN_STATUS)"
[ "$smartdns_previous_redirected" = 2 ] || fail "failed cleanup discarded prior redirect ownership"
[ "$(grep -c ' -D ' "$LOG")" -eq 4 ] || fail "cleanup did not continue checking remaining old rules"
pass "failed old-rule cleanup preserves saved DNS ownership for retry"

reset_mock
sdns_redirect=1; sdns_redirected=0; ADD_STATUS=23
run_change reset
[ "$RUN_STATUS" -eq 23 ] || fail "reset redirect failure status was lost ($RUN_STATUS)"
[ "$(wc -l < "$LOG" | tr -d ' ')" -eq 1 ] || fail "reset continued after redirect add failure"
pass "reset-to-DNS port 53 reports firewall add failures"

reset_mock
if Change_iptable unknown; then fail "unknown firewall operation was accepted"; else RUN_STATUS=$?; fi
[ "$RUN_STATUS" -eq 2 ] || fail "unknown operation returned $RUN_STATUS instead of 2"
pass "unknown firewall operations fail closed"
