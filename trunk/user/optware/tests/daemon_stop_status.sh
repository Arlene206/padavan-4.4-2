#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../../" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/optware-daemon-stop.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
PL_TEST_CALLS="$tmp/calls"
PL_TEST_STATUS=0
export PL_TEST_CALLS PL_TEST_STATUS

cat > "$tmp/process_lifecycle.sh" <<'HELPER'
pl_stop_named()
{
    printf '%s %s %s\n' "$1" "$2" "$3" >> "$PL_TEST_CALLS"
    return "$PL_TEST_STATUS"
}
HELPER

logger()
{
    return 0
}

fail()
{
    echo "Optware daemon stop regression: FAIL: $*" >&2
    exit 1
}

run_service()
{
    service_file=$1
    service_name=$2
    process_name=$3
    term_wait=$4

    sed -n '/^func_stop()/,/^}/p' "$service_file" |
        sed "s|\\. /usr/lib/process_lifecycle[.]sh; then|. \"$tmp/process_lifecycle.sh\"; then|" \
        > "$tmp/func_stop.sh"
    grep -Fq "if ! . \"$tmp/process_lifecycle.sh\"; then" "$tmp/func_stop.sh" ||
        fail "$service_name stop function did not source the test helper"
    . "$tmp/func_stop.sh"

    SVC_NAME=$service_name
    : > "$PL_TEST_CALLS"
    PL_TEST_STATUS=0
    func_stop >/dev/null || fail "$service_name stop rejected a successful helper result"
    [ "$(cat "$PL_TEST_CALLS")" = "$process_name $term_wait 2" ] ||
        fail "$service_name did not pass its process identity and wait bounds"

    : > "$PL_TEST_CALLS"
    PL_TEST_STATUS=1
    if func_stop >/dev/null; then
        fail "$service_name accepted an unconfirmed stop"
    fi
    [ "$(cat "$PL_TEST_CALLS")" = "$process_name $term_wait 2" ] ||
        fail "$service_name omitted the process stop call on failure"

    : > "$PL_TEST_CALLS"
    PL_TEST_STATUS=2
    if func_stop >/dev/null; then
        fail "$service_name accepted an UNKNOWN process state"
    fi
    [ "$(cat "$PL_TEST_CALLS")" = "$process_name $term_wait 2" ] ||
        fail "$service_name omitted the process stop call on UNKNOWN"
}

run_service "$repo_root/trunk/user/optware/K95aria2" "Aria2" "aria2c" 10
run_service "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon" "transmission-daemon" 20

echo "Optware daemon stop hooks propagate identity-bound stop failures: PASS"
