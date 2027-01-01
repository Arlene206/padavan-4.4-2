#!/bin/sh
set -eu

REPO_ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
SCRIPT="$REPO_ROOT/trunk/user/xTun/xTun.sh"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/xtun-lifecycle.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
BIN_DIR="$TMP_DIR/bin"
EVENT_LOG="$TMP_DIR/events"
mkdir -p "$BIN_DIR"
XTUN_ACL_TMP_DIR="$TMP_DIR/acl-tmp"
mkdir "$XTUN_ACL_TMP_DIR"
export EVENT_LOG

cat > "$BIN_DIR/nvram" <<'EOF_NVRAM'
#!/bin/sh
[ "$1" = get_checked ] || exit 2
[ "${XTUN_NVRAM_FAIL_KEY:-}" != "$2" ] || exit "${XTUN_NVRAM_FAIL_STATUS:-47}"
case "$2" in
    xTun_iface) printf '%s\n' "${XTUN_IFACE:-tun0}" ;;
    xTun_cidr) printf '%s\n' "${XTUN_CIDR:-10.8.0.0/24}" ;;
    xTun_server) printf '%s\n' "${XTUN_SERVER:-vpn.example.test}" ;;
    xTun_port) printf '%s\n' "${XTUN_PORT:-443}" ;;
    xTun_tcp) printf '%s\n' "${XTUN_TCP:-1}" ;;
    xTun_key) printf '%s\n' "${XTUN_KEY:-test key}" ;;
    xTun_dns) printf '%s\n' "${XTUN_DNS-1.1.1.1}" ;;
    xTun_black_list) printf '%s\n' "${XTUN_BLACK_LIST:-}" ;;
    *) exit 1 ;;
esac
EOF_NVRAM
chmod 755 "$BIN_DIR/nvram"
PATH="$BIN_DIR:$PATH"
export PATH

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

# Sourcing the entry-point with no command prints usage but leaves its
# lifecycle functions available for deterministic, command-free tests.
set --
. "$SCRIPT"

# Read all configuration through the checked CLI before the production
# network functions are exercised. A backend failure must not publish a
# partial snapshot as if missing values were legitimate empty strings.
XTUN_CONFIG_LOADED=0
xtun_load_config || fail "checked NVRAM snapshot did not load"
[ "$IFACE" = "tun0" ] || fail "checked NVRAM snapshot lost interface value"
[ "$KEY" = "test key" ] || fail "checked NVRAM snapshot lost key value"

# Exercise the production network setup before replacing net_start with the
# lifecycle orchestrator stub below. The procfs root is redirected only
# inside this host fixture; command functions inject a deterministic iptables
# failure so a later successful route flush cannot hide it.
XTUN_PROC_CONF_ROOT="$TMP_DIR/proc-conf"
mkdir -p "$XTUN_PROC_CONF_ROOT/lo"
printf '1\n' > "$XTUN_PROC_CONF_ROOT/lo/rp_filter"
XTUN_NETWORK_LOG="$TMP_DIR/network-commands"
: > "$XTUN_NETWORK_LOG"
sysctl() {
    printf 'sysctl %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    return 0
}
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    [ "${XTUN_FAIL_MATCH:-}" != "$*" ] || return "${XTUN_FAIL_STATUS:-53}"
    return 0
}
ipset() {
    printf 'ipset %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    if [ -n "${XTUN_FAIL_IPSET_ENTRY:-}" ] &&
       [ "$2" = "$SETNAME" ] &&
       [ "$3" = "$XTUN_FAIL_IPSET_ENTRY" ]; then
        return "${XTUN_FAIL_IPSET_STATUS:-61}"
    fi
    return 0
}
ip() {
    printf 'ip %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    case "$*" in
        "rule list")
            [ -z "${XTUN_IP_RULE_LIST:-}" ] || printf '%s\n' "$XTUN_IP_RULE_LIST"
            return 0
            ;;
        "route list table 200")
            if [ "${XTUN_IP_ROUTE_TABLE_STATUS:-0}" -ne 0 ]; then
                return "$XTUN_IP_ROUTE_TABLE_STATUS"
            fi
            [ -z "${XTUN_IP_ROUTE_TABLE_LIST:-}" ] || printf '%s\n' "$XTUN_IP_ROUTE_TABLE_LIST"
            return 0
            ;;
        "route list")
            [ -z "${XTUN_IP_ROUTE_LIST:-}" ] || printf '%s\n' "$XTUN_IP_ROUTE_LIST"
            return 0
            ;;
        *) return 0 ;;
    esac
}
XTUN_FAIL_MATCH='-t nat -A xTun -o tun0 -j MASQUERADE'
XTUN_FAIL_STATUS=53
if net_start; then
    fail "net_start hid a failed NAT rule installation"
else
    network_status=$?
    [ "$network_status" -eq 53 ] || fail "net_start changed NAT rule error to $network_status"
fi
grep -Fqx 'iptables -t nat -A xTun -o tun0 -j MASQUERADE' "$XTUN_NETWORK_LOG" ||
    fail "net_start did not reach the injected NAT rule failure"
! grep -Fq 'iptables -t nat -A POSTROUTING -j xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start continued after the NAT rule failure"
! grep -q '^ip ' "$XTUN_NETWORK_LOG" ||
    fail "net_start mutated routes after the NAT rule failure"
[ "$(cat "$XTUN_PROC_CONF_ROOT/lo/rp_filter")" = "0" ] ||
    fail "net_start did not apply the rp_filter setting through the test root"
unset XTUN_FAIL_MATCH XTUN_FAIL_STATUS
echo "xTun network start propagates first firewall setup failure: PASS"

# Policy-table cleanup must compare the complete lookup token. A substring
# match on "xTun" must never delete rules owned by xTun_backup or xTun2.
XTUN_IP_RULE_LIST=$(printf '%s\n' \
    '100: from all lookup xTun' \
    '101: from all lookup xTun_backup' \
    '102: from all lookup xTun2')
export XTUN_IP_RULE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start failed while cleaning policy rules: $network_status"
fi
grep -Fqx 'ip rule del prio 100' "$XTUN_NETWORK_LOG" ||
    fail "net_start did not remove the stale xTun policy rule"
! grep -Fq 'ip rule del prio 101' "$XTUN_NETWORK_LOG" ||
    fail "net_start removed the unrelated xTun_backup policy rule"
! grep -Fq 'ip rule del prio 102' "$XTUN_NETWORK_LOG" ||
    fail "net_start removed the unrelated xTun2 policy rule"
unset XTUN_IP_RULE_LIST
echo "xTun policy cleanup matches complete route-table names: PASS"
# Existing chains must never be flushed while a parent hook remains attached.
# The create failure is expected for an existing chain; a failed detach is not.
: > "$XTUN_NETWORK_LOG"
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    case "$*" in
        "-t nat -N xTun") return 1 ;;
        "-t nat -S")
            printf '%s\n' '-N xTun' '-A POSTROUTING -j xTun'
            return 0
            ;;
        "-t nat -D POSTROUTING -j xTun") return 65 ;;
    esac
    return 0
}
if net_start; then
    fail "net_start hid a failed NAT hook detach"
else
    network_status=$?
    [ "$network_status" -eq 65 ] || fail "net_start changed NAT hook detach status to $network_status"
fi
! grep -Fq 'iptables -t nat -F xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start flushed NAT chain while POSTROUTING still referenced it"
! grep -Fq 'iptables -t nat -Z xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start zeroed NAT chain while POSTROUTING still referenced it"
! grep -Fq 'iptables -t nat -A xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start appended to NAT chain after detach failed"

: > "$XTUN_NETWORK_LOG"
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    case "$*" in
        "-N xTun") return 1 ;;
        "-t filter -S")
            printf '%s\n' '-N xTun' '-A FORWARD -j xTun'
            return 0
            ;;
        "-t filter -D FORWARD -j xTun") return 66 ;;
    esac
    return 0
}
if net_start; then
    fail "net_start hid a failed filter hook detach"
else
    network_status=$?
    [ "$network_status" -eq 66 ] || fail "net_start changed filter hook detach status to $network_status"
fi
! grep -Fq 'iptables -t filter -F xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start flushed filter chain while FORWARD still referenced it"
! grep -Fq 'iptables -t filter -Z xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start zeroed filter chain while FORWARD still referenced it"

: > "$XTUN_NETWORK_LOG"
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    case "$*" in
        "-t mangle -N xTun") return 1 ;;
        "-t mangle -S")
            printf '%s\n' '-N xTun' '-A PREROUTING -j xTun' '-A OUTPUT -j xTun'
            return 0
            ;;
        "-t mangle -D PREROUTING -j xTun") return 67 ;;
    esac
    return 0
}
if net_start; then
    fail "net_start hid a failed mangle hook detach"
else
    network_status=$?
    [ "$network_status" -eq 67 ] || fail "net_start changed mangle hook detach status to $network_status"
fi
! grep -Fq 'iptables -t mangle -F xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start flushed mangle chain while PREROUTING still referenced it"
! grep -Fq 'iptables -t mangle -Z xTun' "$XTUN_NETWORK_LOG" ||
    fail "net_start zeroed mangle chain while PREROUTING still referenced it"
echo "xTun network start keeps referenced firewall chains intact after detach failure: PASS"
 
# The DNS route exists only when both destination and device tokens match.
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    return 0
}
XTUN_IP_RULE_LIST=
XTUN_IP_ROUTE_LIST=$(printf '%s\n' \
    '1.1.1.1 dev tun0x scope link' \
    '1.1.1.10 dev tun0 scope link')
export XTUN_IP_RULE_LIST XTUN_IP_ROUTE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected unrelated near-match routes: $network_status"
fi
grep -Fqx 'ip route add 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_start mistook a prefix device/destination for the exact DNS route"

XTUN_IP_ROUTE_LIST='1.1.1.1 dev tun0 scope link'
export XTUN_IP_ROUTE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected an exact existing DNS route: $network_status"
fi
! grep -Fq 'ip route add 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_start duplicated an exact existing DNS route"

# An empty optional DNS setting must not generate an invalid empty route.
DNS=
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected an empty optional DNS setting: $network_status"
fi
! grep -Fqx 'ip route list' "$XTUN_NETWORK_LOG" ||
    fail "net_start queried routes for an unset DNS destination"
! grep -Fqx 'ip route add  dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_start attempted to add an empty DNS route destination"
grep -Fqx 'ip route add default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "empty DNS setting skipped the required tunnel default route"
DNS=1.1.1.1

XTUN_IP_ROUTE_LIST='1.1.1.1 dev tun0x scope link'
export XTUN_IP_ROUTE_LIST
: > "$XTUN_NETWORK_LOG"
if net_stop; then
    :
else
    network_status=$?
    fail "net_stop treated a near-match DNS route as its own: $network_status"
fi
! grep -Fq 'ip route del 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_stop attempted to delete a DNS route on a different interface"

XTUN_IP_ROUTE_LIST='1.1.1.1 dev tun0 scope link'
export XTUN_IP_ROUTE_LIST
: > "$XTUN_NETWORK_LOG"
if net_stop; then
    :
else
    network_status=$?
    fail "net_stop failed to delete the exact DNS route: $network_status"
fi
grep -Fqx 'ip route del 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_stop did not delete the exact DNS route"

XTUN_IP_ROUTE_LIST='1.1.1.1 via 192.0.2.1 dev tun0'
export XTUN_IP_ROUTE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected a DNS gateway route snapshot: $network_status"
fi
grep -Fqx 'ip route add 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "net_start mistook a DNS gateway route for its direct host route"

: > "$XTUN_NETWORK_LOG"
if xtun_delete_dns_route; then
    :
else
    network_status=$?
    fail "DNS teardown rejected a gateway route snapshot: $network_status"
fi
! grep -Fqx 'ip route del 1.1.1.1 dev tun0' "$XTUN_NETWORK_LOG" ||
    fail "DNS teardown deleted a gateway route it did not install"
unset XTUN_IP_ROUTE_LIST

# Bundled iproute2 renders numeric marks canonically (0x23/0x23). Recognize
# that exact rule, but do not confuse longer table IDs or a different mask.
XTUN_IP_RULE_LIST='100: from all fwmark 0x23/0x23 lookup 200'
export XTUN_IP_RULE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected an exact existing fwmark rule: $network_status"
fi
! grep -Fqx 'ip rule add fwmark 0x23/0x23 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start duplicated the exact existing fwmark rule"

XTUN_IP_RULE_LIST='101: from all fwmark 0x23/0x23 lookup 2001'
export XTUN_IP_RULE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected a near-match fwmark table: $network_status"
fi
grep -Fqx 'ip rule add fwmark 0x23/0x23 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start treated lookup table 2001 as table 200"

XTUN_IP_RULE_LIST='102: from all fwmark 0x23/0x22 lookup 200'
export XTUN_IP_RULE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected a near-match fwmark mask: $network_status"
fi
grep -Fqx 'ip rule add fwmark 0x23/0x23 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start treated a different fwmark mask as its own rule"
unset XTUN_IP_RULE_LIST
echo "xTun fwmark route lookup matches exact normalized iproute2 tokens: PASS"
echo "xTun DNS route detection matches exact destination and device tokens: PASS"

# Default-route operations must match an exact "dev" token and be idempotent.
XTUN_IP_ROUTE_TABLE_LIST='default dev tun0x scope link'
export XTUN_IP_ROUTE_TABLE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected a near-match default route: $network_status"
fi
grep -Fqx 'ip route add default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start mistook a prefix interface for its default route"

XTUN_IP_ROUTE_TABLE_LIST='default dev tun0 scope link'
export XTUN_IP_ROUTE_TABLE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected an exact existing default route: $network_status"
fi
! grep -Fq 'ip route add default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start duplicated its existing default route"

XTUN_IP_ROUTE_TABLE_LIST='default dev tun0x scope link'
export XTUN_IP_ROUTE_TABLE_LIST
: > "$XTUN_NETWORK_LOG"
if net_stop; then
    :
else
    network_status=$?
    fail "net_stop rejected a near-match default route: $network_status"
fi
! grep -Fq 'ip route del default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_stop attempted to delete a default route on a different interface"

XTUN_IP_ROUTE_TABLE_LIST='default dev tun0 scope link'
export XTUN_IP_ROUTE_TABLE_LIST
: > "$XTUN_NETWORK_LOG"
if net_stop; then
    :
else
    network_status=$?
    fail "net_stop failed to delete its exact default route: $network_status"
fi
grep -Fqx 'ip route del default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_stop did not delete its exact default route"

XTUN_IP_ROUTE_TABLE_LIST='default via 192.0.2.1 dev tun0'
export XTUN_IP_ROUTE_TABLE_LIST
: > "$XTUN_NETWORK_LOG"
if net_start; then
    :
else
    network_status=$?
    fail "net_start rejected a default gateway route snapshot: $network_status"
fi
grep -Fqx 'ip route add default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start mistook a gateway default for its direct route"

: > "$XTUN_NETWORK_LOG"
if xtun_delete_default_route; then
    :
else
    network_status=$?
    fail "default-route teardown rejected a gateway route snapshot: $network_status"
fi
! grep -Fqx 'ip route del default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "default-route teardown deleted a gateway route it did not install"

# A failed route-table snapshot is an error, not proof the route is absent.
XTUN_IP_ROUTE_TABLE_STATUS=68
export XTUN_IP_ROUTE_TABLE_STATUS
: > "$XTUN_NETWORK_LOG"
if net_start; then
    fail "net_start treated a failed route-table query as an absent default route"
else
    network_status=$?
    [ "$network_status" -eq 68 ] || fail "net_start changed route-table query status to $network_status"
fi
! grep -Fq 'ip route add default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_start mutated default routing after route-table query failure"
: > "$XTUN_NETWORK_LOG"
if xtun_delete_default_route; then
    fail "net_stop treated a failed route-table query as an absent route"
else
    network_status=$?
    [ "$network_status" -eq 68 ] || fail "net_stop changed route-table query status to $network_status"
fi
! grep -Fq 'ip route del default dev tun0 table 200' "$XTUN_NETWORK_LOG" ||
    fail "net_stop deleted a default route without a successful snapshot"
unset XTUN_IP_ROUTE_TABLE_STATUS XTUN_IP_ROUTE_TABLE_LIST
echo "xTun default-route matching is exact, idempotent and fail-closed: PASS"




# ACL add/delete must report the first failed entry even when a later
# operation succeeds; all entries are still attempted for complete rollback.
BLACK_LIST="$TMP_DIR/xtun-black-list"
printf '198.51.100.1\n198.51.100.2\n' > "$BLACK_LIST"
XTUN_FAIL_IPSET_ENTRY=198.51.100.1
XTUN_FAIL_IPSET_STATUS=61
: > "$XTUN_NETWORK_LOG"
if acl add; then
    fail "ACL add hid an earlier ipset failure"
else
    acl_status=$?
    [ "$acl_status" -eq 61 ] || fail "ACL add changed first ipset status to $acl_status"
fi
grep -Fqx 'ipset add wall 198.51.100.1 --exist' "$XTUN_NETWORK_LOG" ||
    fail "ACL add skipped first list entry"
grep -Fqx 'ipset add wall 198.51.100.2 --exist' "$XTUN_NETWORK_LOG" ||
    fail "ACL add stopped before attempting remaining list entries"

XTUN_FAIL_IPSET_STATUS=62
: > "$XTUN_NETWORK_LOG"
if acl del; then
    fail "ACL delete hid an earlier ipset failure"
else
    acl_status=$?
    [ "$acl_status" -eq 62 ] || fail "ACL delete changed first ipset status to $acl_status"
fi
grep -Fqx 'ipset del wall 198.51.100.1 --exist' "$XTUN_NETWORK_LOG" ||
    fail "ACL delete skipped first list entry"
grep -Fqx 'ipset del wall 198.51.100.2 --exist' "$XTUN_NETWORK_LOG" ||
    fail "ACL delete stopped before attempting remaining list entries"
unset XTUN_FAIL_IPSET_ENTRY XTUN_FAIL_IPSET_STATUS

# The while compound status is not the read builtin status. A procfs regular
# file that fails on read must be rejected before any ipset mutation.
if [ -f /proc/self/mem ]; then
    BLACK_LIST=/proc/self/mem
    for XTUN_ACL_ACTION in add del; do
        : > "$XTUN_NETWORK_LOG"
        if acl "$XTUN_ACL_ACTION" 2>/dev/null; then
            fail "ACL $XTUN_ACL_ACTION accepted a regular file with a read I/O error"
        else
            acl_read_status=$?
            [ "$acl_read_status" -ne 0 ] || fail "ACL $XTUN_ACL_ACTION returned success after a read I/O error"
        fi
        ! grep -q '^ipset ' "$XTUN_NETWORK_LOG" ||
            fail "ACL $XTUN_ACL_ACTION mutated entries from an unreadable list"
        [ -z "$(ls -A "$XTUN_ACL_TMP_DIR")" ] ||
            fail "ACL $XTUN_ACL_ACTION left a temporary snapshot after read failure"
    done
    BLACK_LIST="$TMP_DIR/xtun-black-list"
fi

# Simulate a source read that yields bytes and then reports EIO. No partial
# blacklist entry may reach ipset, and the private snapshot must be removed.
cat() {
    printf '%s\\n' '198.51.100.99'
    return 74
}
: > "$XTUN_NETWORK_LOG"
if acl add 2>/dev/null; then
    fail "ACL accepted a partially-read blacklist after cat returned an error"
else
    acl_partial_status=$?
    [ "$acl_partial_status" -eq 74 ] || fail "ACL lost the blacklist read failure status"
fi
! grep -q '^ipset ' "$XTUN_NETWORK_LOG" ||
    fail "ACL applied a partial blacklist before confirming the full read"
[ -z "$(ls -A "$XTUN_ACL_TMP_DIR")" ] ||
    fail "ACL left a temporary snapshot after partial-read failure"
unset -f cat
echo "xTun ACL detects full and partial read I/O failures before applying entries: PASS"
echo "xTun ACL preserves first ipset error while attempting every entry: PASS"

# Exercise the real production net_stop before orchestration stubs replace it.
XTUN_NETSTOP_LOG="$TMP_DIR/net-stop-commands"
XTUN_NETSTOP_NAT_HOOK=1
XTUN_NETSTOP_FILTER_HOOK=1
XTUN_NETSTOP_MANGLE_PREROUTING_HOOK=1
XTUN_NETSTOP_MANGLE_OUTPUT_HOOK=1
XTUN_NETSTOP_NAT_CHAIN=1
XTUN_NETSTOP_FILTER_CHAIN=1
XTUN_NETSTOP_MANGLE_CHAIN=1
XTUN_NETSTOP_FAIL_MATCH='-t nat -D POSTROUTING -j xTun'
XTUN_NETSTOP_FAIL_STATUS=63
: > "$XTUN_NETSTOP_LOG"
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETSTOP_LOG"
    case "$*" in
        "-t nat -S")
            [ "$XTUN_NETSTOP_NAT_CHAIN" -eq 0 ] || printf '%s\n' '-N xTun'
            [ "$XTUN_NETSTOP_NAT_HOOK" -eq 0 ] || printf '%s\n' '-A POSTROUTING -j xTun'
            return 0
            ;;
        "-t filter -S")
            [ "$XTUN_NETSTOP_FILTER_CHAIN" -eq 0 ] || printf '%s\n' '-N xTun'
            [ "$XTUN_NETSTOP_FILTER_HOOK" -eq 0 ] || printf '%s\n' '-A FORWARD -j xTun'
            return 0
            ;;
        "-t mangle -S")
            [ "$XTUN_NETSTOP_MANGLE_CHAIN" -eq 0 ] || printf '%s\n' '-N xTun'
            [ "$XTUN_NETSTOP_MANGLE_PREROUTING_HOOK" -eq 0 ] || printf '%s\n' '-A PREROUTING -j xTun'
            [ "$XTUN_NETSTOP_MANGLE_OUTPUT_HOOK" -eq 0 ] || printf '%s\n' '-A OUTPUT -j xTun'
            return 0
            ;;
        "-t nat -D POSTROUTING -j xTun")
            [ "$*" != "$XTUN_NETSTOP_FAIL_MATCH" ] || return "$XTUN_NETSTOP_FAIL_STATUS"
            XTUN_NETSTOP_NAT_HOOK=0
            return 0
            ;;
        "-t filter -D FORWARD -j xTun") XTUN_NETSTOP_FILTER_HOOK=0; return 0 ;;
        "-t mangle -D PREROUTING -j xTun") XTUN_NETSTOP_MANGLE_PREROUTING_HOOK=0; return 0 ;;
        "-t mangle -D OUTPUT -j xTun") XTUN_NETSTOP_MANGLE_OUTPUT_HOOK=0; return 0 ;;
        "-t filter -X xTun") XTUN_NETSTOP_FILTER_CHAIN=0; return 0 ;;
        "-t mangle -X xTun") XTUN_NETSTOP_MANGLE_CHAIN=0; return 0 ;;
        "-t nat -X xTun") return 64 ;;
    esac
    return 0
}
ip() {
    printf 'ip %s\n' "$*" >> "$XTUN_NETSTOP_LOG"
    case "$*" in
        "route list table 200") printf '%s\n' 'default dev tun0 scope link' ;;
        "route list") printf '%s\n' '1.1.1.1 dev tun0 scope link' ;;
        "rule list") printf '%s\n' '100: from all fwmark 0x23/0x23 lookup 200' ;;
    esac
    return 0
}
if net_stop; then
    fail "net_stop hid a failed firewall hook removal"
else
    net_stop_status=$?
    [ "$net_stop_status" -eq 63 ] || fail "net_stop changed first cleanup status to $net_stop_status"
fi
grep -Fqx 'iptables -t nat -D POSTROUTING -j xTun' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop skipped NAT hook removal"
! grep -Fq 'iptables -t nat -F xTun' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop flushed a NAT chain whose hook remained attached"
grep -Fqx 'iptables -t filter -D FORWARD -j xTun' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop skipped filter cleanup after NAT failure"
grep -Fqx 'iptables -t mangle -D OUTPUT -j xTun' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop skipped mangle cleanup after NAT failure"
grep -Fqx 'iptables -t filter -X xTun' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop skipped filter chain removal after its hook was deleted"
grep -Fqx 'ip route flush cache' "$XTUN_NETSTOP_LOG" ||
    fail "net_stop skipped independent route-cache cleanup"

# A repeated stop after all resources are absent remains a successful no-op.
: > "$XTUN_NETSTOP_LOG"
iptables() {
    printf 'iptables %s\n' "$*" >> "$XTUN_NETSTOP_LOG"
    case "$*" in
        "-t nat -S"|"-t filter -S"|"-t mangle -S") return 0 ;;
    esac
    return 0
}
ip() {
    printf 'ip %s\n' "$*" >> "$XTUN_NETSTOP_LOG"
    case "$*" in
        "route list table 200"|"route list"|"rule list") return 0 ;;
    esac
    return 0
}
if net_stop; then
    :
else
    fail "net_stop reported failure for already-absent resources"
fi
if grep -E 'iptables .* -[DFX] |ip route del|ip rule del' "$XTUN_NETSTOP_LOG"; then
    fail "net_stop mutated already-absent resources"
fi
grep -Fqx 'ip route flush cache' "$XTUN_NETSTOP_LOG" ||
    fail "idempotent stop skipped route-cache flush"

# If checked configuration reads fail during stop, still clean the static
# firewall hooks, but skip interface-specific route mutation.
XTUN_ROUTE_CONFIG_AVAILABLE=0
: > "$XTUN_NETSTOP_LOG"
if net_stop; then :; else fail "net_stop failed while only route configuration was unknown"; fi
grep -q '^iptables ' "$XTUN_NETSTOP_LOG" ||
    fail "route-unknown teardown skipped configuration-independent firewall cleanup"
netstop_ip_count=$(grep -c '^ip ' "$XTUN_NETSTOP_LOG" || :)
[ "$netstop_ip_count" -eq 1 ] ||
    fail "route-unknown teardown attempted route-specific operations"
grep -Fqx 'ip route flush cache' "$XTUN_NETSTOP_LOG" ||
    fail "route-unknown teardown skipped independent route-cache flush"
XTUN_ROUTE_CONFIG_AVAILABLE=1
echo "xTun network stop skips route mutation when checked config is unknown: PASS"
echo "xTun network stop preserves first error and handles absent resources: PASS"

# Cache invalidation is independent of NVRAM-derived route configuration.
# If the configuration snapshot is unknown, skip route-specific mutations but
# still attempt the cache flush and report its failure.
ip() {
    printf 'ip %s\n' "$*" >> "$XTUN_NETWORK_LOG"
    case "$*" in
        "route flush cache")
            [ "${XTUN_IP_ROUTE_FLUSH_STATUS:-0}" -eq 0 ] || return "$XTUN_IP_ROUTE_FLUSH_STATUS"
            return 0
            ;;
    esac
    return 0
}
XTUN_ROUTE_CONFIG_AVAILABLE=0
XTUN_IP_ROUTE_FLUSH_STATUS=62
export XTUN_ROUTE_CONFIG_AVAILABLE XTUN_IP_ROUTE_FLUSH_STATUS
: > "$XTUN_NETWORK_LOG"
if net_stop; then
    fail "net_stop hid a failed route-cache flush with unavailable config"
else
    network_status=$?
    [ "$network_status" -eq 62 ] || fail "net_stop changed route-cache flush status to $network_status"
fi
grep -Fqx 'ip route flush cache' "$XTUN_NETWORK_LOG" ||
    fail "net_stop skipped config-independent route-cache flush"
if grep -E '^ip (route list table 200|route list|rule list|route del)' "$XTUN_NETWORK_LOG"; then
    fail "net_stop queried or mutated route-specific state without config"
fi
unset XTUN_ROUTE_CONFIG_AVAILABLE XTUN_IP_ROUTE_FLUSH_STATUS
echo "xTun route-cache cleanup runs even when route config is unavailable: PASS"



xTun() {
    printf 'XTUN_CALL\n' >> "$EVENT_LOG"
    for arg do printf 'XTUN_ARG:%s\n' "$arg" >> "$EVENT_LOG"; done
    case "${1:-}:${2:-}" in
        --signal:stop) return "${XTUN_STOP_STATUS:-0}" ;;
        --signal:quit) return "${XTUN_QUIT_STATUS:-0}" ;;
        *) return "${XTUN_START_STATUS:-0}" ;;
    esac
}

net_start() {
    printf 'NET_START\n' >> "$EVENT_LOG"
    return "${NET_START_STATUS:-0}"
}

net_stop() {
    printf 'NET_STOP\n' >> "$EVENT_LOG"
    return "${NET_STOP_STATUS:-0}"
}

acl() {
    printf 'ACL:%s\n' "$1" >> "$EVENT_LOG"
    case "$1" in
        add) return "${ACL_ADD_STATUS:-0}" ;;
        del) return "${ACL_DEL_STATUS:-0}" ;;
        *) return 2 ;;
    esac
}

expect_status() {
    expected=$1
    shift
    if "$@"; then actual=0; else actual=$?; fi
    [ "$actual" -eq "$expected" ] ||
        fail "$*: status=$actual expected=$expected"
}

reset_state() {
    : > "$EVENT_LOG"
    XTUN_CONFIG_LOADED=0
    XTUN_ROUTE_CONFIG_AVAILABLE=1
    XTUN_NVRAM_FAIL_KEY=
    XTUN_NVRAM_FAIL_STATUS=47
    export XTUN_NVRAM_FAIL_KEY XTUN_NVRAM_FAIL_STATUS
    XTUN_START_STATUS=0
    XTUN_STOP_STATUS=0
    XTUN_QUIT_STATUS=0
    NET_START_STATUS=0
    NET_STOP_STATUS=0
    ACL_ADD_STATUS=0
    ACL_DEL_STATUS=0
    export XTUN_START_STATUS XTUN_STOP_STATUS XTUN_QUIT_STATUS
    export NET_START_STATUS NET_STOP_STATUS ACL_ADD_STATUS ACL_DEL_STATUS
}

# A failed checked NVRAM read must stop before starting the daemon or
# publishing any routes/ACL state.
reset_state
XTUN_NVRAM_FAIL_KEY=xTun_iface
XTUN_NVRAM_FAIL_STATUS=47
export XTUN_NVRAM_FAIL_KEY XTUN_NVRAM_FAIL_STATUS
expect_status 47 start
! grep -q '^XTUN_CALL$' "$EVENT_LOG" || fail "start launched the daemon after checked NVRAM failure"
! grep -q '^NET_START$' "$EVENT_LOG" || fail "start configured routes after checked NVRAM failure"
! grep -q '^ACL:add$' "$EVENT_LOG" || fail "start published ACL state after checked NVRAM failure"
[ "$XTUN_CONFIG_LOADED" -eq 0 ] || fail "failed checked NVRAM read published a loaded snapshot"

# A stop with an unavailable configuration must still attempt independent
# firewall cleanup and daemon signaling, while preserving the first error.
reset_state
XTUN_NVRAM_FAIL_KEY=xTun_iface
XTUN_NVRAM_FAIL_STATUS=48
NET_STOP_STATUS=62
export XTUN_NVRAM_FAIL_KEY XTUN_NVRAM_FAIL_STATUS NET_STOP_STATUS
expect_status 48 stop
grep -q '^NET_STOP$' "$EVENT_LOG" || fail "stop skipped configuration-independent firewall cleanup"
grep -q '^ACL:del$' "$EVENT_LOG" || fail "stop skipped ACL teardown attempt"
grep -q '^XTUN_ARG:stop$' "$EVENT_LOG" || fail "stop skipped daemon signal after checked NVRAM failure"

# The executable dispatcher must expose lifecycle failures to its caller.
# Use successful cleanup stubs so the only result is the checked NVRAM error.
cat > "$BIN_DIR/iptables" <<'EOF_IPTABLES'
#!/bin/sh
exit 0
EOF_IPTABLES
cat > "$BIN_DIR/ip" <<'EOF_IP'
#!/bin/sh
exit 0
EOF_IP
cat > "$BIN_DIR/xTun" <<'EOF_XTUN'
#!/bin/sh
exit 0
EOF_XTUN
chmod 755 "$BIN_DIR/iptables" "$BIN_DIR/ip" "$BIN_DIR/xTun"

if XTUN_NVRAM_FAIL_KEY=xTun_iface XTUN_NVRAM_FAIL_STATUS=49 \
    sh "$SCRIPT" stop >/dev/null 2>&1; then
    fail "xTun CLI dispatcher converted a failed stop into success"
else
    cli_status=$?
    [ "$cli_status" -eq 49 ] || fail "xTun CLI changed stop status to $cli_status"
fi
if XTUN_NVRAM_FAIL_KEY= XTUN_NVRAM_FAIL_STATUS=47 sh "$SCRIPT" stop >/dev/null 2>&1; then
    :
else
    cli_status=$?
    fail "xTun CLI changed a successful stop to $cli_status"
fi
if sh "$SCRIPT" unsupported-command >/dev/null 2>&1; then
    fail "xTun CLI accepted an unknown command"
else
    cli_status=$?
    [ "$cli_status" -eq 1 ] || fail "xTun CLI changed unknown-command status to $cli_status"
fi
echo "xTun CLI preserves lifecycle exit status and rejects unknown commands: PASS"

# A failed daemon launch must not configure routes or claim start success.
reset_state
XTUN_START_STATUS=31
export XTUN_START_STATUS
expect_status 31 start
[ "$(grep -c '^XTUN_CALL$' "$EVENT_LOG")" -eq 1 ] || fail "failed launch did not call xTun exactly once"
! grep -q '^NET_START$' "$EVENT_LOG" || fail "routes were configured after daemon launch failed"
! grep -q '^ACL:add$' "$EVENT_LOG" || fail "ACL was installed after daemon launch failed"

# A route/firewall setup failure rolls back the daemon and preserves the
# original setup status despite cleanup failures.
reset_state
NET_START_STATUS=32
NET_STOP_STATUS=71
ACL_DEL_STATUS=72
XTUN_STOP_STATUS=73
export NET_START_STATUS NET_STOP_STATUS ACL_DEL_STATUS XTUN_STOP_STATUS
expect_status 32 start
grep -q '^NET_STOP$' "$EVENT_LOG" || fail "route failure did not trigger net_stop"
grep -q '^ACL:del$' "$EVENT_LOG" || fail "route failure did not trigger ACL cleanup"
grep -q '^XTUN_ARG:stop$' "$EVENT_LOG" || fail "route failure did not stop the tunnel daemon"

# ACL setup is part of startup. Its failure must roll back routing and daemon
# state instead of being hidden by a later successful operation.
reset_state
ACL_ADD_STATUS=33
NET_STOP_STATUS=74
XTUN_STOP_STATUS=75
export ACL_ADD_STATUS NET_STOP_STATUS XTUN_STOP_STATUS
expect_status 33 start
grep -q '^ACL:add$' "$EVENT_LOG" || fail "ACL setup was not attempted"
grep -q '^NET_STOP$' "$EVENT_LOG" || fail "ACL failure did not roll back routes"
grep -q '^ACL:del$' "$EVENT_LOG" || fail "ACL failure did not roll back ACL state"
grep -q '^XTUN_ARG:stop$' "$EVENT_LOG" || fail "ACL failure did not stop the daemon"

# Verify NVRAM values remain single arguments, including a key containing
# spaces, and TCP mode remains an explicit command-line option.
reset_state
start
grep -Fq 'XTUN_ARG:test key' "$EVENT_LOG" || fail "xTun key was split into multiple arguments"
grep -Fq 'XTUN_ARG:-t' "$EVENT_LOG" || fail "TCP mode argument was lost"
[ "$(grep -c '^NET_START$' "$EVENT_LOG")" -eq 1 ] || fail "successful start did not configure routing once"
grep -q '^ACL:add$' "$EVENT_LOG" || fail "successful start did not add the ACL"

# Teardown attempts every action and reports the first error in operation
# order; a later success must not mask an earlier cleanup failure.
reset_state
NET_STOP_STATUS=41
ACL_DEL_STATUS=42
XTUN_STOP_STATUS=43
export NET_STOP_STATUS ACL_DEL_STATUS XTUN_STOP_STATUS
expect_status 41 stop
grep -q '^NET_STOP$' "$EVENT_LOG" || fail "stop skipped route cleanup"
grep -q '^ACL:del$' "$EVENT_LOG" || fail "stop skipped ACL cleanup"
grep -q '^XTUN_ARG:stop$' "$EVENT_LOG" || fail "stop skipped daemon signal"

reset_state
ACL_DEL_STATUS=44
XTUN_STOP_STATUS=45
export ACL_DEL_STATUS XTUN_STOP_STATUS
expect_status 44 stop
grep -q '^XTUN_ARG:stop$' "$EVENT_LOG" || fail "ACL error prevented daemon stop"

reset_state
NET_STOP_STATUS=46
ACL_DEL_STATUS=47
XTUN_QUIT_STATUS=48
export NET_STOP_STATUS ACL_DEL_STATUS XTUN_QUIT_STATUS
expect_status 46 shutdown
grep -q '^XTUN_ARG:quit$' "$EVENT_LOG" || fail "shutdown skipped quit signal"

# Restart must not launch a second daemon when the previous instance's
# teardown failed.
reset_state
NET_STOP_STATUS=49
export NET_STOP_STATUS
expect_status 49 restart
! grep -q '^NET_START$' "$EVENT_LOG" || fail "restart ignored stop failure and started again"
! grep -q '^XTUN_ARG:-i$' "$EVENT_LOG" || fail "restart launched xTun after failed teardown"

# A clean restart stops the old instance before starting the replacement.
reset_state
expect_status 0 restart
[ "$(grep -c '^XTUN_CALL$' "$EVENT_LOG")" -ge 2 ] || fail "restart did not stop then start xTun"
grep -q '^NET_STOP$' "$EVENT_LOG" || fail "restart omitted route teardown"
grep -q '^NET_START$' "$EVENT_LOG" || fail "restart omitted route setup"

echo "xTun orchestration status and rollback regression: PASS"
