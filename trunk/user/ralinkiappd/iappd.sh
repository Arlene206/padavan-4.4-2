#!/bin/sh

proc_modules=${IAPPD_PROC_MODULES:-/proc/modules}
proc_interrupts=${IAPPD_PROC_INTERRUPTS:-/proc/interrupts}
log_iapp() { logger -t iappd "$1"; }

# Some firmware BusyBox builds omit CONFIG_ASH_CMDCMD. Resolve external
# applets through PATH rather than depending on the optional "command" builtin.
iapp_command_available() {
  local name dir
  name="$1"
  case "$name" in ""|*/*|*[!A-Za-z0-9_.-]*) return 1 ;; esac
  local IFS=:
  for dir in ${PATH:-/bin:/usr/bin}; do
    [ -n "$dir" ] || dir=.
    [ -f "$dir/$name" ] && [ -x "$dir/$name" ] && return 0
  done
  return 1
}

iapp_remove_firewall_rule() {
  local proto tag rules rc attempts
  proto="$1"
  case "$proto" in tcp|udp) ;; *) return 2 ;; esac
  tag="ralinkiappd-$proto"
  attempts=0

  iapp_command_available iptables-save || {
    log_iapp "iptables-save unavailable; cannot verify $tag cleanup"
    return 127
  }
  iapp_command_available iptables || {
    log_iapp "iptables unavailable; cannot remove $tag"
    return 127
  }

  while [ "$attempts" -lt 8 ]; do
    rules=$(iptables-save -t filter) || {
      rc=$?
      log_iapp "cannot inspect filter rules before removing $tag (status=$rc)"
      return "$rc"
    }
    case "$rules" in
      *"$tag"*) ;;
      *) return 0 ;;
    esac
    iptables -D INPUT -i br0 -p "$proto" --dport 3517 \
      -m comment --comment "$tag" -j ACCEPT || {
      rc=$?
      log_iapp "failed to remove $tag firewall rule (status=$rc)"
      return "$rc"
    }
    attempts=$((attempts + 1))
  done

  rules=$(iptables-save -t filter) || {
    rc=$?
    log_iapp "cannot verify bounded $tag cleanup (status=$rc)"
    return "$rc"
  }
  case "$rules" in
    *"$tag"*) log_iapp "too many duplicate $tag rules; cleanup stopped"; return 1 ;;
    *) return 0 ;;
  esac
}

iapp_remove_firewall_rules() {
  local status rc
  status=0
  iapp_remove_firewall_rule tcp || {
    rc=$?
    [ "$status" -ne 0 ] || status="$rc"
  }
  iapp_remove_firewall_rule udp || {
    rc=$?
    [ "$status" -ne 0 ] || status="$rc"
  }
  return "$status"
}


iapp_ensure_firewall_rule() {
  local proto tag rules rc tag_count
  iapp_firewall_rule_created=0
  proto="$1"
  case "$proto" in tcp|udp) ;; *) return 2 ;; esac
  tag="ralinkiappd-$proto"

  for cmd in grep iptables iptables-save; do
    iapp_command_available "$cmd" || {
      log_iapp "required command unavailable while reconciling $tag: $cmd"
      return 127
    }
  done

  rules=$(iptables-save -t filter) || {
    rc=$?
    log_iapp "cannot inspect filter rules while reconciling $tag (status=$rc)"
    return "$rc"
  }
  tag_count=$(printf '%s\n' "$rules" | grep -F -c -- "$tag" || :)
  case "$tag_count" in
    0|1) ;;
    *)
      log_iapp "found duplicate or conflicting owned tags for $tag; refusing reconciliation"
      return 1
      ;;
  esac

  # Use xtables' exact matcher; substring checks can mistake port 35170 or a
  # suffixed comment tag for the required port-3517 firewall rule.
  iptables -C INPUT -i br0 -p "$proto" --dport 3517 \
    -m comment --comment "$tag" -j ACCEPT
  rc=$?
  case "$rc" in
    0)
      [ "$tag_count" -eq 1 ] && return 0
      log_iapp "exact $tag rule is present but its saved inventory is inconsistent"
      return 1
      ;;
    1)
      if [ "$tag_count" -ne 0 ]; then
        log_iapp "found a conflicting rule using owned tag $tag; refusing to add a duplicate"
        return 1
      fi
      ;;
    *)
      log_iapp "cannot check exact $tag rule (status=$rc)"
      return "$rc"
      ;;
  esac

  iptables -A INPUT -i br0 -p "$proto" --dport 3517 -m comment --comment "$tag" -j ACCEPT || {
    rc=$?
    log_iapp "failed to restore missing $tag firewall rule (status=$rc)"
    return "$rc"
  }
  iapp_firewall_rule_created=1

  iptables -C INPUT -i br0 -p "$proto" --dport 3517 \
    -m comment --comment "$tag" -j ACCEPT
  rc=$?
  if [ "$rc" -ne 0 ]; then
    log_iapp "restored $tag firewall rule did not pass exact rule verification (status=$rc)"
    return "$rc"
  fi
  rules=$(iptables-save -t filter) || {
    rc=$?
    log_iapp "cannot verify restored $tag rule inventory (status=$rc)"
    return "$rc"
  }
  tag_count=$(printf '%s\n' "$rules" | grep -F -c -- "$tag" || :)
  if [ "$tag_count" -ne 1 ]; then
    log_iapp "restored $tag rule inventory is duplicated or inconsistent"
    return 1
  fi
  return 0
}

# When a daemon is already running, reconcile TCP and UDP as one transaction.
# Roll back only rules added by this call if either half fails; pre-existing
# rules must remain untouched.
iapp_reconcile_running_firewall_rules() {
  local status tcp_created udp_created cleanup_status
  tcp_created=0
  udp_created=0

  iapp_ensure_firewall_rule tcp
  status=$?
  tcp_created=$iapp_firewall_rule_created
  if [ "$status" -ne 0 ]; then
    if [ "$tcp_created" -eq 1 ]; then
      iapp_remove_firewall_rule tcp || {
        cleanup_status=$?
        log_iapp "failed to roll back newly added TCP rule (status=$cleanup_status)"
      }
    fi
    return "$status"
  fi

  iapp_ensure_firewall_rule udp
  status=$?
  udp_created=$iapp_firewall_rule_created
  if [ "$status" -ne 0 ]; then
    if [ "$udp_created" -eq 1 ]; then
      iapp_remove_firewall_rule udp || {
        cleanup_status=$?
        log_iapp "failed to roll back newly added UDP rule (status=$cleanup_status)"
      }
    fi
    if [ "$tcp_created" -eq 1 ]; then
      iapp_remove_firewall_rule tcp || {
        cleanup_status=$?
        log_iapp "failed to roll back newly added TCP rule (status=$cleanup_status)"
      }
    fi
    return "$status"
  fi
  return 0
}

# Return 0=RUNNING, 1=confirmed ABSENT, 2=UNKNOWN. BusyBox pidof returns
# the same status for an empty process list and some /proc scan failures, so
# inspect the complete procfs listing and classify per-PID read failures.
# Return the process start_time only for the expected daemon executable.
# The comm field is only a candidate filter: it is trivially spoofable with
# PR_SET_NAME and is never sufficient to authorize a stop signal.
iappd_process_identity() {
  local proc_pid proc_dir proc_stat proc_name proc_fields proc_state proc_exe proc_start
  local proc_recheck_name proc_recheck_fields proc_recheck_state proc_recheck_start

  proc_pid="$1"
  case "$proc_pid" in ''|0|1|0*|*[!0-9]*) return 1 ;; esac
  proc_dir="${IAPPD_PROC_ROOT:-/proc}/$proc_pid"
  [ -d "$proc_dir" ] || return 1

  if IFS= read -r proc_stat < "$proc_dir/stat"; then
    :
  else
    [ -d "$proc_dir" ] && return 2
    return 1
  fi
  case "$proc_stat" in "$proc_pid ("*) ;; *) return 2 ;; esac
  case "$proc_stat" in *") "*) ;; *) return 2 ;; esac
  proc_name=${proc_stat#*(}
  proc_name=${proc_name%)*}
  [ "$proc_name" = "ralinkiappd" ] || return 1

  proc_fields=${proc_stat##*) }
  set -- $proc_fields
  [ "$#" -ge 20 ] || return 2
  proc_state=$1
  case "$proc_state" in
    R|S|D|T|t|Z|X|x|K|W|P|I) ;;
    *) return 2 ;;
  esac
  case "$proc_state" in Z|X|x) return 1 ;; esac
  shift 19
  proc_start=$1
  case "$proc_start" in ''|*[!0-9]*) return 2 ;; esac
  case "$proc_start" in *[!0]*) ;; *) return 2 ;; esac

  [ -L "$proc_dir/exe" ] || return 2
  if proc_exe=$(readlink "$proc_dir/exe" 2>/dev/null); then
    :
  else
    [ -d "$proc_dir" ] && return 2
    return 1
  fi
  case "$proc_exe" in
    /sbin/ralinkiappd|"/sbin/ralinkiappd (deleted)") ;;
    *) return 1 ;;
  esac

  # The executable symlink and stat record are separate procfs reads. Re-read
  # stat after resolving exe so a PID recycled between them cannot combine the
  # previous process's executable with the replacement's saved start_time.
  if IFS= read -r proc_stat < "$proc_dir/stat"; then
    :
  else
    [ -d "$proc_dir" ] && return 2
    return 1
  fi
  case "$proc_stat" in "$proc_pid ("*) ;; *) return 2 ;; esac
  case "$proc_stat" in *") "*) ;; *) return 2 ;; esac
  proc_recheck_name=${proc_stat#*(}
  proc_recheck_name=${proc_recheck_name%)*}
  [ "$proc_recheck_name" = "ralinkiappd" ] || return 1

  proc_recheck_fields=${proc_stat##*) }
  set -- $proc_recheck_fields
  [ "$#" -ge 20 ] || return 2
  proc_recheck_state=$1
  case "$proc_recheck_state" in
    R|S|D|T|t|Z|X|x|K|W|P|I) ;;
    *) return 2 ;;
  esac
  case "$proc_recheck_state" in Z|X|x) return 1 ;; esac
  shift 19
  proc_recheck_start=$1
  case "$proc_recheck_start" in ''|*[!0-9]*) return 2 ;; esac
  case "$proc_recheck_start" in *[!0]*) ;; *) return 2 ;; esac
  [ "$proc_recheck_start" = "$proc_start" ] || return 1

  printf '%s\n' "$proc_recheck_start"
}

# Return 0=RUNNING, 1=confirmed ABSENT, 2=UNKNOWN. Preserve a PID/start_time
# snapshot so stop can revalidate executable identity immediately before TERM
# and KILL instead of using broad process-name killall matching.
process_state() {
  local proc_root proc_listing proc_pid proc_dir proc_start proc_status
  local proc_candidates proc_entry proc_saved_pid proc_saved_start proc_current_start
  local proc_verified_ids

  iapp_process_ids=
  proc_root="${IAPPD_PROC_ROOT:-/proc}"
  if [ ! -d "$proc_root" ] || [ ! -r "$proc_root" ] || [ ! -x "$proc_root" ]; then
    log_iapp "process inventory directory is unavailable: $proc_root"
    return 2
  fi
  proc_listing=$(ls -1 "$proc_root" 2>/dev/null) || {
    rc=$?
    log_iapp "cannot enumerate process inventory (status=$rc)"
    return 2
  }

  proc_candidates=
  for proc_pid in $proc_listing; do
    case "$proc_pid" in ''|0|1|0*|*[!0-9]*) continue ;; esac
    proc_dir="$proc_root/$proc_pid"
    [ -d "$proc_dir" ] || continue

    if proc_start=$(iappd_process_identity "$proc_pid"); then
      if [ -n "$proc_candidates" ]; then
        proc_candidates="$proc_candidates $proc_pid:$proc_start"
      else
        proc_candidates="$proc_pid:$proc_start"
      fi
    else
      proc_status=$?
      case "$proc_status" in
        1) ;; # vanished, zombie, or same-name process with another executable
        *) log_iapp "cannot verify process identity for PID $proc_pid"; return 2 ;;
      esac
    fi
  done

  # A later PID's executable lookup can overlap reuse of an earlier PID.
  # Revalidate every saved generation after enumeration and do not expose a
  # partial process list if an extant candidate no longer matches.
  proc_verified_ids=
  for proc_entry in $proc_candidates; do
    case "$proc_entry" in
      *:* )
        proc_saved_pid=${proc_entry%%:*}
        proc_saved_start=${proc_entry#*:}
        ;;
      *) return 2 ;;
    esac
    case "$proc_saved_pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
    case "$proc_saved_start" in ''|*[!0-9]*) return 2 ;; esac
    if proc_current_start=$(iappd_process_identity "$proc_saved_pid"); then
      [ "$proc_current_start" = "$proc_saved_start" ] || {
        log_iapp "process generation changed during inventory for PID $proc_saved_pid"
        return 2
      }
      if [ -n "$proc_verified_ids" ]; then
        proc_verified_ids="$proc_verified_ids $proc_saved_pid:$proc_current_start"
      else
        proc_verified_ids="$proc_saved_pid:$proc_current_start"
      fi
    else
      proc_status=$?
      [ -d "$proc_root/$proc_saved_pid" ] || continue
      log_iapp "cannot revalidate process identity for PID $proc_saved_pid (status=$proc_status)"
      return 2
    fi
  done

  iapp_process_ids=$proc_verified_ids
  [ -n "$iapp_process_ids" ] && return 0
  return 1
}

iappd_signal_snapshot() {
  local signal_name entries entry pid saved_start current_start identity_status signal_status first_status

  signal_name="$1"
  entries="$iapp_process_ids"
  first_status=0
  for entry in $entries; do
    case "$entry" in *:*) ;; *) return 2 ;; esac
    pid=${entry%%:*}
    saved_start=${entry#*:}
    case "$pid" in ''|0|1|0*|*[!0-9]*) return 2 ;; esac
    case "$saved_start" in ''|*[!0-9]*) return 2 ;; esac

    if current_start=$(iappd_process_identity "$pid"); then
      [ "$current_start" = "$saved_start" ] || continue
    else
      identity_status=$?
      case "$identity_status" in
        1) continue ;;
        *) return "$identity_status" ;;
      esac
    fi

    # The helper is a host-test seam and is intentionally disabled for the
    # real /proc tree used by the router service.
    if [ "${IAPPD_PROC_ROOT:-/proc}" != "/proc" ] &&
       [ -n "${IAPPD_KILL_HELPER:-}" ]; then
      "$IAPPD_KILL_HELPER" "$signal_name" "$pid"
    else
      kill "-$signal_name" "$pid"
    fi || {
      signal_status=$?
      [ "$first_status" -ne 0 ] || first_status="$signal_status"
    }
  done
  return "$first_status"
}

wait_running() {
  n=0
  while [ "$n" -lt 5 ]; do
    process_state; rc=$?
    case "$rc" in 0) return 0 ;; 1) ;; *) return "$rc" ;; esac
    n=$((n + 1))
    [ "$n" -lt 5 ] && { sleep 1 || return $?; }
  done
  log_iapp "ralinkiappd did not remain running after launch"
  return 1
}

wait_stopped() {
  n=0
  while [ "$n" -lt 3 ]; do
    sleep 1 || return $?
    process_state; rc=$?
    case "$rc" in 0) ;; 1) return 0 ;; *) return "$rc" ;; esac
    n=$((n + 1))
  done
  return 1
}

start() {
  process_state; rc=$?
  case "$rc" in
    0)
      # A live daemon does not prove that both tagged firewall rules survived.
      # Reconcile missing rules before reporting an idempotent start as healthy.
      log_iapp "already running; reconciling tagged firewall rules"
      iapp_reconcile_running_firewall_rules || return $?
      return 0
      ;;
    1) ;;
    *) return "$rc" ;;
  esac
  for cmd in grep readlink ralinkiappd iptables iptables-save; do
    iapp_command_available "$cmd" || { log_iapp "required command unavailable: $cmd"; return 127; }
  done
  # Remove stale rules from a previous crash before publishing a new daemon.
  iapp_remove_firewall_rules || return $?
  # grep distinguishes an absent match (1) from an unreadable procfs
  # inventory (>1). Never choose a fallback radio when hardware state is unknown.
  grep -q mt76x3_ap "$proc_modules" 2>/dev/null
  match_status=$?
  case "$match_status" in
    0)
      radio=rai0; set -- -wi rai0 -d 0
      ;;
    1)
      grep -q rai0 "$proc_interrupts" 2>/dev/null
      match_status=$?
      case "$match_status" in
        0) radio=rai0; set -- -wi rai0 -wi ra0 -d 0 ;;
        1) radio=rax0; set -- -wi rax0 -wi ra0 -d 0 ;;
        *)
          log_iapp "cannot inspect radio interrupt inventory (status=$match_status)"
          return "$match_status"
          ;;
      esac
      ;;
    *)
      log_iapp "cannot inspect radio module inventory (status=$match_status)"
      return "$match_status"
      ;;
  esac
  # The C daemon forks its own child; foreground invocation exposes fork errors.
  ralinkiappd "$@" || {
    rc=$?
    log_iapp "launcher failed (status=$rc)"
    rollback_start_failure "$rc"
    return $?
  }
  wait_running; rc=$?
  [ "$rc" -eq 0 ] || {
    log_iapp "startup postcondition failed (status=$rc)"
    rollback_start_failure "$rc"
    return $?
  }
  if iapp_command_available sysctl; then
    for setting in "net.ipv4.neigh.$radio.base_reachable_time_ms=10000" "net.ipv4.neigh.$radio.delay_first_probe_time=1" "net.ipv4.neigh.br0.base_reachable_time_ms=10000" "net.ipv4.neigh.br0.delay_first_probe_time=1" "net.ipv4.neigh.eth2.base_reachable_time_ms=10000" "net.ipv4.neigh.eth2.delay_first_probe_time=1" "net.ipv4.neigh.ra0.base_reachable_time_ms=10000" "net.ipv4.neigh.ra0.delay_first_probe_time=1"; do
      sysctl -wq "$setting" || log_iapp "sysctl update failed: $setting"
    done
  else log_iapp "sysctl unavailable; neighbor timing not updated"; fi
  iptables -A INPUT -i br0 -p tcp --dport 3517 -m comment --comment ralinkiappd-tcp -j ACCEPT || {
    rc=$?
    log_iapp "TCP firewall rule failed (status=$rc)"
    rollback_start_failure "$rc"
    return $?
  }
  iptables -A INPUT -i br0 -p udp --dport 3517 -m comment --comment ralinkiappd-udp -j ACCEPT || {
    rc=$?
    log_iapp "UDP firewall rule failed (status=$rc)"
    rollback_start_failure "$rc"
    return $?
  }

  # Firewall setup can take long enough for the daemon to exit after its
  # initial readiness probe. Recheck the complete executable identity before
  # publishing a successful start result.
  if process_state; then
    :
  else
    rc=$?
    case "$rc" in
      1) log_iapp "daemon exited while firewall rules were being published" ;;
      *) log_iapp "cannot verify daemon after firewall publication (status=$rc)" ;;
    esac
    rollback_start_failure "$rc"
    return $?
  fi
  return 0
}

stop() {
  process_state; rc=$?
  case "$rc" in
    1) iapp_remove_firewall_rules; return $? ;;
    0) ;;
    *) return "$rc" ;;
  esac

  iappd_signal_snapshot TERM
  term_status=$?
  [ "$term_status" -eq 0 ] ||
    log_iapp "one or more targeted TERM signals failed (status=$term_status)"
  wait_stopped; rc=$?
  if [ "$rc" -eq 0 ]; then
    iapp_remove_firewall_rules
    return $?
  fi
  [ "$rc" -eq 1 ] || return "$rc"

  # A daemon that ignores TERM gets one bounded KILL escalation. The refreshed
  # process_state snapshot is revalidated by executable and start_time first.
  iappd_signal_snapshot KILL
  kill_status=$?
  [ "$kill_status" -eq 0 ] ||
    log_iapp "one or more targeted KILL signals failed (status=$kill_status)"
  wait_stopped; rc=$?
  if [ "$rc" -eq 0 ]; then
    iapp_remove_firewall_rules
    return $?
  fi
  [ "$rc" -eq 1 ] || return "$rc"
  log_iapp "daemon remained running after bounded TERM/KILL attempts"
  [ "$kill_status" -eq 0 ] || return "$kill_status"
  return 1
}


# Roll back only resources created by this invocation, preserving its cause.
rollback_start_failure() {
  rollback_failure_status=$1
  stop || {
    rollback_stop_status=$?
    log_iapp "daemon/firewall startup rollback failed (status=$rollback_stop_status)"
  }
  return "$rollback_failure_status"
}

 restart() { stop; rc=$?; [ "$rc" -eq 0 ] || return "$rc"; start; }
test_running() { process_state; rc=$?; [ "$rc" -ne 1 ] && return "$rc"; log_iapp "daemon is not running"; return 1; }

# Serialize mutating daemon/firewall transactions under a root-owned private
# child of sticky /var/lock. PID1 provisions this directory before mdev coldplug;
# unlike non-sticky world-writable /var/run, unprivileged users cannot replace
# the lock directory entry. Stale-looking locks fail closed and are never reclaimed.
iappd_lifecycle_lock_acquire() {
  local lock_owner lock_uid lock_dir_info lock_file_info
  iappd_lifecycle_lock_path=${IAPPD_LIFECYCLE_LOCK_DIR:-/var/lock/ralinkiappd/lifecycle.lock}
  iappd_lifecycle_lock_owned=0

  if (umask 077; mkdir "$iappd_lifecycle_lock_path") 2>/dev/null; then
    if (umask 077; printf '%s\n' "$$" > "$iappd_lifecycle_lock_path/pid"); then
      iappd_lifecycle_lock_owned=1
      return 0
    fi
    rmdir "$iappd_lifecycle_lock_path" 2>/dev/null || :
    log_iapp "cannot publish lifecycle lock owner"
    return 1
  fi

  if [ -L "$iappd_lifecycle_lock_path" ] ||
     [ ! -d "$iappd_lifecycle_lock_path" ]; then
    log_iapp "lifecycle lock path is not a private directory"
    return 75
  fi
  if ! iapp_command_available id || ! iapp_command_available stat; then
    log_iapp "cannot verify lifecycle lock ownership and permissions"
    return 75
  fi
  lock_uid=$(id -u) || {
    log_iapp "cannot determine lifecycle lock owner UID"
    return 75
  }
  lock_dir_info=$(stat -c '%u %a' "$iappd_lifecycle_lock_path" 2>/dev/null) || {
    log_iapp "cannot inspect lifecycle lock directory metadata"
    return 75
  }
  set -- $lock_dir_info
  if [ "$#" -ne 2 ] || [ "$1" != "$lock_uid" ] || [ "$2" != "700" ]; then
    log_iapp "lifecycle lock directory owner or mode is unsafe; refusing operation"
    return 75
  fi
  if [ -L "$iappd_lifecycle_lock_path/pid" ] ||
     [ ! -f "$iappd_lifecycle_lock_path/pid" ]; then
    log_iapp "lifecycle lock owner is missing or unsafe; refusing operation"
    return 75
  fi
  lock_file_info=$(stat -c '%u %h %a' "$iappd_lifecycle_lock_path/pid" 2>/dev/null) || {
    log_iapp "cannot inspect lifecycle lock owner metadata"
    return 75
  }
  set -- $lock_file_info
  if [ "$#" -ne 3 ] || [ "$1" != "$lock_uid" ] ||
     [ "$2" != 1 ] || [ "$3" != "600" ]; then
    log_iapp "lifecycle lock owner file metadata is unsafe; refusing operation"
    return 75
  fi
  if ! IFS= read -r lock_owner < "$iappd_lifecycle_lock_path/pid"; then
    log_iapp "cannot read lifecycle lock owner; refusing operation"
    return 75
  fi
  case "$lock_owner" in
    ''|0|0*|*[!0-9]*)
      log_iapp "lifecycle lock owner is malformed; refusing operation"
      return 75
      ;;
  esac
  if kill -0 "$lock_owner" 2>/dev/null; then
    log_iapp "daemon lifecycle transaction is already active (pid=$lock_owner)"
  else
    # Removing a stale directory after a PID check is not atomic with a
    # competing mkdir: another caller could replace it between check/unlink.
    # Fail closed and require verified manual cleanup instead of stealing it.
    log_iapp "lifecycle lock owner is not signalable (pid=$lock_owner); refusing automatic reclaim"
  fi
  return 75
}

iappd_lifecycle_lock_release() {
  local lock_owner
  [ "${iappd_lifecycle_lock_owned:-0}" -eq 1 ] || return 0
  if [ -L "$iappd_lifecycle_lock_path" ] ||
     [ ! -d "$iappd_lifecycle_lock_path" ] ||
     [ -L "$iappd_lifecycle_lock_path/pid" ] ||
     [ ! -f "$iappd_lifecycle_lock_path/pid" ]; then
    iappd_lifecycle_lock_owned=0
    log_iapp "owned lifecycle lock was replaced before release"
    return 1
  fi
  if ! IFS= read -r lock_owner < "$iappd_lifecycle_lock_path/pid" ||
     [ "$lock_owner" != "$$" ]; then
    iappd_lifecycle_lock_owned=0
    log_iapp "lifecycle lock ownership changed before release"
    return 1
  fi
  if ! rm -f "$iappd_lifecycle_lock_path/pid"; then
    log_iapp "cannot remove lifecycle lock owner"
    return 1
  fi
  iappd_lifecycle_lock_owned=0
  if ! rmdir "$iappd_lifecycle_lock_path"; then
    log_iapp "cannot remove lifecycle lock directory"
    return 1
  fi
  return 0
}

iappd_lifecycle_run_locked() {
  local action action_status release_status
  action="$1"
  if iappd_lifecycle_lock_acquire; then
    :
  else
    return $?
  fi

  # EXIT cleanup handles shell termination; normal completion releases
  # explicitly so a lock-cleanup failure can be returned to the caller.
  trap 'iappd_lifecycle_lock_release' EXIT
  case "$action" in
    start) start ;;
    stop) stop ;;
    restart) restart ;;
    *) return 1 ;;
  esac
  action_status=$?
  if iappd_lifecycle_lock_release; then
    release_status=0
  else
    release_status=$?
  fi
  trap - EXIT
  if [ "$release_status" -ne 0 ] && [ "$action_status" -eq 0 ]; then
    action_status=$release_status
  fi
  return "$action_status"
}

case "$1" in
  start) iappd_lifecycle_run_locked start; exit $? ;;
  stop) iappd_lifecycle_run_locked stop; exit $? ;;
  restart) iappd_lifecycle_run_locked restart; exit $? ;;
  test) test_running; exit $? ;;
  *) echo "Usage: $0 {start|stop|restart|test}" >&2; exit 1 ;;
esac
