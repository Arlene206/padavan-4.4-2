#!/bin/sh
set -eu

TEST_DIR="$(mktemp -d)"
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
LAUNCHER="$SCRIPT_DIR/../aliyundrive-webdav.sh"
ALD_LOCK_FILE="$TEST_DIR/aliyundrive-webdav.lock"
TEST_RUN_MARKER="$TEST_DIR/daemon.running"
TEST_START_FAIL_FILE="$TEST_DIR/start-fail"
export TEST_RUN_MARKER TEST_START_FAIL_FILE
(umask 077; : > "$ALD_LOCK_FILE")
[ "$(stat -c %a "$ALD_LOCK_FILE")" = 600 ] || {
  echo "FAIL: test lifecycle lock was not provisioned as mode 0600" >&2; exit 1;
}

TEST_RUNNING=0
TEST_ENABLE=1
TEST_NVRAM_FAIL_KEY=
TEST_PIDOF_MODE=normal
TEST_HTTP_MODE=ready
TEST_HTTP_LOG="$TEST_DIR/http.log"
TEST_HTTP_READY_AFTER=1
TEST_EXPECT_HOST="host name *; literal"
TEST_EXPECT_PORT=8080
TEST_DOMAIN_ID=123
TEST_REFRESH_TOKEN="refresh token with spaces *"
TEST_AUTH_USER="user name"
TEST_AUTH_PASSWORD="secret with spaces ; data"
TEST_HOST="host name *; literal"
TEST_ROOT="/folder with spaces"
TEST_READ_BUFFER_SIZE=64
TEST_CACHE_SIZE=1024
TEST_CACHE_TTL=300
TEST_NO_TRASH=1
TEST_READ_ONLY=1
TEST_SNAPSHOT_ENABLE_OVERRIDE=
TEST_SNAPSHOT_FAIL_KEY=
TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=0
TEST_SNAPSHOT_OUTPUT_OVERRIDE=
TEST_SNAPSHOT_LOG="$TEST_DIR/nvram-snapshots.log"
: > "$TEST_HTTP_LOG"
: > "$TEST_SNAPSHOT_LOG"
TEST_SLEEP_FAIL=0
TEST_TERM_BEHAVIOR=stuck
TEST_KILL_BEHAVIOR=exit
TEST_SLEEP_COUNT=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
TEST_ARG_LOG="$TEST_DIR/argv.log"
TEST_ENV_LOG="$TEST_DIR/env.log"
TEST_SIGNAL_LOG="$TEST_DIR/signals.log"
TEST_ALLOW_SECOND_PID=0
TEST_SECOND_EXE_IDENTITY_MODE=impostor
TEST_UNREADABLE_UID_PID=
TEST_PROC_APPEAR_MARKER="$TEST_DIR/proc-appearance-created"
: > "$TEST_SIGNAL_LOG"
export TEST_ARG_LOG TEST_ENV_LOG

logger() { :; }
nvram() {
  if [ "$1" = get_snapshot_checked ]; then
    [ "$2" = "--" ] || return 1
    shift 2
    [ "$#" -gt 0 ] && [ "$#" -le 16 ] || return 1
    printf '%s\n' "$*" >> "$TEST_SNAPSHOT_LOG"
    if [ "$#" -eq 1 ] && [ "$TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED" = 1 ]; then
      printf '%s\n' "$TEST_SNAPSHOT_OUTPUT_OVERRIDE"
      return 0
    fi
    ald_snapshot_output=
    for ald_snapshot_key do
      [ "${TEST_SNAPSHOT_FAIL_KEY-}" != "$ald_snapshot_key" ] || return 1
      [ "${TEST_NVRAM_FAIL_KEY-}" != "$ald_snapshot_key" ] || return 1
      case "$ald_snapshot_key" in
        aliyundrive_enable)
          if [ -n "$TEST_SNAPSHOT_ENABLE_OVERRIDE" ]; then
            ald_snapshot_value=$TEST_SNAPSHOT_ENABLE_OVERRIDE
          else
            ald_snapshot_value=$TEST_ENABLE
          fi
          ;;
        ald_host) ald_snapshot_value=$TEST_HOST ;;
        ald_port) ald_snapshot_value=$TEST_EXPECT_PORT ;;
        ald_refresh_token) ald_snapshot_value=$TEST_REFRESH_TOKEN ;;
        ald_auth_user) ald_snapshot_value=$TEST_AUTH_USER ;;
        ald_auth_password) ald_snapshot_value=$TEST_AUTH_PASSWORD ;;
        ald_read_buffer_size) ald_snapshot_value=$TEST_READ_BUFFER_SIZE ;;
        ald_cache_size) ald_snapshot_value=$TEST_CACHE_SIZE ;;
        ald_cache_ttl) ald_snapshot_value=$TEST_CACHE_TTL ;;
        ald_root) ald_snapshot_value=$TEST_ROOT ;;
        ald_domain_id) ald_snapshot_value=$TEST_DOMAIN_ID ;;
        ald_no_trash) ald_snapshot_value=$TEST_NO_TRASH ;;
        ald_read_only) ald_snapshot_value=$TEST_READ_ONLY ;;
        *) return 1 ;;
      esac
      case "$ald_snapshot_value" in
        "") ald_snapshot_encoded=- ;;
        *)
          ald_snapshot_encoded="$(printf '%s' "$ald_snapshot_value" | base64 | tr -d '\n')" || return 1
          ;;
      esac
      if [ -n "$ald_snapshot_output" ]; then
        ald_snapshot_output="$ald_snapshot_output:$ald_snapshot_encoded"
      else
        ald_snapshot_output=$ald_snapshot_encoded
      fi
    done
    printf '%s\n' "$ald_snapshot_output"
    return 0
  fi

  [ "$1" = get_checked ] || return 1
  [ "${TEST_NVRAM_FAIL_KEY-}" != "$2" ] || return 1
  case "$2" in
    aliyundrive_enable) printf '%s\n' "$TEST_ENABLE" ;;
    *) return 1 ;;
  esac
}
pidof() {
  [ "$1" = "aliyundrive-webdav" ] || return 2
  case "$TEST_PIDOF_MODE" in
    error|unknown-after-term) return 2 ;;
    false-negative) return 1 ;;
    only-zombie) printf '%s\n' '34567'; return 0 ;;
    partial-success) printf '%s\n' '12345'; return 0 ;;
    empty-success) return 0 ;;
    malformed) printf '%s\n' '12345 nope'; return 0 ;;
    inconsistent) printf '%s\n' '12345'; return 1 ;;
  esac
  if [ "$TEST_RUNNING" = 1 ] || [ -e "$TEST_RUN_MARKER" ]; then
    printf '%s\n' '12345'
    return 0
  fi
  return 1
}
test_mark_stopped() {
  TEST_RUNNING=0
  rm -f "$TEST_RUN_MARKER"
}
kill() {
  [ "$#" -eq 2 ] || {
    TEST_UNEXPECTED_SIGNAL_COUNT=$((TEST_UNEXPECTED_SIGNAL_COUNT + 1))
    return 1
  }
  case "$2" in
    12345) ;;
    23456|45678)
      if [ "${TEST_ALLOW_SECOND_PID:-0}" != 1 ]; then
        TEST_UNEXPECTED_SIGNAL_COUNT=$((TEST_UNEXPECTED_SIGNAL_COUNT + 1))
        return 1
      fi
      ;;
    *)
      TEST_UNEXPECTED_SIGNAL_COUNT=$((TEST_UNEXPECTED_SIGNAL_COUNT + 1))
      return 1
      ;;
  esac
  printf '%s\n' "$2" >> "$TEST_SIGNAL_LOG"
  TEST_TARGETED_SIGNAL_COUNT=$((TEST_TARGETED_SIGNAL_COUNT + 1))
  case "$1" in
    -TERM)
      TEST_TERM_COUNT=$((TEST_TERM_COUNT + 1))
      [ "$TEST_TERM_BEHAVIOR" = "immediate" ] && test_mark_stopped
      [ "$TEST_TERM_BEHAVIOR" = "unknown-after-term" ] && TEST_PIDOF_MODE=error
      [ "$TEST_TERM_BEHAVIOR" = "foreign-after-term" ] && TEST_PROCESS_UID_MODE=foreign
      if [ "$TEST_TERM_BEHAVIOR" = "spawn-after-term" ]; then
        mkdir -p "$ALD_PROC_ROOT/45678" || return 1
        printf '%s\n' '45678 (renamed-webdav-worker) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 789' > "$ALD_PROC_ROOT/45678/stat" || return 1
        TEST_ALLOW_SECOND_PID=1
        TEST_TERM_BEHAVIOR=stuck
      fi
      ;;
    -KILL)
      TEST_KILL_COUNT=$((TEST_KILL_COUNT + 1))
      if [ "$TEST_KILL_BEHAVIOR" = "exit" ]; then
        test_mark_stopped
      elif [ "$TEST_KILL_BEHAVIOR" = "exit-after-two" ] &&
           [ "$TEST_KILL_COUNT" -eq 2 ]; then
        rm -rf "$ALD_PROC_ROOT/12345" "$ALD_PROC_ROOT/45678"
        test_mark_stopped
      fi
      ;;
    *)
      TEST_UNEXPECTED_SIGNAL_COUNT=$((TEST_UNEXPECTED_SIGNAL_COUNT + 1))
      return 1
      ;;
  esac
  return 0
}
sleep() {
  TEST_SLEEP_COUNT=$((TEST_SLEEP_COUNT + 1))
  [ "$TEST_SLEEP_FAIL" != 1 ] || return 1
  if [ "$TEST_TERM_BEHAVIOR" = "after-one-poll" ] && [ "$TEST_SLEEP_COUNT" -eq 1 ]; then
    test_mark_stopped
  fi
  # Yield to background daemon mocks so the readiness marker can become visible.
  # Keep asynchronous mock startup observable under a loaded CI runner.
  command sleep 0.1
  return 0
}
nc() {
  [ "$1" = "-w" ] && [ "$2" = "1" ] || return 2
  [ "$3" = "$TEST_EXPECT_HOST" ] && [ "$4" = "$TEST_EXPECT_PORT" ] || return 2
  printf '%s\n' "$3 $4" >> "$TEST_HTTP_LOG"
  test_probe_count=$(wc -l < "$TEST_HTTP_LOG")
  cat >/dev/null
  case "$TEST_HTTP_MODE" in
    unavailable) return 1 ;;
    delayed)
      [ "$test_probe_count" -ge "$TEST_HTTP_READY_AFTER" ] || return 1
      printf '%s\r\n' 'HTTP/1.1 401 Unauthorized'
      ;;
    ready)
      printf '%s\r\n' 'HTTP/1.1 200 OK'
      ;;
    server-error)
      printf '%s\r\n' 'HTTP/1.1 503 Service Unavailable'
      ;;
    *) return 2 ;;
  esac
  return 0
}

set -- check
. "$LAUNCHER"
set --
ALD_BIN="$TEST_DIR/mock-aliyundrive-webdav"
ALD_WORK_DIR="$TEST_DIR/aliyundrive-webdav-workdir"
TEST_UMASK_LOG="$TEST_DIR/umask.log"
TEST_EXE_IDENTITY_MODE=valid
TEST_PROCESS_UID_MODE=owner
TEST_SECOND_PROCESS_UID_MODE=inherit
TEST_PROCESS_UID_READS_FILE="$TEST_DIR/proc-uid-reads"
TEST_PRIMARY_PROCESS_UID_MODE=inherit
TEST_PRIMARY_PROCESS_UID_READS_FILE="$TEST_DIR/proc-primary-uid-reads"
TEST_PRIMARY_EXE_MODE=inherit
TEST_PRIMARY_EXE_READS_FILE="$TEST_DIR/proc-primary-exe-reads"
TEST_PRIMARY_EXE_LINK_MODE=live
TEST_PROC_STAT_MODE=valid
TEST_PROC_STAT_READS_FILE="$TEST_DIR/proc-stat-reads"
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
printf '0\n' > "$TEST_PROCESS_UID_READS_FILE"
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"
printf '0\n' > "$TEST_PRIMARY_EXE_READS_FILE"
TEST_EXPECTED_UID=$(id -u)
TEST_FOREIGN_UID=$((TEST_EXPECTED_UID + 1))
export ALD_WORK_DIR TEST_UMASK_LOG

# Model the kernel's /proc/PID/exe identity without requiring a real daemon.
# All other stat calls still exercise the real filesystem and BusyBox-compatible
# stat format used by the lifecycle lock and private token directory checks.
stat() {
  if [ "$#" -eq 3 ] && [ "$1" = "-c" ] &&
     [ "$2" = "%u" ] &&
     { [ "$3" = "$ALD_PROC_ROOT/12345" ] ||
       [ "$3" = "$ALD_PROC_ROOT/23456" ] ||
       [ "$3" = "$ALD_PROC_ROOT/45678" ]; }; then
    if [ -n "$TEST_UNREADABLE_UID_PID" ] &&
       [ "$3" = "$ALD_PROC_ROOT/$TEST_UNREADABLE_UID_PID" ]; then
      return 1
    fi
    ald_test_process_uid_mode=$TEST_PROCESS_UID_MODE
    if [ "$3" = "$ALD_PROC_ROOT/12345" ] &&
       [ "${TEST_PROC_APPEAR_MODE:-}" = "after-enumeration" ] &&
       [ ! -e "$TEST_PROC_APPEAR_MARKER" ]; then
      # stat runs in command substitution, so persist this one-shot injection
      # with a file rather than a shell variable in the subshell.
      # The callback runs after the first scan's glob has expanded; the new
      # process must be found by the second complete snapshot.
      (umask 077; : > "$TEST_PROC_APPEAR_MARKER") || return 1
      mkdir -p "$ALD_PROC_ROOT/45678" || return 1
      printf '%s\n' '45678 (aliyundrive-webdav) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 789' > "$ALD_PROC_ROOT/45678/stat" || return 1
    fi
    if [ "$3" = "$ALD_PROC_ROOT/12345" ]; then
      case "$TEST_PRIMARY_PROCESS_UID_MODE" in
        inherit) ;;
        foreign-after-second|foreign-after-third|foreign-after-fourth|foreign-after-fifth|foreign-after-sixth)
          test_primary_uid_reads=$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE") || return 1
          case "$test_primary_uid_reads" in
            ''|*[!0-9]*) return 2 ;;
          esac
          test_primary_uid_reads=$((test_primary_uid_reads + 1))
          printf '%s\n' "$test_primary_uid_reads" > "$TEST_PRIMARY_PROCESS_UID_READS_FILE" || return 1
          case "$TEST_PRIMARY_PROCESS_UID_MODE" in
            foreign-after-second) test_primary_uid_limit=2 ;;
            foreign-after-third) test_primary_uid_limit=3 ;;
            foreign-after-fourth) test_primary_uid_limit=4 ;;
            foreign-after-fifth) test_primary_uid_limit=5 ;;
            foreign-after-sixth) test_primary_uid_limit=6 ;;
          esac
          if [ "$test_primary_uid_reads" -le "$test_primary_uid_limit" ]; then
            printf '%s\n' "$TEST_EXPECTED_UID"
          else
            printf '%s\n' "$TEST_FOREIGN_UID"
          fi
          return 0
          ;;
        *) return 2 ;;
      esac
    fi
    if [ "$3" = "$ALD_PROC_ROOT/23456" ]; then
      case "$TEST_SECOND_PROCESS_UID_MODE" in
        inherit) ;;
        foreign-after-first)
          test_uid_reads=$(command cat "$TEST_PROCESS_UID_READS_FILE") || return 1
          case "$test_uid_reads" in
            ''|*[!0-9]*) return 2 ;;
          esac
          test_uid_reads=$((test_uid_reads + 1))
          printf '%s\n' "$test_uid_reads" > "$TEST_PROCESS_UID_READS_FILE" || return 1
          if [ "$test_uid_reads" -eq 1 ]; then
            printf '%s\n' "$TEST_EXPECTED_UID"
          else
            printf '%s\n' "$TEST_FOREIGN_UID"
          fi
          return 0
          ;;
        *) return 2 ;;
      esac
    fi
    case "$ald_test_process_uid_mode" in
      owner) printf '%s\n' "$TEST_EXPECTED_UID"; return 0 ;;
      foreign) printf '%s\n' "$TEST_FOREIGN_UID"; return 0 ;;
      inaccessible) return 1 ;;
      malformed) printf '%s\n' 'not-a-uid'; return 0 ;;
      *) return 2 ;;
    esac
  fi
  if [ "$#" -eq 4 ] && [ "$1" = "-L" ] &&
     [ "$2" = "-c" ] && [ "$3" = "%h" ]; then
    case "$4" in
      "$ALD_PROC_ROOT/12345/exe")
        case "$TEST_PRIMARY_EXE_LINK_MODE" in
          live) printf '%s\n' '1' ;;
          deleted|other-deleted) printf '%s\n' '0' ;;
          *) return 2 ;;
        esac
        return 0
        ;;
      "$ALD_PROC_ROOT/23456/exe")
        printf '%s\n' '1'
        return 0
        ;;
    esac
  fi
  if [ "$#" -eq 4 ] && [ "$1" = "-L" ] &&
     [ "$2" = "-c" ] && [ "$3" = "%d:%i" ]; then
    case "$4" in
      "${ALD_BIN-}")
        printf '%s\n' '8:100'
        return 0
        ;;
      "$ALD_PROC_ROOT/12345/exe")
        case "$TEST_PRIMARY_EXE_MODE" in
          inherit)
            ald_test_exe_identity_mode=$TEST_EXE_IDENTITY_MODE
            ;;
          deleted)
            printf '%s\n' '8:101'
            return 0
            ;;
          impostor-after-first|impostor-after-fourth)
            test_exe_reads=$(command cat "$TEST_PRIMARY_EXE_READS_FILE") || return 1
            case "$test_exe_reads" in
              ''|*[!0-9]*) return 2 ;;
            esac
            test_exe_reads=$((test_exe_reads + 1))
            printf '%s\n' "$test_exe_reads" > "$TEST_PRIMARY_EXE_READS_FILE" || return 1
            if { [ "$TEST_PRIMARY_EXE_MODE" = impostor-after-first ] && [ "$test_exe_reads" -eq 1 ]; } ||
               { [ "$TEST_PRIMARY_EXE_MODE" = impostor-after-fourth ] && [ "$test_exe_reads" -le 4 ]; }; then
              printf '%s\n' '8:100'
            else
              printf '%s\n' '8:101'
            fi
            return 0
            ;;
          *) return 2 ;;
        esac
        ;;
      "$ALD_PROC_ROOT/23456/exe")
        ald_test_exe_identity_mode=$TEST_SECOND_EXE_IDENTITY_MODE
        ;;
      "$ALD_PROC_ROOT/45678/exe")
        printf '%s\n' '8:100'
        return 0
        ;;
      *) return 2 ;;
    esac
    case "$ald_test_exe_identity_mode" in
      valid) printf '%s\n' '8:100'; return 0 ;;
      impostor) printf '%s\n' '8:101'; return 0 ;;
      inaccessible) return 1 ;;
      malformed) printf '%s\n' 'not-an-inode'; return 0 ;;
      *) return 2 ;;
    esac
  fi
  command stat "$@"
}

TEST_READLINK_CALLS_FILE="$TEST_DIR/readlink-calls"
printf '0\n' > "$TEST_READLINK_CALLS_FILE"
readlink() {
  test_readlink_calls=$(command cat "$TEST_READLINK_CALLS_FILE") || return 1
  case "$test_readlink_calls" in ''|*[!0-9]*) return 2 ;; esac
  test_readlink_calls=$((test_readlink_calls + 1))
  printf '%s\n' "$test_readlink_calls" > "$TEST_READLINK_CALLS_FILE" || return 1
  return 127
}

# Persist reads across command substitutions to model a changing PID generation.
cat() {
  if [ "$#" -eq 1 ] && [ "$1" = "$ALD_PROC_ROOT/12345/stat" ]; then
    test_proc_stat_reads=$(command cat "$TEST_PROC_STAT_READS_FILE") || return 1
    case "$test_proc_stat_reads" in
      ''|*[!0123456789]*) return 2 ;;
    esac
    test_proc_stat_reads=$((test_proc_stat_reads + 1))
    printf '%s\n' "$test_proc_stat_reads" > "$TEST_PROC_STAT_READS_FILE" || return 1
    test_proc_state=S
    case "$TEST_PROC_STAT_MODE" in
      valid) test_proc_starttime=123456 ;;
      zero-starttime) test_proc_starttime=0 ;;
      inaccessible) return 1 ;;
      malformed) test_proc_starttime=not-a-number ;;
      changing|zombie-reused-procfs)
        if [ "$test_proc_stat_reads" -eq 1 ]; then
          test_proc_starttime=123456
          [ "$TEST_PROC_STAT_MODE" != zombie-reused-procfs ] || test_proc_state=Z
        else
          test_proc_starttime=123457
        fi
        ;;
      zombie-live-same-starttime)
        test_proc_starttime=123456
        if [ "$test_proc_stat_reads" -le 2 ]; then
          test_proc_state=Z
        fi
        ;;
      reused)
        if [ "$test_proc_stat_reads" -le 2 ]; then
          test_proc_starttime=123456
        else
          test_proc_starttime=123457
        fi
        ;;
      late-reused-procfs)
        if [ "$test_proc_stat_reads" -le 2 ]; then
          test_proc_starttime=123456
        else
          test_proc_starttime=123457
        fi
        ;;
      late-reused-after-scan)
        if [ "$test_proc_stat_reads" -le 3 ]; then
          test_proc_starttime=123456
        else
          test_proc_starttime=123457
        fi
        ;;
      late-reused-pidof)
        if [ "$test_proc_stat_reads" -le 7 ]; then
          test_proc_starttime=123456
        else
          test_proc_starttime=123457
        fi
        ;;
      *) return 2 ;;
    esac
    printf '12345 (aliyundrive-webdav ) worker) %s 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 %s\n' "$test_proc_state" "$test_proc_starttime"
    return 0
  fi
  command cat "$@"
}
ALD_START_WAIT_SECONDS=10

# HTTP 5xx is not readiness; healthy and authentication-required status codes are.
TEST_HTTP_MODE=server-error
: > "$TEST_HTTP_LOG"
if ald_http_ready "$TEST_EXPECT_HOST" "$TEST_EXPECT_PORT"; then
  echo "FAIL: HTTP 503 was accepted as readiness" >&2
  exit 1
fi
TEST_HTTP_MODE=ready
: > "$TEST_HTTP_LOG"
ald_http_ready "$TEST_EXPECT_HOST" "$TEST_EXPECT_PORT" || {
  echo "FAIL: HTTP 200 was not accepted as readiness" >&2; exit 1;
}
TEST_HTTP_MODE=delayed
TEST_HTTP_READY_AFTER=1
: > "$TEST_HTTP_LOG"
ald_http_ready "$TEST_EXPECT_HOST" "$TEST_EXPECT_PORT" || {
  echo "FAIL: authentication-required HTTP 401 was not accepted" >&2; exit 1;
}

# The upstream daemon persists its rotated refresh token using the process
# umask. Harden existing paths before the daemon can read or replace them.
ald_secure_workdir || { echo "FAIL: secure workdir creation failed" >&2; exit 1; }
[ "$(stat -c %a "$ALD_WORK_DIR")" = 700 ] || {
  echo "FAIL: newly created workdir is not mode 0700" >&2; exit 1;
}
chmod 755 "$ALD_WORK_DIR"
printf '%s' "old-token" > "$ALD_WORK_DIR/refresh_token"
chmod 644 "$ALD_WORK_DIR/refresh_token"
ald_secure_workdir || { echo "FAIL: existing workdir hardening failed" >&2; exit 1; }
[ "$(stat -c %a "$ALD_WORK_DIR")" = 700 ] &&
[ "$(stat -c %a "$ALD_WORK_DIR/refresh_token")" = 600 ] || {
  echo "FAIL: existing token path was not reduced to private modes" >&2; exit 1;
}
ln "$ALD_WORK_DIR/refresh_token" "$TEST_DIR/token-hardlink"
if ald_secure_workdir; then
  echo "FAIL: multiply-linked refresh-token file was accepted" >&2; exit 1;
fi
[ "$(stat -c %a "$TEST_DIR/token-hardlink")" = 600 ] || {
  echo "FAIL: hardlink rejection changed the external file mode" >&2; exit 1;
}
rm -f "$TEST_DIR/token-hardlink"

# Reject directory and token symlinks without changing their targets.
rm -rf "$ALD_WORK_DIR" "$TEST_DIR/workdir-target" "$TEST_DIR/token-target"
mkdir "$TEST_DIR/workdir-target"
chmod 755 "$TEST_DIR/workdir-target"
ln -s "$TEST_DIR/workdir-target" "$ALD_WORK_DIR"
if ald_secure_workdir; then
  echo "FAIL: symlink workdir was accepted" >&2; exit 1;
fi
[ "$(stat -c %a "$TEST_DIR/workdir-target")" = 755 ] || {
  echo "FAIL: rejected symlink target was modified" >&2; exit 1;
}
rm -f "$ALD_WORK_DIR"
ald_secure_workdir || { echo "FAIL: secure workdir recreation failed" >&2; exit 1; }
printf '%s' "external-target" > "$TEST_DIR/token-target"
chmod 644 "$TEST_DIR/token-target"
ln -s "$TEST_DIR/token-target" "$ALD_WORK_DIR/refresh_token"
if ald_secure_workdir; then
  echo "FAIL: symlink refresh-token file was accepted" >&2; exit 1;
fi
[ "$(stat -c %a "$TEST_DIR/token-target")" = 644 ] || {
  echo "FAIL: rejected token symlink target was modified" >&2; exit 1;
}
rm -f "$ALD_WORK_DIR/refresh_token"
ald_secure_workdir || { echo "FAIL: workdir recovery after rejected symlink failed" >&2; exit 1; }

# The lifecycle lock is provisioned, private and not replaceable by a local user.
ald_run_locked true || { echo "FAIL: pre-provisioned lifecycle lock was rejected" >&2; exit 1; }
lock_target="$TEST_DIR/lock-target"
printf '%s\n' sentinel > "$lock_target"
ALD_LOCK_FILE="$TEST_DIR/lock-symlink"
ln -s "$lock_target" "$ALD_LOCK_FILE"
if ald_run_locked true; then
  echo "FAIL: a symbolic-link lifecycle lock path was accepted" >&2; exit 1
fi
grep -Fqx sentinel "$lock_target" || {
  echo "FAIL: rejected lifecycle lock symlink changed its target" >&2; exit 1;
}
rm -f "$ALD_LOCK_FILE"

ALD_LOCK_FILE="$TEST_DIR/lock-hardlink"
ln "$TEST_DIR/aliyundrive-webdav.lock" "$ALD_LOCK_FILE"
if ald_run_locked true; then
  echo "FAIL: a multiply-linked lifecycle lock was accepted" >&2; exit 1
fi
rm -f "$ALD_LOCK_FILE"

ALD_LOCK_FILE="$TEST_DIR/lock-insecure-mode"
cp "$TEST_DIR/aliyundrive-webdav.lock" "$ALD_LOCK_FILE"
chmod 644 "$ALD_LOCK_FILE"
if ald_run_locked true; then
  echo "FAIL: a non-private lifecycle lock file was accepted" >&2; exit 1
fi

ALD_LOCK_FILE="$TEST_DIR/missing.lock"
if ald_run_locked true; then
  echo "FAIL: a missing lifecycle lock path was recreated" >&2; exit 1
fi
[ ! -e "$ALD_LOCK_FILE" ] || {
  echo "FAIL: missing lifecycle lock was created implicitly" >&2; exit 1;
}

mkdir "$TEST_DIR/untrusted-lock-dir"
chmod 777 "$TEST_DIR/untrusted-lock-dir"
(umask 077; : > "$TEST_DIR/untrusted-lock-dir/lock")
ALD_LOCK_FILE="$TEST_DIR/untrusted-lock-dir/lock"
if ald_run_locked true; then
  echo "FAIL: an insecure lifecycle lock directory was accepted" >&2; exit 1
fi

ALD_LOCK_FILE="$TEST_DIR/aliyundrive-webdav.lock"
echo "AliyunDrive WebDAV pre-provisioned private lifecycle lock regression: PASS"

# Lifecycle transitions are serialized by one stable lock inode.
exec 8>"$ALD_LOCK_FILE"
flock -n 8
TEST_RUNNING=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
if start_ald; then
  echo "FAIL: lock contention allowed a lifecycle transition" >&2
  exit 1
fi
[ ! -e "$TEST_ARG_LOG" ] && [ "$TEST_TERM_COUNT" -eq 0 ] || {
  echo "FAIL: contended start read credentials or launched the daemon" >&2; exit 1;
}
TEST_RUNNING=1
if kill_ald; then
  echo "FAIL: lock contention allowed a stop transition" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: contended stop signaled the daemon" >&2; exit 1;
}
if status_ald; then
  echo "FAIL: lock contention returned a known service status" >&2
  exit 1
else
  status_result=$?
fi
[ "$status_result" -eq 4 ] || {
  echo "FAIL: contended status did not map to UNKNOWN exit 4" >&2; exit 1;
}
flock -u 8
exec 8>&-

# pidof must distinguish confirmed absence from command errors and malformed output.
for TEST_PIDOF_MODE in error empty-success malformed inconsistent; do
  if ald_process_state; then
    echo "FAIL: pidof mode $TEST_PIDOF_MODE was accepted as a valid process state" >&2
    exit 1
  else
    TEST_STATE_STATUS=$?
  fi
  [ "$TEST_STATE_STATUS" -eq 2 ] || {
    echo "FAIL: pidof mode $TEST_PIDOF_MODE did not return UNKNOWN" >&2; exit 1;
  }
done
# pidof may miss a daemon after its comm/process title is rewritten.
# Reconcile same-UID executable inodes independently of the comm string.
TEST_PROC_ROOT="$TEST_DIR/proc"
mkdir -p "$TEST_PROC_ROOT/2" "$TEST_PROC_ROOT/12345" "$TEST_PROC_ROOT/23456" "$TEST_PROC_ROOT/34567"
printf '%s\n' '2 (kthreadd) S 0 0 0 0 0 2097152 0 0 0 0 0 0 0 0 20 0 1 0 111' > "$TEST_PROC_ROOT/2/stat"
printf '%s\n' '23456 (unrelated) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 654321' > "$TEST_PROC_ROOT/23456/stat"
printf '%s\n' '34567 (zombie) Z 0 0 0 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 222' > "$TEST_PROC_ROOT/34567/stat"
ALD_PROC_ROOT="$TEST_PROC_ROOT"

# Field 22 must be a real process generation, not merely a decimal token.
TEST_PROC_STAT_MODE=zero-starttime
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_read_pid_starttime 12345 > "$TEST_DIR/zero-starttime.out" 2>/dev/null; then
  echo "FAIL: AliyunDrive accepted a zero process start_time generation" >&2
  exit 1
fi
[ ! -s "$TEST_DIR/zero-starttime.out" ] || {
  echo "FAIL: AliyunDrive published a zero process start_time token" >&2; exit 1;
}
echo "AliyunDrive zero process generation fails closed: PASS"
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

TEST_RUNNING=1
TEST_PIDOF_MODE=false-negative
TEST_PROC_STAT_MODE=valid
TEST_PROCESS_UID_MODE=owner
TEST_EXE_IDENTITY_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  :
else
  TEST_STATE_STATUS=$?
  echo "FAIL: procfs executable-inode fallback missed a daemon hidden by pidof (status=$TEST_STATE_STATUS root=$ALD_PROC_ROOT pid_status=$ald_pid_status scan_entries=$ald_proc_scan_entries pid=$ald_proc_pid start=$ald_pid_starttime exe=$ald_proc_actual_exe expected_exe=$ald_proc_expected_exe uid=$ald_proc_actual_uid expected_uid=$ald_proc_expected_uid identities=$ald_proc_exe_identities)" >&2
  exit 1
fi
[ "$ald_process_pids" = "12345:123456" ] &&
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 5 ] &&
[ "$ald_proc_scan_entries" -ge 4 ] || {
  echo "FAIL: pidof false-negative fallback did not retain stable identity while excluding kernel threads/zombies (state=${TEST_STATE_STATUS-} pids='${ald_process_pids-}' reads=$(command cat "$TEST_PROC_STAT_READS_FILE" 2>/dev/null || echo unreadable) scan_entries=${ald_proc_scan_entries-} discovered='${ald_proc_exe_identities-}' verified='${ald_proc_verified_identities-}' expected_uid=${ald_proc_expected_uid-} actual_uid=${ald_proc_actual_uid-} first_start=${ald_proc_first_starttime-} check_start=${ald_proc_check_starttime-})" >&2
  exit 1
}
echo "AliyunDrive procfs kernel-thread/zombie inventory regression: PASS"

# A daemon can publish its procfs directory after the first shell glob has
# expanded but before that scan returns ABSENT. The independent second scan
# must catch it rather than allowing a duplicate start or false successful stop.
TEST_EXE_IDENTITY_MODE=impostor
TEST_SECOND_EXE_IDENTITY_MODE=impostor
rm -f "$TEST_PROC_APPEAR_MARKER"
TEST_PROC_APPEAR_MODE=after-enumeration
TEST_PIDOF_MODE=false-negative
if ald_process_state; then
  :
else
  TEST_STATE_STATUS=$?
  echo "FAIL: second procfs scan missed a daemon published after the first enumeration (status=$TEST_STATE_STATUS)" >&2
  exit 1
fi
[ "$ald_process_pids" = "45678:789" ] || {
  echo "FAIL: double-scan absence confirmation did not publish the newly appeared daemon: $ald_process_pids" >&2
  exit 1
}
echo "AliyunDrive confirmed-absence double procfs scan race regression: PASS"
rm -rf "$TEST_PROC_ROOT/45678"
TEST_PROC_APPEAR_MODE=
rm -f "$TEST_PROC_APPEAR_MARKER"
TEST_EXE_IDENTITY_MODE=valid
TEST_SECOND_EXE_IDENTITY_MODE=impostor
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# Reuse the same numeric PID between its first no-image snapshot and the skip.
# Both pidof and procfs enumeration must return UNKNOWN for the live reuse.
for TEST_PIDOF_MODE in false-negative partial-success; do
  TEST_PROC_STAT_MODE=zombie-reused-procfs
  printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
  if ald_process_state; then
    echo "FAIL: no-image PID reuse was accepted as an absent daemon" >&2
    exit 1
  else
    TEST_STATE_STATUS=$?
  fi
  test_proc_stat_reads=$(command cat "$TEST_PROC_STAT_READS_FILE") || exit 1
  [ "$TEST_STATE_STATUS" -eq 2 ] && [ "$test_proc_stat_reads" -eq 2 ] || {
    echo "FAIL: no-image PID reuse was not rejected after the fresh generation read (mode=$TEST_PIDOF_MODE status=$TEST_STATE_STATUS reads=$test_proc_stat_reads)" >&2
    exit 1
  }
  case "$TEST_PIDOF_MODE" in
    false-negative) echo "AliyunDrive procfs no-image PID-reuse generation recheck regression: PASS" ;;
    partial-success) echo "AliyunDrive pidof no-image PID-reuse generation recheck regression: PASS" ;;
  esac
done

# Reuse the PID after the owner check without changing its tick-granularity
# starttime. The final stat must still prove that the task has no user image.
for TEST_PIDOF_MODE in false-negative partial-success; do
  TEST_PROC_STAT_MODE=zombie-live-same-starttime
  printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
  if ald_process_state; then
    echo "FAIL: same-starttime live PID reuse was skipped as a zombie" >&2
    exit 1
  else
    TEST_STATE_STATUS=$?
  fi
  test_proc_stat_reads=$(command cat "$TEST_PROC_STAT_READS_FILE") || exit 1
  [ "$TEST_STATE_STATUS" -eq 2 ] && [ "$test_proc_stat_reads" -eq 3 ] || {
    echo "FAIL: final no-image snapshot did not reject same-starttime PID reuse (mode=$TEST_PIDOF_MODE status=$TEST_STATE_STATUS reads=$test_proc_stat_reads)" >&2
    exit 1
  }
  case "$TEST_PIDOF_MODE" in
    false-negative) echo "AliyunDrive procfs no-image final-state recheck regression: PASS" ;;
    partial-success) echo "AliyunDrive pidof no-image final-state recheck regression: PASS" ;;
  esac
done
TEST_PROC_STAT_MODE=valid
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

TEST_EXE_IDENTITY_MODE=impostor
TEST_PIDOF_MODE=only-zombie
if ald_process_state; then
  echo "FAIL: pidof zombie-only output was reported as a running daemon" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 1 ] && [ -z "$ald_process_pids" ] || {
  echo "FAIL: pidof zombie-only inventory was not reconciled to confirmed ABSENT" >&2
  exit 1
}
echo "AliyunDrive pidof zombie-only inventory regression: PASS"
TEST_EXE_IDENTITY_MODE=valid
TEST_PIDOF_MODE=false-negative

# A foreign UID observed after the final executable read invalidates procfs-only inventory.
TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-second
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"
if ald_process_state; then
  echo "FAIL: procfs fallback published a PID after its post-executable UID changed" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
test_primary_uid_reads=$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE") || {
  echo "FAIL: cannot read procfs UID race fixture counter" >&2
  exit 1
}
if [ "$TEST_STATE_STATUS" -ne 2 ] || [ "$test_primary_uid_reads" -ne 3 ]; then
  echo "FAIL: procfs post-executable UID change was not rejected as UNKNOWN (status=$TEST_STATE_STATUS uid_reads=$test_primary_uid_reads pid=${ald_proc_pid-} actual_uid=${ald_proc_actual_uid-} last_uid=${ald_proc_last_uid-} scan_entries=${ald_proc_scan_entries-})" >&2
  exit 1
fi
echo "AliyunDrive procfs post-executable UID recheck regression: PASS"
TEST_PRIMARY_PROCESS_UID_MODE=inherit
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"

# PID generation must also be rechecked after the final executable observation.
TEST_PROC_STAT_MODE=late-reused-procfs
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: procfs fallback published a PID after its post-executable generation changed" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 3 ] || {
  echo "FAIL: procfs post-executable PID-generation change was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive procfs post-executable PID-generation recheck regression: PASS"

# A PID can be reused after its own three observations while the scanner is
# still walking later /proc entries. The completed inventory must take a
# fourth, final generation snapshot before returning RUNNING.
TEST_PROC_STAT_MODE=late-reused-after-scan
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: procfs candidate reused during the full scan was published" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 4 ] &&
[ -z "$ald_process_pids" ] || {
  echo "FAIL: post-scan PID-generation drift did not remain UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive procfs full-scan PID-generation revalidation regression: PASS"
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# Validate the earlier PID again after a second same-binary candidate has
# been scanned. A foreign-owner transition after the old per-PID checks must
# invalidate the entire procfs-derived snapshot.
TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-third
TEST_SECOND_EXE_IDENTITY_MODE=valid
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"
if ald_process_state; then
  echo "FAIL: procfs full-scan owner change was published as RUNNING" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
test_primary_uid_reads=$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE") || exit 1
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$test_primary_uid_reads" -eq 4 ] &&
[ "$ald_proc_exe_identities" = "12345:123456 23456:654321" ] &&
[ -z "$ald_process_pids" ] || {
  echo "FAIL: full-scan owner revalidation did not reject the earlier PID after scanning the later candidate" >&2
  exit 1
}
echo "AliyunDrive procfs full-scan UID revalidation regression: PASS"
TEST_PRIMARY_PROCESS_UID_MODE=inherit
TEST_SECOND_EXE_IDENTITY_MODE=impostor
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"

TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# An unlinked executable no longer exposes enough pathname identity to
# prove it is the configured daemon without a readlink applet. Keep it UNKNOWN.
TEST_PRIMARY_EXE_MODE=deleted
TEST_PRIMARY_EXE_LINK_MODE=deleted
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: unlinked configured executable was accepted without pathname identity" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: unlinked executable did not remain UNKNOWN (status=$TEST_STATE_STATUS)" >&2
  exit 1
}
: > "$TEST_SIGNAL_LOG"
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if ald_signal_validated_processes TERM; then
  echo "FAIL: unlinked executable authorized a signal" >&2
  exit 1
fi
[ ! -s "$TEST_SIGNAL_LOG" ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 0 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: unlinked executable caused a signal" >&2
  exit 1
}
echo "AliyunDrive deleted-executable identity fails closed without path resolution: PASS"

# An unrelated unlinked executable is equally ambiguous without a pathname
# readlink result; never report it absent or authorize a signal.
TEST_PRIMARY_EXE_LINK_MODE=other-deleted
if ald_process_state; then
  echo "FAIL: unrelated unlinked executable was accepted as the configured daemon" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: unrelated unlinked executable was not UNKNOWN (status=$TEST_STATE_STATUS)" >&2
  exit 1
}
: > "$TEST_SIGNAL_LOG"
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if ald_signal_validated_processes TERM; then
  echo "FAIL: unrelated unlinked executable authorized a signal" >&2
  exit 1
fi
[ ! -s "$TEST_SIGNAL_LOG" ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 0 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: unrelated unlinked executable received a signal" >&2
  exit 1
}
echo "AliyunDrive unrelated deleted-executable identity fails closed: PASS"

TEST_PRIMARY_EXE_MODE=inherit
TEST_PRIMARY_EXE_LINK_MODE=live
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# execve() does not change /proc/PID/stat starttime. A changed executable
# between the two procfs observations must make this inventory UNKNOWN.
TEST_PRIMARY_EXE_MODE=impostor-after-first
printf '0\n' > "$TEST_PRIMARY_EXE_READS_FILE"
if ald_process_state; then
  echo "FAIL: procfs inventory accepted a PID that execed another binary during validation" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PRIMARY_EXE_READS_FILE")" -eq 2 ] || {
  echo "FAIL: procfs executable change was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive procfs executable-change/PID-reuse regression: PASS"
TEST_PRIMARY_EXE_MODE=inherit
printf '0\n' > "$TEST_PRIMARY_EXE_READS_FILE"

# A successful pidof may still return only a subset of daemon instances.
# A same-binary process whose comm was renamed must still be discovered.
printf '%s\n' '23456 (renamed-worker) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 654321' > "$TEST_PROC_ROOT/23456/stat"
TEST_PIDOF_MODE=partial-success
TEST_SECOND_EXE_IDENTITY_MODE=valid
TEST_ALLOW_SECOND_PID=1
: > "$TEST_SIGNAL_LOG"
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  :
else
  TEST_STATE_STATUS=$?
  echo "FAIL: successful partial pidof inventory was not reconciled (status=$TEST_STATE_STATUS)" >&2
  exit 1
fi
[ "$ald_process_pids" = "12345:123456 23456:654321" ] || {
  echo "FAIL: partial pidof inventory omitted a same-binary process with a renamed comm: $ald_process_pids" >&2
  exit 1
}

# A pidof-visible process with a deleted executable remains UNKNOWN: it
# must not be signalled or silently omitted from an incomplete PID snapshot.
TEST_PRIMARY_EXE_MODE=deleted
TEST_PRIMARY_EXE_LINK_MODE=deleted
TEST_PIDOF_MODE=partial-success
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: pidof accepted an unlinked executable without pathname identity" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: pidof unlinked executable did not remain UNKNOWN (status=$TEST_STATE_STATUS)" >&2
  exit 1
}
echo "AliyunDrive pidof deleted-executable identity fails closed: PASS"
TEST_PRIMARY_EXE_MODE=inherit
TEST_PRIMARY_EXE_LINK_MODE=live
TEST_PIDOF_MODE=partial-success
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# A PID reused by a different owner during procfs inventory must be UNKNOWN.
TEST_PROCESS_UID_MODE=foreign
TEST_SECOND_PROCESS_UID_MODE=foreign-after-first
printf '0\n' > "$TEST_PROCESS_UID_READS_FILE"
TEST_SECOND_EXE_IDENTITY_MODE=valid
TEST_PIDOF_MODE=false-negative
if ald_process_state; then
  echo "FAIL: procfs owner change during PID generation validation was accepted" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] && [ "$(command cat "$TEST_PROCESS_UID_READS_FILE")" -eq 2 ] || {
  echo "FAIL: changed process owner was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive procfs owner-change/PID-reuse regression: PASS"
TEST_PROCESS_UID_MODE=owner
TEST_SECOND_PROCESS_UID_MODE=inherit
printf '0\n' > "$TEST_PROCESS_UID_READS_FILE"
TEST_SECOND_EXE_IDENTITY_MODE=valid
TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-fifth
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"
TEST_PIDOF_MODE=partial-success
TEST_PROC_STAT_MODE=valid
TEST_EXE_IDENTITY_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: pidof inventory accepted a PID whose owner changed during final generation validation" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE")" -eq 6 ] || {
  echo "FAIL: pidof owner change was not rejected after final starttime validation" >&2
  exit 1
}
echo "AliyunDrive pidof owner-change/PID-reuse regression: PASS"
TEST_PRIMARY_PROCESS_UID_MODE=inherit
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"

# The successful-pidof path must reject an owner change after final exe lookup too.
TEST_PRIMARY_PROCESS_UID_MODE=foreign-after-sixth
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"
TEST_PIDOF_MODE=partial-success
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: pidof inventory published a PID after its post-executable UID changed" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PRIMARY_PROCESS_UID_READS_FILE")" -eq 7 ] || {
  echo "FAIL: pidof post-executable UID change was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive pidof post-executable UID recheck regression: PASS"
TEST_PRIMARY_PROCESS_UID_MODE=inherit
printf '0\n' > "$TEST_PRIMARY_PROCESS_UID_READS_FILE"

# In the pidof-visible path, the eighth stat read is after the final exe check.
TEST_PROC_STAT_MODE=late-reused-pidof
TEST_PIDOF_MODE=partial-success
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: pidof inventory published a PID after its post-executable generation changed" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 8 ] || {
  echo "FAIL: pidof post-executable PID-generation change was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive pidof post-executable PID-generation recheck regression: PASS"
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"

# execve() keeps starttime unchanged, so successful-pidof reconciliation must
# recheck the executable after its final starttime and UID observations too.
# The first four observations stay on the target inode; the fifth changes.
TEST_PRIMARY_EXE_MODE=impostor-after-fourth
printf '0\n' > "$TEST_PRIMARY_EXE_READS_FILE"
if ald_process_state; then
  echo "FAIL: pidof inventory published a PID after its executable changed during final validation" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PRIMARY_EXE_READS_FILE")" -eq 5 ] || {
  echo "FAIL: final pidof executable change was not rejected as UNKNOWN" >&2
  exit 1
}
echo "AliyunDrive pidof executable-change/PID-reuse regression: PASS"
TEST_PRIMARY_EXE_MODE=inherit
printf '0\n' > "$TEST_PRIMARY_EXE_READS_FILE"

TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if ! ald_signal_validated_processes TERM; then
  echo "FAIL: reconciled multi-instance inventory could not be signaled safely" >&2
  exit 1
fi
[ "$(command cat "$TEST_SIGNAL_LOG")" = "$(printf '12345\n23456')" ] &&
[ "$TEST_TERM_COUNT" -eq 2 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 2 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: stop did not signal every exact validated daemon instance once" >&2
  exit 1
}
TEST_ALLOW_SECOND_PID=0
printf '%s\n' '23456 (unrelated) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 654321' > "$TEST_PROC_ROOT/23456/stat"
TEST_PIDOF_MODE=false-negative
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
TEST_PROC_STAT_MODE=inaccessible
if ald_process_state; then
  echo "FAIL: unreadable same-UID process stat was accepted as a confirmed absence" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: unreadable same-UID process stat was not reported as UNKNOWN" >&2
  exit 1
}
TEST_PROC_STAT_MODE=valid
TEST_SECOND_EXE_IDENTITY_MODE=impostor
printf '%s\n' '23456 (aliyundrive-web) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 654321' > "$TEST_PROC_ROOT/23456/stat"
TEST_EXE_IDENTITY_MODE=impostor
if ald_process_state; then
  echo "FAIL: same-comm process with a different executable was accepted" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 1 ] || {
  echo "FAIL: a different executable sharing the truncated comm prefix was not treated as ABSENT" >&2
  exit 1
}

# A second numeric procfs entry with unreadable owner metadata makes the
# complete inventory UNKNOWN; a valid pidof hit must not hide that gap.
mkdir -p "$TEST_PROC_ROOT/45678"
printf '%s\n' '45678 (unreadable-owner) S 1 1 1 0 0 0 0 0 0 0 0 0 0 0 20 0 1 0 789' > "$TEST_PROC_ROOT/45678/stat"
TEST_RUNNING=1
TEST_PIDOF_MODE=normal
TEST_PROCESS_UID_MODE=owner
TEST_EXE_IDENTITY_MODE=valid
TEST_UNREADABLE_UID_PID=45678
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if kill_ald; then
  echo "FAIL: procfs scan with unreadable numeric PID owner was treated as complete" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 0 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: incomplete procfs owner metadata caused an unvalidated signal" >&2
  exit 1
}
echo "AliyunDrive procfs incomplete numeric-entry inventory fails closed: PASS"
TEST_UNREADABLE_UID_PID=
rm -rf "$TEST_PROC_ROOT/45678"
TEST_RUNNING=0
TEST_PIDOF_MODE=false-negative
TEST_EXE_IDENTITY_MODE=impostor
ALD_PROC_ROOT=/proc
TEST_PIDOF_MODE=normal
TEST_RUNNING=0
TEST_ENABLE=1
rm -f "$TEST_ARG_LOG"
if start_ald; then
  echo "FAIL: pidof error was accepted as process absence during start" >&2; exit 1
fi
[ ! -e "$TEST_ARG_LOG" ] || {
  echo "FAIL: unknown process inventory allowed a duplicate launch" >&2; exit 1;
}
TEST_RUNNING=1
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_PIDOF_MODE=error
if kill_ald; then
  echo "FAIL: pidof error was accepted as process absence during stop" >&2; exit 1
fi
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: unknown process inventory caused a signal" >&2; exit 1;
}
if ald_wait_started; then
  echo "FAIL: unknown startup inventory was accepted as readiness" >&2; exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: unknown startup inventory did not propagate UNKNOWN" >&2; exit 1;
}
TEST_PIDOF_MODE=normal
TEST_RUNNING=1

# pidof's argv[0]/comm match is not proof that this is the configured daemon.
TEST_EXE_IDENTITY_MODE=impostor
if ald_process_state; then
  echo "FAIL: a same-name process with a different executable was accepted" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: executable mismatch was not reported as UNKNOWN" >&2; exit 1;
}
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if kill_ald; then
  echo "FAIL: stop accepted a same-name process with a different executable" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: executable mismatch caused a signal" >&2; exit 1;
}
rm -f "$TEST_ARG_LOG"
if start_ald; then
  echo "FAIL: start treated a same-name impostor as an existing daemon" >&2
  exit 1
fi
[ ! -e "$TEST_ARG_LOG" ] || {
  echo "FAIL: start launched another daemon while inventory was UNKNOWN" >&2; exit 1;
}

# A same-binary process owned by another account is not our managed service.
# Keep its executable inode valid while testing foreign, unreadable and malformed UID data.
TEST_EXE_IDENTITY_MODE=valid
for TEST_PROCESS_UID_MODE in foreign inaccessible malformed; do
  if ald_process_state; then
    echo "FAIL: same-binary process owned by another UID was accepted ($TEST_PROCESS_UID_MODE)" >&2
    exit 1
  else
    TEST_STATE_STATUS=$?
  fi
  [ "$TEST_STATE_STATUS" -eq 2 ] || {
    echo "FAIL: process UID mode $TEST_PROCESS_UID_MODE was not reported as UNKNOWN" >&2; exit 1;
  }
  TEST_TERM_COUNT=0
  TEST_KILL_COUNT=0
  if kill_ald; then
    echo "FAIL: stop accepted a same-binary process with UID mode $TEST_PROCESS_UID_MODE" >&2
    exit 1
  fi
  [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
    echo "FAIL: foreign UID caused a signal ($TEST_PROCESS_UID_MODE)" >&2; exit 1;
  }
  rm -f "$TEST_ARG_LOG"
  if start_ald; then
    echo "FAIL: start treated process UID mode $TEST_PROCESS_UID_MODE as the managed daemon" >&2
    exit 1
  fi
  [ ! -e "$TEST_ARG_LOG" ] || {
    echo "FAIL: foreign UID process allowed a duplicate daemon launch ($TEST_PROCESS_UID_MODE)" >&2; exit 1;
  }
done
TEST_PROCESS_UID_MODE=owner

TEST_EXE_IDENTITY_MODE=inaccessible
if ald_process_state; then
  echo "FAIL: unreadable /proc/PID/exe was accepted as RUNNING" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: unreadable executable identity did not return UNKNOWN" >&2; exit 1;
}
TEST_EXE_IDENTITY_MODE=malformed
if ald_process_state; then
  echo "FAIL: malformed executable identity was accepted as RUNNING" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] || {
  echo "FAIL: malformed executable identity did not return UNKNOWN" >&2; exit 1;
}

TEST_EXE_IDENTITY_MODE=valid

# Missing, unreadable or malformed generation metadata must remain UNKNOWN.
for TEST_PROC_STAT_MODE in inaccessible malformed; do
  printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
  if ald_process_state; then
    echo "FAIL: /proc/PID/stat mode $TEST_PROC_STAT_MODE was accepted" >&2
    exit 1
  else
    TEST_STATE_STATUS=$?
  fi
  [ "$TEST_STATE_STATUS" -eq 2 ] || {
    echo "FAIL: /proc/PID/stat mode $TEST_PROC_STAT_MODE was not UNKNOWN" >&2
    exit 1
  }
done

# A generation change during one UID/executable scan must also fail closed.
TEST_PROC_STAT_MODE=changing
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
if ald_process_state; then
  echo "FAIL: PID generation changed during identity validation" >&2
  exit 1
else
  TEST_STATE_STATUS=$?
fi
[ "$TEST_STATE_STATUS" -eq 2 ] &&
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 2 ] || {
  echo "FAIL: changing PID generation was not rejected" >&2
  exit 1
}

# Same PID, UID and executable, but a different starttime on the next inventory.
# Use the synthetic proc root so the full scan observes the same PID that pidof reports.
ALD_PROC_ROOT="$TEST_PROC_ROOT"
TEST_PROC_STAT_MODE=reused
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
TEST_RUNNING=1
TEST_PIDOF_MODE=normal
TEST_PROCESS_UID_MODE=owner
TEST_EXE_IDENTITY_MODE=valid
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if ald_signal_validated_processes TERM; then
  echo "FAIL: PID reuse was not rejected after full inventory reconciliation" >&2
  exit 1
fi
[ "$(command cat "$TEST_PROC_STAT_READS_FILE")" -eq 8 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 0 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: PID-reused process received a signal or generation was not rechecked" >&2
  exit 1
}
ALD_PROC_ROOT="$TEST_PROC_ROOT"
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
TEST_RUNNING=0

# Firmware rollback status is independent of NVRAM and uses the stable
# lifecycle lock. 0=RUNNING, 3=confirmed ABSENT, 4=UNKNOWN.
TEST_RUNNING=1
TEST_PIDOF_MODE=normal
TEST_PROCESS_UID_MODE=owner
TEST_EXE_IDENTITY_MODE=valid
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
status_ald || {
  echo "FAIL: status did not report a validated running daemon" >&2; exit 1;
}

TEST_RUNNING=0
TEST_PIDOF_MODE=normal
# The procfs inventory must no longer contain the just-finished test daemon;
# otherwise executable-inode reconciliation correctly overrides pidof absence.
rm -rf "$TEST_PROC_ROOT/12345"
TEST_NVRAM_FAIL_KEY=aliyundrive_enable
if status_ald; then
  echo "FAIL: confirmed-absent status returned RUNNING" >&2; exit 1;
else
  status_result=$?
fi
[ "$status_result" -eq 3 ] || {
  echo "FAIL: status did not map confirmed absence to exit 3" >&2; exit 1;
}
TEST_NVRAM_FAIL_KEY=

TEST_PIDOF_MODE=error
if status_ald; then
  echo "FAIL: UNKNOWN process inventory returned RUNNING" >&2; exit 1;
else
  status_result=$?
fi
[ "$status_result" -eq 4 ] || {
  echo "FAIL: UNKNOWN process inventory did not map to exit 4" >&2; exit 1;
}

TEST_PIDOF_MODE=normal
ALD_LOCK_FILE="$TEST_DIR/missing-status-lock"
if status_ald; then
  echo "FAIL: unavailable lifecycle lock returned a known status" >&2; exit 1;
else
  status_result=$?
fi
[ "$status_result" -eq 4 ] || {
  echo "FAIL: lock-path failure did not map to UNKNOWN exit 4" >&2; exit 1;
}
ALD_LOCK_FILE="$TEST_DIR/aliyundrive-webdav.lock"
TEST_NVRAM_FAIL_KEY=
TEST_RUNNING=0
TEST_PROC_STAT_MODE=valid
printf '0\n' > "$TEST_PROC_STAT_READS_FILE"
echo "AliyunDrive WebDAV status query RUNNING/ABSENT/UNKNOWN and fail-closed flock regression: PASS"

# No-process stop is a no-op and must not signal anything.
TEST_RUNNING=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
kill_ald || { echo "FAIL: no-process stop returned failure" >&2; exit 1; }
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 0 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: no-process stop sent a signal" >&2; exit 1;
}

# If process inventory becomes UNKNOWN after TERM, never escalate to KILL.
TEST_RUNNING=1
TEST_PIDOF_MODE=normal
TEST_TERM_BEHAVIOR=unknown-after-term
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
if kill_ald; then
  echo "FAIL: UNKNOWN after TERM was reported as stopped" >&2; exit 1
fi
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 1 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: UNKNOWN after TERM escalated or signaled an unvalidated PID" >&2; exit 1;
}
TEST_PIDOF_MODE=normal
TEST_TERM_BEHAVIOR=stuck

# A same-name process that becomes foreign-owned after TERM is UNKNOWN;
# the refreshed inventory must prevent escalation to KILL.
TEST_RUNNING=1
TEST_PROCESS_UID_MODE=owner
TEST_TERM_BEHAVIOR=foreign-after-term
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if kill_ald; then
  echo "FAIL: foreign UID after TERM was reported as stopped" >&2; exit 1
fi
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 1 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: foreign UID after TERM received KILL or an unvalidated signal" >&2; exit 1;
}
TEST_PROCESS_UID_MODE=owner
TEST_TERM_BEHAVIOR=stuck

# A failed sleep primitive is UNKNOWN, not proof that the daemon exited.
TEST_RUNNING=1
TEST_SLEEP_FAIL=1
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
if kill_ald; then
  echo "FAIL: sleep failure was reported as a successful stop" >&2; exit 1
fi
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 1 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: sleep failure escalated or signaled an unvalidated PID" >&2; exit 1;
}
TEST_SLEEP_FAIL=0
TEST_RUNNING=0

# A daemon that exits during the TERM grace period must never receive KILL.
TEST_RUNNING=1
TEST_TERM_BEHAVIOR=after-one-poll
TEST_KILL_BEHAVIOR=exit
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
kill_ald || { echo "FAIL: graceful stop returned failure" >&2; exit 1; }
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$TEST_SLEEP_COUNT" -eq 1 ] && [ "$TEST_TARGETED_SIGNAL_COUNT" -eq 1 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: graceful stop did not signal exactly the validated PID once" >&2; exit 1;
}

# A TERM-resistant daemon is freshly inventoried and exact-PID signaled for KILL.
TEST_RUNNING=1
TEST_TERM_BEHAVIOR=stuck
TEST_KILL_BEHAVIOR=exit
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
kill_ald || { echo "FAIL: KILL escalation did not complete" >&2; exit 1; }
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 1 ] &&
[ "$TEST_SLEEP_COUNT" -eq 5 ] && [ "$TEST_RUNNING" -eq 0 ] &&
[ "$TEST_TARGETED_SIGNAL_COUNT" -eq 2 ] && [ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: bounded TERM/KILL sequence did not target only the validated PID" >&2; exit 1;
}

# A same-binary daemon published after TERM must enter the fresh KILL inventory.
TEST_RUNNING=1
TEST_PIDOF_MODE=normal
TEST_PROCESS_UID_MODE=owner
TEST_TERM_BEHAVIOR=spawn-after-term
TEST_KILL_BEHAVIOR=exit-after-two
TEST_ALLOW_SECOND_PID=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
TEST_UNEXPECTED_SIGNAL_COUNT=0
: > "$TEST_SIGNAL_LOG"
rm -rf "$TEST_PROC_ROOT/45678"
if ! kill_ald; then
  echo "FAIL: process appearing after TERM was not included in the fresh KILL inventory" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 2 ] &&
[ "$TEST_SLEEP_COUNT" -eq 5 ] && [ "$TEST_TARGETED_SIGNAL_COUNT" -eq 3 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] &&
[ "$(command cat "$TEST_SIGNAL_LOG")" = "$(printf '12345\n12345\n45678')" ] || {
  echo "FAIL: process appearing after TERM was not included in the fresh KILL inventory" >&2
  exit 1
}
echo "AliyunDrive TERM-to-KILL process appearance reconciliation regression: PASS"
TEST_ALLOW_SECOND_PID=0
TEST_SECOND_EXE_IDENTITY_MODE=impostor
TEST_TERM_BEHAVIOR=stuck
TEST_KILL_BEHAVIOR=exit
TEST_RUNNING=0

# If the daemon survives KILL, stop fails and reports no false success.
TEST_RUNNING=1
TEST_TERM_BEHAVIOR=stuck
TEST_KILL_BEHAVIOR=stuck
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_TARGETED_SIGNAL_COUNT=0
if kill_ald; then
  echo "FAIL: permanently running daemon was reported stopped" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 1 ] &&
[ "$TEST_SLEEP_COUNT" -eq 10 ] && [ "$TEST_TARGETED_SIGNAL_COUNT" -eq 2 ] &&
[ "$TEST_UNEXPECTED_SIGNAL_COUNT" -eq 0 ] || {
  echo "FAIL: stuck-daemon timeout was unbounded or signaled an unvalidated PID" >&2; exit 1;
}

# A duplicate start must be a no-op before it reads credentials or launches.
TEST_RUNNING=1
TEST_ENABLE=1
: > "$TEST_SNAPSHOT_LOG"
rm -f "$TEST_ARG_LOG"
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
start_ald || { echo "FAIL: duplicate start returned failure" >&2; exit 1; }
[ ! -e "$TEST_ARG_LOG" ] && [ "$TEST_TERM_COUNT" -eq 0 ] &&
[ "$TEST_KILL_COUNT" -eq 0 ] &&
[ "$(command cat "$TEST_SNAPSHOT_LOG")" = "aliyundrive_enable ald_host ald_port" ] || {
  echo "FAIL: duplicate start launched or stopped an existing daemon, or read credentials" >&2; exit 1;
}

# A disabled start request must use the same checked stop path.
TEST_RUNNING=1
TEST_ENABLE=0
TEST_TERM_BEHAVIOR=after-one-poll
TEST_KILL_BEHAVIOR=exit
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
start_ald || { echo "FAIL: disabled start did not stop the daemon" >&2; exit 1; }
[ "$TEST_RUNNING" -eq 0 ] && [ "$TEST_TERM_COUNT" -eq 1 ] &&
 [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: disabled start did not complete graceful stop" >&2; exit 1;
}

# Every supported disabled spelling retains the historical stop behavior.
for TEST_ENABLE in '' off false no disabled OFF FALSE NO DISABLED; do
  TEST_RUNNING=1
  TEST_TERM_BEHAVIOR=after-one-poll
  TEST_TERM_COUNT=0
  TEST_KILL_COUNT=0
  TEST_SLEEP_COUNT=0
  start_ald || {
    echo "FAIL: explicit disabled selector '$TEST_ENABLE' did not stop the daemon" >&2
    exit 1
  }
  [ "$TEST_RUNNING" -eq 0 ] && [ "$TEST_TERM_COUNT" -eq 1 ] &&
  [ "$TEST_KILL_COUNT" -eq 0 ] || {
    echo "FAIL: explicit disabled selector '$TEST_ENABLE' did not use graceful stop" >&2
    exit 1;
  }
done

# A malformed enable selector is not an explicit disable: preserve the daemon.
TEST_RUNNING=1
TEST_ENABLE=unexpected
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
rm -f "$TEST_ARG_LOG"
if start_ald; then
  echo "FAIL: malformed enable selector was accepted" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] &&
[ "$TEST_KILL_COUNT" -eq 0 ] && [ ! -e "$TEST_ARG_LOG" ] || {
  echo "FAIL: malformed enable selector stopped or relaunched the healthy daemon" >&2
  exit 1;
}
# A stale disabled read must not stop a service after NVRAM re-enables it.
TEST_RUNNING=1
TEST_ENABLE=0
TEST_SNAPSHOT_ENABLE_OVERRIDE=1
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if start_ald; then
  echo "FAIL: start accepted a stale disabled selector after re-enablement" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: changed disabled-start selector stopped the existing service" >&2
  exit 1
}
TEST_RUNNING=1
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if restart_ald; then
  echo "FAIL: restart accepted a stale disabled selector after re-enablement" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: changed disabled-restart selector stopped the existing service" >&2
  exit 1
}
TEST_SNAPSHOT_ENABLE_OVERRIDE=

# An unreadable disabled-selector snapshot is UNKNOWN, never permission to stop.
TEST_RUNNING=1
TEST_ENABLE=0
TEST_SNAPSHOT_FAIL_KEY=aliyundrive_enable
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if start_ald; then
  echo "FAIL: start accepted an unreadable disabled-selector snapshot" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: unreadable disabled-start selector stopped the existing service" >&2
  exit 1
}
TEST_RUNNING=1
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if restart_ald; then
  echo "FAIL: restart accepted an unreadable disabled-selector snapshot" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: unreadable disabled-restart selector stopped the existing service" >&2
  exit 1
}
TEST_SNAPSHOT_FAIL_KEY=

# Empty, malformed base64 and multi-field replies are not valid one-key snapshots.
TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=1
TEST_TERM_BEHAVIOR=after-one-poll
TEST_KILL_BEHAVIOR=exit
for TEST_SNAPSHOT_OUTPUT_OVERRIDE in not-base64 'YQ==:Yg==' ''; do
  TEST_RUNNING=1
  TEST_ENABLE=0
  TEST_TERM_COUNT=0
  TEST_KILL_COUNT=0
  if start_ald; then
    echo "FAIL: malformed disabled-selector snapshot was accepted by start ($TEST_SNAPSHOT_OUTPUT_OVERRIDE)" >&2
    exit 1
  fi
  [ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
    echo "FAIL: malformed disabled-selector snapshot stopped the service during start ($TEST_SNAPSHOT_OUTPUT_OVERRIDE)" >&2
    exit 1
  }

  TEST_RUNNING=1
  TEST_TERM_COUNT=0
  TEST_KILL_COUNT=0
  if restart_ald; then
    echo "FAIL: malformed disabled-selector snapshot was accepted by restart ($TEST_SNAPSHOT_OUTPUT_OVERRIDE)" >&2
    exit 1
  fi
  [ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
    echo "FAIL: malformed disabled-selector snapshot stopped the service during restart ($TEST_SNAPSHOT_OUTPUT_OVERRIDE)" >&2
    exit 1
  }
done
TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=0
TEST_SNAPSHOT_OUTPUT_OVERRIDE=
TEST_ENABLE=1

TEST_ENABLE=1

# A concurrent enable change between the initial getter and the coherent
# snapshot must preserve the existing daemon for both start and restart.
TEST_RUNNING=1
TEST_SNAPSHOT_ENABLE_OVERRIDE=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if start_ald; then
  echo "FAIL: start accepted an enable value changed after its checked read" >&2
  exit 1
fi
if restart_ald; then
  echo "FAIL: restart accepted an enable value changed after its checked read" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] &&
[ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: snapshot enable mismatch stopped the existing daemon" >&2; exit 1;
}
TEST_SNAPSHOT_ENABLE_OVERRIDE=

# A failed checked-get is not an absent/disabled key; never stop a live daemon.
TEST_RUNNING=1
TEST_ENABLE=1
TEST_NVRAM_FAIL_KEY=aliyundrive_enable
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if start_ald; then
  echo "FAIL: NVRAM enable read failure allowed a lifecycle transition" >&2
  exit 1
fi
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: NVRAM enable read failure stopped the existing daemon" >&2; exit 1;
}

# Restart must use the same checked selector before its first stop operation.
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
if restart_ald; then
  echo "FAIL: restart accepted an unreadable enable selector" >&2
  exit 1
fi
[ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: restart stopped the existing daemon before validating its enable selector" >&2; exit 1;
}

# Restart must preflight every replacement setting before stopping the healthy daemon.
TEST_RUNNING=1
TEST_ENABLE=1
# The preceding secure-workdir regression intentionally left private modes;
# this failure-path fixture starts from permissive modes to detect mutation.
chmod 755 "$ALD_WORK_DIR"
printf '%s' "old-token" > "$ALD_WORK_DIR/refresh_token"
chmod 644 "$ALD_WORK_DIR/refresh_token"
for TEST_NVRAM_FAIL_KEY in ald_host ald_port ald_refresh_token ald_auth_user \
  ald_auth_password ald_read_buffer_size ald_cache_size ald_cache_ttl \
  ald_root ald_domain_id ald_no_trash ald_read_only; do
  TEST_TERM_COUNT=0
  TEST_KILL_COUNT=0
  TEST_SLEEP_COUNT=0
  rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
  if restart_ald; then
    echo "FAIL: restart accepted unreadable setting $TEST_NVRAM_FAIL_KEY" >&2
    exit 1
  fi
  [ "$TEST_RUNNING" -eq 1 ] && [ "$TEST_TERM_COUNT" -eq 0 ] && \
  [ "$TEST_KILL_COUNT" -eq 0 ] && [ ! -e "$TEST_ARG_LOG" ] && \
  [ ! -e "$TEST_RUN_MARKER" ] && \
  [ "$(stat -c %a "$ALD_WORK_DIR")" = 755 ] && \
  [ "$(stat -c %a "$ALD_WORK_DIR/refresh_token")" = 644 ] || {
    echo "FAIL: restart stopped the healthy daemon or mutated its workdir after $TEST_NVRAM_FAIL_KEY read failure" >&2
    exit 1
  }
done
TEST_NVRAM_FAIL_KEY=

# Fail every enabled-start setting before workdir permissions or process launch change.
TEST_RUNNING=0
chmod 755 "$ALD_WORK_DIR"
printf '%s' "old-token" > "$ALD_WORK_DIR/refresh_token"
chmod 644 "$ALD_WORK_DIR/refresh_token"
for TEST_NVRAM_FAIL_KEY in ald_host ald_port ald_refresh_token ald_auth_user \
  ald_auth_password ald_read_buffer_size ald_cache_size ald_cache_ttl \
  ald_root ald_domain_id ald_no_trash ald_read_only; do
  rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
  TEST_SLEEP_COUNT=0
  if start_ald; then
    echo "FAIL: NVRAM read failure for $TEST_NVRAM_FAIL_KEY allowed startup" >&2
    exit 1
  fi
  [ ! -e "$TEST_ARG_LOG" ] && [ ! -e "$TEST_RUN_MARKER" ] &&
  [ "$TEST_SLEEP_COUNT" -eq 0 ] &&
  [ "$(stat -c %a "$ALD_WORK_DIR")" = 755 ] &&
  [ "$(stat -c %a "$ALD_WORK_DIR/refresh_token")" = 644 ] || {
    echo "FAIL: NVRAM read failure allowed launch/workdir mutation" >&2; exit 1;
  }
done
TEST_NVRAM_FAIL_KEY=
chmod 700 "$ALD_WORK_DIR"
chmod 600 "$ALD_WORK_DIR/refresh_token"
cat > "$ALD_BIN" <<'MOCK'
#!/bin/sh
: > "$TEST_ARG_LOG"
for arg do
  printf '%s\n' "$arg" >> "$TEST_ARG_LOG"
done
{
  printf '%s\n' "${REFRESH_TOKEN-}"
  printf '%s\n' "${WEBDAV_AUTH_USER-}"
  printf '%s\n' "${WEBDAV_AUTH_PASSWORD-}"
  printf '%s\n' "${RUST_LOG-}"
} > "$TEST_ENV_LOG"
umask > "$TEST_UMASK_LOG"
: > "$ALD_WORK_DIR/umask-probe"
if [ ! -e "$TEST_START_FAIL_FILE" ]; then
  : > "$TEST_RUN_MARKER"
fi
MOCK
chmod 700 "$ALD_BIN"

# A live process without an HTTP listener must not satisfy readiness.
# Model a pre-existing PID directly; the no-listener contract is independent
# of the separate background-launch mock and its marker-file scheduling.
# The preceding disabled-stop test set this mock to stop after one poll.
TEST_TERM_BEHAVIOR=stuck
TEST_RUNNING=1
TEST_ENABLE=1
TEST_HTTP_MODE=unavailable
: > "$TEST_HTTP_LOG"
TEST_SLEEP_COUNT=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER" "$TEST_START_FAIL_FILE"
if start_ald; then
  echo "FAIL: process presence without an HTTP listener was reported ready" >&2
  exit 1
fi
test_http_probe_lines=$(wc -l < "$TEST_HTTP_LOG")
if [ "$test_http_probe_lines" -ne 11 ] ||
   [ "$TEST_SLEEP_COUNT" -ne "$ALD_START_WAIT_SECONDS" ] ||
   [ -e "$TEST_ARG_LOG" ] ||
   [ "$TEST_TERM_COUNT" -ne 0 ] || [ "$TEST_KILL_COUNT" -ne 0 ]; then
  echo "FAIL: HTTP timeout probes=$test_http_probe_lines sleeps=$TEST_SLEEP_COUNT expected_sleeps=$ALD_START_WAIT_SECONDS argv=$([ -e "$TEST_ARG_LOG" ] && echo present || echo absent) term=$TEST_TERM_COUNT kill=$TEST_KILL_COUNT" >&2
  exit 1
fi

# A running process whose listener appears after three probes is accepted.
TEST_TERM_BEHAVIOR=stuck
TEST_RUNNING=1
TEST_HTTP_MODE=delayed
TEST_HTTP_READY_AFTER=3
: > "$TEST_HTTP_LOG"
TEST_SLEEP_COUNT=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
start_ald || { echo "FAIL: delayed HTTP readiness did not recover" >&2; exit 1; }
[ "$(wc -l < "$TEST_HTTP_LOG")" -eq 3 ] &&
[ ! -e "$TEST_ARG_LOG" ] &&
[ "$TEST_TERM_COUNT" -eq 0 ] && [ "$TEST_KILL_COUNT" -eq 0 ] || {
  echo "FAIL: delayed HTTP readiness did not recover without a duplicate launch" >&2
  exit 1
}

# Duplicate-start preflight must not treat an unhealthy existing process as ready.
TEST_RUNNING=1
TEST_HTTP_MODE=unavailable
: > "$TEST_HTTP_LOG"
TEST_SLEEP_COUNT=0
rm -f "$TEST_ARG_LOG"
if start_ald; then
  echo "FAIL: unhealthy existing HTTP service was accepted as ready" >&2
  exit 1
fi
[ ! -e "$TEST_ARG_LOG" ] && [ "$(wc -l < "$TEST_HTTP_LOG")" -eq 11 ] || {
  echo "FAIL: unhealthy duplicate start launched a second daemon or did not wait" >&2
  exit 1
}
TEST_RUNNING=0
TEST_HTTP_MODE=ready
TEST_HTTP_READY_AFTER=1
: > "$TEST_HTTP_LOG"

# A launched daemon must become observable before start reports success.
TEST_RUNNING=0
TEST_ENABLE=1
TEST_TERM_BEHAVIOR=stuck
: > "$TEST_START_FAIL_FILE"
rm -f "$TEST_RUN_MARKER" "$TEST_ARG_LOG"
TEST_SLEEP_COUNT=0
if start_ald; then
  echo "FAIL: startup timeout was reported successful" >&2
  exit 1
fi
[ -f "$TEST_ARG_LOG" ] && [ "$TEST_SLEEP_COUNT" -eq "$ALD_START_WAIT_SECONDS" ] && [ ! -e "$TEST_RUN_MARKER" ] || {
  echo "FAIL: startup readiness wait was not bounded or did not time out" >&2; exit 1;
}
rm -f "$TEST_START_FAIL_FILE"

# A newly launched daemon that stays alive but never serves HTTP must be cleaned up.
# An existing unhealthy daemon is covered separately and is intentionally left untouched.
TEST_RUNNING=0
TEST_ENABLE=1
TEST_PIDOF_MODE=normal
TEST_EXE_IDENTITY_MODE=valid
TEST_TERM_BEHAVIOR=immediate
TEST_HTTP_MODE=server-error
TEST_SLEEP_COUNT=0
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
: > "$TEST_HTTP_LOG"
rm -f "$TEST_START_FAIL_FILE" "$TEST_RUN_MARKER" "$TEST_ARG_LOG"
if start_ald; then
  echo "FAIL: known unready launched daemon was reported successful" >&2
  exit 1
fi
test_http_probe_count=$(wc -l < "$TEST_HTTP_LOG")
if [ ! -f "$TEST_ARG_LOG" ] ||
   [ "$test_http_probe_count" -lt 1 ] ||
   [ "$test_http_probe_count" -gt $((ALD_START_WAIT_SECONDS + 1)) ] ||
   [ "$TEST_SLEEP_COUNT" -ne "$ALD_START_WAIT_SECONDS" ] ||
   [ "$TEST_TERM_COUNT" -ne 1 ] ||
   [ "$TEST_KILL_COUNT" -ne 0 ] ||
   [ -e "$TEST_RUN_MARKER" ]; then
  echo "FAIL: unready launched daemon cleanup probes=$test_http_probe_count sleeps=$TEST_SLEEP_COUNT term=$TEST_TERM_COUNT kill=$TEST_KILL_COUNT marker=$([ -e "$TEST_RUN_MARKER" ] && echo present || echo absent) argv=$([ -f "$TEST_ARG_LOG" ] && echo present || echo absent)" >&2
  exit 1
fi
TEST_RUNNING=0
TEST_TERM_BEHAVIOR=stuck
TEST_HTTP_MODE=ready
: > "$TEST_HTTP_LOG"

# Credentials must travel only in the environment; other NVRAM values remain exact argv items.
rm -f "$TEST_RUN_MARKER"
TEST_RUNNING=0
TEST_ENABLE=1
TEST_HTTP_MODE=ready
: > "$TEST_HTTP_LOG"
rm -f "$TEST_START_FAIL_FILE" "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
: > "$TEST_SNAPSHOT_LOG"
start_ald || { echo "FAIL: enabled start failed" >&2; exit 1; }
TEST_LAUNCH_PID=$!
cat > "$TEST_DIR/expected-start-snapshots" <<'EXPECTED_SNAPSHOTS'
aliyundrive_enable ald_host ald_port
aliyundrive_enable ald_host ald_port ald_refresh_token ald_auth_user ald_auth_password ald_read_buffer_size ald_cache_size ald_cache_ttl ald_root ald_domain_id ald_no_trash ald_read_only
EXPECTED_SNAPSHOTS
cmp -s "$TEST_DIR/expected-start-snapshots" "$TEST_SNAPSHOT_LOG" || {
  echo "FAIL: launch did not read listener and complete configuration snapshots in order" >&2
  diff -u "$TEST_DIR/expected-start-snapshots" "$TEST_SNAPSHOT_LOG" >&2 || :
  exit 1
}
wait "$TEST_LAUNCH_PID"
cat > "$TEST_DIR/expected-argv" <<EXPECTED
-I
--no-trash
--read-only
--host
host name *; literal
--root
/folder with spaces
-p
8080
-S
64
--cache-size
1024
--cache-ttl
300
--workdir
$ALD_WORK_DIR
EXPECTED
cmp -s "$TEST_DIR/expected-argv" "$TEST_ARG_LOG" || {
  echo "FAIL: non-secret NVRAM values were split, globbed or reordered in daemon argv" >&2
  diff -u "$TEST_DIR/expected-argv" "$TEST_ARG_LOG" >&2 || :
  exit 1
}
cat > "$TEST_DIR/expected-env" <<'EXPECTED_ENV'
refresh token with spaces *
user name
secret with spaces ; data
aliyundrive_webdav=warn
EXPECTED_ENV
cmp -s "$TEST_DIR/expected-env" "$TEST_ENV_LOG" || {
  echo "FAIL: credentials and log filter were not passed as exact environment values" >&2
  diff -u "$TEST_DIR/expected-env" "$TEST_ENV_LOG" >&2 || :
  exit 1
}
[ "$(cat "$TEST_UMASK_LOG")" = "0077" ] &&
[ "$(stat -c %a "$ALD_WORK_DIR/umask-probe")" = 600 ] || {
  echo "FAIL: daemon did not inherit the private workdir umask" >&2; exit 1;
}
[ "$(stat -c %a "$ALD_WORK_DIR")" = 700 ] || {
  echo "FAIL: daemon workdir permissions are not private" >&2; exit 1;
}
! grep -Fq "refresh token with spaces" "$TEST_ARG_LOG" &&
! grep -Fq "user name" "$TEST_ARG_LOG" &&
! grep -Fq "secret with spaces" "$TEST_ARG_LOG" || {
  echo "FAIL: a credential value leaked into daemon argv" >&2
  exit 1
}

# The special domain profile must not inherit normal-mode optional flags.
TEST_ENABLE=1
TEST_REFRESH_TOKEN=token
TEST_AUTH_USER=user
TEST_AUTH_PASSWORD=pass
TEST_READ_BUFFER_SIZE=64
TEST_CACHE_SIZE=1024
TEST_CACHE_TTL=300
TEST_HOST=127.0.0.1
TEST_EXPECT_HOST=127.0.0.1
TEST_ROOT=/
TEST_DOMAIN_ID=99999
TEST_NO_TRASH=1
TEST_READ_ONLY=1
TEST_RUNNING=0
TEST_EXPECT_HOST=127.0.0.1
TEST_EXPECT_PORT=8080
TEST_HTTP_MODE=ready
: > "$TEST_HTTP_LOG"
rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
start_ald || { echo "FAIL: special-domain start failed" >&2; exit 1; }
TEST_LAUNCH_PID=$!
wait "$TEST_LAUNCH_PID"
cat > "$TEST_DIR/expected-special-env" <<'SPECIAL_ENV'
token
user
pass
aliyundrive_webdav=warn
SPECIAL_ENV
grep -Fqx -- '--domain-id' "$TEST_ARG_LOG" &&
grep -Fqx -- '99999' "$TEST_ARG_LOG" &&
! grep -Fqx -- '--no-trash' "$TEST_ARG_LOG" &&
! grep -Fqx -- '--read-only' "$TEST_ARG_LOG" &&
cmp -s "$TEST_DIR/expected-special-env" "$TEST_ENV_LOG" &&
! grep -Fqx -- 'token' "$TEST_ARG_LOG" &&
! grep -Fqx -- 'user' "$TEST_ARG_LOG" &&
! grep -Fqx -- 'pass' "$TEST_ARG_LOG" || {
  echo "FAIL: special-domain options differ from the existing policy" >&2; exit 1;
}

# Restart must stop and relaunch under one script-owned lock.
TEST_ENABLE=1
TEST_NVRAM_FAIL_KEY=
TEST_RUNNING=1
TEST_TERM_BEHAVIOR=after-one-poll
TEST_KILL_BEHAVIOR=exit
TEST_TERM_COUNT=0
TEST_KILL_COUNT=0
TEST_SLEEP_COUNT=0
TEST_HTTP_MODE=ready
: > "$TEST_HTTP_LOG"
rm -f "$TEST_ARG_LOG" "$TEST_RUN_MARKER"
: > "$TEST_SNAPSHOT_LOG"
restart_ald || { echo "FAIL: enabled restart did not complete a stop/start transaction" >&2; exit 1; }
[ "$(command cat "$TEST_SNAPSHOT_LOG")" = "aliyundrive_enable ald_host ald_port ald_refresh_token ald_auth_user ald_auth_password ald_read_buffer_size ald_cache_size ald_cache_ttl ald_root ald_domain_id ald_no_trash ald_read_only" ] &&
[ "$TEST_TERM_COUNT" -eq 1 ] && [ "$TEST_KILL_COUNT" -eq 0 ] &&
[ -f "$TEST_ARG_LOG" ] && [ -e "$TEST_RUN_MARKER" ] || {
  echo "FAIL: enabled restart did not stop once and launch the replacement daemon" >&2; exit 1;
}
echo "AliyunDrive WebDAV private token workdir and umask regression: PASS"
echo "AliyunDrive WebDAV bounded stop and validated-PID signaling regression: PASS"
echo "AliyunDrive WebDAV duplicate-start guard and argv integrity regression: PASS"
echo "AliyunDrive WebDAV serialized lifecycle lock, restart preflight and startup readiness regression: PASS"

[ "$(command cat "$TEST_READLINK_CALLS_FILE")" -eq 0 ] || {
  echo "FAIL: lifecycle process identity invoked the unavailable readlink applet" >&2
  exit 1
}
echo "AliyunDrive lifecycle process identity is readlink-independent: PASS"
