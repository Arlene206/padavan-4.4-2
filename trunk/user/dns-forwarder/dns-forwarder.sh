#!/bin/sh

PROCESS_LIFECYCLE_LIB="/usr/lib/process_lifecycle.sh"
if [ ! -r "$PROCESS_LIFECYCLE_LIB" ]; then
  logger -t "DNS Forwarder" "process lifecycle helper is unavailable"
  exit 127
fi
. "$PROCESS_LIFECYCLE_LIB" || exit 127

# Match the exact executable, not merely a process comm name accepted by pidof.
dns_forwarder_bin="/usr/bin/dns-forwarder"
dns_forwarder_enable_snapshot=0
dns_forwarder_start_config_ready=0
dns_forwarder_lifecycle_lock_path() {
  echo /tmp/.dns-forwarder.lifecycle.lock
}

# Keep the lock inode stable: unlinking it while another process holds flock(2)
# would allow a concurrent caller to lock a different inode.
dns_forwarder_lifecycle_lock_prepare() {
  lock_file="$1"
  [ -n "$lock_file" ] || return 1

  case "$lock_file" in
    */*) lock_dir="${lock_file%/*}" ;;
    *) lock_dir=. ;;
  esac
  [ -n "$lock_dir" ] || lock_dir=/

  if [ -L "$lock_dir" ] || [ ! -d "$lock_dir" ]; then
    logger -t "DNS Forwarder" "lifecycle lock directory is not a real directory"
    return 1
  fi

  lock_uid="$(id -u)" || return 1
  dir_info="$(stat -c '%u %a' "$lock_dir")" || return 1
  set -- $dir_info
  if [ "$#" -ne 2 ] || [ "$1" != "$lock_uid" ]; then
    logger -t "DNS Forwarder" "lifecycle lock directory has an unexpected owner"
    return 1
  fi
  dir_mode=$((0$2))
  if [ $((dir_mode & 0022)) -ne 0 ] &&
     [ $((dir_mode & 01000)) -eq 0 ]; then
    logger -t "DNS Forwarder" "lifecycle lock directory is writable without sticky protection"
    return 1
  fi

  if [ -L "$lock_file" ]; then
    logger -t "DNS Forwarder" "lifecycle lock file must not be a symlink"
    return 1
  fi
  if [ ! -e "$lock_file" ]; then
    (umask 077; set -C; : > "$lock_file") 2>/dev/null || :
  fi
  if [ -L "$lock_file" ] || [ ! -f "$lock_file" ]; then
    logger -t "DNS Forwarder" "lifecycle lock path is not a regular file"
    return 1
  fi

  file_info="$(stat -c '%u %a %h' "$lock_file")" || return 1
  set -- $file_info
  if [ "$#" -ne 3 ] || [ "$1" != "$lock_uid" ] ||
     [ "$2" != 600 ] || [ "$3" != 1 ]; then
    logger -t "DNS Forwarder" "lifecycle lock file owner, mode or link count is unsafe"
    return 1
  fi
  return 0
}

# FD 9 remains open for the operation, but must never leak into the daemon.
dns_forwarder_lifecycle_lock_execute() {
  lock_file="$1"
  wait_seconds="$2"
  shift 2
  case "$wait_seconds" in
    ''|*[!0-9]*) return 1 ;;
  esac
  [ "$#" -gt 0 ] || return 1

  if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
    logger -t "DNS Forwarder" "reserved lifecycle lock FD 9 is already occupied"
    return 1
  fi

  old_umask="$(umask)"
  umask 077
  if ! exec 9>>"$lock_file"; then
    umask "$old_umask"
    logger -t "DNS Forwarder" "cannot open lifecycle lock file"
    return 1
  fi
  umask "$old_umask"

  attempt=0
  while :; do
    if flock -n 9; then
      break
    else
      flock_status=$?
    fi
    case "$flock_status" in
      1) ;; # Lock contention; continue the bounded wait.
      127)
        exec 9>&-
        logger -t "DNS Forwarder" "flock is unavailable; refusing an unlocked service operation"
        return 127
        ;;
      *)
        exec 9>&-
        logger -t "DNS Forwarder" "flock failed (status=$flock_status); refusing service operation"
        return "$flock_status"
        ;;
    esac
    if [ "$attempt" -ge "$wait_seconds" ]; then
      exec 9>&-
      logger -t "DNS Forwarder" "timed out waiting for lifecycle lock"
      return 1
    fi
    attempt=$((attempt + 1))
    sleep 1
  done

  if "$@"; then
    action_status=0
  else
    action_status=$?
  fi
  exec 9>&-
  return "$action_status"
}

# Compare the procfs executable link with the exact firmware binary inode.
dns_forwarder_executable_matches() {
  [ "$#" -eq 2 ] || return 1
  [ "$1" -ef "$2" ]
}

# Parse procfs field 22 without requiring comm to retain the pidof name.
# Return 0=valid, 1=gone/zombie, 2=unreadable or malformed procfs.
dns_forwarder_read_proc_start_time() {
  [ "$#" -eq 1 ] || return 2
  dns_forwarder_stat_pid="$1"
  case "$dns_forwarder_stat_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
  dns_forwarder_stat_dir="${PL_PROC_ROOT:-/proc}/$dns_forwarder_stat_pid"
  [ -d "$dns_forwarder_stat_dir" ] || return 1
  if IFS= read -r dns_forwarder_stat_line < "$dns_forwarder_stat_dir/stat"; then :; else
    [ -d "$dns_forwarder_stat_dir" ] && return 2
    return 1
  fi
  case "$dns_forwarder_stat_line" in "$dns_forwarder_stat_pid ("*) ;; *) return 2 ;; esac
  dns_forwarder_stat_fields=${dns_forwarder_stat_line##*) }
  [ "$dns_forwarder_stat_fields" != "$dns_forwarder_stat_line" ] || return 2
  if [ "${IFS+x}" = x ]; then dns_forwarder_stat_ifs_set=1; dns_forwarder_stat_old_ifs=$IFS; else dns_forwarder_stat_ifs_set=0; fi
  case "$-" in *f*) dns_forwarder_stat_glob_disabled=1 ;; *) dns_forwarder_stat_glob_disabled=0; set -f ;; esac
  IFS=' '
  set -- $dns_forwarder_stat_fields
  if [ "$dns_forwarder_stat_ifs_set" -eq 1 ]; then IFS=$dns_forwarder_stat_old_ifs; else unset IFS; fi
  [ "$dns_forwarder_stat_glob_disabled" -eq 1 ] || set +f
  [ "$#" -ge 20 ] || return 2
  case "$1" in R|S|D|T|t|K|W|P|I) ;; Z|X|x) return 1 ;; *) return 2 ;; esac
  case "${20}" in ''|*[!0123456789]*) return 2 ;; esac
  case "${20}" in *[1-9]*) ;; *) return 2 ;; esac
  DNS_FORWARDER_PROCESS_START_TIME=${20}
  return 0
}
# Capture a process identity only when executable and start_time
# all identify the DNS Forwarder built for this firmware.
# Return 0=verified identity, 1=gone/zombie, 2=UNKNOWN or changed generation,
# 3=definite executable mismatch.
dns_forwarder_read_identity() {
  [ "$#" -eq 2 ] || return 2
  dns_forwarder_identity_pid="$1"
  dns_forwarder_identity_expected_start="$2"
  case "$dns_forwarder_identity_pid" in
    ''|0*|*[!0-9]*) return 2 ;;
  esac
  dns_forwarder_identity_dir="${PL_PROC_ROOT:-/proc}/$dns_forwarder_identity_pid"
  [ -d "$dns_forwarder_identity_dir" ] || return 1

  if dns_forwarder_read_proc_start_time "$dns_forwarder_identity_pid"; then
    dns_forwarder_identity_start=$DNS_FORWARDER_PROCESS_START_TIME
  else
    return $?
  fi
  case "$dns_forwarder_identity_start" in
    ''|*[!0-9]*) return 2 ;;
  esac
  dns_forwarder_identity_uid=$(id -u 2>/dev/null) || return 2
  dns_forwarder_identity_actual_uid=$(stat -c %u "$dns_forwarder_identity_dir" 2>/dev/null) || {
    [ -d "$dns_forwarder_identity_dir" ] && return 2
    return 1
  }
  [ "$dns_forwarder_identity_actual_uid" = "$dns_forwarder_identity_uid" ] || return 2
  if [ -n "$dns_forwarder_identity_expected_start" ] &&
     [ "$dns_forwarder_identity_start" != "$dns_forwarder_identity_expected_start" ]; then
    # A live PID with a different start_time is a new generation, not a
    # confirmed non-daemon process. Keep the whole inventory UNKNOWN.
    return 2
  fi
  dns_forwarder_identity_expected_exe=$(stat -L -c '%d:%i' "$dns_forwarder_bin" 2>/dev/null) || return 2
  case "$dns_forwarder_identity_expected_exe" in ''|*[!0123456789:]*|:*|*:|*:*:*) return 2 ;; esac

  # BusyBox on supported firmware disables the readlink applet. The
  # POSIX test -ef primary compares the procfs exe link with the configured
  # daemon inode without adding a missing applet dependency.
  if dns_forwarder_executable_matches \
      "$dns_forwarder_identity_dir/exe" "$dns_forwarder_bin"; then
    :
  else
    dns_forwarder_identity_actual_exe=$(stat -L -c '%d:%i' "$dns_forwarder_identity_dir/exe" 2>/dev/null) || {
      [ -d "$dns_forwarder_identity_dir" ] && return 2
      return 1
    }
    case "$dns_forwarder_identity_actual_exe" in ''|*[!0123456789:]*|:*|*:|*:*:*) return 2 ;; esac
    [ "$dns_forwarder_identity_actual_exe" = "$dns_forwarder_identity_expected_exe" ] && return 2
    return 3
  fi

  # /proc/PID/stat and /proc/PID/exe are separate lookups. Recheck start_time
  # after resolving exe so PID reuse between those observations is UNKNOWN.
  if dns_forwarder_read_proc_start_time "$dns_forwarder_identity_pid"; then
    dns_forwarder_identity_start_after=$DNS_FORWARDER_PROCESS_START_TIME
  else
    return $?
  fi
  [ "$dns_forwarder_identity_start_after" = "$dns_forwarder_identity_start" ] || return 2
  dns_forwarder_identity_uid_after=$(stat -c %u "$dns_forwarder_identity_dir" 2>/dev/null) || {
    [ -d "$dns_forwarder_identity_dir" ] && return 2
    return 1
  }
  [ "$dns_forwarder_identity_uid_after" = "$dns_forwarder_identity_uid" ] || return 2
  if dns_forwarder_executable_matches "$dns_forwarder_identity_dir/exe" "$dns_forwarder_bin"; then
    :
  else
    dns_forwarder_identity_final_exe=$(stat -L -c '%d:%i' "$dns_forwarder_identity_dir/exe" 2>/dev/null) || {
      [ -d "$dns_forwarder_identity_dir" ] && return 2
      return 1
    }
    case "$dns_forwarder_identity_final_exe" in ''|*[!0123456789:]*|:*|*:|*:*:*) return 2 ;; esac
    [ "$dns_forwarder_identity_final_exe" = "$dns_forwarder_identity_expected_exe" ] && return 2
    return 3
  fi
  if dns_forwarder_read_proc_start_time "$dns_forwarder_identity_pid"; then
    dns_forwarder_identity_start_final=$DNS_FORWARDER_PROCESS_START_TIME
  else
    return $?
  fi
  [ "$dns_forwarder_identity_start_final" = "$dns_forwarder_identity_start" ] || return 2

  DNS_FORWARDER_PROCESS_START_TIME="$dns_forwarder_identity_start_final"
  return 0
}

# Return 0=RUNNING, 1=confirmed ABSENT, 2=UNKNOWN. The snapshot is immutable
# PID/start_time pairs; pidof output alone never authorizes a signal.
# pidof only indexes comm names. Scan procfs for this exact executable inode too.
dns_forwarder_scan_executable_pids() {
  DNS_FORWARDER_SCAN_TOKENS=
  dns_forwarder_scan_root=${PL_PROC_ROOT:-/proc}
  [ -d "$dns_forwarder_scan_root" ] && [ -r "$dns_forwarder_scan_root" ] && [ -x "$dns_forwarder_scan_root" ] || return 2
  dns_forwarder_scan_uid=$(id -u 2>/dev/null) || return 2
  case "$dns_forwarder_scan_uid" in ''|*[!0123456789]*) return 2 ;; esac
  dns_forwarder_scan_expected_exe=$(stat -L -c '%d:%i' "$dns_forwarder_bin" 2>/dev/null) || return 2
  case "$dns_forwarder_scan_expected_exe" in ''|*[!0123456789:]*|:*|*:|*:*:*) return 2 ;; esac
  dns_forwarder_scan_numeric_found=0
  dns_forwarder_scan_status=0
  case "$-" in *f*) set +f; dns_forwarder_scan_restore_glob=1 ;; *) dns_forwarder_scan_restore_glob=0 ;; esac
  for dns_forwarder_scan_dir in "$dns_forwarder_scan_root"/[0-9]*; do
    [ -d "$dns_forwarder_scan_dir" ] || continue
    dns_forwarder_scan_pid=${dns_forwarder_scan_dir##*/}
    case "$dns_forwarder_scan_pid" in ''|0*|*[!0123456789]*) continue ;; esac
    dns_forwarder_scan_numeric_found=1
    [ "$dns_forwarder_scan_pid" = 1 ] && continue
    if dns_forwarder_scan_owner=$(stat -c %u "$dns_forwarder_scan_dir" 2>/dev/null); then :; else
      [ -d "$dns_forwarder_scan_dir" ] || continue
      dns_forwarder_scan_status=2; break
    fi
    case "$dns_forwarder_scan_owner" in ''|*[!0123456789]*) dns_forwarder_scan_status=2; break ;; esac
    [ "$dns_forwarder_scan_owner" = "$dns_forwarder_scan_uid" ] || continue
    # Validate every same-UID stat record, not just executable matches; this
    # also reveals a hidden same-name process omitted by a partial pidof list.
    if dns_forwarder_read_proc_start_time "$dns_forwarder_scan_pid"; then
      dns_forwarder_scan_start=$DNS_FORWARDER_PROCESS_START_TIME
    else
      dns_forwarder_scan_start_status=$?
      [ "$dns_forwarder_scan_start_status" -eq 1 ] && continue
      [ -d "$dns_forwarder_scan_dir" ] || continue
      dns_forwarder_scan_status=2; break
    fi
    dns_forwarder_scan_comm=${dns_forwarder_stat_line#*(}
    dns_forwarder_scan_comm=${dns_forwarder_scan_comm%)*}
    [ -n "$dns_forwarder_scan_comm" ] || { dns_forwarder_scan_status=2; break; }
    # A same-name process with no readable executable is not confirmed absent.
    if [ ! -L "$dns_forwarder_scan_dir/exe" ]; then
      [ "$dns_forwarder_scan_comm" = "dns-forwarder" ] && { dns_forwarder_scan_status=2; break; }
      continue
    fi
    if dns_forwarder_scan_exe=$(stat -L -c '%d:%i' "$dns_forwarder_scan_dir/exe" 2>/dev/null); then :; else
      [ -d "$dns_forwarder_scan_dir" ] || continue
      dns_forwarder_scan_status=2; break
    fi
    case "$dns_forwarder_scan_exe" in ''|*[!0123456789:]*|:*|*:|*:*:*) dns_forwarder_scan_status=2; break ;; esac
    if [ "$dns_forwarder_scan_exe" != "$dns_forwarder_scan_expected_exe" ]; then
      [ "$dns_forwarder_scan_comm" = "dns-forwarder" ] && { dns_forwarder_scan_status=2; break; }
      continue
    fi
    if dns_forwarder_read_identity "$dns_forwarder_scan_pid" "$dns_forwarder_scan_start"; then
      dns_forwarder_scan_token="$dns_forwarder_scan_pid:$DNS_FORWARDER_PROCESS_START_TIME"
      case " $DNS_FORWARDER_SCAN_TOKENS " in *" $dns_forwarder_scan_token "*) dns_forwarder_scan_status=2; break ;; esac
      DNS_FORWARDER_SCAN_TOKENS="${DNS_FORWARDER_SCAN_TOKENS}${DNS_FORWARDER_SCAN_TOKENS:+ }$dns_forwarder_scan_token"
    else
      dns_forwarder_scan_identity_status=$?
      case "$dns_forwarder_scan_identity_status" in
        3) continue ;; # A later lookup proved this PID now runs another image.
        *)
          [ -d "$dns_forwarder_scan_dir" ] || continue
          dns_forwarder_scan_status=2; break
          ;;
      esac
    fi
  done
  [ "$dns_forwarder_scan_restore_glob" -eq 0 ] || set -f
  [ "$dns_forwarder_scan_status" -eq 0 ] || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }
  [ "$dns_forwarder_scan_numeric_found" -eq 1 ] || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }
  dns_forwarder_scan_expected_exe_after=$(stat -L -c '%d:%i' "$dns_forwarder_bin" 2>/dev/null) || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }
  [ "$dns_forwarder_scan_expected_exe_after" = "$dns_forwarder_scan_expected_exe" ] || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }

  # A candidate checked near the start of the procfs walk can be recycled or
  # replaced with another executable while later entries are examined. Revalidate every saved generation
  # after enumeration and publish only the complete, stable candidate set.
  dns_forwarder_scan_candidate_tokens=$DNS_FORWARDER_SCAN_TOKENS
  dns_forwarder_verified_tokens=
  DNS_FORWARDER_SCAN_TOKENS=
  for dns_forwarder_scan_identity in $dns_forwarder_scan_candidate_tokens; do
    case "$dns_forwarder_scan_identity" in
      *:*)
        dns_forwarder_recheck_pid=${dns_forwarder_scan_identity%%:*}
        dns_forwarder_recheck_start=${dns_forwarder_scan_identity#*:}
        ;;
      *) return 2 ;;
    esac
    case "$dns_forwarder_recheck_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
    case "$dns_forwarder_recheck_start" in ''|*[!0-9]*) return 2 ;; esac
    dns_forwarder_recheck_dir="$dns_forwarder_scan_root/$dns_forwarder_recheck_pid"
    if dns_forwarder_read_identity "$dns_forwarder_recheck_pid" "$dns_forwarder_recheck_start"; then
      dns_forwarder_verified_token="$dns_forwarder_recheck_pid:$DNS_FORWARDER_PROCESS_START_TIME"
      dns_forwarder_verified_tokens="${dns_forwarder_verified_tokens}${dns_forwarder_verified_tokens:+ }$dns_forwarder_verified_token"
    else
      dns_forwarder_recheck_status=$?
      case "$dns_forwarder_recheck_status" in
        3)
          # The original PID generation is still readable but now names a
          # different executable. Exclude it and keep other verified daemons.
          continue
          ;;
        *)
          [ -d "$dns_forwarder_recheck_dir" ] || continue
          # A changed generation, owner or unreadable identity invalidates
          # the complete snapshot; never expose its verified prefix.
          DNS_FORWARDER_SCAN_TOKENS=
          return 2
          ;;
      esac
    fi
  done
  dns_forwarder_scan_expected_exe_final=$(stat -L -c '%d:%i' "$dns_forwarder_bin" 2>/dev/null) || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }
  [ "$dns_forwarder_scan_expected_exe_final" = "$dns_forwarder_scan_expected_exe" ] || {
    DNS_FORWARDER_SCAN_TOKENS=
    return 2
  }
  DNS_FORWARDER_SCAN_TOKENS=$dns_forwarder_verified_tokens
  return 0
}

dns_forwarder_process_state() {
  dns_forwarder_snapshot=
  dns_forwarder_candidate_snapshot=
  dns_forwarder_seen_identities=" "
  if dns_forwarder_pid_output=$(pidof dns-forwarder 2>/dev/null); then dns_forwarder_pidof_status=0; else dns_forwarder_pidof_status=$?; fi
  case "$dns_forwarder_pidof_status" in
    0)
      [ -n "$dns_forwarder_pid_output" ] || return 2
      case "$dns_forwarder_pid_output" in *[!0123456789\ ]*) return 2 ;; esac
      case $- in *f*) dns_forwarder_restore_noglob=0 ;; *) set -f; dns_forwarder_restore_noglob=1 ;; esac
      set -- $dns_forwarder_pid_output
      [ "$dns_forwarder_restore_noglob" -eq 0 ] || set +f
      [ "$#" -gt 0 ] || return 2
      dns_forwarder_seen_pids=" "
      for dns_forwarder_pid in "$@"; do
        case "$dns_forwarder_pid" in ''|0*|*[!0123456789]*) return 2 ;; esac
        case "$dns_forwarder_seen_pids" in *" $dns_forwarder_pid "*) return 2 ;; esac
        dns_forwarder_seen_pids="${dns_forwarder_seen_pids}${dns_forwarder_pid} "
        dns_forwarder_proc_dir="${PL_PROC_ROOT:-/proc}/$dns_forwarder_pid"
        [ -d "$dns_forwarder_proc_dir" ] || continue
        if dns_forwarder_read_identity "$dns_forwarder_pid" ""; then
          dns_forwarder_identity_token="$dns_forwarder_pid:$DNS_FORWARDER_PROCESS_START_TIME"
          dns_forwarder_seen_identities="${dns_forwarder_seen_identities}${dns_forwarder_seen_identities:+ }$dns_forwarder_identity_token"
          dns_forwarder_candidate_snapshot="${dns_forwarder_candidate_snapshot}${dns_forwarder_candidate_snapshot:+
}${dns_forwarder_pid} ${DNS_FORWARDER_PROCESS_START_TIME}"
        else
          dns_forwarder_identity_status=$?
          [ -d "$dns_forwarder_proc_dir" ] || continue
          return 2
        fi
      done
      ;;
    1) [ -z "$dns_forwarder_pid_output" ] || return 2 ;;
    *) return 2 ;;
  esac
  # Merge same-binary processes whose comm changed and pidof cannot see.
  dns_forwarder_scan_executable_pids || return 2
  for dns_forwarder_scan_token in $DNS_FORWARDER_SCAN_TOKENS; do
    dns_forwarder_scan_pid=${dns_forwarder_scan_token%%:*}
    dns_forwarder_existing_pid_seen=0
    for dns_forwarder_existing_token in $dns_forwarder_seen_identities; do
      dns_forwarder_existing_pid=${dns_forwarder_existing_token%%:*}
      if [ "$dns_forwarder_existing_pid" = "$dns_forwarder_scan_pid" ]; then
        [ "$dns_forwarder_existing_token" = "$dns_forwarder_scan_token" ] || return 2
        dns_forwarder_existing_pid_seen=1
        break
      fi
    done
    if [ "$dns_forwarder_existing_pid_seen" -eq 0 ]; then
      dns_forwarder_seen_identities="${dns_forwarder_seen_identities}${dns_forwarder_seen_identities:+ }$dns_forwarder_scan_token"
      dns_forwarder_candidate_snapshot="${dns_forwarder_candidate_snapshot}${dns_forwarder_candidate_snapshot:+
}${dns_forwarder_scan_pid} ${dns_forwarder_scan_token#*:}"
    fi
  done
  # Reconcile the comm-based inventory too: a same-name process that could
  # not be tied to this executable makes the complete state UNKNOWN.
  if pl_process_state dns-forwarder; then
    # A successful comm scan is consistent only with pidof reporting the
    # validated same-name PIDs above. With pidof=1 it reveals a hidden peer.
    [ "$dns_forwarder_pidof_status" -eq 0 ] || return 2
  else
    dns_forwarder_inventory_status=$?
    [ "$dns_forwarder_inventory_status" -eq 1 ] || return 2
  fi

  # The initial pidof snapshot predates the complete procfs and comm scans.
  # Revalidate every captured generation after both scans; a PID may have
  # exited or been recycled in that interval. Never publish a verified prefix
  # if any still-live candidate has an unknown identity.
  dns_forwarder_snapshot=
  dns_forwarder_verified_snapshot=
  while IFS=' ' read -r dns_forwarder_candidate_pid dns_forwarder_candidate_start; do
    [ -n "$dns_forwarder_candidate_pid" ] || continue
    case "$dns_forwarder_candidate_pid" in ''|0*|*[!0123456789]*) return 2 ;; esac
    case "$dns_forwarder_candidate_start" in ''|*[!0123456789]*) return 2 ;; esac
    if dns_forwarder_read_identity \
        "$dns_forwarder_candidate_pid" "$dns_forwarder_candidate_start"; then
      if [ -n "$dns_forwarder_verified_snapshot" ]; then
        dns_forwarder_verified_snapshot="$dns_forwarder_verified_snapshot
$dns_forwarder_candidate_pid $dns_forwarder_candidate_start"
      else
        dns_forwarder_verified_snapshot="$dns_forwarder_candidate_pid $dns_forwarder_candidate_start"
      fi
    else
      dns_forwarder_candidate_status=$?
      case "$dns_forwarder_candidate_status" in
        1|3) continue ;; # Vanished, zombie or now a different executable.
        *) dns_forwarder_snapshot=; return 2 ;;
      esac
    fi
  done <<EOF
$dns_forwarder_candidate_snapshot
EOF
  dns_forwarder_snapshot=$dns_forwarder_verified_snapshot
  [ -n "$dns_forwarder_snapshot" ] && return 0
  return 1
}
dns_forwarder_is_running() {
  dns_forwarder_process_state
}

# A PID is signalled only if the same start_time and exact executable still
# match immediately before kill. Linux 4.4 has no pidfd signal primitive.
dns_forwarder_signal_one() {
  [ "$#" -eq 2 ] || return 2
  dns_forwarder_signal_pid="$1"
  dns_forwarder_signal_start="$2"
  if dns_forwarder_read_identity \
      "$dns_forwarder_signal_pid" "$dns_forwarder_signal_start"; then
    :
  else
    dns_forwarder_signal_identity_status=$?
    case "$dns_forwarder_signal_identity_status" in
      1|3) return 0 ;; # vanished or now names another image; never signal it
      *) return "$dns_forwarder_signal_identity_status" ;;
    esac
  fi
  kill -TERM "$dns_forwarder_signal_pid"
}

func_stop() {
  if dns_forwarder_is_running; then
    process_status=0
  else
    process_status=$?
  fi
  case "$process_status" in
    1) return 0 ;;
    0) ;;
    *)
      logger -t "DNS Forwarder" "cannot verify daemon state; refusing to stop"
      return 2
      ;;
  esac

  # Use the PID/start_time snapshot created by the verified inventory above.
  # Revalidate each entry immediately before the PID-scoped signal.
  signal_status=0
  while IFS=' ' read -r dns_forwarder_pid dns_forwarder_start; do
    [ -n "$dns_forwarder_pid" ] || continue
    if dns_forwarder_signal_one "$dns_forwarder_pid" "$dns_forwarder_start"; then
      :
    else
      current_signal_status=$?
      if [ "$signal_status" -eq 0 ]; then
        signal_status=$current_signal_status
        [ "$signal_status" -ne 0 ] || signal_status=1
      fi
    fi
  done <<EOF
$dns_forwarder_snapshot
EOF
  if [ "$signal_status" -ne 0 ]; then
    if dns_forwarder_is_running; then
      logger -t "DNS Forwarder" "failed to signal the existing daemon (status=$signal_status)"
      return "$signal_status"
    else
      process_status=$?
    fi
    case "$process_status" in
      1) return 0 ;;
      *)
        logger -t "DNS Forwarder" "cannot verify daemon after failed stop signal"
        return 2
        ;;
    esac
  fi

  attempt=0
  while :; do
    if dns_forwarder_is_running; then
      process_status=0
    else
      process_status=$?
    fi
    case "$process_status" in
      1) return 0 ;;
      0) ;;
      *)
        logger -t "DNS Forwarder" "cannot verify daemon stop postcondition"
        return 2
        ;;
    esac
    if [ "$attempt" -ge 5 ]; then
      logger -t "DNS Forwarder" "daemon is still running after the bounded stop wait"
      return 1
    fi
    attempt=$((attempt + 1))
    sleep 1
  done
}
# Decode one field from nvram get_snapshot_checked. "-" represents a
# missing/empty key; every other field must be valid Base64.
dns_forwarder_decode_snapshot_field() {
  dns_forwarder_snapshot_value=
  case "$1" in
    -) return 0 ;;
    ''|*[!A-Za-z0-9+/=]*)
      return 22
      ;;
  esac

  dns_forwarder_snapshot_value="$(printf '%s' "$1" | base64 -d 2>/dev/null)" || {
    logger -t "DNS Forwarder" "NVRAM snapshot contains an invalid Base64 field"
    return 22
  }
  return 0
}

# Clear both the enable decision and its coupled launch arguments together.
dns_forwarder_clear_start_config() {
  dns_forwarder_enable_snapshot=0
  dns_forwarder_enable_value=
  dns_forwarder_bind_snapshot=
  dns_forwarder_port_snapshot=
  dns_forwarder_server_snapshot=
  dns_forwarder_start_config_ready=0
}

# Capture the enable selector and every launch argument in one NVRAM
# transaction, so independent key reads cannot straddle a concurrent update.
dns_forwarder_prepare_start_config() {
  dns_forwarder_clear_start_config
  dns_forwarder_nvram_snapshot="$(nvram get_snapshot_checked -- dns_forwarder_enable dns_forwarder_bind dns_forwarder_port dns_forwarder_server)"
  dns_forwarder_snapshot_status=$?
  if [ "$dns_forwarder_snapshot_status" -ne 0 ]; then
    logger -t "DNS Forwarder" "cannot read startup NVRAM snapshot (status=$dns_forwarder_snapshot_status)"
    return "$dns_forwarder_snapshot_status"
  fi

  case "$dns_forwarder_nvram_snapshot" in
    ''|:*|*:|*::*|*[!A-Za-z0-9+/=:-]*)
      logger -t "DNS Forwarder" "startup NVRAM snapshot has an invalid field layout"
      return 22
      ;;
  esac

  dns_forwarder_saved_ifs=$IFS
  IFS=:
  set -- $dns_forwarder_nvram_snapshot
  IFS=$dns_forwarder_saved_ifs
  if [ "$#" -ne 4 ]; then
    logger -t "DNS Forwarder" "startup NVRAM snapshot must contain exactly four fields"
    return 22
  fi

  if ! dns_forwarder_decode_snapshot_field "$1"; then
    dns_forwarder_clear_start_config
    return 22
  fi
  dns_forwarder_enable_value="$dns_forwarder_snapshot_value"
  case "$dns_forwarder_enable_value" in
    ''|0|1) ;;
    *)
      logger -t "DNS Forwarder" "invalid dns_forwarder_enable selector; expected 0 or 1"
      dns_forwarder_clear_start_config
      return 22
      ;;
  esac

  # Keep the legacy missing/zero selector disabled. No executable or other
  # configuration is required for a disabled service restart.
  dns_forwarder_enable_snapshot=1
  [ "$dns_forwarder_enable_value" = "1" ] || return 0

  # Verify the replacement image before a restart can stop the current daemon.
  if [ ! -x "$dns_forwarder_bin" ]; then
    logger -t "DNS Forwarder" "daemon executable is missing or not executable; refusing startup"
    dns_forwarder_clear_start_config
    return 127
  fi

  if ! dns_forwarder_decode_snapshot_field "$2"; then
    dns_forwarder_clear_start_config
    return 22
  fi
  dns_forwarder_bind_snapshot="$dns_forwarder_snapshot_value"

  if ! dns_forwarder_decode_snapshot_field "$3"; then
    dns_forwarder_clear_start_config
    return 22
  fi
  dns_forwarder_port_snapshot="$dns_forwarder_snapshot_value"

  if ! dns_forwarder_decode_snapshot_field "$4"; then
    dns_forwarder_clear_start_config
    return 22
  fi
  dns_forwarder_server_snapshot="$dns_forwarder_snapshot_value"

  dns_forwarder_start_config_ready=1
  return 0
}

# A detached launcher may publish a late child after the final readiness
# probe or even after the first stop observes ABSENT. Keep checking for a
# bounded grace window and latch UNKNOWN so a later clean scan cannot erase it.
dns_forwarder_start_rollback() {
  dns_forwarder_rollback_primary_status="$1"
  dns_forwarder_rollback_unknown=0
  dns_forwarder_rollback_state=2

  if func_stop; then
    logger -t "DNS Forwarder" "startup rollback initial stop completed"
  else
    dns_forwarder_rollback_cleanup_status=$?
    [ "$dns_forwarder_rollback_cleanup_status" -ne 2 ] ||
      dns_forwarder_rollback_unknown=1
    logger -t "DNS Forwarder" "startup rollback initial stop incomplete (status=$dns_forwarder_rollback_cleanup_status)"
  fi

  dns_forwarder_rollback_attempt=0
  while [ "$dns_forwarder_rollback_attempt" -lt 3 ]; do
    if sleep 1; then
      :
    else
      dns_forwarder_rollback_wait_status=$?
      dns_forwarder_rollback_unknown=1
      logger -t "DNS Forwarder" "startup rollback grace wait failed (status=$dns_forwarder_rollback_wait_status)"
      break
    fi

    if dns_forwarder_is_running; then
      dns_forwarder_rollback_state=0
      logger -t "DNS Forwarder" "startup rollback found a late child; stopping its verified identity snapshot"
      if func_stop; then
        :
      else
        dns_forwarder_rollback_cleanup_status=$?
        [ "$dns_forwarder_rollback_cleanup_status" -ne 2 ] ||
          dns_forwarder_rollback_unknown=1
        logger -t "DNS Forwarder" "startup rollback late-child stop incomplete (status=$dns_forwarder_rollback_cleanup_status)"
      fi

      # Re-scan immediately after the PID/start_time-scoped stop. A late child
      # which resists termination remains visible for the next grace pass.
      if dns_forwarder_is_running; then
        dns_forwarder_rollback_state=0
      else
        dns_forwarder_rollback_scan_status=$?
        case "$dns_forwarder_rollback_scan_status" in
          1) dns_forwarder_rollback_state=1 ;;
          *) dns_forwarder_rollback_state=2; dns_forwarder_rollback_unknown=1 ;;
        esac
      fi
    else
      dns_forwarder_rollback_scan_status=$?
      case "$dns_forwarder_rollback_scan_status" in
        1) dns_forwarder_rollback_state=1 ;;
        *) dns_forwarder_rollback_state=2; dns_forwarder_rollback_unknown=1 ;;
      esac
    fi
    dns_forwarder_rollback_attempt=$((dns_forwarder_rollback_attempt + 1))
  done

  if [ "$dns_forwarder_rollback_unknown" -eq 1 ] ||
     [ "$dns_forwarder_rollback_state" -ne 1 ]; then
    logger -t "DNS Forwarder" "startup rollback could not confirm daemon absence after grace window (state=$dns_forwarder_rollback_state)"
  else
    logger -t "DNS Forwarder" "startup rollback confirmed daemon absence after grace window"
  fi
  return "$dns_forwarder_rollback_primary_status"
}

dns_forwarder_launch_prepared() {
  [ "${dns_forwarder_start_config_ready:-0}" = 1 ] || {
    logger -t "DNS Forwarder" "startup refused without a complete checked configuration"
    return 22
  }
  bind_address="$dns_forwarder_bind_snapshot"
  bind_port="$dns_forwarder_port_snapshot"
  server="$dns_forwarder_server_snapshot"

  # Make start idempotent and protect against duplicate/stale RC requests.
  if dns_forwarder_is_running; then
    return 0
  else
    process_status=$?
  fi
  case "$process_status" in
    1) ;;
    *)
      logger -t "DNS Forwarder" "cannot verify existing daemon state; refusing duplicate start"
      return 2
      ;;
  esac

  if start-stop-daemon -S -b -x "$dns_forwarder_bin" -- \
      -b "$bind_address" -p "$bind_port" -s "$server" 9>&-; then
    :
  else
    launch_status=$?
    logger -t "DNS Forwarder" "daemon launcher failed (status=$launch_status)"
    return "$launch_status"
  fi

  attempt=0
  while :; do
    if dns_forwarder_is_running; then
      return 0
    else
      process_status=$?
    fi
    case "$process_status" in
      1) ;;
      *)
        logger -t "DNS Forwarder" "cannot verify startup daemon state"
        dns_forwarder_start_rollback 2
        return $?
        ;;
    esac
    if [ "$attempt" -ge 3 ]; then
      logger -t "DNS Forwarder" "launcher returned success but no daemon appeared"
      dns_forwarder_start_rollback 1
      return $?
    fi
    attempt=$((attempt + 1))
    sleep 1
  done
}

func_start() {
  if [ "${dns_forwarder_enable_snapshot:-0}" != 1 ]; then
    dns_forwarder_prepare_start_config || return $?
  fi
  if [ "$dns_forwarder_enable_value" != "1" ]; then
    dns_forwarder_clear_start_config
    return 0
  fi
  if [ "${dns_forwarder_start_config_ready:-0}" != 1 ]; then
    logger -t "DNS Forwarder" "enabled service has no complete startup configuration snapshot"
    dns_forwarder_clear_start_config
    return 22
  fi

  if dns_forwarder_launch_prepared; then
    dns_forwarder_launch_status=0
  else
    dns_forwarder_launch_status=$?
  fi
  dns_forwarder_clear_start_config
  return "$dns_forwarder_launch_status"
}

dns_forwarder_locked_action() {
  case "$1" in
    start)
      func_start
      ;;
    stop)
      func_stop
      ;;
    restart)
      # Pin the enable selector and all launch arguments in one NVRAM snapshot
      # before stopping the current daemon.
      dns_forwarder_prepare_start_config || return $?
      # Never launch a replacement over a process which failed to stop.
      if func_stop; then
        :
      else
        dns_forwarder_stop_status=$?
        dns_forwarder_clear_start_config
        logger -t "DNS Forwarder" "restart aborted because stop did not complete (status=$dns_forwarder_stop_status)"
        return "$dns_forwarder_stop_status"
      fi
      func_start
      ;;
    *)
      return 2
      ;;
  esac
}

case "$1" in
  start|stop|restart) action="$1" ;;
  *)
    echo "Usage: $0 { start | stop | restart }"
    exit 1
    ;;
esac

lock_file="$(dns_forwarder_lifecycle_lock_path)" || exit 1
if ! dns_forwarder_lifecycle_lock_prepare "$lock_file"; then
  logger -t "DNS Forwarder" "cannot safely prepare lifecycle lock; refusing service operation"
  exit 1
fi
dns_forwarder_lifecycle_lock_execute "$lock_file" 10 \
  dns_forwarder_locked_action "$action"
