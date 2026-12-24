#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../../" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/optware-daemon-reload.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
PL_TEST_CALLS="$tmp/calls"
PL_TEST_STATUS=0
export PL_TEST_CALLS PL_TEST_STATUS

cat > "$tmp/process_lifecycle.sh" <<'HELPER'
pl_reload_named()
{
    printf 'CALL:%s\\n' "$1" >> "$PL_TEST_CALLS"
    return "$PL_TEST_STATUS"
}
HELPER

logger()
{
    return 0
}

fail()
{
    echo "Optware daemon reload regression: FAIL: $*" >&2
    exit 1
}

run_service()
{
    service_file=$1
    service_name=$2
    process_name=$3

    sed -n '/^func_reload()/,/^}/p' "$service_file" |
        sed "s|\\. /usr/lib/process_lifecycle[.]sh; then|. \"$tmp/process_lifecycle.sh\"; then|" \
        > "$tmp/func_reload.sh"
    grep -Fq "if ! . \"$tmp/process_lifecycle.sh\"; then" "$tmp/func_reload.sh" ||
        fail "$service_name reload function did not source the test helper"
    . "$tmp/func_reload.sh"

    SVC_NAME=$service_name
    for result in "0:0" "1:1" "2:2"; do
        expected=${result%%:*}
        PL_TEST_STATUS=${result#*:}
        : > "$PL_TEST_CALLS"
        if output=$(func_reload); then
            actual=0
        else
            actual=$?
        fi
        [ "$actual" -eq "$expected" ] ||
            fail "$service_name reload returned $actual for helper status $PL_TEST_STATUS"
        [ "$(cat "$PL_TEST_CALLS")" = "CALL:$process_name" ] ||
            fail "$service_name reload used the wrong process identity"
        case "$expected" in
            0)
                printf '%s\\n' "$output" | grep -Fq '[  OK  ]' ||
                    fail "$service_name omitted success output"
                if printf '%s\\n' "$output" | grep -Fq '[FAILED]'; then
                    fail "$service_name reported failure after accepted HUP"
                fi ;;
            *)
                printf '%s\\n' "$output" | grep -Fq '[FAILED]' ||
                    fail "$service_name hid an unconfirmed HUP"
                if printf '%s\\n' "$output" | grep -Fq '[  OK  ]'; then
                    fail "$service_name reported success for helper status $expected"
                fi ;;
        esac
    done

    sed "s|\\. \"$tmp/process_lifecycle.sh\"; then|. \"$tmp/missing-helper\"; then|" \
        "$tmp/func_reload.sh" > "$tmp/func_reload-missing.sh"
    . "$tmp/func_reload-missing.sh"
    if func_reload >/dev/null; then
        fail "$service_name accepted an unavailable lifecycle helper"
    else
        actual=$?
    fi
    [ "$actual" -eq 1 ] || fail "$service_name helper-load failure returned $actual"
}

run_service "$repo_root/trunk/user/optware/K95aria2" "Aria2" "aria2c"
run_service "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon" "transmission-daemon"

echo "Optware daemon reload hooks propagate identity-bound HUP delivery results: PASS"
