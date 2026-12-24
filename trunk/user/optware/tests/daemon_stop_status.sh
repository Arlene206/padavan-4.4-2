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

run_restart_guard()
{
    service_file=$1
    service_name=$2
    sed -n '/^case "$1" in/,$p' "$service_file" > "$tmp/restart_case.sh"
    {
        cat <<'DISPATCH'
#!/bin/sh
func_stop()
{
    printf 'stop\n' >> "$PL_TEST_CALLS"
    return "$PL_TEST_STATUS"
}
func_start()
{
    printf 'start\n' >> "$PL_TEST_CALLS"
    return 0
}
DISPATCH
        cat "$tmp/restart_case.sh"
    } > "$tmp/restart_dispatch.sh"

    for result in "0:0" "1:1" "2:2"; do
        expected=${result%%:*}
        PL_TEST_STATUS=${result#*:}
        : > "$PL_TEST_CALLS"
        if sh "$tmp/restart_dispatch.sh" restart >/dev/null; then
            actual=0
        else
            actual=$?
        fi
        [ "$actual" -eq "$expected" ] ||
            fail "$service_name restart returned $actual after stop status $PL_TEST_STATUS"

        if [ "$PL_TEST_STATUS" -eq 0 ]; then
            expected_calls='stop
start'
        else
            expected_calls='stop'
        fi
        [ "$(cat "$PL_TEST_CALLS")" = "$expected_calls" ] ||
            fail "$service_name restart started a daemon without a confirmed stop"
    done
}

run_service "$repo_root/trunk/user/optware/K95aria2" "Aria2" "aria2c" 10
run_service "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon" "transmission-daemon" 20
run_start_status()
{
    service_file=$1
    service_name=$2
    binary_name=$3
    process_name=$4
    download_path=$5

    (
        grep()
        {
            return 0
        }

        mkdir -p "$tmp/media/AiDisk_a1/$download_path" "$tmp/bin"
        cat > "$tmp/process_lifecycle.sh" <<'HELPER'
pl_process_state()
{
    return "$PL_TEST_STATE"
}
pl_wait_started()
{
    [ "$1" = "$PL_EXPECT_PROCESS" ] || return 2
    printf '%s %s %s %s\n' "$1" "$2" "$3" "$4" >> "$PL_READY_CALLS"
    return "$PL_TEST_READY_STATE"
}
HELPER
        sed -n '/^func_start()/,/^}/p' "$service_file" |
            sed \
                -e "s|/usr/lib/process_lifecycle[.]sh|$tmp/process_lifecycle.sh|g" \
                -e "s|/media/AiDisk_|$tmp/media/AiDisk_|g" \
                -e "s|/sbin/start-stop-daemon|$tmp/bin/start-stop-daemon.disabled|g" \
                -e "s|/opt/home/nobody|$tmp/home/nobody|g" \
                -e "s|/opt/var/log|$tmp/log|g" \
                -e "s|/opt/share/transmission/web|$tmp/share/transmission/web|g" \
                > "$tmp/func_start.sh"
        . "$tmp/func_start.sh"

        SVC_NAME=$service_name
        SVC_PATH="$tmp/bin/$binary_name"
        DIR_CONF="$tmp/$binary_name-conf"
        REL_DLPATH=$download_path
        SVC_ROOT=1
        SVC_PRIORITY=3
        RPC_ACL="127.0.0.1"
        SVC_PROCESS=$process_name
        PL_EXPECT_PROCESS=$process_name
        PL_START_CALLS="$tmp/$binary_name-launches"
        PL_READY_CALLS="$tmp/$binary_name-readiness"
        PL_TEST_READY_STATE=0
        export SVC_PROCESS PL_EXPECT_PROCESS PL_START_CALLS PL_READY_CALLS PL_TEST_READY_STATE

        cat > "$SVC_PATH" <<'LAUNCHER'
#!/bin/sh
printf '%s\n' "$PL_START_STATUS" >> "$PL_START_CALLS"
exit "$PL_START_STATUS"
LAUNCHER
        chmod 755 "$SVC_PATH"

        mkdir()
        {
            last_arg=
            for last_arg in "$@"; do :; done
            if [ "$last_arg" = "$PL_FAIL_MKDIR_PATH" ]; then
                return 73
            fi
            command mkdir "$@"
        }
        PL_FAIL_MKDIR_PATH=$DIR_CONF
        PL_TEST_STATE=1
        PL_TEST_READY_STATE=0
        PL_START_STATUS=0
        export PL_FAIL_MKDIR_PATH PL_TEST_STATE PL_TEST_READY_STATE PL_START_STATUS
        if output=$(func_start); then
            fail "$service_name accepted a failed required-directory creation"
        fi
        case "$output" in
            *"[FAILED]"*) ;;
            *) fail "$service_name did not report a required-directory creation failure" ;;
        esac
        [ ! -s "$PL_START_CALLS" ] ||
            fail "$service_name launched after required-directory creation failed"
        PL_FAIL_MKDIR_PATH=

        PL_TEST_STATE=0
        PL_START_STATUS=0
        export PL_TEST_STATE PL_START_STATUS
        output=$(func_start) || fail "$service_name accepted no-op state as failure"
        case "$output" in
            *"already running!"*) ;;
            *) fail "$service_name did not preserve the already-running result" ;;
        esac
        [ ! -s "$PL_START_CALLS" ] ||
            fail "$service_name launched a duplicate while inventory reported RUNNING"

        PL_TEST_STATE=2
        if output=$(func_start); then
            fail "$service_name started while process inventory was UNKNOWN"
        fi
        case "$output" in
            *"[FAILED]"*) ;;
            *) fail "$service_name did not report UNKNOWN inventory failure" ;;
        esac
        [ ! -s "$PL_START_CALLS" ] ||
            fail "$service_name launched after an UNKNOWN process inventory"

        PL_TEST_STATE=1
        for PL_TEST_READY_STATE in 1 2 0; do
            PL_START_STATUS=0
            export PL_TEST_STATE PL_TEST_READY_STATE PL_START_STATUS
            if output=$(func_start); then
                actual=0
            else
                actual=$?
            fi
            [ "$actual" -eq "$PL_TEST_READY_STATE" ] ||
                fail "$service_name returned $actual for readiness state $PL_TEST_READY_STATE"
            if [ "$PL_TEST_READY_STATE" -eq 0 ]; then
                case "$output" in
                    *"[  OK  ]"*) ;;
                    *) fail "$service_name omitted successful readiness output" ;;
                esac
            else
                case "$output" in
                    *"[FAILED]"*) ;;
                    *) fail "$service_name hid an unconfirmed startup" ;;
                esac
            fi
        done

        PL_START_STATUS=23
        PL_TEST_READY_STATE=0
        export PL_START_STATUS PL_TEST_READY_STATE
        if output=$(func_start); then
            actual=0
        else
            actual=$?
        fi
        [ "$actual" -eq 23 ] ||
            fail "$service_name did not preserve launcher failure status 23"
        case "$output" in
            *"[FAILED]"*) ;;
            *) fail "$service_name hid its launcher failure" ;;
        esac

        [ "$(cat "$PL_START_CALLS")" = "0
0
0
23" ] ||
            fail "$service_name did not invoke only the four confirmed-ABSENT launches"
        [ "$(cat "$PL_READY_CALLS")" = "$process_name 1 5 1
$process_name 1 5 1
$process_name 1 5 1" ] ||
            fail "$service_name readiness helper was not called exactly after successful launches"
    ) || fail "$service_name start status regression failed"
}

run_start_status "$repo_root/trunk/user/optware/K95aria2" "Aria2" "aria2c" "aria2c" "share/Download/Complete"
run_start_status "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon" "transmission-daemon" "transmission-daemon" "share/Download"

run_restart_guard "$repo_root/trunk/user/optware/K95aria2" "Aria2"
run_restart_guard "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon"

echo "Optware daemon start, stop and restart postconditions: PASS"
