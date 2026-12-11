#!/bin/sh
set -eu

TEST_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
SQM_LIB_DIR="$TEST_DIR/../files/usr/lib/sqm"
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/sqm-profile-start.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
EVENT_LOG="$TMP_DIR/commands"
export EVENT_LOG

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

run_ipt_wrapper_status_test() {
    (
        set +u
        . "$SQM_LIB_DIR/functions.sh"
        set -u
        OUTPUT_TARGET=/dev/null
        sqm_trace() { :; }
        iptables() {
            printf "IPV4:%s\n" "$*" >> "$EVENT_LOG"
            case " $* " in
                *" -D "*)
                    [ "${IPT_FAIL_DELETE_FAMILY:-}" != ipv4 ] || return "${IPT_FAIL_DELETE_STATUS:-51}"
                    return 0
                    ;;
            esac
            [ "${IPT_FAIL_FAMILY:-}" != ipv4 ] &&
                [ "${IPT_FAIL_FAMILY:-}" != both ] || return "${IPT_FAIL_STATUS:-41}"
            return 0
        }
        ip6tables() {
            printf "IPV6:%s\n" "$*" >> "$EVENT_LOG"
            case " $* " in
                *" -D "*)
                    [ "${IPT_FAIL_DELETE_FAMILY:-}" != ipv6 ] || return "${IPT_FAIL_DELETE_STATUS:-52}"
                    return 0
                    ;;
            esac
            [ "${IPT_FAIL_FAMILY:-}" != ipv6 ] &&
                [ "${IPT_FAIL_FAMILY:-}" != both ] || return "${IPT_FAIL_STATUS:-42}"
            return 0
        }

        : > "$EVENT_LOG"
        IPT_FAIL_FAMILY=ipv4
        if ipt -t mangle -A TEST_CHAIN -j ACCEPT; then actual=0; else actual=$?; fi
        [ "$actual" -eq 41 ] || fail "ipt lost IPv4 failure status=$actual expected=41"
        grep -Fq "IPV4:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv4 add was not attempted"
        grep -Fq "IPV6:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" ||
            fail "ipt skipped IPv6 after an IPv4 add failure"

        : > "$EVENT_LOG"
        IPT_FAIL_FAMILY=ipv6
        if ipt -t mangle -A TEST_CHAIN -j ACCEPT; then actual=0; else actual=$?; fi
        [ "$actual" -eq 42 ] || fail "ipt lost IPv6 failure status=$actual expected=42"
        grep -Fq "IPV4:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv4 add was not attempted before IPv6"
        grep -Fq "IPV6:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv6 add was not attempted"

        : > "$EVENT_LOG"
        IPT_FAIL_FAMILY=both
        if ipt -t mangle -A TEST_CHAIN -j ACCEPT; then actual=0; else actual=$?; fi
        [ "$actual" -eq 41 ] || fail "ipt did not preserve the first family failure (status=$actual)"
        grep -Fq "IPV4:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv4 failure was not attempted"
        grep -Fq "IPV6:-t mangle -A TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv6 failure was not attempted"

        : > "$EVENT_LOG"
        IPT_FAIL_FAMILY=
        IPT_FAIL_DELETE_FAMILY=ipv4
        if ipt -t mangle -D TEST_CHAIN -j ACCEPT; then actual=0; else actual=$?; fi
        [ "$actual" -eq 51 ] || fail "ipt delete did not preserve IPv4 cleanup error (status=$actual)"
        grep -Fq "IPV4:-t mangle -D TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv4 delete was not attempted"
        grep -Fq "IPV6:-t mangle -D TEST_CHAIN -j ACCEPT" "$EVENT_LOG" || fail "IPv6 delete was skipped after IPv4 failure"

        : > "$EVENT_LOG"
        IPT_FAIL_DELETE_FAMILY=
        if ipt -t mangle -A TEST_CHAIN -j ACCEPT; then actual=0; else actual=$?; fi
        [ "$actual" -eq 0 ] || fail "successful ipt returned status=$actual"
    )
}

run_ipt_wrapper_status_test

run_diffserv_failure_test() {
    (
        set +u
        . "$SQM_LIB_DIR/functions.sh"
        set -u
        OUTPUT_TARGET=/dev/null
        sqm_trace() { :; }
        TC_FILTER_CALL=0
        FAIL_TC_FILTER_CALL=0
        tc_filter_test() {
            TC_FILTER_CALL=$((TC_FILTER_CALL + 1))
            printf 'FILTER:%s\n' "$*" >> "$EVENT_LOG"
            if [ "$FAIL_TC_FILTER_CALL" -ne 0 ] &&
               [ "$TC_FILTER_CALL" -eq "$FAIL_TC_FILTER_CALL" ]; then
                return 66
            fi
            return 0
        }
        TC=tc_filter_test

        for failed_call in 1 2 3 16; do
            TC_FILTER_CALL=0
            FAIL_TC_FILTER_CALL=$failed_call
            : > "$EVENT_LOG"
            if diffserv eth0; then actual=0; else actual=$?; fi
            [ "$actual" -eq 66 ] || fail "diffserv filter $failed_call status=$actual expected=66"
            [ "$TC_FILTER_CALL" -eq "$failed_call" ] ||
                fail "diffserv continued after filter $failed_call failed (calls=$TC_FILTER_CALL)"
        done

        TC_FILTER_CALL=0
        FAIL_TC_FILTER_CALL=0
        diffserv eth0
        [ "$TC_FILTER_CALL" -eq 16 ] || fail "diffserv success installed $TC_FILTER_CALL filters expected=16"
    )
}

run_diffserv_failure_test

tc_test() {
    printf 'TC:%s\n' "$*" >> "$EVENT_LOG"
    if [ "${1:-}" = qdisc ] && [ "${2:-}" = add ] &&
       [ "${3:-}" = dev ] && [ "${4:-}" = "${IFACE:-}" ]; then
        case "${FAIL_TC_KIND:-}:${5:-}" in
            egress:root)
                return "${FAIL_TC_STATUS:-61}"
                ;;
            ingress:handle)
                [ "${6:-}" = "ffff:" ] &&
                    return "${FAIL_TC_STATUS:-62}"
                ;;
        esac
    fi
    return 0
}

ip_test() {
    printf 'IP:%s\n' "$*" >> "$EVENT_LOG"
    return 0
}

# All five in-tree profiles must stop at the first failed qdisc operation.
# The startup coordinator relies on sqm_start's nonzero result to roll back
# the partial state and retain/remove the state marker appropriately.
run_profile_failure_test() {
    profile=$1
    (
        . "$SQM_LIB_DIR/functions.sh"
        SQM_STATE_DIR="$TMP_DIR/state"
        # The upstream defaults file intentionally assumes unset variables
        # are empty. Temporarily disable nounset while sourcing it, then keep
        # strict checking enabled for the test and shaper code.
        set +u
        . "$SQM_LIB_DIR/defaults.sh"
        set -u
        . "$SQM_LIB_DIR/$profile"

        IFACE=eth0
        SCRIPT=$profile
        DEV=
        UPLINK=10000
        DOWNLINK=0
        QDISC=fq_codel
        TC=tc_test
        IP=ip_test

        sqm_debug() { :; }
        sqm_error() { :; }
        sqm_warn() { :; }
        do_modules() { return 0; }
        verify_qdisc() { return 0; }
        sqm_prepare_ifb() { DEV=ifb4eth0; return 0; }
        IPT_CALL=0
        ipt() {
            IPT_CALL=$((IPT_CALL + 1))
            printf 'IPT:%s\n' "$*" >> "$EVENT_LOG"
            if [ "${FAIL_IPT_CALL:-0}" -ne 0 ] &&
               [ "$IPT_CALL" -eq "$FAIL_IPT_CALL" ]; then
                return "${FAIL_IPT_STATUS:-63}"
            fi
            return 0
        }
        get_stab_string() { :; }
        get_cake_lla_string() { :; }
        get_htb_quantum() { echo 300; }
        get_htb_burst() { echo 1600; }
        get_htb_adsll_string() { :; }
        get_limit() { :; }
        get_target() { :; }
        get_ecn() { :; }
        get_flows() { :; }
        get_quantum() { :; }
        get_mtu() { echo 1500; }
        get_burst() { echo 1514; }
        diffserv() { return 0; }

        : > "$EVENT_LOG"
        FAIL_TC_KIND=egress
        FAIL_TC_STATUS=61
        UPLINK=10000
        DOWNLINK=0
        if sqm_start; then actual=0; else actual=$?; fi
        [ "$actual" -eq 61 ] ||
            fail "$profile egress failure status=$actual expected=61"
        if grep -q '^TC:filter add ' "$EVENT_LOG"; then
            fail "$profile continued after failed egress qdisc creation"
        fi

        : > "$EVENT_LOG"
        FAIL_TC_KIND=ingress
        FAIL_TC_STATUS=62
        UPLINK=0
        DOWNLINK=10000
        DEV=
        if sqm_start; then actual=0; else actual=$?; fi
        [ "$actual" -eq 62 ] ||
            fail "$profile ingress failure status=$actual expected=62"
        if grep -q '^TC:filter add ' "$EVENT_LOG" ||
           grep -q '^IP:link set dev ifb4eth0 up' "$EVENT_LOG"; then
            fail "$profile continued after failed ingress qdisc creation"
        fi

        # simple.qos additionally installs the packet-mark iptables rules
        # required by its class filters; a failed setup must block shaping.
        case "$profile" in
            simple.qos)
                : > "$EVENT_LOG"
                unset FAIL_TC_KIND
                IPT_CALL=0
                FAIL_IPT_CALL=3
                FAIL_IPT_STATUS=63
                UPLINK=10000
                DOWNLINK=0
                if sqm_start; then actual=0; else actual=$?; fi
                [ "$actual" -eq 63 ] ||
                    fail "$profile iptables setup status=$actual expected=63"
                [ "$IPT_CALL" -eq 3 ] ||
                    fail "$profile continued installing iptables rules after failure (calls=$IPT_CALL)"
                if grep -q '^TC:qdisc add ' "$EVENT_LOG"; then
                    fail "$profile shaped traffic after iptables setup failed"
                fi
                ;;
        esac
    )
}

for profile in \
    layer_cake.qos piece_of_cake.qos simple.qos simplest.qos simplest_tbf.qos; do
    run_profile_failure_test "$profile"
done

echo "SQM shaper command failure propagation regression: PASS"
