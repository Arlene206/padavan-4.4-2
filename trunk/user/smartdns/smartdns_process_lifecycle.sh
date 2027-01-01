#!/bin/sh
# SmartDNS process inventory is tri-state: RUNNING, ABSENT, or UNKNOWN.
# The shared lifecycle library contains only function definitions, so it
# can be sourced safely whenever the tri-state fallback needs it. Avoid
# command -v here: firmware ash may omit CONFIG_ASH_CMDCMD.
smartdns_load_shared_process_lifecycle()
{
    _smartdns_shared_process_lib=${SMARTDNS_SHARED_PROCESS_LIFECYCLE_LIB:-/usr/lib/process_lifecycle.sh}
    [ -r "$_smartdns_shared_process_lib" ] || return 2
    . "$_smartdns_shared_process_lib" || return 2
}

# Adbyby uses a separate generic read-only name-based process probe.
smartdns_named_process_state()
{
    [ "$#" -eq 1 ] || return 2
    _smartdns_name=$1
    [ -n "$_smartdns_name" ] || return 2
    _smartdns_pids=$(pidof "$_smartdns_name" 2>/dev/null)
    _smartdns_pid_status=$?
    case "$_smartdns_pid_status" in
        0)
            [ -n "$_smartdns_pids" ] || return 2
            case "$_smartdns_pids" in *[!0123456789\ ]*) return 2 ;;
            esac
            case $- in
                *f*) _smartdns_restore_glob=0 ;;
                *) set -f; _smartdns_restore_glob=1 ;;
            esac
            set -- $_smartdns_pids
            [ "$_smartdns_restore_glob" -eq 0 ] || set +f
            [ "$#" -gt 0 ] || return 2
            for _smartdns_pid in "$@"; do
                case "$_smartdns_pid" in ''|0*|*[!0-9]*) return 2 ;;
                esac
            done
            return 0
            ;;
        1)
            [ -z "$_smartdns_pids" ] || return 2
            # BusyBox pidof status 1 is not authoritative absence: it can mean
            # that procfs enumeration was incomplete. Confirm with the shared
            # tri-state scanner so a hidden Adbyby process is not missed.
            smartdns_load_shared_process_lifecycle || return 2
            if PL_PROC_ROOT="${SMARTDNS_PROC_ROOT:-/proc}" pl_process_state "$_smartdns_name"; then
                return 0
            else
                _smartdns_named_status=$?
            fi
            case "$_smartdns_named_status" in
                1) return 1 ;;
                *) return 2 ;;
            esac
            ;;
        *) return 2 ;;
    esac
}

# Read the generation marker used to bracket independent procfs observations.
smartdns_read_process_start_time()
{
    _smartdns_start_pid=$1
    case "$_smartdns_start_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
    _smartdns_start_dir=${SMARTDNS_PROC_ROOT:-/proc}/$_smartdns_start_pid
    [ -d "$_smartdns_start_dir" ] || return 2
    [ -r "$_smartdns_start_dir/stat" ] && [ -f "$_smartdns_start_dir/stat" ] || return 2

    _smartdns_start_time=$(awk -v expected_pid="$_smartdns_start_pid" '
        NR != 1 { invalid = 1 }
        NR == 1 {
            prefix = expected_pid " ("
            if (index($0, prefix) != 1)
                invalid = 1
            sub(/^.*\) /, "")
            if (NF < 20 || $1 !~ /^[RSDZTtXxKWPI]$/ ||
                $20 !~ /^[0-9]+$/ || $20 !~ /[1-9]/ ||
                $1 == "Z" || $1 == "X" || $1 == "x")
                invalid = 1
            else
                start_time = $20
        }
        END {
            if (invalid || NR != 1)
                exit 1
            print start_time
        }
    ' "$_smartdns_start_dir/stat" 2>/dev/null) || return 2
    case "$_smartdns_start_time" in ''|*[!0-9]*) return 2 ;; esac
    printf '%s\n' "$_smartdns_start_time"
}

# Compare /proc/PID/exe with the configured binary without depending on the
# optional BusyBox readlink applet (disabled by this firmware configuration).
# Return 1 for a different executable and 2 when identity cannot be checked.
smartdns_process_executable_matches()
{
    [ "$#" -eq 2 ] || return 2
    [ -L "$1" ] && [ -e "$1" ] || return 2
    [ -f "$2" ] && [ -x "$2" ] || return 2
    [ "$1" -ef "$2" ]
}

# Verify the daemon still has root real/effective credentials. The service is
# launched by PID 1 as root and its generated config does not drop privileges.
# comm/exe/argv alone cannot distinguish a user-launched copy of this binary.
smartdns_process_uid_status()
{
    _smartdns_uid_pid=$1
    case "$_smartdns_uid_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
    _smartdns_uid_root=$SMARTDNS_PROC_ROOT
    [ -n "$_smartdns_uid_root" ] || _smartdns_uid_root=/proc
    _smartdns_uid_dir="$_smartdns_uid_root/$_smartdns_uid_pid"
    [ -d "$_smartdns_uid_dir" ] || return 1
    if ! _smartdns_uid_pair=$(awk '
        $1 == "Uid:" {
            if (NF != 5 || $2 !~ /^[0-9]+$/ || $3 !~ /^[0-9]+$/ ||
                $4 !~ /^[0-9]+$/ || $5 !~ /^[0-9]+$/)
                exit 2
            printf "%s %s\n", $2, $3
            found = 1
            exit
        }
        END {
            if (!found)
                exit 2
        }
    ' "$_smartdns_uid_dir/status" 2>/dev/null); then
        [ ! -d "$_smartdns_uid_dir" ] && return 1
        return 2
    fi
    set -- $_smartdns_uid_pair
    [ "$#" -eq 2 ] || return 2
    [ "$1" = 0 ] && [ "$2" = 0 ] && return 0
    return 1
}

# Return start_time only when /proc proves this PID is the configured SmartDNS
# executable with the complete argv tuple used by Start_smartdns().
# Status 1 means absent/non-matching; 2 means identity unknown.
smartdns_process_identity()
{
    _smartdns_identity_pid=$1
    case "$_smartdns_identity_pid" in ''|0|1|0*|*[!0-9]*) return 1 ;; esac
    _smartdns_proc_root=${SMARTDNS_PROC_ROOT:-/proc}
    _smartdns_proc_dir="$_smartdns_proc_root/$_smartdns_identity_pid"
    [ -d "$_smartdns_proc_dir" ] || return 1
    [ -L "$_smartdns_proc_dir/exe" ] || return 2

    smartdns_process_uid_status "$_smartdns_identity_pid"
    _smartdns_uid_status=$?
    case "$_smartdns_uid_status" in
        0) ;;
        1) return 1 ;;
        *) return 2 ;;
    esac

    _smartdns_start_time_before=$(smartdns_read_process_start_time "$_smartdns_identity_pid") || return 2
    _smartdns_expected_exe=$smartdns_Bin
    [ -n "$_smartdns_expected_exe" ] || _smartdns_expected_exe=/usr/bin/smartdns
    if smartdns_process_executable_matches "$_smartdns_proc_dir/exe" "$_smartdns_expected_exe"; then
        :
    else
        _smartdns_executable_status=$?
        case "$_smartdns_executable_status" in
            1) return 1 ;;
            *) return 2 ;;
        esac
    fi

    [ -r "$_smartdns_proc_dir/cmdline" ] &&
        [ -f "$_smartdns_proc_dir/cmdline" ] &&
        [ -s "$_smartdns_proc_dir/cmdline" ] || return 2
    # /proc/PID/cmdline is NUL-delimited. Reject embedded LF before converting
    # separators to LF, otherwise one argv item can spoof an extra empty argv.
    _smartdns_cmdline_lf_count=$(LC_ALL=C wc -l < "$_smartdns_proc_dir/cmdline" 2>/dev/null) || return 2
    _smartdns_cmdline_lf_count=$(printf '%s' "$_smartdns_cmdline_lf_count" | LC_ALL=C tr -d '[:space:]') || return 2
    case "$_smartdns_cmdline_lf_count" in
        0) ;;
        ''|*[!0-9]*) return 2 ;;
        *) return 1 ;;
    esac
    _smartdns_expected_config=$smartdns_Conf
    [ -n "$_smartdns_expected_config" ] || _smartdns_expected_config=/etc/storage/smartdns.conf
    if ! tr '\000' '\n' < "$_smartdns_proc_dir/cmdline" 2>/dev/null |
        awk -v executable="$_smartdns_expected_exe" -v config="$_smartdns_expected_config" '
            NR == 1 { if ($0 != executable) invalid = 1; next }
            NR == 2 { if ($0 != "-f") invalid = 1; next }
            NR == 3 { if ($0 != "-c") invalid = 1; next }
            NR == 4 { if ($0 != config) invalid = 1; next }
            NR == 5 {
                if ($0 != "" && $0 != "-S")
                    invalid = 1
                optional_arg = 1
                next
            }
            { invalid = 1 }
            END {
                if ((NR == 4 || (NR == 5 && optional_arg)) && !invalid)
                    exit 0
                exit 1
            }
        '; then
        return 1
    fi

    _smartdns_start_time_after=$(smartdns_read_process_start_time "$_smartdns_identity_pid") || return 2
    [ "$_smartdns_start_time_after" = "$_smartdns_start_time_before" ] || return 2
    # Recheck credentials after the PID/executable/argv snapshot is complete.
    smartdns_process_uid_status "$_smartdns_identity_pid"
    _smartdns_uid_status=$?
    case "$_smartdns_uid_status" in
        0) ;;
        1) return 1 ;;
        *) return 2 ;;
    esac
    printf '%s\n' "$_smartdns_start_time_before"
}

# Confirm ABSENT only after the shared helper completes its procfs
# inventory and post-scan pidof check. A same-name process omitted by pidof
# is UNKNOWN here because no validated PID/start-time set is available.
smartdns_process_confirm_absent()
{
    _smartdns_confirm_root=${SMARTDNS_PROC_ROOT:-/proc}
    smartdns_load_shared_process_lifecycle || return 2
    if PL_PROC_ROOT="$_smartdns_confirm_root" pl_process_state smartdns; then
        return 2
    else
        _smartdns_confirm_status=$?
    fi
    case "$_smartdns_confirm_status" in
        1) return 1 ;;
        *) return 2 ;;
    esac
}

# pidof supplies candidate PIDs only; it never authorizes process control.
# Validate numeric pidof output: only canonical, space-separated decimal PIDs.
smartdns_pid_list_validate()
{
    _smartdns_validate_list=$1
    [ -n "$_smartdns_validate_list" ] || return 2
    case "$_smartdns_validate_list" in *[!0123456789\ ]*) return 2 ;; esac
    _smartdns_validate_lines=$(printf '%s\n' "$_smartdns_validate_list" | tr ' ' '\n') || return 2
    _smartdns_validate_count=0
    while IFS= read -r _smartdns_validate_pid; do
        [ -n "$_smartdns_validate_pid" ] || continue
        case "$_smartdns_validate_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
        _smartdns_validate_count=$((_smartdns_validate_count + 1))
    done <<EOF
$_smartdns_validate_lines
EOF
    [ "$_smartdns_validate_count" -gt 0 ] || return 2
    return 0
}

# pidof may report a name-spoofing process while omitting the actual daemon.
# Scan every visible PID and validate executable, complete argv and start
# time before reporting RUNNING or confirmed ABSENT.
smartdns_process_scan_procfs()
{
    smartdns_process_pids=
    smartdns_process_ids=
    _smartdns_scan_root=${SMARTDNS_PROC_ROOT:-/proc}
    [ -d "$_smartdns_scan_root" ] &&
        [ -r "$_smartdns_scan_root" ] &&
        [ -x "$_smartdns_scan_root" ] || return 2
    _smartdns_scan_entries=$(LC_ALL=C ls -1 "$_smartdns_scan_root" 2>/dev/null) || return 2
    [ -n "$_smartdns_scan_entries" ] || return 2
    _smartdns_scan_numeric_found=0
    _smartdns_scan_candidates=

    while IFS= read -r _smartdns_scan_pid; do
        case "$_smartdns_scan_pid" in
            ''|*[!0-9]*) continue ;;
            0*) return 2 ;;
        esac
        _smartdns_scan_dir="$_smartdns_scan_root/$_smartdns_scan_pid"
        [ -d "$_smartdns_scan_dir" ] || continue
        _smartdns_scan_numeric_found=1
        if IFS= read -r _smartdns_scan_stat < "$_smartdns_scan_dir/stat"; then
            :
        else
            [ -d "$_smartdns_scan_dir" ] || continue
            return 2
        fi
        case "$_smartdns_scan_stat" in
            "$_smartdns_scan_pid ("*) ;;
            *) return 2 ;;
        esac
        _smartdns_scan_rest=${_smartdns_scan_stat#"$_smartdns_scan_pid ("}
        _smartdns_scan_comm=${_smartdns_scan_rest%)*}
        [ "$_smartdns_scan_comm" != "$_smartdns_scan_rest" ] || return 2
        [ "$_smartdns_scan_comm" = smartdns ] || continue

        if _smartdns_scan_start=$(smartdns_process_identity "$_smartdns_scan_pid"); then
            if [ -n "$_smartdns_scan_candidates" ]; then
                _smartdns_scan_candidates="$_smartdns_scan_candidates
$_smartdns_scan_pid:$_smartdns_scan_start"
            else
                _smartdns_scan_candidates="$_smartdns_scan_pid:$_smartdns_scan_start"
            fi
        else
            _smartdns_scan_identity_status=$?
            case "$_smartdns_scan_identity_status" in
                1) ;; # Same comm, but executable or argv proves it is an impostor.
                *) return 2 ;;
            esac
        fi
    done <<EOF
$_smartdns_scan_entries
EOF

    [ "$_smartdns_scan_numeric_found" -eq 1 ] || return 2

    # Later executable/argv reads can overlap reuse of an earlier candidate.
    # Revalidate the original generation set before publishing any PID.
    _smartdns_verified_ids=
    _smartdns_verified_pids=
    while IFS= read -r _smartdns_recheck_record; do
        [ -n "$_smartdns_recheck_record" ] || continue
        case "$_smartdns_recheck_record" in
            *:*)
                _smartdns_recheck_pid=${_smartdns_recheck_record%%:*}
                _smartdns_saved_start=${_smartdns_recheck_record#*:}
                ;;
            *) return 2 ;;
        esac
        case "$_smartdns_recheck_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
        case "$_smartdns_saved_start" in ''|*[!0-9]*) return 2 ;; esac

        if _smartdns_recheck_start=$(smartdns_process_identity "$_smartdns_recheck_pid"); then
            [ "$_smartdns_recheck_start" = "$_smartdns_saved_start" ] || return 2
            [ -d "$_smartdns_scan_root/$_smartdns_recheck_pid" ] || continue
            if [ -n "$_smartdns_verified_ids" ]; then
                _smartdns_verified_ids="$_smartdns_verified_ids $_smartdns_recheck_pid:$_smartdns_recheck_start"
                _smartdns_verified_pids="$_smartdns_verified_pids $_smartdns_recheck_pid"
            else
                _smartdns_verified_ids="$_smartdns_recheck_pid:$_smartdns_recheck_start"
                _smartdns_verified_pids=$_smartdns_recheck_pid
            fi
        else
            _smartdns_recheck_status=$?
            case "$_smartdns_recheck_status" in
                1)
                    # The PID is still visible, but its executable or argv
                    # proves it is no longer the captured SmartDNS candidate.
                    # Drop that stale generation and keep validating the
                    # remaining original candidates.
                    continue
                    ;;
                2)
                    [ -d "$_smartdns_scan_root/$_smartdns_recheck_pid" ] || continue
                    # An extant candidate whose identity cannot be read makes
                    # the complete scan UNKNOWN, never a partial snapshot.
                    return 2
                    ;;
                *) return 2 ;;
            esac
        fi
    done <<EOF
$_smartdns_scan_candidates
EOF

    # If every original candidate vanished, this sample cannot prove ABSENT.
    if [ -n "$_smartdns_scan_candidates" ]; then
        [ -n "$_smartdns_verified_ids" ] || return 2
    fi
    smartdns_process_ids=$_smartdns_verified_ids
    smartdns_process_pids=$_smartdns_verified_pids
    [ -n "$smartdns_process_ids" ] && return 0
    return 1
}

# pidof supplies candidates, never authority for process control.
smartdns_process_state()
{
    smartdns_process_pids=
    smartdns_process_ids=
    _smartdns_pid_output=$(pidof smartdns 2>/dev/null)
    _smartdns_pid_status=$?
    case "$_smartdns_pid_status" in
        0)
            smartdns_pid_list_validate "$_smartdns_pid_output" || return 2
            ;;
        1)
            [ -z "$_smartdns_pid_output" ] || return 2
            smartdns_process_confirm_absent
            return $?
            ;;
        *) return 2 ;;
    esac

    if smartdns_process_scan_procfs; then
        return 0
    else
        _smartdns_scan_status=$?
    fi
    case "$_smartdns_scan_status" in
        1) ;;
        *) return 2 ;;
    esac

    # Close the appearance race by revalidating the post-scan PID snapshot.
    _smartdns_post_output=$(pidof smartdns 2>/dev/null)
    _smartdns_post_status=$?
    case "$_smartdns_post_status" in
        1)
            [ -z "$_smartdns_post_output" ] || return 2
            return 1
            ;;
        0)
            smartdns_pid_list_validate "$_smartdns_post_output" || return 2
            _smartdns_post_lines=$(printf '%s\n' "$_smartdns_post_output" | tr ' ' '\n') || return 2
            while IFS= read -r _smartdns_post_pid; do
                [ -n "$_smartdns_post_pid" ] || continue
                if _smartdns_post_start=$(smartdns_process_identity "$_smartdns_post_pid"); then
                    if [ -n "$smartdns_process_ids" ]; then
                        smartdns_process_ids="$smartdns_process_ids $_smartdns_post_pid:$_smartdns_post_start"
                        smartdns_process_pids="$smartdns_process_pids $_smartdns_post_pid"
                    else
                        smartdns_process_ids="$_smartdns_post_pid:$_smartdns_post_start"
                        smartdns_process_pids=$_smartdns_post_pid
                    fi
                else
                    _smartdns_post_identity_status=$?
                    case "$_smartdns_post_identity_status" in
                        1) ;;
                        *) return 2 ;;
                    esac
                fi
            done <<EOF
$_smartdns_post_lines
EOF
            [ -n "$smartdns_process_ids" ] && return 0
            return 1
            ;;
        *) return 2 ;;
    esac
}

# Return 0 when absent, 1 when still running after bounded wait, 2 unknown.
smartdns_wait_stopped()
{
    _smartdns_wait_count=0
    while [ "$_smartdns_wait_count" -lt 3 ]; do
        if smartdns_process_state; then _smartdns_wait_state=0
        else _smartdns_wait_state=$?; fi
        case "$_smartdns_wait_state" in
            1) return 0 ;;
            2) return 2 ;;
            0) ;;
        esac
        _smartdns_wait_count=$((_smartdns_wait_count + 1))
        if [ "$_smartdns_wait_count" -lt 3 ]; then sleep 1 || return 2; fi
    done
    if smartdns_process_state; then return 1
    else _smartdns_wait_state=$?; fi
    case "$_smartdns_wait_state" in
        1) return 0 ;;
        2) return 2 ;;
        *) return 1 ;;
    esac
}

# Revalidate each PID/start_time immediately before its PID-scoped signal.
smartdns_signal_process_ids()
{
    _smartdns_signal=$1
    _smartdns_signal_ids=$2
    case "$_smartdns_signal" in TERM|KILL) ;; *) return 2 ;; esac
    _smartdns_signal_status=0
    for _smartdns_identity in $_smartdns_signal_ids; do
        case "$_smartdns_identity" in *:*) ;; *) return 2 ;; esac
        _smartdns_signal_pid=$(printf '%s\n' "$_smartdns_identity" | cut -d: -f1)
        _smartdns_signal_start=$(printf '%s\n' "$_smartdns_identity" | cut -d: -f2)
        case "$_smartdns_signal_start" in ''|*[!0-9]*) return 2 ;; esac
        if _smartdns_current_start=$(smartdns_process_identity "$_smartdns_signal_pid"); then
            [ "$_smartdns_current_start" = "$_smartdns_signal_start" ] || continue
        else
            _smartdns_identity_status=$?
            case "$_smartdns_identity_status" in 1) continue ;; *) return 2 ;; esac
        fi
        if kill "-$_smartdns_signal" "$_smartdns_signal_pid" >/dev/null 2>&1; then
            :
        else
            _smartdns_kill_status=$?
            if [ "$_smartdns_signal_status" -eq 0 ]; then
                _smartdns_signal_status=$_smartdns_kill_status
                [ "$_smartdns_signal_status" -ne 0 ] || _smartdns_signal_status=1
            fi
        fi
    done
    return "$_smartdns_signal_status"
}

smartdns_stop_process()
{
    if smartdns_process_state; then _smartdns_state=0
    else _smartdns_state=$?; fi
    case "$_smartdns_state" in
        1) return 0 ;;
        0) _smartdns_stop_ids=$smartdns_process_ids ;;
        *) return 2 ;;
    esac

    # Linux 4.4 has no pidfd; a final validate-to-kill race remains.
    smartdns_signal_process_ids TERM "$_smartdns_stop_ids" || {
        _smartdns_signal_status=$?
        [ "$_smartdns_signal_status" -ne 2 ] || return 2
    }
    smartdns_wait_stopped
    _smartdns_wait_status=$?
    case "$_smartdns_wait_status" in
        0) return 0 ;;
        2) return 2 ;;
        1) _smartdns_kill_ids=$_smartdns_stop_ids ;;
        *) return 2 ;;
    esac
    smartdns_signal_process_ids KILL "$_smartdns_kill_ids" || {
        _smartdns_signal_status=$?
        [ "$_smartdns_signal_status" -ne 2 ] || return 2
    }
    smartdns_wait_stopped
}
