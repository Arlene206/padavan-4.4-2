#!/bin/sh
set -eu

test_dir=$(mktemp -d /tmp/adbyby-ip-rule-test.XXXXXX)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
source_file="$repo_root/trunk/user/adbyby/adbyby.sh"
functions_file="$test_dir/functions.sh"
command_log="$test_dir/commands.log"
: > "$command_log"

sed -n \
    -e '/^adbyby_read_static_ip_rules_count()/,/^}/p' \
    -e '/^add_rule()/,/^}/p' \
    "$source_file" > "$functions_file"
. "$functions_file"

# Keep this test cap synchronized with the production source contract.
ADBYBY_MAX_STATIC_IP_RULES=64

PROG_PATH="$test_dir/adbyby"
mkdir -p "$PROG_PATH"
ipt_n='iptables -t nat'
adbyby_ip_x=1
wan_mode=0

nvram()
{
    [ "$1" = get ] || return 2
    case "$2" in
        adbybyip_staticnum_x)
            printf '%s' "${ADBYBY_TEST_COUNT_VALUE:-}"
            return "${ADBYBY_TEST_COUNT_STATUS:-0}"
            ;;
        adbybyip_ip_x*|adbybyip_ip_road_x*) return 0 ;;
        *) return 2 ;;
    esac
}
ipset() { printf 'ipset %s\n' "$*" >> "$command_log"; return 0; }
iptables() { printf 'iptables %s\n' "$*" >> "$command_log"; return 0; }
logger() { :; }
ip_rule() { printf 'ip_rule\n' >> "$command_log"; return 0; }
adbyby_abort_rule_setup() { printf 'abort %s\n' "$*" >> "$command_log"; return 1; }
save_adbyby_rule_snapshot() { return 0; }

fail() { echo "Adbyby per-client rule regression: FAIL: $*" >&2; exit 1; }
assert_no_firewall_mutation()
{
    [ ! -s "$command_log" ] || fail "$1 touched ipset/iptables before NVRAM preflight completed"
}
expect_add_rule_failure()
{
    expected_status=$1
    description=$2
    : > "$command_log"
    if add_rule; then
        fail "$description was accepted"
    else
        actual_status=$?
    fi
    [ "$actual_status" -eq "$expected_status" ] || fail "$description returned $actual_status, expected $expected_status"
    assert_no_firewall_mutation "$description"
}

# A backend error must remain visible; it cannot become a zero-row table.
ADBYBY_TEST_COUNT_VALUE=3
ADBYBY_TEST_COUNT_STATUS=47
expect_add_rule_failure 47 'NVRAM count read failure'

# Malformed and excessive counts must be rejected before any firewall rule is created.
ADBYBY_TEST_COUNT_STATUS=0
ADBYBY_TEST_COUNT_VALUE=64x
expect_add_rule_failure 22 'malformed rule count'
ADBYBY_TEST_COUNT_VALUE=-1
expect_add_rule_failure 22 'negative rule count'
ADBYBY_TEST_COUNT_VALUE=65
expect_add_rule_failure 22 'rule count above the UI limit'
ADBYBY_TEST_COUNT_VALUE=999999999999999999999999999999
expect_add_rule_failure 22 'overflowing rule count'

# The UI maximum remains accepted, and leading zeroes are normalized safely.
ADBYBY_TEST_COUNT_VALUE=00064
adbyby_read_static_ip_rules_count || fail '64-rule boundary was rejected'
[ "$adbyby_static_ip_rules_count" = 64 ] || fail '64-rule boundary was not normalized'
ADBYBY_TEST_COUNT_VALUE=
adbyby_read_static_ip_rules_count || fail 'empty legacy count should mean zero'
[ "$adbyby_static_ip_rules_count" = 0 ] || fail 'empty legacy count did not default to zero'

# Disabled legacy selector skips table access; unknown selector fails closed.
adbyby_ip_x=0
ADBYBY_TEST_COUNT_STATUS=47
adbyby_read_static_ip_rules_count || fail 'disabled per-client policy read the table'
[ "$adbyby_static_ip_rules_count" = 0 ] || fail 'disabled per-client policy did not produce zero rows'
adbyby_ip_x=2
expect_add_rule_failure 22 'invalid per-client selector'

echo 'Adbyby per-client NVRAM count bounds and fail-closed firewall preflight: PASS'
