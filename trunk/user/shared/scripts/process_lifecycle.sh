#!/bin/sh
# Shared POSIX process lifecycle primitives.
# pl_process_state NAME: 0=RUNNING, 1=confirmed ABSENT, 2=UNKNOWN.
# Confirm at least one whitespace-separated pidof candidate still names a live
# process. A successful pidof exit status alone is only a possibly stale snapshot.
pl_pidof_process_running()
{
    [ "$#" -eq 2 ] || return 2
    pl_pidof_name="$1"
    pl_pidof_output="$2"
    [ -n "$pl_pidof_name" ] && [ -n "$pl_pidof_output" ] || return 2

    pl_pidof_candidates=$(printf '%s\n' "$pl_pidof_output" |
        awk '{ for (i = 1; i <= NF; i++) {
            if ($i !~ /^[1-9][0-9]*$/) invalid = 1;
            else print $i;
            count++
        } }
        END { if (invalid || count == 0) exit 1 }' 2>/dev/null) || return 2
    pl_pidof_identity_found=0
    while IFS= read -r pl_pidof_candidate; do
        [ -n "$pl_pidof_candidate" ] || continue
        if pl_process_start_time "$pl_pidof_candidate" "$pl_pidof_name" >/dev/null 2>&1; then
            pl_pidof_identity_found=1
        fi
    done <<EOF
$pl_pidof_candidates
EOF
    [ "$pl_pidof_identity_found" -eq 1 ] || return 2
    return 0
}

pl_process_state()
{
    pl_name="$1"
    [ -n "$pl_name" ] || return 2
    if pl_pid_output=$(pidof "$pl_name" 2>/dev/null); then pl_pid_status=0; else pl_pid_status=$?; fi
    case "$pl_pid_status" in
        0)
            [ -n "$pl_pid_output" ] || return 2
            # A positive pidof result is provisional until its PID is checked in procfs.
            pl_pidof_process_running "$pl_name" "$pl_pid_output" || return 2
            return 0 ;;
        1)
            [ -z "$pl_pid_output" ] || return 2
            # pidof status 1 is ambiguous on BusyBox: it can mean either
            # "not found" or an incomplete procfs scan. Confirm absence by
            # enumerating every visible numeric PID and reading its stat file.
            pl_proc_root="${PL_PROC_ROOT:-/proc}"
            if [ ! -d "$pl_proc_root" ] || [ ! -r "$pl_proc_root" ] || [ ! -x "$pl_proc_root" ]; then
                return 2
            fi
            pl_proc_listing=$(ls -1 "$pl_proc_root" 2>/dev/null) || return 2
            # An empty or non-PID-only listing is not a complete procfs
            # inventory. A live PID namespace always exposes at least PID 1.
            pl_proc_numeric_found=0
            # Linux TASK_COMM_LEN truncates comm to 15 bytes. Retain the
            # expected truncated name so the argv[0] fallback below is used
            # only for plausible matches, not every unrelated proc entry.
            pl_proc_expected_comm=$(printf '%s\n' "$pl_name" | LC_ALL=C cut -c 1-15) || return 2
            # procfs names are newline-delimited. Do not use the caller's
            # IFS for this inventory: callers may deliberately set IFS=:.
            while IFS= read -r pl_proc_pid; do
                case "$pl_proc_pid" in
                    ''|*[!0-9]*) continue ;;
                    0*) return 2 ;;
                esac
                pl_proc_dir="$pl_proc_root/$pl_proc_pid"
                [ -d "$pl_proc_dir" ] || continue
                pl_proc_numeric_found=1
                if IFS= read -r pl_proc_stat < "$pl_proc_dir/stat"; then
                    :
                else
                    # PID exit between enumeration and read is normal; a
                    # still-present directory with unreadable stat is UNKNOWN.
                    [ -d "$pl_proc_dir" ] || continue
                    return 2
                fi
                # The PID field must match the procfs directory. Parsing
                # only a command name and a nonempty state can misclassify a
                # truncated or malformed stat record as a live task.
                case "$pl_proc_stat" in
                    "$pl_proc_pid ("*) ;;
                    *) return 2 ;;
                esac
                pl_proc_name=${pl_proc_stat#*(}
                pl_proc_name=${pl_proc_name%)*}
                pl_proc_fields=${pl_proc_stat##*) }
                # A valid /proc/PID/stat record contains fields 3 through 22.
                # Checking only PID/state accepted newline-terminated truncated
                # records as a complete process observation.
                # Preserve both the value and set/unset state of IFS. An
                # unset IFS means the shell's default whitespace separators;
                # restoring it as an explicitly empty value changes caller behavior.
                if [ "${IFS+x}" = x ]; then
                    pl_proc_ifs_was_set=1
                    pl_proc_saved_ifs=$IFS
                else
                    pl_proc_ifs_was_set=0
                fi
                case "$-" in *f*) pl_proc_glob_disabled=1 ;; *) pl_proc_glob_disabled=0 ;; esac
                set -f
                IFS=' '
                set -- $pl_proc_fields
                if [ "$pl_proc_ifs_was_set" -eq 1 ]; then
                    IFS=$pl_proc_saved_ifs
                else
                    unset IFS
                fi
                [ "$pl_proc_glob_disabled" -eq 1 ] || set +f
                [ "$#" -ge 20 ] || return 2
                pl_proc_state=$1
                case "${20}" in
                    ''|*[!0-9]*) return 2 ;;
                    *[1-9]*) ;;
                    *) return 2 ;;
                esac
                case "$pl_proc_state" in
                    R|S|D|Z|T|t|X|x|K|W|P|I) ;;
                    *) return 2 ;;
                esac
                case "$pl_proc_state" in Z|X|x) continue ;; esac
                [ "$pl_proc_name" = "$pl_name" ] && return 0
                # A long executable name may have a truncated comm even
                # though pidof returned no candidates. Check argv[0] only
                # when this task's comm matches the expected 15-byte prefix.
                if [ "$pl_name" != "$pl_proc_expected_comm" ] &&
                    [ "$pl_proc_name" = "$pl_proc_expected_comm" ]; then
                    if pl_proc_start=$(pl_process_start_time "$pl_proc_pid" "$pl_name"); then
                        return 0
                    else
                        pl_proc_identity_status=$?
                    fi
                    case "$pl_proc_identity_status" in
                        1) ;;
                        2)
                            [ -d "$pl_proc_dir" ] || continue
                            return 2 ;;
                        *) return 2 ;;
                    esac
                fi
            done <<EOF
$pl_proc_listing
EOF
            [ "$pl_proc_numeric_found" -eq 1 ] || return 2
            # Close the startup race between the procfs directory snapshot and
            # the end of this scan. A daemon appearing after ls captured its
            # names must not be reported ABSENT to a concurrent start request.
            if pl_proc_postscan_output=$(pidof "$pl_name" 2>/dev/null); then
                pl_proc_postscan_status=0
            else
                pl_proc_postscan_status=$?
            fi
            case "$pl_proc_postscan_status" in
                0)
                    # The post-scan race check is also a candidate list: never
                    # turn stale pidof output into a false RUNNING result.
                    pl_pidof_process_running "$pl_name" "$pl_proc_postscan_output" || return 2
                    return 0 ;;
                1)
                    [ -z "$pl_proc_postscan_output" ] || return 2
                    return 1 ;;
                *) return 2 ;;
            esac ;;
        *) return 2 ;;
    esac
}
# pl_wait_started NAME INITIAL_WAIT PROBES RETRY_WAIT:
# 0=confirmed RUNNING, 1=confirmed ABSENT after bounded probes,
# 2=UNKNOWN, invalid arguments or an interrupted wait.
pl_wait_started()
{
    pl_start_name="$1"
    pl_start_initial="$2"
    pl_start_attempts="$3"
    pl_start_retry="$4"
    [ -n "$pl_start_name" ] || return 2
    for pl_start_value in "$pl_start_initial" "$pl_start_attempts" "$pl_start_retry"; do
        case "$pl_start_value" in ''|*[!0-9]*) return 2 ;; esac
    done
    [ "$pl_start_attempts" -gt 0 ] || return 2
    if [ "$pl_start_initial" -gt 0 ]; then
        sleep "$pl_start_initial" || return 2
    fi
    pl_start_attempt=0
    while [ "$pl_start_attempt" -lt "$pl_start_attempts" ]; do
        if pl_process_state "$pl_start_name"; then pl_start_state=0; else pl_start_state=$?; fi
        case "$pl_start_state" in 0) return 0 ;; 1) ;; *) return 2 ;; esac
        pl_start_attempt=$((pl_start_attempt + 1))
        [ "$pl_start_attempt" -lt "$pl_start_attempts" ] || return 1
        if [ "$pl_start_retry" -gt 0 ]; then sleep "$pl_start_retry" || return 2; fi
    done
    return 1
}
pl_wait_stopped()
{
    pl_wait_name="$1"; pl_wait_limit="$2"
    case "$pl_wait_limit" in ''|*[!0-9]*) return 2 ;; esac
    pl_wait_count=0
    while :; do
        if pl_process_state "$pl_wait_name"; then pl_wait_state=0; else pl_wait_state=$?; fi
        case "$pl_wait_state" in 1) return 0 ;; 0) ;; *) return 2 ;; esac
        [ "$pl_wait_count" -lt "$pl_wait_limit" ] || return 1
        sleep 1 || return 2
        pl_wait_count=$((pl_wait_count + 1))
    done
}
# Return a process' start time when PID plus executable-name evidence match.
# Linux truncates task comm to 15 bytes; if comm differs, verify argv[0].
# Status 1 means the PID disappeared or names another process; status 2 means
# the procfs/cmdline identity could not be verified.
pl_process_stat_identity()
{
    [ "$#" -eq 2 ] || return 2
    pl_stat_pid="$1"
    pl_stat_name="$2"
    case "$pl_stat_pid" in ''|0|*[!0-9]*) return 2 ;; esac
    [ -n "$pl_stat_name" ] || return 2
    pl_stat_dir="${PL_PROC_ROOT:-/proc}/$pl_stat_pid"
    [ -d "$pl_stat_dir" ] || return 1
    [ -r "$pl_stat_dir/stat" ] || return 2
    pl_stat_identity=$(LC_ALL=C awk -v expected_pid="$pl_stat_pid" \
        -v expected_name="$pl_stat_name" '
        NR != 1 { malformed = 1 }
        NR == 1 {
            if (index($0, expected_pid " (") != 1)
                malformed = 1
            raw = $0
            tail = $0
            if (sub(/^.*[)] /, "", tail) == 0)
                malformed = 1
            comm_length = length(raw) - length(tail) - length(expected_pid) - 4
            if (comm_length < 0)
                malformed = 1
            else
                comm = substr(raw, length(expected_pid) + 3, comm_length)
            count = split(tail, fields, / +/)
            if (count < 20 || fields[1] !~ /^[RSDZTtXxKWPI]$/ ||
                fields[20] !~ /^[0-9]+$/ || fields[20] !~ /[1-9]/)
                malformed = 1
            else {
                state = fields[1]
                start_time = fields[20]
            }
        }
        END {
            if (NR != 1 || malformed)
                exit 2
            if (state == "Z" || state == "X" || state == "x")
                exit 1
            if (comm == expected_name)
                match_mode = "comm"
            else if (length(expected_name) > 15 &&
                     comm == substr(expected_name, 1, 15))
                match_mode = "argv0"
            else
                exit 1
            print start_time " " match_mode
        }
    ' "$pl_stat_dir/stat" 2>/dev/null) || return $?
    case "$pl_stat_identity" in
        *' '*) ;;
        *) return 2 ;;
    esac
    printf '%s\n' "$pl_stat_identity"
}

pl_process_start_time()
{
    [ "$#" -eq 2 ] || return 2
    pl_identity_pid="$1"
    pl_identity_name="$2"
    case "$pl_identity_pid" in ''|0|*[!0-9]*) return 2 ;; esac
    [ -n "$pl_identity_name" ] || return 2
    pl_identity_dir="${PL_PROC_ROOT:-/proc}/$pl_identity_pid"
    pl_identity_start=$(pl_process_stat_identity "$pl_identity_pid" "$pl_identity_name") || return $?
    # Parse the AWK result with parameter expansion rather than IFS-driven
    # field splitting: this library is sourced into callers that may customize
    # IFS, and process identity checks must not depend on that shell setting.
    case "$pl_identity_start" in
        *' '*) ;;
        *) return 2 ;;
    esac
    pl_identity_start_value=${pl_identity_start%% *}
    pl_identity_match_mode=${pl_identity_start#* }
    case "$pl_identity_start_value" in
        ''|*[!0-9]*) return 2 ;;
    esac
    case "$pl_identity_match_mode" in
        comm)
            ;;
        argv0)
            [ -r "$pl_identity_dir/cmdline" ] || return 2
            # argv[0] is NUL-delimited and may itself contain newlines. Parse
            # its exact bytes rather than truncating it through line tools.
            pl_identity_cmdline_hex=$(hexdump -v -e '1/1 "%02x"' "$pl_identity_dir/cmdline" 2>/dev/null) || return 2
            # Require a complete NUL-terminated argv snapshot. Long scripts
            # and BusyBox applets may expose their executable/script name in
            # argv[1], while argv[0] names the interpreter or BusyBox binary.
            case "$pl_identity_cmdline_hex" in
                *00) ;;
                *) return 2 ;;
            esac
            case "$pl_identity_cmdline_hex" in
                *00*)
                    pl_identity_argv0_hex=${pl_identity_cmdline_hex%%00*}
                    pl_identity_after_argv0=${pl_identity_cmdline_hex#*00} ;;
                *) return 2 ;;
            esac
            # An empty argv[0] cannot corroborate a truncated comm name.
            [ -n "$pl_identity_argv0_hex" ] || return 2
            pl_identity_name_hex=$(printf '%s' "$pl_identity_name" |
                hexdump -v -e '1/1 "%02x"' 2>/dev/null) || return 2
            pl_identity_argv0_basename_hex=${pl_identity_argv0_hex##*2f}
            if [ "$pl_identity_argv0_basename_hex" != "$pl_identity_name_hex" ]; then
                case "$pl_identity_after_argv0" in
                    *00*) pl_identity_argv1_hex=${pl_identity_after_argv0%%00*} ;;
                    '') return 1 ;;
                    *) return 2 ;;
                esac
                [ -n "$pl_identity_argv1_hex" ] || return 1
                pl_identity_argv1_basename_hex=${pl_identity_argv1_hex##*2f}
                [ "$pl_identity_argv1_basename_hex" = "$pl_identity_name_hex" ] || return 1
            fi
            # PID can be recycled after stat was read but before cmdline was
            # sampled. Re-read /proc/PID/stat and require the same generation
            # before returning an identity that may later authorize a signal.
            pl_identity_verified_start=$(pl_process_stat_identity \
                "$pl_identity_pid" "$pl_identity_name") || return $?
            [ "$pl_identity_verified_start" = "$pl_identity_start" ] || return 2

            # execve() preserves PID and start_time, and a replacement command
            # can retain the same truncated comm prefix. Read cmdline again and
            # require byte-for-byte equality before accepting argv identity.
            pl_identity_verified_cmdline_hex=$(hexdump -v -e '1/1 "%02x"' \
                "$pl_identity_dir/cmdline" 2>/dev/null) || return 2
            case "$pl_identity_verified_cmdline_hex" in
                *00) ;;
                *) return 2 ;;
            esac
            [ "$pl_identity_verified_cmdline_hex" = "$pl_identity_cmdline_hex" ] ||
                return 2

            # Bracket the second argv sample with a final stat-generation read.
            pl_identity_verified_start_after_cmdline=$(pl_process_stat_identity \
                "$pl_identity_pid" "$pl_identity_name") || return $?
            [ "$pl_identity_verified_start_after_cmdline" = "$pl_identity_start" ] ||
                return 2
            ;;
        *)
            return 2 ;;
    esac
    printf '%s\n' "$pl_identity_start_value"
}

# When pidof cannot produce a complete candidate list, rebuild a stable
# PID/start-time snapshot from procfs. Every numeric PID must be inspectable,
# and two complete passes must agree before any caller is allowed to signal.
# Return 0 with a snapshot, 1 only for a stable empty inventory, or 2 UNKNOWN.
pl_process_snapshot_procfs()
{
    [ "$#" -eq 1 ] || return 2
    pl_snapshot_procfs_name="$1"
    [ -n "$pl_snapshot_procfs_name" ] || return 2
    pl_snapshot_procfs_root="${PL_PROC_ROOT:-/proc}"
    [ -d "$pl_snapshot_procfs_root" ] &&
        [ -r "$pl_snapshot_procfs_root" ] &&
        [ -x "$pl_snapshot_procfs_root" ] || return 2

    pl_snapshot_procfs_first=""
    for pl_snapshot_procfs_pass in 1 2; do
        pl_snapshot_procfs_listing=$(LC_ALL=C ls -1 "$pl_snapshot_procfs_root" 2>/dev/null) || return 2
        pl_snapshot_procfs_numeric_found=0
        pl_snapshot_procfs_result=""
        while IFS= read -r pl_snapshot_procfs_pid; do
            case "$pl_snapshot_procfs_pid" in
                ''|*[!0-9]*) continue ;;
                0*) return 2 ;;
            esac
            pl_snapshot_procfs_dir="$pl_snapshot_procfs_root/$pl_snapshot_procfs_pid"
            [ -d "$pl_snapshot_procfs_dir" ] || continue
            pl_snapshot_procfs_numeric_found=1
            if pl_snapshot_procfs_start=$(pl_process_start_time \
                "$pl_snapshot_procfs_pid" "$pl_snapshot_procfs_name"); then
                pl_snapshot_procfs_result="${pl_snapshot_procfs_result}${pl_snapshot_procfs_pid} ${pl_snapshot_procfs_start}
"
            else
                pl_snapshot_procfs_identity_status=$?
                case "$pl_snapshot_procfs_identity_status" in
                    1) ;;
                    2)
                        [ -d "$pl_snapshot_procfs_dir" ] || continue
                        return 2 ;;
                    *) return 2 ;;
                esac
            fi
        done <<EOF
$pl_snapshot_procfs_listing
EOF
        [ "$pl_snapshot_procfs_numeric_found" -eq 1 ] || return 2
        if [ "$pl_snapshot_procfs_pass" -eq 1 ]; then
            pl_snapshot_procfs_first="$pl_snapshot_procfs_result"
        else
            [ "$pl_snapshot_procfs_result" = "$pl_snapshot_procfs_first" ] || return 2
        fi
    done

    if [ -z "$pl_snapshot_procfs_result" ]; then
        # A fresh state check catches a process that appeared after the second
        # directory listing; a failed or incomplete recheck remains UNKNOWN.
        if pl_process_state "$pl_snapshot_procfs_name"; then
            return 2
        else
            pl_snapshot_procfs_state=$?
        fi
        [ "$pl_snapshot_procfs_state" -eq 1 ] && return 1
        return 2
    fi
    printf '%s' "$pl_snapshot_procfs_result"
}

# Capture only PIDs returned by pidof whose /proc identity matches the name.
# Each line is "pid starttime"; no later same-name process joins this snapshot.
pl_process_snapshot()
{
    [ "$#" -eq 1 ] || return 2
    pl_snapshot_name="$1"
    [ -n "$pl_snapshot_name" ] || return 2
    if pl_snapshot_pids=$(pidof "$pl_snapshot_name" 2>/dev/null); then
        pl_snapshot_pid_status=0
    else
        pl_snapshot_pid_status=$?
    fi
    case "$pl_snapshot_pid_status" in
        1)
            if pl_snapshot_fallback=$(pl_process_snapshot_procfs "$pl_snapshot_name"); then
                printf '%s' "$pl_snapshot_fallback"
                return 0
            else
                pl_snapshot_fallback_status=$?
            fi
            case "$pl_snapshot_fallback_status" in
                1) return 1 ;;
                *) return 2 ;;
            esac ;;
        0)
            [ -n "$pl_snapshot_pids" ] || return 2
            # pidof returns a whitespace-separated PID list, usually on one
            # line. Normalize it before the per-PID procfs identity loop below.
            pl_snapshot_pids_normalized=$(printf '%s\n' "$pl_snapshot_pids" |
                awk '{
                    for (i = 1; i <= NF; i++) {
                        if ($i !~ /^[1-9][0-9]*$/ || seen[$i]++)
                            invalid = 1
                        else
                            print $i
                        count++
                    }
                }
                END { if (invalid || count == 0) exit 1 }' 2>/dev/null) || return 2 ;;
        *) return 2 ;;
    esac
    pl_snapshot_result=""
    while IFS= read -r pl_snapshot_pid; do
        [ -n "$pl_snapshot_pid" ] || continue
        pl_snapshot_dir="${PL_PROC_ROOT:-/proc}/$pl_snapshot_pid"
        [ -d "$pl_snapshot_dir" ] || continue
        if pl_snapshot_start=$(pl_process_start_time "$pl_snapshot_pid" "$pl_snapshot_name"); then
            pl_snapshot_result="${pl_snapshot_result}${pl_snapshot_pid} ${pl_snapshot_start}
"
        else
            pl_snapshot_identity_status=$?
            case "$pl_snapshot_identity_status" in
                1) continue ;;
                2)
                    [ -d "$pl_snapshot_dir" ] || continue
                    return 2 ;;
                *) return 2 ;;
            esac
        fi
    done <<EOF
$pl_snapshot_pids_normalized
EOF
    if [ -z "$pl_snapshot_result" ]; then
        if pl_process_state "$pl_snapshot_name"; then
            return 2
        else
            pl_snapshot_state=$?
        fi
        [ "$pl_snapshot_state" -eq 1 ] && return 1
        return 2
    fi
    printf '%s' "$pl_snapshot_result"
}

# Tests override this signal primitive to model process transitions. Production
# always delivers a PID-scoped signal rather than resolving a mutable name.
pl_signal_pid()
{
    case "$1" in TERM|KILL|HUP) ;; *) return 2 ;; esac
    kill "-$1" "$2" >/dev/null 2>&1
}

# Signal only original snapshot members whose comm and starttime still match.
# A replacement or reused PID is never substituted into the original target set.
pl_signal_process_snapshot()
{
    [ "$#" -eq 3 ] || return 2
    pl_signal_name="$1"
    pl_signal_snapshot="$2"
    pl_signal_members="$3"
    case "$pl_signal_name" in TERM|KILL|HUP) ;; *) return 2 ;; esac
    [ -n "$pl_signal_snapshot" ] || return 2
    pl_signal_delivered=0
    while IFS=' ' read -r pl_signal_pid_value pl_signal_start_value; do
        [ -n "$pl_signal_pid_value" ] || continue
        case "$pl_signal_pid_value" in ''|0*|*[!0-9]*) return 2 ;; esac
        case "$pl_signal_start_value" in ''|*[!0-9]*) return 2 ;; esac
        pl_signal_dir="${PL_PROC_ROOT:-/proc}/$pl_signal_pid_value"
        [ -d "$pl_signal_dir" ] || continue
        if pl_signal_current_start=$(pl_process_start_time "$pl_signal_pid_value" "$pl_signal_members"); then
            [ "$pl_signal_current_start" = "$pl_signal_start_value" ] || continue
        else
            pl_signal_identity_status=$?
            case "$pl_signal_identity_status" in
                1) continue ;;
                2)
                    [ -d "$pl_signal_dir" ] || continue
                    return 2 ;;
                *) return 2 ;;
            esac
        fi
        if pl_signal_pid "$pl_signal_name" "$pl_signal_pid_value"; then
            pl_signal_delivered=$((pl_signal_delivered + 1))
        else
            [ -d "$pl_signal_dir" ] || continue
            if pl_signal_current_start=$(pl_process_start_time "$pl_signal_pid_value" "$pl_signal_members"); then
                [ "$pl_signal_current_start" = "$pl_signal_start_value" ] || continue
                return 2
            else
                pl_signal_identity_status=$?
                case "$pl_signal_identity_status" in
                    1) continue ;;
                    2)
                        [ -d "$pl_signal_dir" ] || continue
                        return 2 ;;
                    *) return 2 ;;
                esac
            fi
        fi
    done <<EOF
$pl_signal_snapshot
EOF
    return 0
}


# pl_reload_named NAME:
# 0=at least one process in the original identity-bound snapshot accepted HUP,
# 1=confirmed absent/no original process accepted HUP, 2=inventory or signal
# delivery could not be verified. Never trust stale pidof output as success.
pl_reload_named()
{
    [ "$#" -eq 1 ] || return 2
    pl_reload_name="$1"
    [ -n "$pl_reload_name" ] || return 2

    if pl_reload_snapshot=$(pl_process_snapshot "$pl_reload_name"); then
        :
    else
        pl_reload_snapshot_status=$?
        case "$pl_reload_snapshot_status" in
            1) return 1 ;;
            *) return 2 ;;
        esac
    fi

    pl_signal_process_snapshot HUP "$pl_reload_snapshot" "$pl_reload_name" || return $?
    [ "$pl_signal_delivered" -gt 0 ] || return 1
    return 0
}

# TERM first; escalate only to processes captured before the first signal.
# Every signal is preceded by PID, comm and start-time revalidation.
pl_stop_named()
{
    pl_stop_name="$1"; pl_term_wait="$2"; pl_kill_wait="$3"
    [ -n "$pl_stop_name" ] || return 2
    if pl_stop_snapshot=$(pl_process_snapshot "$pl_stop_name"); then
        :
    else
        pl_stop_snapshot_status=$?
        case "$pl_stop_snapshot_status" in 1) return 0 ;; *) return 2 ;; esac
    fi
    pl_signal_process_snapshot TERM "$pl_stop_snapshot" "$pl_stop_name" || return $?
    if pl_wait_stopped "$pl_stop_name" "$pl_term_wait"; then return 0; else pl_wait_status=$?; fi
    case "$pl_wait_status" in 2) return 2 ;; 1) ;; *) return 2 ;; esac
    pl_signal_process_snapshot KILL "$pl_stop_snapshot" "$pl_stop_name" || return $?
    if pl_wait_stopped "$pl_stop_name" "$pl_kill_wait"; then return 0; else pl_wait_status=$?; fi
    case "$pl_wait_status" in 1) return 1 ;; *) return 2 ;; esac
}


# pl_process_pattern_state ERE: 0=RUNNING, 1=confirmed ABSENT, 2=UNKNOWN.
# Use pgrep -f for shell-script clients whose process comm is only "sh".
# Verify a pgrep status-1 result against a complete /proc inventory.
# Return 0 when a matching live command line exists, 1 only after a complete
# scan proves absence, and 2 when any part of the inventory is uncertain.
# Read the task state and start_time from one strict /proc/PID/stat record.
# The caller uses start_time to fence command-line reads against PID reuse.
pl_pattern_read_task_identity()
{
    [ "$#" -eq 2 ] || return 2
    case "$1" in ''|0*|*[!0-9]*) return 2 ;; esac
    [ -n "$2" ] || return 2

    awk -v expected_pid="$1" '
        NR != 1 { invalid = 1 }
        NR == 1 {
            if (index($0, expected_pid " (") != 1)
                invalid = 1
            sub(/^.*\) /, "")
            if (NF < 20 || $1 !~ /^[RSDZTtXxKWI]$/ ||
                $20 !~ /^[0-9]+$/ || $20 !~ /[1-9]/)
                invalid = 1
            else
                identity = $1 ":" $20
        }
        END {
            if (invalid || NR != 1)
                exit 1
            print identity
        }
    ' "$2" 2>/dev/null
}

pl_process_pattern_procfs_state()
{
    pl_pattern_scan_pattern="$1"
    [ -n "$pl_pattern_scan_pattern" ] || return 2
    pl_pattern_scan_root=${PL_PROC_ROOT:-/proc}
    [ -d "$pl_pattern_scan_root" ] && [ -r "$pl_pattern_scan_root" ] || return 2

    pl_pattern_scan_entries=$(ls -1 "$pl_pattern_scan_root" 2>/dev/null) || return 2
    [ -n "$pl_pattern_scan_entries" ] || return 2
    pl_pattern_scan_numeric_found=0

    while IFS= read -r pl_pattern_scan_pid; do
        case "$pl_pattern_scan_pid" in
            ''|*[!0-9]*) continue ;;
            0*) return 2 ;;
        esac
        pl_pattern_scan_dir="$pl_pattern_scan_root/$pl_pattern_scan_pid"
        [ -d "$pl_pattern_scan_dir" ] || continue
        pl_pattern_scan_numeric_found=1

        pl_pattern_scan_identity=$(pl_pattern_read_task_identity \
            "$pl_pattern_scan_pid" "$pl_pattern_scan_dir/stat") || {
            [ -d "$pl_pattern_scan_dir" ] || continue
            return 2
        }
        case "$pl_pattern_scan_identity" in
            [RSDZTtXxKWI]:[0-9]*) ;;
            *) return 2 ;;
        esac
        pl_pattern_scan_task_state=${pl_pattern_scan_identity%%:*}
        pl_pattern_scan_start_time=${pl_pattern_scan_identity#*:}
        case "$pl_pattern_scan_task_state" in
            Z|X|x) continue ;;
        esac

        # Match pgrep -f semantics: the process performing this fallback
        # inventory must never be mistaken for the target it is searching.
        [ "$pl_pattern_scan_pid" = "$$" ] && continue

        pl_pattern_scan_cmdline="$pl_pattern_scan_dir/cmdline"
        [ -f "$pl_pattern_scan_cmdline" ] &&
            [ -r "$pl_pattern_scan_cmdline" ] || {
                [ -d "$pl_pattern_scan_dir" ] || continue
                return 2
            }
        pl_pattern_scan_arguments=$(tr '\000\n' '  ' < "$pl_pattern_scan_cmdline" 2>/dev/null) || {
            [ -d "$pl_pattern_scan_dir" ] || continue
            return 2
        }

        # Re-read cmdline to detect an execve between observations. A PID can
        # retain its start_time while argv changes to another script.
        pl_pattern_scan_verified_arguments=$(tr '\000\n' '  ' < "$pl_pattern_scan_cmdline" 2>/dev/null) || {
            [ -d "$pl_pattern_scan_dir" ] || continue
            return 2
        }
        [ "$pl_pattern_scan_arguments" = "$pl_pattern_scan_verified_arguments" ] || return 2

        # Fence both command-line observations with the original PID generation.
        pl_pattern_scan_verified_identity=$(pl_pattern_read_task_identity \
            "$pl_pattern_scan_pid" "$pl_pattern_scan_dir/stat") || {
            [ -d "$pl_pattern_scan_dir" ] || continue
            return 2
        }
        case "$pl_pattern_scan_verified_identity" in
            [RSDZTtXxKWI]:[0-9]*) ;;
            *) return 2 ;;
        esac
        pl_pattern_scan_verified_state=${pl_pattern_scan_verified_identity%%:*}
        pl_pattern_scan_verified_start=${pl_pattern_scan_verified_identity#*:}
        [ "$pl_pattern_scan_verified_start" = "$pl_pattern_scan_start_time" ] || return 2
        case "$pl_pattern_scan_verified_state" in
            Z|X|x) continue ;;
        esac

        if printf '%s\n' "$pl_pattern_scan_arguments" |
            grep -E -q -- "$pl_pattern_scan_pattern"; then
            return 0
        else
            pl_pattern_scan_grep_status=$?
            [ "$pl_pattern_scan_grep_status" -eq 1 ] || return 2
        fi
    done <<EOF
$pl_pattern_scan_entries
EOF

    [ "$pl_pattern_scan_numeric_found" -eq 1 ] || return 2
    return 1
}

pl_process_pattern_state()
{
    pl_pattern="$1"
    [ -n "$pl_pattern" ] || return 2

    if pl_pattern_pids=$(pgrep -f "$pl_pattern" 2>/dev/null); then
        [ -n "$pl_pattern_pids" ] || return 2
        printf '%s\n' "$pl_pattern_pids" |
            awk -v self_pid="$$" '
                {
                    for (i = 1; i <= NF; i++) {
                        if ($i !~ /^[1-9][0-9]*$/ || $i == 1 || $i == self_pid)
                            invalid = 1
                        count++
                    }
                }
                END {
                    if (invalid || count == 0)
                        exit 1
                    exit 0
                }
            ' >/dev/null 2>&1 || return 2
        return 0
    else
        pl_pattern_status=$?
        [ "$pl_pattern_status" -eq 1 ] && [ -z "$pl_pattern_pids" ] || return 2
        if pl_process_pattern_procfs_state "$pl_pattern"; then
            return 0
        else
            pl_pattern_scan_status=$?
            [ "$pl_pattern_scan_status" -eq 1 ] || return 2
        fi
        # Close the start race: a package client may appear after the procfs
        # directory snapshot was taken but before the complete scan finished.
        if pl_pattern_pids=$(pgrep -f "$pl_pattern" 2>/dev/null); then
            [ -n "$pl_pattern_pids" ] || return 2
            printf '%s\n' "$pl_pattern_pids" |
                awk -v self_pid="$$" '
                    {
                        for (i = 1; i <= NF; i++) {
                            if ($i !~ /^[1-9][0-9]*$/ || $i == 1 || $i == self_pid)
                                invalid = 1
                            count++
                        }
                    }
                    END {
                        if (invalid || count == 0)
                            exit 1
                        exit 0
                    }
                ' >/dev/null 2>&1 || return 2
            return 0
        else
            pl_pattern_status=$?
            [ "$pl_pattern_status" -eq 1 ] && [ -z "$pl_pattern_pids" ] || return 2
            return 1
        fi
    fi
}


# Serialize lifecycle mutations for shell-managed optional daemons.
# /tmp is accepted only when it is owned by the current uid and a
# group/world-writable mode is protected by the sticky bit. Tests may provide
# an owner-only PL_LIFECYCLE_LOCK_ROOT.
pl_lifecycle_lock_acquire()
{
    [ "$#" -eq 1 ] || return 1
    pl_lock_name=$1
    case "$pl_lock_name" in
        ''|*[!A-Za-z0-9_-]*) return 1 ;;
    esac

    pl_lock_root=${PL_LIFECYCLE_LOCK_ROOT:-/tmp}
    case "$pl_lock_root" in /*) ;; *) return 1 ;; esac
    [ ! -L "$pl_lock_root" ] && [ -d "$pl_lock_root" ] || return 1

    pl_lock_uid=$(id -u 2>/dev/null) || return 1
    pl_lock_dir_owner=$(stat -c %u "$pl_lock_root" 2>/dev/null) || return 1
    pl_lock_dir_mode=$(stat -c %a "$pl_lock_root" 2>/dev/null) || return 1
    case "$pl_lock_dir_mode" in ''|*[!01234567]*) return 1 ;; esac
    pl_lock_dir_mode_value=$((0$pl_lock_dir_mode))
    pl_lock_dir_write_bits=$((pl_lock_dir_mode_value & 0022))
    pl_lock_dir_sticky=$((pl_lock_dir_mode_value & 01000))
    if [ "$pl_lock_dir_owner" != "$pl_lock_uid" ] ||
       { [ "$pl_lock_dir_write_bits" -ne 0 ] &&
         [ "$pl_lock_dir_sticky" -eq 0 ]; }; then
        return 1
    fi

    pl_lock_file="$pl_lock_root/.$pl_lock_name.lifecycle.lock"
    if [ ! -e "$pl_lock_file" ] && [ ! -L "$pl_lock_file" ]; then
        # noclobber prevents following a symlink if another actor wins creation.
        (umask 077; set -C; : > "$pl_lock_file") 2>/dev/null || :
    fi
    [ ! -L "$pl_lock_file" ] && [ -f "$pl_lock_file" ] || return 1

    pl_lock_file_owner=$(stat -c %u "$pl_lock_file" 2>/dev/null) || return 1
    pl_lock_file_links=$(stat -c %h "$pl_lock_file" 2>/dev/null) || return 1
    pl_lock_file_mode=$(stat -c %a "$pl_lock_file" 2>/dev/null) || return 1
    if [ "$pl_lock_file_owner" != "$pl_lock_uid" ] ||
       [ "$pl_lock_file_links" != 1 ] || [ "$pl_lock_file_mode" != 600 ]; then
        return 1
    fi

    pl_lock_path_identity=$(stat -c '%d:%i' "$pl_lock_file" 2>/dev/null) || return 1
    exec 8>>"$pl_lock_file" || return 1
    pl_lock_fd_identity=$(stat -L -c '%d:%i' "/proc/$$/fd/8" 2>/dev/null) || {
        exec 8>&-
        return 1
    }
    if [ "$pl_lock_fd_identity" != "$pl_lock_path_identity" ]; then
        exec 8>&-
        return 1
    fi
    if ! flock 8; then
        exec 8>&-
        return 1
    fi
    return 0
}

# Launch daemon children with 8>&- so they cannot retain this descriptor.
# Process exit also releases the lock after signals or unexpected failures.
pl_lifecycle_lock_release()
{
    exec 8>&-
}
