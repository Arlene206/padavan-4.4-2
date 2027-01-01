#!/bin/sh

NAME=aliyundrive-webdav
ALD_BIN=/usr/bin/aliyundrive-webdav
ALD_PROC_ROOT=/proc
ALD_WORK_DIR="/tmp/$NAME"
ALD_SNAPSHOT_DECODE_SENTINEL="__PADAVAN_ALD_CONFIG_SNAPSHOT_END__"
ALD_STOP_WAIT_SECONDS=5
ALD_START_WAIT_SECONDS=10
# dev_init provisions this owner-only lock in sticky /tmp before starting mdev.
ALD_LOCK_FILE=${ALD_LOCK_FILE:-/tmp/aliyundrive-webdav.lock}

# Read state (field 3), flags (field 9) and starttime (field 22); strip comm from the right.
ald_read_pid_starttime() {
  ald_stat_pid=$1
  case "$ald_stat_pid" in
    ''|*[!0123456789]*) return 1 ;;
  esac
  ald_stat_line=$(cat "$ALD_PROC_ROOT/$ald_stat_pid/stat" 2>/dev/null) || return 1
  case "$ald_stat_line" in
    "$ald_stat_pid ("*) ;;
    *) return 1 ;;
  esac
  ald_stat_comm_tail=${ald_stat_line#"$ald_stat_pid ("}
  [ "$ald_stat_comm_tail" != "$ald_stat_line" ] || return 1
  case "$ald_stat_comm_tail" in
    *") "*) ;;
    *) return 1 ;;
  esac
  ald_stat_fields=${ald_stat_line##*) }
  [ "$ald_stat_fields" != "$ald_stat_line" ] || return 1
  ald_stat_field_count=0
  ald_pid_state=
  ald_pid_flags=
  ald_pid_starttime=
  for ald_stat_field in $ald_stat_fields; do
    ald_stat_field_count=$((ald_stat_field_count + 1))
    case "$ald_stat_field_count" in
      1)
        case "$ald_stat_field" in [A-Za-z]) ;; *) return 1 ;; esac
        ald_pid_state=$ald_stat_field
        ;;
      7)
        case "$ald_stat_field" in ''|*[!0123456789]*) return 1 ;; esac
        ald_pid_flags=$ald_stat_field
        ;;
      20)
        case "$ald_stat_field" in
          ''|*[!0123456789]*) return 1 ;;
        esac
        case "$ald_stat_field" in
          *[1-9]*) ;;
          *) return 1 ;;
        esac
        ald_pid_starttime=$ald_stat_field
        [ -n "$ald_pid_state" ] && [ -n "$ald_pid_flags" ] || return 1
        return 0
        ;;
    esac
  done
  return 1
}

# Zombies and kernel threads do not have a userspace executable image.
# PF_KTHREAD is 0x00200000 (2097152) in the target Linux 4.4 kernel.
ald_pid_has_no_userspace_image() {
  case "$ald_pid_state" in
    Z|X) return 0 ;;
  esac
  case "$ald_pid_flags" in
    ''|*[!0123456789]*) return 2 ;;
  esac
  [ $((ald_pid_flags & 2097152)) -ne 0 ]
}

# Revalidate a no-userspace snapshot before excluding its PID from inventory.
# Reuse, owner changes or unreadable extant metadata must remain UNKNOWN.
ald_confirm_no_userspace_identity() {
  ald_skip_pid=$1
  ald_skip_starttime=$2
  ald_skip_uid=$3
  ald_skip_proc_dir="$ALD_PROC_ROOT/$ald_skip_pid"

  if ! ald_read_pid_starttime "$ald_skip_pid"; then
    [ -d "$ald_skip_proc_dir" ] && return 2
    return 0
  fi
  [ "$ald_pid_starttime" = "$ald_skip_starttime" ] || return 2
  ald_pid_has_no_userspace_image || return 2

  if ald_skip_actual_uid=$(stat -c %u "$ald_skip_proc_dir" 2>/dev/null); then
    :
  else
    [ -d "$ald_skip_proc_dir" ] && return 2
    return 0
  fi
  case "$ald_skip_actual_uid" in
    ''|*[!0123456789]*) return 2 ;;
  esac
  [ "$ald_skip_actual_uid" = "$ald_skip_uid" ] || return 2

  if ! ald_read_pid_starttime "$ald_skip_pid"; then
    [ -d "$ald_skip_proc_dir" ] && return 2
    return 0
  fi
  [ "$ald_pid_starttime" = "$ald_skip_starttime" ] || return 2
  # Recheck the final observation too: a PID can be recycled between the
  # owner read and this last stat, including within one starttime tick.
  ald_pid_has_no_userspace_image || return 2
  return 0
}

# Return 0 for the configured live inode, 1 for a positively different
# linked executable, and 2 when an unlinked image cannot be identified safely.
ald_process_exe_identity_matches() {
  ald_identity_pid=$1
  ald_identity_inode=$2
  ald_identity_expected_inode=$3

  [ "$ald_identity_inode" = "$ald_identity_expected_inode" ] && return 0
  if ald_identity_exe_links=$(stat -L -c '%h' "$ALD_PROC_ROOT/$ald_identity_pid/exe" 2>/dev/null); then
    :
  else
    [ -d "$ALD_PROC_ROOT/$ald_identity_pid" ] && return 2
    return 1
  fi
  case "$ald_identity_exe_links" in
    ''|*[!0123456789]*) return 2 ;;
  esac
  # A zero link count means the image was unlinked. Its former pathname cannot
  # be proven with stat alone, so keep the process UNKNOWN rather than signal it.
  [ "$ald_identity_exe_links" -gt 0 ] 2>/dev/null || return 2
  return 1
}

# BusyBox pidof can miss truncated comm names when argv data is unavailable.
# Reconcile an ABSENT result against the target executable inode before
# permitting a duplicate start or reporting a successful stop.
ald_scan_proc_executable_pids() {
  ald_proc_exe_identities=
  ald_proc_scan_entries=0
  ald_proc_expected_exe=
  ald_proc_expected_uid=

  [ -d "$ALD_PROC_ROOT" ] && [ -r "$ALD_PROC_ROOT" ] || return 2

  for ald_proc_dir in "$ALD_PROC_ROOT"/[0-9]*; do
    [ -d "$ald_proc_dir" ] || continue
    ald_proc_pid=${ald_proc_dir##*/}
    case "$ald_proc_pid" in
      ''|0*|1|*[!0-9]*) continue ;;
    esac
    [ "$ald_proc_pid" -gt 1 ] 2>/dev/null || continue
    ald_proc_scan_entries=$((ald_proc_scan_entries + 1))

    if [ -z "$ald_proc_expected_exe" ]; then
      ald_proc_expected_exe=$(stat -L -c '%d:%i' "$ALD_BIN" 2>/dev/null) || return 2
      case "$ald_proc_expected_exe" in
        ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
      esac
      ald_proc_expected_uid=$(id -u 2>/dev/null) || return 2
      case "$ald_proc_expected_uid" in
        ''|*[!0-9]*) return 2 ;;
      esac
    fi

    # Do not use comm as an identity filter: daemons may rewrite PR_SET_NAME
    # or their command line. UID + executable inode + stable starttime are
    # the authoritative process identity for duplicate-start/stop decisions.
    if ald_proc_actual_uid=$(stat -c %u "$ald_proc_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    case "$ald_proc_actual_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_actual_uid" = "$ald_proc_expected_uid" ] || continue

    if ! ald_read_pid_starttime "$ald_proc_pid"; then
      # A vanished PID is a normal procfs race; an extant malformed entry
      # means that a negative inventory cannot be trusted.
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    ald_proc_first_starttime=$ald_pid_starttime
    if ald_pid_has_no_userspace_image; then
      ald_confirm_no_userspace_identity "$ald_proc_pid" \
        "$ald_proc_first_starttime" "$ald_proc_actual_uid" || return 2
      continue
    else
      ald_proc_image_status=$?
      [ "$ald_proc_image_status" -eq 1 ] || return 2
    fi

    if ald_proc_actual_exe=$(stat -L -c '%d:%i' "$ald_proc_dir/exe" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    case "$ald_proc_actual_exe" in
      ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
    esac
    if ald_process_exe_identity_matches "$ald_proc_pid" "$ald_proc_actual_exe" \
       "$ald_proc_expected_exe"; then
      :
    else
      ald_proc_exe_match_status=$?
      case "$ald_proc_exe_match_status" in
        1) continue ;;
        *) return 2 ;;
      esac
    fi

    if ! ald_read_pid_starttime "$ald_proc_pid"; then
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    [ "$ald_pid_starttime" = "$ald_proc_first_starttime" ] || return 2

    # Bracket the PID-generation check with owner reads. A PID can be reused
    # by a different UID between the initial directory stat and starttime.
    if ald_proc_final_uid=$(stat -c %u "$ald_proc_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    case "$ald_proc_final_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_final_uid" = "$ald_proc_actual_uid" ] || return 2

    # execve() keeps the PID starttime unchanged. Re-read exe after the
    # starttime/owner checks so a process that changed binaries mid-scan is
    # never published as the configured daemon.
    if ald_proc_final_exe=$(stat -L -c '%d:%i' "$ald_proc_dir/exe" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    case "$ald_proc_final_exe" in
      ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
    esac
    [ "$ald_proc_final_exe" = "$ald_proc_actual_exe" ] || return 2
    ald_process_exe_identity_matches "$ald_proc_pid" "$ald_proc_final_exe" \
      "$ald_proc_expected_exe" || return 2

    # Reconfirm ownership after the final executable observation, then read
    # starttime last so PID reuse during either procfs lookup is rejected.
    if ald_proc_last_uid=$(stat -c %u "$ald_proc_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    case "$ald_proc_last_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_last_uid" = "$ald_proc_actual_uid" ] || return 2
    if ! ald_read_pid_starttime "$ald_proc_pid"; then
      [ -d "$ald_proc_dir" ] && return 2
      continue
    fi
    [ "$ald_pid_starttime" = "$ald_proc_first_starttime" ] || return 2

    ald_proc_exe_identities="${ald_proc_exe_identities}${ald_proc_exe_identities:+ }$ald_proc_pid:$ald_proc_first_starttime"
  done

  # An early candidate can exit, exec or be recycled while later /proc
  # entries are inspected. Revalidate the whole candidate set after enumeration
  # so no stale per-PID observation escapes the completed inventory snapshot.
  ald_proc_verified_identities=
  for ald_proc_check_identity in $ald_proc_exe_identities; do
    case "$ald_proc_check_identity" in
      *:*)
        ald_proc_check_pid=${ald_proc_check_identity%%:*}
        ald_proc_check_starttime=${ald_proc_check_identity#*:}
        ;;
      *) return 2 ;;
    esac
    ald_proc_check_dir="$ALD_PROC_ROOT/$ald_proc_check_pid"

    if ! ald_read_pid_starttime "$ald_proc_check_pid"; then
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    [ "$ald_pid_starttime" = "$ald_proc_check_starttime" ] || return 2
    if ald_pid_has_no_userspace_image; then
      return 2
    else
      ald_proc_check_image_status=$?
      [ "$ald_proc_check_image_status" -eq 1 ] || return 2
    fi

    if ald_proc_check_uid=$(stat -c %u "$ald_proc_check_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    case "$ald_proc_check_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_check_uid" = "$ald_proc_expected_uid" ] || return 2

    if ald_proc_check_exe=$(stat -L -c '%d:%i' "$ald_proc_check_dir/exe" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    case "$ald_proc_check_exe" in
      ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
    esac
    [ "$ald_proc_check_exe" = "$ald_proc_expected_exe" ] || return 2

    if ald_proc_check_final_uid=$(stat -c %u "$ald_proc_check_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    case "$ald_proc_check_final_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_check_final_uid" = "$ald_proc_check_uid" ] || return 2

    if ald_proc_check_final_exe=$(stat -L -c '%d:%i' "$ald_proc_check_dir/exe" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    case "$ald_proc_check_final_exe" in
      ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
    esac
    [ "$ald_proc_check_final_exe" = "$ald_proc_check_exe" ] || return 2

    if ald_proc_check_last_uid=$(stat -c %u "$ald_proc_check_dir" 2>/dev/null); then
      :
    else
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    case "$ald_proc_check_last_uid" in
      ''|*[!0-9]*) return 2 ;;
    esac
    [ "$ald_proc_check_last_uid" = "$ald_proc_expected_uid" ] || return 2

    if ! ald_read_pid_starttime "$ald_proc_check_pid"; then
      [ -d "$ald_proc_check_dir" ] && return 2
      continue
    fi
    [ "$ald_pid_starttime" = "$ald_proc_check_starttime" ] || return 2
    if ald_pid_has_no_userspace_image; then
      return 2
    else
      ald_proc_check_final_image_status=$?
      [ "$ald_proc_check_final_image_status" -eq 1 ] || return 2
    fi

    ald_proc_verified_identities="${ald_proc_verified_identities}${ald_proc_verified_identities:+ }$ald_proc_check_identity"
  done
  ald_proc_exe_identities=$ald_proc_verified_identities

  [ "$ald_proc_scan_entries" -gt 0 ] || return 2
  return 0
}
ald_process_state() {
  # Publish the validated PID set only after the complete scan succeeds.
  ald_process_pids=
  ald_validated_pids=
  if ald_pid_output=$(pidof "$NAME" 2>/dev/null); then
    ald_pid_status=0
  else
    ald_pid_status=$?
  fi
  case "$ald_pid_status" in
    0)
      [ -n "$ald_pid_output" ] || return 2
      case "$ald_pid_output" in
        *[!0123456789\ ]*) return 2 ;;
      esac
      ald_expected_uid=$(id -u 2>/dev/null) || return 2
      case "$ald_expected_uid" in
        ''|*[!0-9]*) return 2 ;;
      esac
      ald_pid_count=0
      for ald_pid in $ald_pid_output; do
        case "$ald_pid" in
          ''|0*|1|*[!0-9]*) return 2 ;;
        esac
        [ "${#ald_pid}" -le 10 ] || return 2
        [ "$ald_pid" -gt 1 ] 2>/dev/null || return 2

        # Bind UID/executable checks to one kernel process generation.
        ald_read_pid_starttime "$ald_pid" || return 2
        ald_first_starttime=$ald_pid_starttime
        if ald_pid_has_no_userspace_image; then
          ald_confirm_no_userspace_identity "$ald_pid" \
            "$ald_first_starttime" "$ald_expected_uid" || return 2
          continue
        else
          ald_pid_image_status=$?
          [ "$ald_pid_image_status" -eq 1 ] || return 2
        fi
        ald_actual_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_pid" 2>/dev/null) || return 2
        case "$ald_actual_uid" in
          ''|*[!0-9]*) return 2 ;;
        esac
        [ "$ald_actual_uid" = "$ald_expected_uid" ] || return 2

        ald_expected_exe=$(stat -L -c '%d:%i' "$ALD_BIN" 2>/dev/null) || return 2
        case "$ald_expected_exe" in
          *:*) ;;
          *) return 2 ;;
        esac
        case "$ald_expected_exe" in
          ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
        esac
        ald_actual_exe=$(stat -L -c '%d:%i' "$ALD_PROC_ROOT/$ald_pid/exe" 2>/dev/null) || return 2
        ald_process_exe_identity_matches "$ald_pid" "$ald_actual_exe" \
          "$ald_expected_exe" || return 2
        ald_read_pid_starttime "$ald_pid" || return 2
        [ "$ald_pid_starttime" = "$ald_first_starttime" ] || return 2
        ald_actual_starttime=$ald_first_starttime

        ald_validated_pids="${ald_validated_pids}${ald_validated_pids:+ }$ald_pid:$ald_actual_starttime"
        ald_pid_count=$((ald_pid_count + 1))
      done
      if [ "$ald_pid_count" -eq 0 ]; then
        # pidof can report only a zombie/kernel task. Reconcile against a
        # complete procfs inventory, then require a second clean inventory
        # before declaring ABSENT: a daemon can appear after the first glob
        # snapshot while unrelated entries are still being inspected.
        if ! ald_scan_proc_executable_pids; then
          return 2
        fi
        if [ -n "$ald_proc_exe_identities" ]; then
          ald_process_pids=$ald_proc_exe_identities
          return 0
        fi
        if ! ald_scan_proc_executable_pids; then
          return 2
        fi
        if [ -n "$ald_proc_exe_identities" ]; then
          ald_process_pids=$ald_proc_exe_identities
          return 0
        fi
        return 1
      fi

      # A successful pidof result is not necessarily a complete inventory:
      # truncated comm names can hide additional instances of this executable.
      if ! ald_scan_proc_executable_pids; then
        return 2
      fi

      # Revalidate every pidof result after the full scan so an exited/reused
      # PID cannot survive in the published snapshot.
      for ald_check_identity in $ald_validated_pids; do
        ald_check_pid=${ald_check_identity%%:*}
        ald_check_starttime=${ald_check_identity#*:}
        ald_read_pid_starttime "$ald_check_pid" || return 2
        [ "$ald_pid_starttime" = "$ald_check_starttime" ] || return 2
        ald_check_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_check_pid" 2>/dev/null) || return 2
        [ "$ald_check_uid" = "$ald_expected_uid" ] || return 2
        ald_check_expected_exe=$(stat -L -c '%d:%i' "$ALD_BIN" 2>/dev/null) || return 2
        case "$ald_check_expected_exe" in
          ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
        esac
        ald_check_actual_exe=$(stat -L -c '%d:%i' "$ALD_PROC_ROOT/$ald_check_pid/exe" 2>/dev/null) || return 2
        ald_process_exe_identity_matches "$ald_check_pid" "$ald_check_actual_exe" \
          "$ald_check_expected_exe" || return 2
        ald_read_pid_starttime "$ald_check_pid" || return 2
        [ "$ald_pid_starttime" = "$ald_check_starttime" ] || return 2
        # Recheck ownership after the generation-stability pair. A PID may
        # be recycled by another UID between the preceding owner read and
        # the final starttime read.
        ald_check_final_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_check_pid" 2>/dev/null) || return 2
        case "$ald_check_final_uid" in
          ''|*[!0123456789]*) return 2 ;;
        esac
        [ "$ald_check_final_uid" = "$ald_expected_uid" ] || return 2
        # A process may exec another image without changing PID starttime.
        # Confirm the executable still matches after the final generation and
        # owner checks, before adding this PID to the published snapshot.
        ald_check_final_exe=$(stat -L -c '%d:%i' "$ALD_PROC_ROOT/$ald_check_pid/exe" 2>/dev/null) || return 2
        case "$ald_check_final_exe" in
          ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
        esac
        [ "$ald_check_final_exe" = "$ald_check_actual_exe" ] || return 2
        ald_process_exe_identity_matches "$ald_check_pid" "$ald_check_final_exe" \
          "$ald_expected_exe" || return 2
        # Keep the final UID and generation observations after the last exe
        # lookup: a PID can be recycled while stat follows /proc/PID/exe.
        ald_check_last_uid=$(stat -c %u "$ALD_PROC_ROOT/$ald_check_pid" 2>/dev/null) || return 2
        case "$ald_check_last_uid" in
          ''|*[!0-9]*) return 2 ;;
        esac
        [ "$ald_check_last_uid" = "$ald_expected_uid" ] || return 2
        ald_read_pid_starttime "$ald_check_pid" || return 2
        [ "$ald_pid_starttime" = "$ald_check_starttime" ] || return 2
      done

      # Merge the procfs-discovered subset with pidof-visible processes.
      # A PID with conflicting generations makes the whole inventory UNKNOWN.
      ald_process_pids=$ald_validated_pids
      for ald_scan_identity in $ald_proc_exe_identities; do
        ald_scan_pid=${ald_scan_identity%%:*}
        ald_scan_present=0
        for ald_check_identity in $ald_validated_pids; do
          ald_check_pid=${ald_check_identity%%:*}
          if [ "$ald_check_pid" = "$ald_scan_pid" ]; then
            [ "$ald_check_identity" = "$ald_scan_identity" ] || return 2
            ald_scan_present=1
            break
          fi
        done
        if [ "$ald_scan_present" -eq 0 ]; then
          ald_process_pids="${ald_process_pids}${ald_process_pids:+ }$ald_scan_identity"
        fi
      done
      return 0
      ;;
    1)
      [ -z "$ald_pid_output" ] || return 2
      if ! ald_scan_proc_executable_pids; then
        return 2
      fi
      if [ -n "$ald_proc_exe_identities" ]; then
        ald_process_pids=$ald_proc_exe_identities
        return 0
      fi
      # Require two consecutive complete no-match snapshots. pidof's negative
      # result and one procfs walk can both precede a concurrently published
      # process directory; only a second clean walk confirms ABSENT.
      if ! ald_scan_proc_executable_pids; then
        return 2
      fi
      if [ -n "$ald_proc_exe_identities" ]; then
        ald_process_pids=$ald_proc_exe_identities
        return 0
      fi
      return 1
      ;;
    *) return 2 ;;
  esac
}


ald_wait_stopped() {
  ald_wait=0
  while [ "$ald_wait" -lt "$ALD_STOP_WAIT_SECONDS" ]; do
    if ald_process_state; then
      ald_state=0
    else
      ald_state=$?
    fi
    case "$ald_state" in
      1) return 0 ;;
      0) ;;
      *) return 2 ;;
    esac
    sleep 1 || return 2
    ald_wait=$((ald_wait + 1))
  done

  if ald_process_state; then
    return 1
  else
    ald_state=$?
  fi
  case "$ald_state" in
    1) return 0 ;;
    0) return 1 ;;
    *) return 2 ;;
  esac
}


ald_nvram_get() {
  # Missing keys are valid empty values; backend read failures are not.
  if ald_value=$(nvram get_checked "$1"); then
    printf '%s' "$ald_value"
    return 0
  else
    ald_status=$?
  fi
  logger -t "阿里云盘" "NVRAM key read failed: $1 (status=$ald_status)"
  return 1
}

# Snapshot fields use '-' for empty values and base64 for non-empty values.
# A trailing sentinel preserves decoded newlines across command substitution.
ald_decode_snapshot_field() {
  [ "$#" -eq 1 ] || return 1
  ALD_SNAPSHOT_DECODED=""
  case "$1" in
    -)
      return 0
      ;;
    ""|*[!ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=]*)
      return 1
      ;;
  esac

  ald_snapshot_decoded_output="$(
    printf '%s' "$1" | base64 -d || exit 1
    printf '%s' "$ALD_SNAPSHOT_DECODE_SENTINEL"
  )" || return 1
  case "$ald_snapshot_decoded_output" in
    *"$ALD_SNAPSHOT_DECODE_SENTINEL")
      ALD_SNAPSHOT_DECODED=${ald_snapshot_decoded_output%"$ALD_SNAPSHOT_DECODE_SENTINEL"}
      ;;
    *)
      return 1
      ;;
  esac
  return 0
}


# Revalidate the disable selector in a checked transaction immediately before
# stopping. A stale initial get must not stop a service after re-enablement.
ald_confirm_enable_snapshot_unlocked() {
  [ "$#" -eq 1 ] || return 1
  if ald_enable_snapshot="$(nvram get_snapshot_checked -- aliyundrive_enable)"; then
    :
  else
    logger -t "阿里云盘" "无法重新读取 enable 快照，保留现有服务"
    return 1
  fi

  # A one-key snapshot is a single base64 field and therefore has no colon.
  case "$ald_enable_snapshot" in
    ""|*:*)
      logger -t "阿里云盘" "enable 快照格式无效，保留现有服务"
      return 1
      ;;
  esac
  if ! ald_decode_snapshot_field "$ald_enable_snapshot"; then
    logger -t "阿里云盘" "enable 快照解码失败，保留现有服务"
    return 1
  fi
  if [ "$ALD_SNAPSHOT_DECODED" != "$1" ]; then
    logger -t "阿里云盘" "enable 配置已变化，拒绝停止现有服务"
    return 1
  fi
  return 0
}

ald_http_ready() {
  ald_http_status_line=$(
    printf 'HEAD / HTTP/1.0\r\nHost: localhost\r\nConnection: close\r\n\r\n' |
      nc -w 1 "$1" "$2" 2>/dev/null | head -n 1
  ) || return 1
  ald_http_protocol=${ald_http_status_line%% *}
  ald_http_status=${ald_http_status_line#* }
  ald_http_status=${ald_http_status%% *}
  case "$ald_http_protocol" in
    HTTP/1.0|HTTP/1.1) ;;
    *) return 1 ;;
  esac
  case "$ald_http_status" in
    2[0-9][0-9]|3[0-9][0-9]|401|403|404|405) return 0 ;;
    *) return 1 ;;
  esac
}

ald_wait_started() {
  ald_wait=0
  while [ "$ald_wait" -lt "$ALD_START_WAIT_SECONDS" ]; do
    if ald_process_state; then
      ald_state=0
    else
      ald_state=$?
    fi
    case "$ald_state" in
      0)
        if ald_http_ready "$host" "$port"; then
          return 0
        fi
        ;;
      1) ;;
      *) return 2 ;;
    esac
    sleep 1 || return 2
    ald_wait=$((ald_wait + 1))
  done

  if ald_process_state; then
    if ald_http_ready "$host" "$port"; then
      return 0
    fi
    return 1
  else
    ald_state=$?
  fi
  case "$ald_state" in
    1) return 1 ;;
    *) return 2 ;;
  esac
}

ald_cleanup_failed_start() {
  if ald_process_state; then
    ald_cleanup_state=0
  else
    ald_cleanup_state=$?
  fi
  case "$ald_cleanup_state" in
    0)
      logger -t "阿里云盘" "启动后HTTP端点未就绪，停止未就绪服务进程"
      if ald_kill_unlocked; then
        return 0
      fi
      logger -t "阿里云盘" "启动失败后的进程清理未完成"
      return 1
      ;;
    1) return 0 ;;
    *)
      logger -t "阿里云盘" "启动失败后的进程状态未知，拒绝发送信号"
      return 1
      ;;
  esac
}



ald_run_locked() {
  case "$ALD_LOCK_FILE" in
    /*)
      ald_lock_dir=${ALD_LOCK_FILE%/*}
      [ -n "$ald_lock_dir" ] || ald_lock_dir=/
      ;;
    *)
      logger -t "阿里云盘" "生命周期锁路径必须是绝对路径"
      return 1
      ;;
  esac

  # /tmp is root-owned and sticky; private test/work directories must not
  # be group/world writable unless sticky. Refuse lock-path substitution.
  if [ -L "$ald_lock_dir" ] || [ ! -d "$ald_lock_dir" ] ||
     [ -L "$ALD_LOCK_FILE" ] || [ ! -f "$ALD_LOCK_FILE" ]; then
    logger -t "阿里云盘" "生命周期锁或其目录不是可信普通路径"
    return 1
  fi
  ald_lock_uid=$(id -u 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁所有者"
    return 1
  }
  ald_lock_dir_owner=$(stat -c %u "$ald_lock_dir" 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁目录所有者"
    return 1
  }
  ald_lock_dir_mode=$(stat -c %a "$ald_lock_dir" 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁目录权限"
    return 1
  }
  case "$ald_lock_dir_mode" in
    ''|*[!01234567]*)
      logger -t "阿里云盘" "生命周期锁目录权限无效"
      return 1
      ;;
  esac
  ald_lock_dir_mode_value=$((0$ald_lock_dir_mode))
  ald_lock_dir_write_bits=$((ald_lock_dir_mode_value & 0022))
  ald_lock_dir_sticky=$((ald_lock_dir_mode_value & 01000))
  if [ "$ald_lock_dir_owner" != "$ald_lock_uid" ] ||
     { [ "$ald_lock_dir_write_bits" -ne 0 ] && [ "$ald_lock_dir_sticky" -eq 0 ]; }; then
    logger -t "阿里云盘" "生命周期锁目录可被其他用户替换"
    return 1
  fi

  ald_lock_owner=$(stat -c %u "$ALD_LOCK_FILE" 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁文件所有者"
    return 1
  }
  ald_lock_links=$(stat -c %h "$ALD_LOCK_FILE" 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁文件链接数"
    return 1
  }
  ald_lock_mode=$(stat -c %a "$ALD_LOCK_FILE" 2>/dev/null) || {
    logger -t "阿里云盘" "无法确认生命周期锁文件权限"
    return 1
  }
  if [ "$ald_lock_owner" != "$ald_lock_uid" ] ||
     [ "$ald_lock_links" != 1 ] || [ "$ald_lock_mode" != 600 ]; then
    logger -t "阿里云盘" "生命周期锁必须是当前用户独占的 0600 普通文件"
    return 1
  fi

  # dev_init creates this inode atomically in sticky /tmp; never create,
  # follow or replace a lock path during a service transition.
  if ! exec 9>>"$ALD_LOCK_FILE"; then
    logger -t "阿里云盘" "无法打开生命周期锁文件"
    return 1
  fi
  if ! flock -n 9; then
    exec 9>&-
    logger -t "阿里云盘" "另一个生命周期操作正在执行"
    return 1
  fi

  "$@"
  ald_status=$?
  flock -u 9 >/dev/null 2>&1 || :
  exec 9>&-
  return "$ald_status"
}

ald_secure_workdir() {
  ald_workdir_owner="$(id -u 2>/dev/null)" || {
    logger -t "阿里云盘" "无法确认工作目录所有者"
    return 1
  }
  if [ -L "$ALD_WORK_DIR" ]; then
    logger -t "阿里云盘" "工作目录不能是符号链接"
    return 1
  fi
  if [ ! -e "$ALD_WORK_DIR" ]; then
    (umask 077; mkdir "$ALD_WORK_DIR") || {
      logger -t "阿里云盘" "无法安全创建工作目录"
      return 1
    }
  fi
  if [ -L "$ALD_WORK_DIR" ] || [ ! -d "$ALD_WORK_DIR" ]; then
    logger -t "阿里云盘" "工作路径不是可信目录"
    return 1
  fi
  ald_workdir_owner_on_disk="$(stat -c %u "$ALD_WORK_DIR" 2>/dev/null)" || {
    logger -t "阿里云盘" "无法读取工作目录所有者"
    return 1
  }
  if [ "$ald_workdir_owner_on_disk" != "$ald_workdir_owner" ]; then
    logger -t "阿里云盘" "工作目录所有者不匹配"
    return 1
  fi
  chmod 700 "$ALD_WORK_DIR" || {
    logger -t "阿里云盘" "无法限制工作目录权限"
    return 1
  }
  ald_token_file="$ALD_WORK_DIR/refresh_token"
  if [ -L "$ald_token_file" ]; then
    logger -t "阿里云盘" "刷新令牌文件不能是符号链接"
    return 1
  fi
  if [ -e "$ald_token_file" ]; then
    if [ ! -f "$ald_token_file" ]; then
      logger -t "阿里云盘" "刷新令牌路径不是普通文件"
      return 1
    fi
    ald_token_owner_on_disk="$(stat -c %u "$ald_token_file" 2>/dev/null)" || {
      logger -t "阿里云盘" "无法读取刷新令牌文件所有者"
      return 1
    }
    if [ "$ald_token_owner_on_disk" != "$ald_workdir_owner" ]; then
      logger -t "阿里云盘" "刷新令牌文件所有者不匹配"
      return 1
    fi
    ald_token_links="$(stat -c %h "$ald_token_file" 2>/dev/null)" || {
      logger -t "阿里云盘" "无法读取刷新令牌文件链接数"
      return 1
    }
    if [ "$ald_token_links" != 1 ]; then
      logger -t "阿里云盘" "刷新令牌文件存在额外硬链接"
      return 1
    fi
    chmod 600 "$ald_token_file" || {
      logger -t "阿里云盘" "无法限制刷新令牌文件权限"
      return 1
    }
  fi
  return 0
}


ald_signal_validated_processes() {
  case "$1" in
    TERM|KILL) ald_signal=$1 ;;
    *) return 1 ;;
  esac

  # Capture a complete validated inventory; avoid a second name-based lookup.
  if ald_process_state; then
    ald_state=0
  else
    ald_state=$?
  fi
  case "$ald_state" in
    1) return 0 ;;
    0) ;;
    *) return 1 ;;
  esac
  ald_signal_targets=$ald_process_pids

  for ald_signal_target in $ald_signal_targets; do
    case "$ald_signal_target" in
      *:*)
        ald_signal_pid=${ald_signal_target%%:*}
        ald_signal_starttime=${ald_signal_target#*:}
        ;;
      *) return 1 ;;
    esac

    # Revalidate the complete live inventory before each exact-PID signal.
    if ald_process_state; then
      ald_state=0
    else
      ald_state=$?
    fi
    case "$ald_state" in
      1) return 0 ;;
      0) ;;
      *) return 1 ;;
    esac
    # Same UID and executable do not make a recycled PID the same process.
    case " $ald_process_pids " in
      *" $ald_signal_pid:$ald_signal_starttime "*) ;;
      *) continue ;;
    esac

    if ! kill "-$ald_signal" "$ald_signal_pid" >/dev/null 2>&1; then
      if ald_process_state; then
        ald_state=0
      else
        ald_state=$?
      fi
      [ "$ald_state" -eq 1 ] && return 0
      return 1
    fi
  done

  return 0
}

ald_kill_unlocked() {
  NAME=aliyundrive-webdav

  logger -t "阿里云盘" "关闭进程..."
  if ! ald_signal_validated_processes TERM; then
    logger -t "阿里云盘" "TERM前目标进程状态或身份校验失败，拒绝发送信号"
    return 1
  fi
  if ald_wait_stopped; then
    return 0
  else
    ald_wait_status=$?
  fi
  case "$ald_wait_status" in
    1) ;;
    *)
      logger -t "阿里云盘" "TERM后进程状态未知，拒绝升级信号"
      return 1
      ;;
  esac

  logger -t "阿里云盘" "正常停止超时，尝试强制停止"
  if ! ald_signal_validated_processes KILL; then
    logger -t "阿里云盘" "强制停止前目标进程状态或身份校验失败，拒绝发送信号"
    return 1
  fi
  if ald_wait_stopped; then
    return 0
  fi

  logger -t "阿里云盘" "进程仍在运行或状态未知，保留运行状态"
  return 1
}


ald_load_start_network_settings_unlocked() {
  # Duplicate-start readiness needs only the listener tuple. Include enable so
  # a concurrent disable cannot be mistaken for a healthy enabled service.
  if ald_network_snapshot="$(nvram get_snapshot_checked -- aliyundrive_enable ald_host ald_port)"; then
    :
  else
    logger -t "阿里云盘" "无法原子读取网络启动配置"
    return 1
  fi

  ald_network_rest=$ald_network_snapshot
  ald_network_field_count=1
  while :; do
    case "$ald_network_rest" in
      *:*)
        ald_network_field_count=$((ald_network_field_count + 1))
        ald_network_rest=${ald_network_rest#*:}
        ;;
      *)
        break
        ;;
    esac
  done
  case "$ald_network_snapshot" in
    :*|*::*|*:)
      logger -t "阿里云盘" "网络启动配置快照格式无效"
      return 1
      ;;
  esac
  [ "$ald_network_field_count" -eq 3 ] || {
    logger -t "阿里云盘" "网络启动配置快照字段数量无效"
    return 1
  }

  ald_network_rest=$ald_network_snapshot
  ald_network_enable_encoded=${ald_network_rest%%:*}
  ald_network_rest=${ald_network_rest#*:}
  ald_network_host_encoded=${ald_network_rest%%:*}
  ald_network_port_encoded=${ald_network_rest#*:}

  if ! ald_decode_snapshot_field "$ald_network_enable_encoded"; then
    logger -t "阿里云盘" "网络启动 enable 字段解码失败"
    return 1
  fi
  ald_network_enable=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_network_host_encoded"; then
    logger -t "阿里云盘" "网络启动 host 字段解码失败"
    return 1
  fi
  ald_network_host=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_network_port_encoded"; then
    logger -t "阿里云盘" "网络启动 port 字段解码失败"
    return 1
  fi
  ald_network_port=$ALD_SNAPSHOT_DECODED

  if [ "$ald_network_enable" != "$enable" ]; then
    logger -t "阿里云盘" "读取网络配置时 enable 已变化，拒绝使用混合启动状态"
    return 1
  fi
  host=$ald_network_host
  port=$ald_network_port
}

ald_load_start_settings_unlocked() {
  # Capture every daemon setting in one NVRAM generation. Compare the
  # snapshot's enable selector with the initial checked read before any
  # workdir mutation or disruption of a running daemon.
  if ald_start_snapshot="$(nvram get_snapshot_checked -- aliyundrive_enable ald_host ald_port ald_refresh_token ald_auth_user ald_auth_password ald_read_buffer_size ald_cache_size ald_cache_ttl ald_root ald_domain_id ald_no_trash ald_read_only)"; then
    :
  else
    logger -t "阿里云盘" "无法原子读取完整启动配置"
    return 1
  fi

  ald_start_snapshot_rest=$ald_start_snapshot
  ald_start_snapshot_field_count=1
  while :; do
    case "$ald_start_snapshot_rest" in
      *:*)
        ald_start_snapshot_field_count=$((ald_start_snapshot_field_count + 1))
        ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
        ;;
      *)
        break
        ;;
    esac
  done
  case "$ald_start_snapshot" in
    :*|*::*|*:)
      logger -t "阿里云盘" "启动配置快照包含空字段"
      return 1
      ;;
  esac
  [ "$ald_start_snapshot_field_count" -eq 13 ] || {
    logger -t "阿里云盘" "启动配置快照必须包含 13 个字段"
    return 1
  }

  ald_start_snapshot_rest=$ald_start_snapshot
  ald_start_enable_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_host_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_port_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_refresh_token_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_auth_user_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_auth_password_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_read_buf_size_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_cache_size_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_cache_ttl_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_root_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_domain_id_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_snapshot_rest=${ald_start_snapshot_rest#*:}
  ald_start_no_trash_encoded=${ald_start_snapshot_rest%%:*}
  ald_start_read_only_encoded=${ald_start_snapshot_rest#*:}

  if ! ald_decode_snapshot_field "$ald_start_enable_encoded"; then
    logger -t "阿里云盘" "启动 enable 字段解码失败"
    return 1
  fi
  ald_start_enable=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_host_encoded"; then
    logger -t "阿里云盘" "启动 host 字段解码失败"
    return 1
  fi
  ald_start_host=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_port_encoded"; then
    logger -t "阿里云盘" "启动 port 字段解码失败"
    return 1
  fi
  ald_start_port=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_refresh_token_encoded"; then
    logger -t "阿里云盘" "启动 refresh-token 字段解码失败"
    return 1
  fi
  ald_start_refresh_token=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_auth_user_encoded"; then
    logger -t "阿里云盘" "启动 auth-user 字段解码失败"
    return 1
  fi
  ald_start_auth_user=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_auth_password_encoded"; then
    logger -t "阿里云盘" "启动 auth-password 字段解码失败"
    return 1
  fi
  ald_start_auth_password=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_read_buf_size_encoded"; then
    logger -t "阿里云盘" "启动 read-buffer 字段解码失败"
    return 1
  fi
  ald_start_read_buf_size=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_cache_size_encoded"; then
    logger -t "阿里云盘" "启动 cache-size 字段解码失败"
    return 1
  fi
  ald_start_cache_size=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_cache_ttl_encoded"; then
    logger -t "阿里云盘" "启动 cache-ttl 字段解码失败"
    return 1
  fi
  ald_start_cache_ttl=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_root_encoded"; then
    logger -t "阿里云盘" "启动 root 字段解码失败"
    return 1
  fi
  ald_start_root=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_domain_id_encoded"; then
    logger -t "阿里云盘" "启动 domain-id 字段解码失败"
    return 1
  fi
  ald_start_domain_id=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_no_trash_encoded"; then
    logger -t "阿里云盘" "启动 no-trash 字段解码失败"
    return 1
  fi
  ald_start_no_trash=$ALD_SNAPSHOT_DECODED
  if ! ald_decode_snapshot_field "$ald_start_read_only_encoded"; then
    logger -t "阿里云盘" "启动 read-only 字段解码失败"
    return 1
  fi
  ald_start_read_only=$ALD_SNAPSHOT_DECODED

  if [ "$ald_start_enable" != "$enable" ]; then
    logger -t "阿里云盘" "预检期间 enable 已变化，拒绝停止或启动服务"
    return 1
  fi

  # Publish globals only after every field has decoded successfully.
  host=$ald_start_host
  port=$ald_start_port
  refresh_token=$ald_start_refresh_token
  auth_user=$ald_start_auth_user
  auth_password=$ald_start_auth_password
  read_buf_size=$ald_start_read_buf_size
  cache_size=$ald_start_cache_size
  cache_ttl=$ald_start_cache_ttl
  root=$ald_start_root
  domain_id=$ald_start_domain_id
  no_trash=$ald_start_no_trash
  read_only=$ald_start_read_only

  # Protect the upstream daemon workdir before it reads or writes persisted tokens.
  ald_secure_workdir || return 1
}

ald_start_loaded_config_unlocked() {
  NAME=aliyundrive-webdav

  # Non-secret NVRAM values stay individually quoted in argv. The bundled
  # v1.2.1 CLI advertises the credential env bindings verified under MIPSel QEMU.
  set -- -I
  if [ "$domain_id" = "99999" ]; then
    set -- "$@" --domain-id "$domain_id"
  else
    case "$no_trash" in
      1|on|true|yes|enabled)
        set -- "$@" --no-trash
        ;;
      *) ;;
    esac

    case "$read_only" in
      1|on|true|yes|enabled)
        set -- "$@" --read-only
        ;;
      *) ;;
    esac
  fi

  (
    umask 077
    exec 9>&-
    RUST_LOG=aliyundrive_webdav=warn \
    REFRESH_TOKEN="$refresh_token" \
    WEBDAV_AUTH_USER="$auth_user" \
    WEBDAV_AUTH_PASSWORD="$auth_password" \
      "$ALD_BIN" "$@" --host "$host" --root "$root" -p "$port" \
      -S "$read_buf_size" --cache-size "$cache_size" \
      --cache-ttl "$cache_ttl" --workdir "$ALD_WORK_DIR" >/dev/null 2>&1 9>&-
  ) &
  if ald_wait_started; then
    return 0
  else
    ald_start_status=$?
    if [ "$ald_start_status" -eq 2 ]; then
      logger -t "阿里云盘" "启动后进程状态未知，保留现场"
    else
      logger -t "阿里云盘" "启动后未能确认服务进程就绪"
      # Only a confirmed live executable is eligible for bounded cleanup.
      # UNKNOWN must never trigger TERM/KILL; an already-exited child is a no-op.
      if ! ald_cleanup_failed_start; then
        logger -t "阿里云盘" "未就绪进程未能安全清理"
      fi
    fi
    return 1
  fi
}

ald_start_with_enable_unlocked() {
  enable=$1
  logger -t "阿里云盘" "正在启动..."
  NAME=aliyundrive-webdav
  case "$enable" in
    1|on|true|yes|enabled)
      ald_load_start_network_settings_unlocked || return 1

      # A live PID is not service readiness: require an HTTP response as well.
      if ald_process_state; then
        if ald_wait_started; then
          logger -t "阿里云盘" "HTTP 服务已就绪，跳过重复启动"
          return 0
        else
          logger -t "阿里云盘" "服务进程存在，但 HTTP 端点未就绪"
          return 1
        fi
      else
        ald_state=$?
      fi
      if [ "$ald_state" -ne 1 ]; then
        logger -t "阿里云盘" "无法确认进程状态，拒绝启动重复实例"
        return 1
      fi

      ald_load_start_settings_unlocked || return 1
      ald_start_loaded_config_unlocked
      ;;
    ''|0|off|false|no|disabled|OFF|FALSE|NO|DISABLED)
      ald_confirm_enable_snapshot_unlocked "$enable" || return 1
      ald_kill_unlocked
      ;;
    *)
      logger -t "阿里云盘" "NVRAM enable selector is invalid; preserving current service"
      return 1
      ;;
  esac
}

ald_start_unlocked() {
  if enable="$(ald_nvram_get aliyundrive_enable)"; then :; else return 1; fi
  ald_start_with_enable_unlocked "$enable"
}

ald_restart_unlocked() {
  # Validate the complete replacement configuration before disrupting a live service.
  if enable="$(ald_nvram_get aliyundrive_enable)"; then :; else return 1; fi
  case "$enable" in
    1|on|true|yes|enabled)
      if ! ald_load_start_settings_unlocked; then
        logger -t "阿里云盘" "重启前配置检查失败，保留现有服务"
        return 1
      fi
      ald_kill_unlocked || return 1
      logger -t "阿里云盘" "正在启动..."
      ald_start_loaded_config_unlocked
      ;;
    ''|0|off|false|no|disabled|OFF|FALSE|NO|DISABLED)
      ald_confirm_enable_snapshot_unlocked "$enable" || return 1
      ald_kill_unlocked
      ;;
    *)
      logger -t "阿里云盘" "NVRAM enable selector is invalid; preserving current service"
      return 1
      ;;
  esac
}

kill_ald() {
  ald_run_locked ald_kill_unlocked
}

start_ald() {
  ald_run_locked ald_start_unlocked
}

stop_ald() {
  kill_ald
}

restart_ald() {
  ald_run_locked ald_restart_unlocked
}

# Firmware rollback needs a process-only query. Lock/setup failures must never
# be confused with confirmed absence.
ald_status_unlocked() {
  NAME=aliyundrive-webdav
  if ald_process_state; then
    return 0
  else
    ald_status_state=$?
  fi
  case "$ald_status_state" in
    1) return 3 ;; # Confirmed ABSENT
    *) return 4 ;; # UNKNOWN
  esac
}

status_ald() {
  if ald_run_locked ald_status_unlocked; then
    ald_status_result=0
  else
    ald_status_result=$?
  fi
  case "$ald_status_result" in
    0|3|4) return "$ald_status_result" ;;
    *) return 4 ;;
  esac
}

case "$1" in
  start)
    start_ald
    ;;
  stop)
    stop_ald
    ;;
  restart)
    restart_ald
    ;;
  status)
    status_ald
    ;;
  *)
    echo "check"
    ;;
esac
