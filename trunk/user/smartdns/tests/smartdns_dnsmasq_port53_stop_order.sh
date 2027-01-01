#!/bin/sh
set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
T=$(mktemp -d "/tmp/smartdns-port53-stop.XXXXXX")
trap 'rm -rf "$T"' 0
trap 'exit 1' HUP INT TERM
fail() { echo "SmartDNS port-53 stop regression: FAIL: $*" >&2; exit 1; }
pass() { echo "SmartDNS port-53 stop regression: PASS: $*"; }

SOURCE="$HERE/../smartdns.sh"
sed -n '/^smartdns_restart_dnsmasq()/,/^}/p' "$SOURCE" > "$T/functions.sh"
sed -n '/^Stop_smartdns () {/,/^}/p' "$SOURCE" >> "$T/functions.sh"
[ -s "$T/functions.sh" ] || fail "stop functions were not extracted"
. "$T/functions.sh"

EVENTS="$T/events"
RESTART_STATUS=0
PROCESS_STATE=0
STOP_STATUS=0
RESTORE_STATUS=0
FIREWALL_STATUS=0
DNSMASQ_CLEANUP_STATUS=0

record() { printf '%s\n' "$1" >> "$EVENTS"; }
logger() { :; }
Change_dnsmasq() { record dnsmasq_cleanup; return "$DNSMASQ_CLEANUP_STATUS"; }
Change_iptable() { record firewall_cleanup; return "$FIREWALL_STATUS"; }
smartdns_restart_dnsmasq() { record dnsmasq_restart; return "$RESTART_STATUS"; }
smartdns_process_state() { record process_state; return "$PROCESS_STATE"; }
smartdns_stop_process()
{
    record smartdns_stop
    if [ "$STOP_STATUS" -eq 0 ]; then PROCESS_STATE=1; fi
    return "$STOP_STATUS"
}
smartdns_restore_previous_instance()
{
    record smartdns_restore
    [ "$smartdns_previous_running" = 1 ] || fail "restore attempted without a previously running daemon"
    if [ "$RESTORE_STATUS" -eq 0 ]; then PROCESS_STATE=0; fi
    return "$RESTORE_STATUS"
}
Change_adbyby() { record adbyby_transition; return 0; }

reset_fixture()
{
    : > "$EVENTS"
    RESTART_STATUS=0
    PROCESS_STATE=0
    STOP_STATUS=0
    RESTORE_STATUS=0
    FIREWALL_STATUS=0
    DNSMASQ_CLEANUP_STATUS=0
    smartdns_Ini="$T/smartdns-state.ini"
    printf '%s\n' saved-state > "$smartdns_Ini"
    smartdns_state_saved=1
    smartdns_state_version=managed-v1
    sdns_enable=0
    dnsmasq_md5=not-used-when-state-is-saved
    dnsmasq_Conf="$T/dnsmasq.conf"
    : > "$dnsmasq_Conf"
    hosts_type=SmartDNS
    args=
}

reset_fixture
sdns_ported=6053
Stop_smartdns || fail "non-53 stop failed"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' dnsmasq_cleanup dnsmasq_restart firewall_cleanup smartdns_stop adbyby_transition)" ] ||
    fail "non-53 order changed; SmartDNS must serve DNSMasq during its reload"
[ ! -e "$smartdns_Ini" ] || fail "successful non-53 stop retained saved state"
pass "non-53 upstream keeps current reload-before-daemon-stop ordering"

reset_fixture
sdns_ported=53
Stop_smartdns || fail "port-53 handoff failed"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' dnsmasq_cleanup firewall_cleanup process_state smartdns_stop dnsmasq_restart adbyby_transition)" ] ||
    fail "port-53 handoff attempted to restart DNSMasq before releasing SmartDNS"
[ ! -e "$smartdns_Ini" ] || fail "successful port-53 handoff retained saved state"
pass "port-53 DNSMasq restart occurs only after SmartDNS releases the listener"

reset_fixture
sdns_ported=53
RESTART_STATUS=47
if Stop_smartdns; then status=0; else status=$?; fi
[ "$status" -eq 47 ] || fail "port-53 DNSMasq restart failure returned $status instead of 47"
[ "$(cat "$EVENTS")" = "$(printf '%s\n' dnsmasq_cleanup firewall_cleanup process_state smartdns_stop dnsmasq_restart smartdns_restore)" ] ||
    fail "failed handoff did not restore the previously running SmartDNS instance"
[ "$PROCESS_STATE" -eq 0 ] || fail "failed handoff did not restore DNS service"
[ -e "$smartdns_Ini" ] && [ "$smartdns_state_saved" -eq 1 ] ||
    fail "failed handoff discarded durable state"
pass "failed port-53 reload restores SmartDNS and preserves retry state"

reset_fixture
sdns_ported=53
PROCESS_STATE=1
RESTART_STATUS=47
if Stop_smartdns; then status=0; else status=$?; fi
[ "$status" -eq 47 ] || fail "already-absent daemon changed DNSMasq failure status"
! grep -Fxq smartdns_restore "$EVENTS" || fail "stop relaunched a daemon that was absent before handoff"
[ -e "$smartdns_Ini" ] || fail "failed reload of an already-absent daemon discarded retry state"
pass "failed handoff does not resurrect a previously absent SmartDNS daemon"

reset_fixture
sdns_ported=53
PROCESS_STATE=2
if Stop_smartdns; then status=0; else status=$?; fi
[ "$status" -eq 2 ] || fail "unknown process inventory did not fail closed (status=$status)"
! grep -Fxq smartdns_stop "$EVENTS" || fail "unknown process state allowed a port handoff"
! grep -Fxq dnsmasq_restart "$EVENTS" || fail "unknown process state restarted DNSMasq"
[ -e "$smartdns_Ini" ] || fail "unknown process state discarded saved retry state"
pass "unknown SmartDNS process state aborts port handoff without losing retry state"

reset_fixture
sdns_ported=6053
RESTART_STATUS=47
if Stop_smartdns; then status=0; else status=$?; fi
[ "$status" -eq 47 ] || fail "non-53 DNSMasq reload failure changed status"
! grep -Fxq smartdns_stop "$EVENTS" || fail "non-53 failure stopped the still-serving SmartDNS daemon"
[ -e "$smartdns_Ini" ] || fail "non-53 reload failure discarded saved retry state"
pass "non-53 DNSMasq reload failure retains the currently serving daemon"

echo "SmartDNS port-53 stop ordering regression: PASS"
