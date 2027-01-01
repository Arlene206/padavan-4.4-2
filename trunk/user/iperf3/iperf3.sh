#!/bin/sh

PROCESS_LIFECYCLE_LIB="${PROCESS_LIFECYCLE_LIB:-/usr/lib/process_lifecycle.sh}"
if [ ! -r "$PROCESS_LIFECYCLE_LIB" ]; then
    echo "iperf3 process lifecycle helper is unavailable" >&2
    exit 127
fi
. "$PROCESS_LIFECYCLE_LIB" || exit 127

IPERF3_BIN="${IPERF3_BIN:-/bin/iperf3}"
IPERF3_PROC_ROOT="${IPERF3_PROC_ROOT:-/proc}"
LOG_TAG="iperf3"

log_message() {
    logger -t "$LOG_TAG" "$1"
}

# Match only the server started by this wrapper. A comm/pidof match alone can
# include an unrelated executable or an iperf3 client; never signal either.
# Capture procfs start_time and revalidate it before each signal to reject PID
# reuse. Linux 4.4 has no pidfd, so a small validate-to-signal race remains.
# Parse one /proc/PID/stat record. Return OTHER for another comm or zombie;
# return 2 when the record cannot be read or parsed completely.
iperf3_read_stat_summary() {
    iperf3_stat_pid="$1"
    iperf3_stat_dir="$IPERF3_PROC_ROOT/$iperf3_stat_pid"
    [ -d "$iperf3_stat_dir" ] || return 1
    awk -v expected_pid="$iperf3_stat_pid" '
        NR != 1 { invalid = 1; next }
        NR == 1 {
            prefix = expected_pid " ("
            if (index($0, prefix) != 1) {
                invalid = 1
                next
            }
            tail = substr($0, length(prefix) + 1)
            close_pos = 0
            for (i = length(tail); i >= 1; i--) {
                if (substr(tail, i, 2) == ") ") {
                    close_pos = i
                    break
                }
            }
            if (!close_pos) {
                invalid = 1
                next
            }
            comm = substr(tail, 1, close_pos - 1)
            rest = substr(tail, close_pos + 2)
            count = split(rest, field, /[[:space:]]+/)
            if (count < 20 ||
                field[1] !~ /^[RSDZTtXxKWPI]$/ ||
                field[20] !~ /^[0-9]+$/ || field[20] !~ /[1-9]/) {
                invalid = 1
                next
            }
            if (comm != "iperf3" || field[1] ~ /^[ZXx]$/)
                print "OTHER"
            else
                print field[1], field[20]
        }
        END {
            if (invalid || NR != 1)
                exit 1
        }
    ' "$iperf3_stat_dir/stat" 2>/dev/null
}

iperf3_read_identity() {
    iperf3_identity_pid="$1"
    iperf3_identity_start="$2"
    iperf3_identity_dir="$IPERF3_PROC_ROOT/$iperf3_identity_pid"
    [ -d "$iperf3_identity_dir" ] || return 1

    iperf3_identity_summary=$(iperf3_read_stat_summary "$iperf3_identity_pid") || {
        [ -d "$iperf3_identity_dir" ] || return 1
        return 2
    }
    case "$iperf3_identity_summary" in
        OTHER) return 1 ;;
        '') return 2 ;;
    esac
    set -- $iperf3_identity_summary
    iperf3_identity_state=$1
    iperf3_identity_start_time=$2
    case "$iperf3_identity_start_time" in
        ''|*[!0-9]*) return 2 ;;
    esac
    if [ -n "$iperf3_identity_start" ] &&
       [ "$iperf3_identity_start_time" != "$iperf3_identity_start" ]; then
        return 1
    fi

    iperf3_identity_exe=$(readlink "$iperf3_identity_dir/exe" 2>/dev/null) || {
        [ -d "$iperf3_identity_dir" ] || return 1
        return 2
    }
    [ "$iperf3_identity_exe" = "$IPERF3_EXPECTED_EXE" ] || return 1

    iperf3_identity_cmdline=$(tr '\000' '\n' < "$iperf3_identity_dir/cmdline" 2>/dev/null) || {
        [ -d "$iperf3_identity_dir" ] || return 1
        return 2
    }
    [ -n "$iperf3_identity_cmdline" ] || return 2
    case "$iperf3_identity_cmdline" in
        *'
'*) iperf3_identity_args=${iperf3_identity_cmdline#*'
'} ;;
        *) return 1 ;;
    esac
    iperf3_identity_argv1=${iperf3_identity_args%%'
'*}
    [ "$iperf3_identity_argv1" = "-s" ] || return 1

    # Executable and cmdline reads are separate observations from stat.
    # Re-read stat after both so a recycled PID cannot mix process identities.
    iperf3_identity_recheck_summary=$(iperf3_read_stat_summary "$iperf3_identity_pid") || {
        [ -d "$iperf3_identity_dir" ] || return 1
        return 2
    }
    case "$iperf3_identity_recheck_summary" in
        OTHER) return 1 ;;
        '') return 2 ;;
    esac
    set -- $iperf3_identity_recheck_summary
    iperf3_identity_recheck_start=$2
    case "$iperf3_identity_recheck_start" in
        ''|*[!0-9]*) return 2 ;;
    esac
    [ "$iperf3_identity_recheck_start" = "$iperf3_identity_start_time" ] || return 1
    IPERF3_PROCESS_START_TIME=$iperf3_identity_recheck_start
    return 0
}

iperf3_scan_once() {
    IPERF3_MATCHES=
    IPERF3_MATCH_COUNT=0
    [ -d "$IPERF3_PROC_ROOT" ] &&
        [ -r "$IPERF3_PROC_ROOT" ] &&
        [ -x "$IPERF3_PROC_ROOT" ] || return 2
    # Do not probe with "command -v": firmware ash may omit CONFIG_ASH_CMDCMD.
    # Required utilities report errors at their actual use sites below.
    IPERF3_EXPECTED_EXE=$(readlink -f "$IPERF3_BIN" 2>/dev/null) || return 2
    [ -n "$IPERF3_EXPECTED_EXE" ] || return 2
    iperf3_scan_entries=$(ls -1 "$IPERF3_PROC_ROOT" 2>/dev/null) || return 2
    [ -n "$iperf3_scan_entries" ] || return 2
    iperf3_scan_numeric_found=0
    iperf3_scan_candidates=

    while IFS= read -r iperf3_scan_pid; do
        case "$iperf3_scan_pid" in
            ''|*[!0-9]*) continue ;;
            0*) return 2 ;;
        esac
        iperf3_scan_dir="$IPERF3_PROC_ROOT/$iperf3_scan_pid"
        [ -d "$iperf3_scan_dir" ] || continue
        iperf3_scan_numeric_found=1
        if iperf3_read_identity "$iperf3_scan_pid" ""; then
            if [ -n "$iperf3_scan_candidates" ]; then
                iperf3_scan_candidates="$iperf3_scan_candidates
$iperf3_scan_pid $IPERF3_PROCESS_START_TIME"
            else
                iperf3_scan_candidates="$iperf3_scan_pid $IPERF3_PROCESS_START_TIME"
            fi
        else
            iperf3_scan_status=$?
            case "$iperf3_scan_status" in
                1) ;;
                *) return 2 ;;
            esac
        fi
    done <<EOF_IPERF3_PIDS
$iperf3_scan_entries
EOF_IPERF3_PIDS

    [ "$iperf3_scan_numeric_found" -eq 1 ] || return 2

    # A later PID's executable lookup can overlap reuse of an earlier PID.
    # Keep the public snapshot empty until every first-pass generation has
    # been revalidated after the complete procfs enumeration.
    iperf3_scan_verified_matches=
    iperf3_scan_verified_count=0
    while IFS=' ' read -r iperf3_recheck_pid iperf3_recheck_start; do
        [ -n "$iperf3_recheck_pid" ] || continue
        case "$iperf3_recheck_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
        case "$iperf3_recheck_start" in ''|*[!0-9]*) return 2 ;; esac
        if iperf3_read_identity "$iperf3_recheck_pid" "$iperf3_recheck_start"; then
            if [ -n "$iperf3_scan_verified_matches" ]; then
                iperf3_scan_verified_matches="$iperf3_scan_verified_matches
$iperf3_recheck_pid $IPERF3_PROCESS_START_TIME"
            else
                iperf3_scan_verified_matches="$iperf3_recheck_pid $IPERF3_PROCESS_START_TIME"
            fi
            iperf3_scan_verified_count=$((iperf3_scan_verified_count + 1))
        else
            iperf3_recheck_status=$?
            [ -d "$IPERF3_PROC_ROOT/$iperf3_recheck_pid" ] || continue
            # An extant changed or unreadable process makes the whole scan UNKNOWN.
            return 2
        fi
    done <<EOF_IPERF3_CANDIDATES
$iperf3_scan_candidates
EOF_IPERF3_CANDIDATES

    iperf3_expected_exe_after=$(readlink -f "$IPERF3_BIN" 2>/dev/null) || return 2
    [ -n "$iperf3_expected_exe_after" ] || return 2
    [ "$iperf3_expected_exe_after" = "$IPERF3_EXPECTED_EXE" ] || return 2

    IPERF3_MATCHES=$iperf3_scan_verified_matches
    IPERF3_MATCH_COUNT=$iperf3_scan_verified_count
    [ "$IPERF3_MATCH_COUNT" -gt 0 ] && return 0
    return 1
}

iperf3_process_state() {
    if iperf3_scan_once; then
        return 0
    else
        iperf3_state_status=$?
    fi
    case "$iperf3_state_status" in
        1)
            # A second complete inventory closes the common race where a
            # service appears after the first procfs directory snapshot.
            if iperf3_scan_once; then
                return 0
            else
                iperf3_state_status=$?
            fi
            [ "$iperf3_state_status" -eq 1 ] && return 1
            return 2
            ;;
        *) return 2 ;;
    esac
}

is_running() {
    iperf3_process_state
}

# A detached launcher can succeed before the child becomes visible in procfs.
# Keep checking under the caller's lifecycle lock so a late child is stopped
# using a fresh executable/argv/start_time snapshot.
iperf3_start_rollback() {
    iperf3_rollback_primary_status="$1"
    iperf3_rollback_cleanup_status=0
    iperf3_rollback_grace_unknown=0
    iperf3_rollback_final_state=2

    if func_stop; then
        :
    else
        iperf3_rollback_initial_stop_status=$?
        iperf3_rollback_cleanup_status=$iperf3_rollback_initial_stop_status
        [ "$iperf3_rollback_initial_stop_status" -eq 2 ] &&
            iperf3_rollback_grace_unknown=1
    fi

    iperf3_rollback_attempt=0
    while [ "$iperf3_rollback_attempt" -lt 3 ]; do
        if sleep 1; then
            :
        else
            iperf3_rollback_wait_status=$?
            [ "$iperf3_rollback_cleanup_status" -ne 0 ] ||
                iperf3_rollback_cleanup_status=$iperf3_rollback_wait_status
            iperf3_rollback_grace_unknown=1
            iperf3_rollback_final_state=2
            break
        fi

        if iperf3_process_state; then
            iperf3_rollback_probe_state=0
        else
            iperf3_rollback_probe_state=$?
        fi
        case "$iperf3_rollback_probe_state" in
            1)
                iperf3_rollback_final_state=1
                ;;
            0)
                iperf3_rollback_final_state=0
                if func_stop; then
                    :
                else
                    iperf3_rollback_retry_stop_status=$?
                    [ "$iperf3_rollback_cleanup_status" -ne 0 ] ||
                        iperf3_rollback_cleanup_status=$iperf3_rollback_retry_stop_status
                    [ "$iperf3_rollback_retry_stop_status" -eq 2 ] &&
                        iperf3_rollback_grace_unknown=1
                fi
                if iperf3_process_state; then
                    iperf3_rollback_after_stop_state=0
                else
                    iperf3_rollback_after_stop_state=$?
                fi
                case "$iperf3_rollback_after_stop_state" in
                    1) iperf3_rollback_final_state=1 ;;
                    0) iperf3_rollback_final_state=0 ;;
                    *)
                        iperf3_rollback_final_state=2
                        iperf3_rollback_grace_unknown=1
                        [ "$iperf3_rollback_cleanup_status" -ne 0 ] ||
                            iperf3_rollback_cleanup_status=$iperf3_rollback_after_stop_state
                        ;;
                esac
                ;;
            *)
                iperf3_rollback_final_state=2
                iperf3_rollback_grace_unknown=1
                [ "$iperf3_rollback_cleanup_status" -ne 0 ] ||
                    iperf3_rollback_cleanup_status=$iperf3_rollback_probe_state
                ;;
        esac
        iperf3_rollback_attempt=$((iperf3_rollback_attempt + 1))
    done

    # UNKNOWN is sticky: later ABSENT samples cannot prove the whole window.
    if [ "$iperf3_rollback_grace_unknown" -eq 0 ] &&
       [ "$iperf3_rollback_final_state" -eq 1 ]; then
        log_message "startup rollback confirmed server absence after grace window (stop status=$iperf3_rollback_cleanup_status)"
    else
        log_message "startup rollback could not confirm server absence (status=$iperf3_rollback_cleanup_status state=$iperf3_rollback_final_state unknown=$iperf3_rollback_grace_unknown)"
    fi
    return "$iperf3_rollback_primary_status"
}

iperf3_check_start_binary() {
    if [ ! -x "$IPERF3_BIN" ]; then
        log_message "server binary is missing or not executable: $IPERF3_BIN"
        return 127
    fi
    return 0
}

func_start() {
    iperf3_check_start_binary || return $?
    if is_running; then
        return 0
    else
        process_status=$?
    fi
    case "$process_status" in
        1) ;;
        *)
            log_message "Cannot verify existing server state (status=$process_status); refusing start"
            return 2
            ;;
    esac

    if start-stop-daemon 8>&- -S -b -x "$IPERF3_BIN" -- -s; then
        :
    else
        launch_status=$?
        log_message "server launcher failed (status=$launch_status)"
        iperf3_start_rollback "$launch_status"
        return "$launch_status"
    fi

    attempt=0
    while :; do
        if is_running; then
            log_message "server started"
            return 0
        else
            process_status=$?
        fi
        case "$process_status" in
            1) ;;
            *)
                log_message "Cannot verify startup process state (status=$process_status)"
                iperf3_start_rollback "$process_status"
                return "$process_status"
                ;;
        esac
        if [ "$attempt" -ge 3 ]; then
            log_message "launcher returned success but no server process appeared"
            iperf3_start_rollback 1
            return $?
        fi
        attempt=$((attempt + 1))
        sleep 1
    done
}

# Revalidate executable/argv identity and procfs start_time immediately before
# each PID-scoped signal through the firmware BusyBox kill applet.
iperf3_signal_one() {
    iperf3_signal_pid="$1"
    iperf3_signal_start="$2"
    iperf3_signal_name="$3"
    if iperf3_read_identity "$iperf3_signal_pid" "$iperf3_signal_start"; then
        :
    else
        iperf3_signal_identity_status=$?
        return "$iperf3_signal_identity_status"
    fi
    busybox kill "$iperf3_signal_name" "$iperf3_signal_pid" || {
        IPERF3_SIGNAL_STATUS=$?
        return 3
    }
    return 0
}

iperf3_signal_matches() {
    iperf3_signal_name="$1"
    IPERF3_SIGNAL_FAILURE=0
    while IFS=' ' read -r iperf3_signal_pid iperf3_signal_start; do
        [ -n "$iperf3_signal_pid" ] || continue
        if iperf3_signal_one "$iperf3_signal_pid" "$iperf3_signal_start" "$iperf3_signal_name"; then
            :
        else
            iperf3_signal_result=$?
            case "$iperf3_signal_result" in
                1) ;; # The process exited or its PID was reused.
                2) return 2 ;;
                3) IPERF3_SIGNAL_FAILURE=1 ;;
                *) return 2 ;;
            esac
        fi
    done <<EOF_IPERF3_MATCHES
$IPERF3_MATCHES
EOF_IPERF3_MATCHES
    # A failed signal is not a successful stop attempt. Do not silently
    # continue into wait/escalation as though every validated PID was signalled.
    [ "$IPERF3_SIGNAL_FAILURE" -eq 0 ] || return 3
    return 0
}

func_stop() {
    if is_running; then
        process_status=0
    else
        process_status=$?
    fi
    case "$process_status" in
        1) return 0 ;;
        0) ;;
        *)
            log_message "Cannot verify server state (status=$process_status); refusing stop"
            return 2
            ;;
    esac

    iperf3_signal_matches -TERM || {
        signal_status=$?
        log_message "Cannot safely signal server (status=$signal_status)"
        return 2
    }

    attempt=0
    while :; do
        if is_running; then
            process_status=0
        else
            process_status=$?
        fi
        case "$process_status" in
            1) return 0 ;;
            0) ;;
            *)
                log_message "Cannot verify server stop postcondition (status=$process_status)"
                return 2
                ;;
        esac
        if [ "$attempt" -ge 5 ]; then
            break
        fi
        attempt=$((attempt + 1))
        sleep 1 || return 2
    done

    # Re-scan and escalate only against the same executable, server argv and
    # start_time tuple. Never fall back to process-name-wide killall.
    if iperf3_process_state; then
        :
    else
        process_status=$?
        case "$process_status" in
            1) return 0 ;;
            *) return 2 ;;
        esac
    fi
    iperf3_signal_matches -KILL || {
        signal_status=$?
        log_message "Cannot safely escalate server stop (status=$signal_status)"
        return 2
    }

    attempt=0
    while :; do
        if is_running; then
            process_status=0
        else
            process_status=$?
        fi
        case "$process_status" in
            1) return 0 ;;
            0) ;;
            *)
                log_message "Cannot verify server after force-stop (status=$process_status)"
                return 2
                ;;
        esac
        if [ "$attempt" -ge 5 ]; then
            log_message "server is still running after the bounded force-stop wait"
            return 1
        fi
        attempt=$((attempt + 1))
        sleep 1 || return 2
    done
}

func_restart() {
    # Never tear down a running server when its replacement image is unavailable.
    iperf3_check_start_binary || return $?

    if func_stop; then
        :
    else
        restart_stop_status=$?
        if iperf3_process_state; then
            restart_process_state=0
        else
            restart_process_state=$?
        fi
        case "$restart_process_state" in
            1)
                log_message "Stop reported status=$restart_stop_status, but complete process inventory confirms absence; continuing restart"
                ;;
            0)
                log_message "restart aborted because the previous server is still running (stop_status=$restart_stop_status)"
                return "$restart_stop_status"
                ;;
            *)
                log_message "restart aborted because previous server absence is unknown (stop_status=$restart_stop_status, state=$restart_process_state)"
                return "$restart_stop_status"
                ;;
        esac
    fi

    func_start
}

# Protect procfs discovery, detached startup/readiness and identity-safe stop
# as one operation. Direct rc commands may revoke this listener concurrently
# with PID 1 notifications, so neither caller is a sufficient lock boundary.
iperf3_run_locked() {
    if pl_lifecycle_lock_acquire iperf3; then
        :
    else
        lock_status=$?
        log_message "Cannot acquire lifecycle lock (status=$lock_status); refusing $1"
        return "$lock_status"
    fi

    action_status=0
    case "$1" in
        start)
            func_start || action_status=$?
            ;;
        stop)
            func_stop || action_status=$?
            ;;
        restart)
            func_restart || action_status=$?
            ;;
    esac

    if pl_lifecycle_lock_release; then
        :
    else
        release_status=$?
        log_message "Cannot release lifecycle lock (status=$release_status)"
        [ "$action_status" -ne 0 ] || action_status=$release_status
    fi
    return "$action_status"
}

case "$1" in
    start|stop|restart)
        iperf3_run_locked "$1"
        ;;
    *)
        echo "Usage: $0 { start | stop | restart }"
        exit 2
        ;;
esac
