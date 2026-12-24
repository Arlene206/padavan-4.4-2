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

    for expected_status in 1 2; do
        : > "$PL_TEST_CALLS"
        PL_TEST_STATUS=$expected_status
        if func_stop >/dev/null; then
            actual_status=0
        else
            actual_status=$?
        fi
        [ "$actual_status" -eq "$expected_status" ] ||
            fail "$service_name collapsed stop status $expected_status into $actual_status"
        [ "$(cat "$PL_TEST_CALLS")" = "$process_name $term_wait 2" ] ||
            fail "$service_name omitted the process stop call for status $expected_status"
    done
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
        awk()
        {
            [ "$#" -eq 4 ] && [ "$1" = "-v" ] || return 2
            awk_mountpoint=${2#mountpoint=}
            [ "$2" = "mountpoint=$awk_mountpoint" ] || return 2
            [ "$4" = "/proc/mounts" ] || return 2
            [ "$PL_TEST_MOUNT_ENTRY" = "$awk_mountpoint" ]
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
        PL_ROOT_FALLBACK_CALLS="$tmp/$binary_name-root-fallbacks"
        PL_TEST_READY_STATE=0
        PL_TEST_MOUNT_ENTRY="/media/AiDisk_a1"
        : > "$PL_ROOT_FALLBACK_CALLS"
        export SVC_PROCESS PL_EXPECT_PROCESS PL_START_CALLS PL_READY_CALLS PL_TEST_READY_STATE
        export PL_ROOT_FALLBACK_CALLS PL_TEST_MOUNT_ENTRY

        cat > "$SVC_PATH" <<'LAUNCHER'
#!/bin/sh
printf '%s\n' "$PL_START_STATUS" >> "$PL_START_CALLS"
exit "$PL_START_STATUS"
LAUNCHER
        chmod 755 "$SVC_PATH"

        mkdir()
        {
            last_arg=
            for last_arg in "$@"; do
                last_arg=$last_arg
                case "$last_arg" in
                    /share/Download|/share/Download/*)
                        printf '%s\n' "$last_arg" >> "$PL_ROOT_FALLBACK_CALLS"
                        return 0
                        ;;
                esac
            done
            if [ "$last_arg" = "$PL_FAIL_MKDIR_PATH" ]; then
                return 73
            fi
            command mkdir "$@"
        }

        PL_TEST_STATE=1
        PL_TEST_READY_STATE=0
        PL_START_STATUS=0
        PL_TEST_MOUNT_ENTRY=""
        export PL_TEST_STATE PL_TEST_READY_STATE PL_START_STATUS PL_TEST_MOUNT_ENTRY
        : > "$PL_START_CALLS"
        if output=$(func_start); then
            fail "$service_name started without any mounted AiDisk"
        fi
        case "$output" in
            *"[FAILED]"*) ;;
            *) fail "$service_name did not report missing external storage" ;;
        esac
        [ ! -s "$PL_ROOT_FALLBACK_CALLS" ] ||
            fail "$service_name attempted to create a root-filesystem download directory without a mounted disk"
        [ ! -s "$PL_START_CALLS" ] ||
            fail "$service_name launched after all external disks were absent"

        # A longer mountpoint such as AiDisk_a10 must not satisfy AiDisk_a1.
        PL_TEST_MOUNT_ENTRY="/media/AiDisk_a10"
        export PL_TEST_MOUNT_ENTRY
        : > "$PL_ROOT_FALLBACK_CALLS"
        : > "$PL_START_CALLS"
        if output=$(func_start); then
            fail "$service_name accepted a longer AiDisk mountpoint prefix"
        fi
        [ ! -s "$PL_ROOT_FALLBACK_CALLS" ] ||
            fail "$service_name created a download path after a mountpoint prefix false positive"
        [ ! -s "$PL_START_CALLS" ] ||
            fail "$service_name launched after a mountpoint prefix false positive"

        PL_TEST_MOUNT_ENTRY="/media/AiDisk_a1"
        export PL_TEST_MOUNT_ENTRY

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

run_dispatch_lock_guard()
{
    service_file=$1
    service_name=$2
    process_name=$3
    lock_name="optware-$process_name"
    sed -n '/^run_with_lifecycle_lock()/,/^}/p' "$service_file" |
        sed 's|/usr/lib/process_lifecycle[.]sh|'"$tmp"'/process_lifecycle.sh|g' > "$tmp/dispatch.sh"
    sed -n '/^case "\$1" in/,$p' "$service_file" >> "$tmp/dispatch.sh"
    cat > "$tmp/process_lifecycle.sh" <<'HELPER'
pl_lifecycle_lock_acquire()
{
    [ "$1" = "$PL_EXPECT_LOCK" ] || return 31
    printf 'acquire:%s\n' "$1" >> "$PL_EVENTS"
    [ "${PL_LOCK_FAIL:-0}" -eq 0 ] || return 32
    [ "${PL_LOCK_HELD:-0}" -eq 0 ] || return 33
    PL_LOCK_HELD=1
    return 0
}
pl_lifecycle_lock_release()
{
    printf 'release\n' >> "$PL_EVENTS"
    [ "${PL_LOCK_HELD:-0}" -eq 1 ] || return 34
    PL_LOCK_HELD=0
    return "${PL_RELEASE_STATUS:-0}"
}
HELPER
    cat > "$tmp/dispatch-harness.sh" <<'HARNESS'
#!/bin/sh
SVC_NAME=$PL_SERVICE_NAME
SVC_PROCESS=$PL_PROCESS_NAME
func_start()
{
    [ "$PL_LOCK_HELD" -eq 1 ] || return 41
    printf 'start\n' >> "$PL_EVENTS"
    return "${PL_START_STATUS:-0}"
}
func_stop()
{
    [ "$PL_LOCK_HELD" -eq 1 ] || return 42
    printf 'stop\n' >> "$PL_EVENTS"
    return "${PL_STOP_STATUS:-0}"
}
func_reload()
{
    [ "$PL_LOCK_HELD" -eq 1 ] || return 43
    printf 'reload\n' >> "$PL_EVENTS"
    return "${PL_RELOAD_STATUS:-0}"
}
. "$PL_DISPATCH_HELPER"
HARNESS
    cat "$tmp/dispatch.sh" >> "$tmp/dispatch-harness.sh"

    run_dispatch_case()
    {
        action=$1
        expected_status=$2
        expected_events=$3
        shift 3
        : > "$PL_EVENTS"
        if env "$@" sh "$tmp/dispatch-harness.sh" "$action"; then
            actual_status=0
        else
            actual_status=$?
        fi
        [ "$actual_status" -eq "$expected_status" ] ||
            fail "$service_name $action returned $actual_status; expected $expected_status"
        actual_events=$(cat "$PL_EVENTS")
        [ "$actual_events" = "$expected_events" ] ||
            fail "$service_name $action lock/action order mismatch: $actual_events"
    }

    export PL_DISPATCH_HELPER="$tmp/dispatch.sh"
    export PL_EVENTS="$tmp/$process_name.events"
    export PL_EXPECT_LOCK="$lock_name"
    export PL_PROCESS_NAME="$process_name"
    export PL_SERVICE_NAME="$service_name"
    export PL_LOCK_HELD=0 PL_LOCK_FAIL=0 PL_RELEASE_STATUS=0
    run_dispatch_case start 0 "acquire:$lock_name
start
release" PL_LOCK_HELD=0
    run_dispatch_case stop 17 "acquire:$lock_name
stop
release" PL_LOCK_HELD=0 PL_STOP_STATUS=17
    run_dispatch_case reload 18 "acquire:$lock_name
reload
release" PL_LOCK_HELD=0 PL_RELOAD_STATUS=18
    run_dispatch_case restart 0 "acquire:$lock_name
stop
start
release" PL_LOCK_HELD=0
    run_dispatch_case restart 17 "acquire:$lock_name
stop
release" PL_LOCK_HELD=0 PL_STOP_STATUS=17
    run_dispatch_case start 32 "acquire:$lock_name" PL_LOCK_HELD=0 PL_LOCK_FAIL=1
    run_dispatch_case start 19 "acquire:$lock_name
start
release" PL_LOCK_HELD=0 PL_RELEASE_STATUS=19
}

run_dispatch_lock_guard "$repo_root/trunk/user/optware/K95aria2" "Aria2" "aria2c"
run_dispatch_lock_guard "$repo_root/trunk/user/optware/K95transmission" "transmission-daemon" "transmission-daemon"

echo "Optware daemon entrypoints serialize start, stop, reload and restart: PASS"
