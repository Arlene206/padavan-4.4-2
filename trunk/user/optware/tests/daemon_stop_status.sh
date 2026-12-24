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
            printf 'argc=%s arg1=%s arg2=%s arg4=%s mounted=%s\\n' "$#" "$1" "$2" "$4" "$PL_TEST_MOUNT_ENTRY" >> "$PL_AWK_CALLS"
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
    [ "$1" = "$PL_EXPECT_PROCESS" ] || {
        printf 'name-mismatch expected=%s actual=%s\\n' "$PL_EXPECT_PROCESS" "$1" >> "$PL_READY_STATUS_CALLS"
        return 2
    }
    printf '%s %s %s %s\n' "$1" "$2" "$3" "$4" >> "$PL_READY_CALLS"
    printf 'ready-state=%s\\n' "$PL_TEST_READY_STATE" >> "$PL_READY_STATUS_CALLS"
    return "$PL_TEST_READY_STATE"
}
HELPER
        sed -n \
            -e '/^aria2_path_has_symlink_component()/,/^}/p' \
            -e '/^aria2_secure_rpc_config()/,/^}/p' \
            -e '/^transmission_path_has_symlink_component()/,/^}/p' \
            -e '/^func_start()/,/^}/p' "$service_file" |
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
        PL_READY_STATUS_CALLS="$tmp/$binary_name-readiness-status"
        PL_AWK_CALLS="$tmp/$binary_name-awk"
        PL_LOG_CALLS="$tmp/$binary_name-logger"
        PL_ROOT_FALLBACK_CALLS="$tmp/$binary_name-root-fallbacks"
        PL_TEST_READY_STATE=0
        PL_TEST_MOUNT_ENTRY="$tmp/media/AiDisk_a1"
        : > "$PL_ROOT_FALLBACK_CALLS"
        export SVC_PROCESS PL_EXPECT_PROCESS PL_START_CALLS PL_READY_CALLS PL_READY_STATUS_CALLS PL_TEST_READY_STATE
        export PL_ROOT_FALLBACK_CALLS PL_TEST_MOUNT_ENTRY PL_AWK_CALLS PL_LOG_CALLS
        logger() { printf '%s\\n' "$*" >> "$PL_LOG_CALLS"; }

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
        PL_TEST_MOUNT_ENTRY="$tmp/media/AiDisk_a10"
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

        PL_TEST_MOUNT_ENTRY="$tmp/media/AiDisk_a1"
        export PL_TEST_MOUNT_ENTRY

        if [ "$service_name" = "transmission-daemon" ]; then
            storage_root="$tmp/media/AiDisk_a1/$download_path"
            storage_outside="$tmp/unmanaged-transmission-storage"
            command mkdir -p "$storage_outside"

            # The mounted-volume selector must reject the storage leaf and
            # any symlinked parent before accepting the drive as a download root.
            for storage_link in root share; do
                if [ "$storage_link" = root ]; then
                    rm -rf "$storage_root"
                    ln -s "$storage_outside" "$storage_root"
                else
                    rm -rf "$tmp/media/AiDisk_a1/share"
                    ln -s "$storage_outside" "$tmp/media/AiDisk_a1/share"
                fi
                : > "$PL_START_CALLS"
                if output=$(func_start); then
                    fail "Transmission accepted a symlinked mounted-volume $storage_link"
                fi
                case "$output" in *"[FAILED]"*) ;; *) fail "Transmission hid the $storage_link symlink refusal" ;; esac
                [ ! -s "$PL_START_CALLS" ] || fail "Transmission launched with symlinked volume storage"
                if [ "$storage_link" = root ]; then
                    rm -f "$storage_root"
                else
                    rm -f "$tmp/media/AiDisk_a1/share"
                fi
                command mkdir -p "$storage_root/Complete" "$storage_root/Incomplete" "$storage_root/Watch"
            done

            # Every writable child is checked before mkdir/chmod/chown and
            # daemon start, including a pre-existing symlink to an outside path.
            for storage_child in Complete Incomplete Watch; do
                rm -rf "$storage_root/$storage_child"
                ln -s "$storage_outside" "$storage_root/$storage_child"
                : > "$PL_START_CALLS"
                if output=$(func_start); then
                    fail "Transmission accepted a symlinked $storage_child directory"
                fi
                case "$output" in *"[FAILED]"*) ;; *) fail "Transmission hid the $storage_child symlink refusal" ;; esac
                [ ! -s "$PL_START_CALLS" ] || fail "Transmission launched with a symlinked $storage_child directory"
                [ ! -e "$storage_outside/pinned-marker" ] || fail "Transmission modified an outside storage target"
                rm -f "$storage_root/$storage_child"
                command mkdir "$storage_root/$storage_child"
            done
        fi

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
        else
            actual=$?
        fi
        [ "$actual" -eq 2 ] ||
            fail "$service_name collapsed UNKNOWN process inventory to status $actual"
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
                fail "$service_name returned $actual for readiness state $PL_TEST_READY_STATE; helper=$(cat "$PL_READY_STATUS_CALLS" 2>/dev/null); launch=$(cat "$PL_START_CALLS" 2>/dev/null); awk=$(cat "$PL_AWK_CALLS" 2>/dev/null); log=$(cat "$PL_LOG_CALLS" 2>/dev/null); output=$output"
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

        if [ "$service_name" = "Aria2" ]; then
            cp "$PL_START_CALLS" "$tmp/aria2-launches-before-permissions"
            cp "$PL_READY_CALLS" "$tmp/aria2-readiness-before-permissions"

            storage_mount="$tmp/media/AiDisk_a1"
            storage_path="$storage_mount/$download_path"
            storage_outside="$tmp/unmanaged-aria2-storage"
            command mkdir -p "$storage_outside"
            printf '%s\n' 'do-not-modify' > "$storage_outside/pinned-marker"
            chmod 755 "$storage_outside"
            for storage_component in share Download Complete; do
                case "$storage_component" in
                    share) link_path="$storage_mount/share" ;;
                    Download) link_path="$storage_mount/share/Download" ;;
                    Complete) link_path="$storage_path" ;;
                esac
                rm -rf "$link_path"
                ln -s "$storage_outside" "$link_path"
                : > "$PL_START_CALLS"
                if func_start >/dev/null; then
                    fail "Aria2 accepted a symlinked $storage_component storage path"
                fi
                [ ! -s "$PL_START_CALLS" ] ||
                    fail "Aria2 launched with a symlinked $storage_component storage path"
                [ "$(/usr/bin/stat -c '%a' "$storage_outside")" = 755 ] ||
                    fail "Aria2 changed permissions through a symlinked $storage_component path"
                [ "$(cat "$storage_outside/pinned-marker")" = "do-not-modify" ] ||
                    fail "Aria2 modified an outside storage target"
                rm -f "$link_path"
                command mkdir -p "$storage_path"
            done
            cp "$tmp/aria2-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-permissions" "$PL_READY_CALLS"

            rpc_secret="$DIR_CONF/aria2.rpc-secret"
            rpc_secret_mode=$(/usr/bin/stat -c '%a' "$rpc_secret") ||
                fail "Aria2 RPC secret mode could not be inspected"
            [ "$rpc_secret_mode" = 600 ] ||
                fail "Aria2 RPC secret is readable by other local users (mode=$rpc_secret_mode)"
            rpc_secret_value=$(cat "$rpc_secret") ||
                fail "Aria2 RPC secret could not be read"
            case "$rpc_secret_value" in ''|*[!0123456789abcdef]*) fail "Aria2 RPC secret is not lowercase hex" ;; esac
            [ "${#rpc_secret_value}" -eq 32 ] ||
                fail "Aria2 RPC secret does not contain 128 random bits"
            grep -qx "rpc-secret=$rpc_secret_value" "$DIR_CONF/aria2.conf" ||
                fail "Aria2 RPC config does not use its private secret"
            if grep -Eq '^rpc-(user|passwd)=admin
            session_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst") ||
                fail "Aria2 session file mode could not be inspected"
            [ "$config_mode" = 600 ] ||
                fail "Aria2 RPC credentials are readable by other local users (mode=$config_mode)"
            [ "$session_mode" = 600 ] ||
                fail "Aria2 session URLs are readable by other local users (mode=$session_mode)"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 config directory exposes private service files"

            # Existing directory and files are hardened on every start.
            chmod 755 "$DIR_CONF"
            chmod 644 "$DIR_CONF/aria2.conf" "$DIR_CONF/incomplete.lst"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 did not tighten existing config directory permissions"

            # Config/session targets are pinned under a real, private directory.
            mv "$DIR_CONF" "$tmp/aria2-config-real"
            ln -s "$tmp/aria2-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config directory"
            fi
            [ "$(/usr/bin/stat -c '%a' "$tmp/aria2-config-real")" = 700 ] ||
                fail "Aria2 changed the real config directory through its symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/aria2-config-real" "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config/session files"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/aria2.conf")" = 600 ] ||
                fail "Aria2 did not tighten existing config permissions"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst")" = 600 ] ||
                fail "Aria2 did not tighten existing session permissions"

            symlink_target="$tmp/aria2-conf-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/aria2.conf"
            ln -s "$symlink_target" "$DIR_CONF/aria2.conf"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked config target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config file"
            rm -f "$DIR_CONF/aria2.conf"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=false
CONF
            chmod 600 "$DIR_CONF/aria2.conf"

            symlink_target="$tmp/aria2-session-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/incomplete.lst"
            ln -s "$symlink_target" "$DIR_CONF/incomplete.lst"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked session file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked session target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked session file"
            rm -f "$DIR_CONF/incomplete.lst"
            ( umask 077; : > "$DIR_CONF/incomplete.lst" ) ||
                fail "could not restore a regular Aria2 session file"
            cp "$tmp/aria2-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-permissions" "$PL_READY_CALLS"
        fi

        if [ "$service_name" = "transmission-daemon" ]; then
            config_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF") ||
                fail "Transmission config directory mode could not be inspected"
            [ "$config_mode" = 700 ] ||
                fail "Transmission config directory exposes settings/credential files (mode=$config_mode)"

            # Existing installs are hardened before the daemon can write
            # settings.json or resume metadata using its default umask 022.
            cp "$PL_START_CALLS" "$tmp/transmission-launches-before-permissions"
            cp "$PL_READY_CALLS" "$tmp/transmission-readiness-before-permissions"
            chmod 755 "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Transmission did not secure an existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Transmission did not tighten existing config directory permissions"

            # A config-dir symlink could redirect settings and RPC metadata
            # outside the protected directory. It must fail before launch.
            mv "$DIR_CONF" "$tmp/transmission-config-real"
            ln -s "$tmp/transmission-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Transmission accepted a symlinked config directory"
            fi
            [ -d "$tmp/transmission-config-real" ] ||
                fail "Transmission replaced or removed the real config directory"
            [ "$(/usr/bin/stat -c '%a' "$tmp/transmission-config-real")" = 700 ] ||
                fail "Transmission changed the protected target through its config symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Transmission launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/transmission-config-real" "$DIR_CONF"
            cp "$tmp/transmission-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/transmission-readiness-before-permissions" "$PL_READY_CALLS"
        fi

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

echo "Optware daemon start, stop and readiness postconditions: PASS"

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
. "$PL_LIFECYCLE_HELPER"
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

    export PL_LIFECYCLE_HELPER="$tmp/process_lifecycle.sh"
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
 "$DIR_CONF/aria2.conf"; then
                fail "Aria2 retained the static admin/admin RPC credentials"
            fi

            # Existing installations with the historical stock credentials
            # must migrate to the same durable private token on next start.
            cp "$PL_START_CALLS" "$tmp/aria2-launches-before-rpc-migration"
            cp "$PL_READY_CALLS" "$tmp/aria2-readiness-before-rpc-migration"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=true
rpc-user=admin
rpc-passwd=admin
CONF
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not migrate the legacy admin/admin RPC config"
            [ "$(cat "$rpc_secret")" = "$rpc_secret_value" ] ||
                fail "Aria2 changed the existing private RPC secret during migration"
            grep -qx "rpc-secret=$rpc_secret_value" "$DIR_CONF/aria2.conf" ||
                fail "Aria2 migration did not publish the token"
            if grep -Eq '^rpc-(user|passwd)=admin
            session_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst") ||
                fail "Aria2 session file mode could not be inspected"
            [ "$config_mode" = 600 ] ||
                fail "Aria2 RPC credentials are readable by other local users (mode=$config_mode)"
            [ "$session_mode" = 600 ] ||
                fail "Aria2 session URLs are readable by other local users (mode=$session_mode)"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 config directory exposes private service files"

            # Existing directory and files are hardened on every start.
            chmod 755 "$DIR_CONF"
            chmod 644 "$DIR_CONF/aria2.conf" "$DIR_CONF/incomplete.lst"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 did not tighten existing config directory permissions"

            # Config/session targets are pinned under a real, private directory.
            mv "$DIR_CONF" "$tmp/aria2-config-real"
            ln -s "$tmp/aria2-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config directory"
            fi
            [ "$(/usr/bin/stat -c '%a' "$tmp/aria2-config-real")" = 700 ] ||
                fail "Aria2 changed the real config directory through its symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/aria2-config-real" "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config/session files"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/aria2.conf")" = 600 ] ||
                fail "Aria2 did not tighten existing config permissions"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst")" = 600 ] ||
                fail "Aria2 did not tighten existing session permissions"

            symlink_target="$tmp/aria2-conf-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/aria2.conf"
            ln -s "$symlink_target" "$DIR_CONF/aria2.conf"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked config target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config file"
            rm -f "$DIR_CONF/aria2.conf"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=false
CONF
            chmod 600 "$DIR_CONF/aria2.conf"

            symlink_target="$tmp/aria2-session-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/incomplete.lst"
            ln -s "$symlink_target" "$DIR_CONF/incomplete.lst"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked session file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked session target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked session file"
            rm -f "$DIR_CONF/incomplete.lst"
            ( umask 077; : > "$DIR_CONF/incomplete.lst" ) ||
                fail "could not restore a regular Aria2 session file"
            cp "$tmp/aria2-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-permissions" "$PL_READY_CALLS"
        fi

        if [ "$service_name" = "transmission-daemon" ]; then
            config_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF") ||
                fail "Transmission config directory mode could not be inspected"
            [ "$config_mode" = 700 ] ||
                fail "Transmission config directory exposes settings/credential files (mode=$config_mode)"

            # Existing installs are hardened before the daemon can write
            # settings.json or resume metadata using its default umask 022.
            cp "$PL_START_CALLS" "$tmp/transmission-launches-before-permissions"
            cp "$PL_READY_CALLS" "$tmp/transmission-readiness-before-permissions"
            chmod 755 "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Transmission did not secure an existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Transmission did not tighten existing config directory permissions"

            # A config-dir symlink could redirect settings and RPC metadata
            # outside the protected directory. It must fail before launch.
            mv "$DIR_CONF" "$tmp/transmission-config-real"
            ln -s "$tmp/transmission-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Transmission accepted a symlinked config directory"
            fi
            [ -d "$tmp/transmission-config-real" ] ||
                fail "Transmission replaced or removed the real config directory"
            [ "$(/usr/bin/stat -c '%a' "$tmp/transmission-config-real")" = 700 ] ||
                fail "Transmission changed the protected target through its config symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Transmission launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/transmission-config-real" "$DIR_CONF"
            cp "$tmp/transmission-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/transmission-readiness-before-permissions" "$PL_READY_CALLS"
        fi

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

echo "Optware daemon start, stop and readiness postconditions: PASS"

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
. "$PL_LIFECYCLE_HELPER"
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

    export PL_LIFECYCLE_HELPER="$tmp/process_lifecycle.sh"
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
 "$DIR_CONF/aria2.conf"; then
                fail "Aria2 migration retained the static admin/admin credentials"
            fi

            # Custom basic authentication remains user-owned and is not
            # silently replaced by a generated token.
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=true
rpc-user=custom-user
rpc-passwd=custom-password
CONF
            func_start >/dev/null || fail "Aria2 rejected custom RPC credentials"
            grep -qx 'rpc-user=custom-user' "$DIR_CONF/aria2.conf" ||
                fail "Aria2 overwrote a custom RPC username"
            grep -qx 'rpc-passwd=custom-password' "$DIR_CONF/aria2.conf" ||
                fail "Aria2 overwrote a custom RPC password"
            cp "$tmp/aria2-launches-before-rpc-migration" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-rpc-migration" "$PL_READY_CALLS"

            # A symlinked secret leaf must not be read or modified.
            rpc_secret_target="$tmp/aria2-secret-target"
            printf '%s\n' 'do-not-overwrite' > "$rpc_secret_target"
            rm -f "$rpc_secret"
            ln -s "$rpc_secret_target" "$rpc_secret"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=true
rpc-user=admin
rpc-passwd=admin
CONF
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked RPC secret"
            fi
            [ "$(cat "$rpc_secret_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked RPC secret target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked RPC secret"
            rm -f "$rpc_secret"
            printf '%s\n' "$rpc_secret_value" > "$rpc_secret"
            chmod 600 "$rpc_secret"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=false
rpc-user=
rpc-passwd=
CONF
            cp "$tmp/aria2-launches-before-rpc-migration" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-rpc-migration" "$PL_READY_CALLS"

            config_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF/aria2.conf") ||
                fail "Aria2 config file mode could not be inspected"
            session_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst") ||
                fail "Aria2 session file mode could not be inspected"
            [ "$config_mode" = 600 ] ||
                fail "Aria2 RPC credentials are readable by other local users (mode=$config_mode)"
            [ "$session_mode" = 600 ] ||
                fail "Aria2 session URLs are readable by other local users (mode=$session_mode)"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 config directory exposes private service files"

            # Existing directory and files are hardened on every start.
            chmod 755 "$DIR_CONF"
            chmod 644 "$DIR_CONF/aria2.conf" "$DIR_CONF/incomplete.lst"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Aria2 did not tighten existing config directory permissions"

            # Config/session targets are pinned under a real, private directory.
            mv "$DIR_CONF" "$tmp/aria2-config-real"
            ln -s "$tmp/aria2-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config directory"
            fi
            [ "$(/usr/bin/stat -c '%a' "$tmp/aria2-config-real")" = 700 ] ||
                fail "Aria2 changed the real config directory through its symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/aria2-config-real" "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Aria2 did not secure existing config/session files"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/aria2.conf")" = 600 ] ||
                fail "Aria2 did not tighten existing config permissions"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF/incomplete.lst")" = 600 ] ||
                fail "Aria2 did not tighten existing session permissions"

            symlink_target="$tmp/aria2-conf-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/aria2.conf"
            ln -s "$symlink_target" "$DIR_CONF/aria2.conf"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked config file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked config target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked config file"
            rm -f "$DIR_CONF/aria2.conf"
            cat > "$DIR_CONF/aria2.conf" <<'CONF'
rpc-listen-all=false
CONF
            chmod 600 "$DIR_CONF/aria2.conf"

            symlink_target="$tmp/aria2-session-target"
            printf 'do-not-overwrite\n' > "$symlink_target"
            rm -f "$DIR_CONF/incomplete.lst"
            ln -s "$symlink_target" "$DIR_CONF/incomplete.lst"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Aria2 accepted a symlinked session file"
            fi
            [ "$(cat "$symlink_target")" = "do-not-overwrite" ] ||
                fail "Aria2 modified a symlinked session target"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Aria2 launched with a symlinked session file"
            rm -f "$DIR_CONF/incomplete.lst"
            ( umask 077; : > "$DIR_CONF/incomplete.lst" ) ||
                fail "could not restore a regular Aria2 session file"
            cp "$tmp/aria2-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/aria2-readiness-before-permissions" "$PL_READY_CALLS"
        fi

        if [ "$service_name" = "transmission-daemon" ]; then
            config_mode=$(/usr/bin/stat -c '%a' "$DIR_CONF") ||
                fail "Transmission config directory mode could not be inspected"
            [ "$config_mode" = 700 ] ||
                fail "Transmission config directory exposes settings/credential files (mode=$config_mode)"

            # Existing installs are hardened before the daemon can write
            # settings.json or resume metadata using its default umask 022.
            cp "$PL_START_CALLS" "$tmp/transmission-launches-before-permissions"
            cp "$PL_READY_CALLS" "$tmp/transmission-readiness-before-permissions"
            chmod 755 "$DIR_CONF"
            PL_START_STATUS=0
            PL_TEST_STATE=1
            PL_TEST_READY_STATE=0
            func_start >/dev/null || fail "Transmission did not secure an existing config directory"
            [ "$(/usr/bin/stat -c '%a' "$DIR_CONF")" = 700 ] ||
                fail "Transmission did not tighten existing config directory permissions"

            # A config-dir symlink could redirect settings and RPC metadata
            # outside the protected directory. It must fail before launch.
            mv "$DIR_CONF" "$tmp/transmission-config-real"
            ln -s "$tmp/transmission-config-real" "$DIR_CONF"
            : > "$PL_START_CALLS"
            if func_start >/dev/null; then
                fail "Transmission accepted a symlinked config directory"
            fi
            [ -d "$tmp/transmission-config-real" ] ||
                fail "Transmission replaced or removed the real config directory"
            [ "$(/usr/bin/stat -c '%a' "$tmp/transmission-config-real")" = 700 ] ||
                fail "Transmission changed the protected target through its config symlink"
            [ ! -s "$PL_START_CALLS" ] ||
                fail "Transmission launched with a symlinked config directory"
            rm -f "$DIR_CONF"
            mv "$tmp/transmission-config-real" "$DIR_CONF"
            cp "$tmp/transmission-launches-before-permissions" "$PL_START_CALLS"
            cp "$tmp/transmission-readiness-before-permissions" "$PL_READY_CALLS"
        fi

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

echo "Optware daemon start, stop and readiness postconditions: PASS"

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
. "$PL_LIFECYCLE_HELPER"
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

    export PL_LIFECYCLE_HELPER="$tmp/process_lifecycle.sh"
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
