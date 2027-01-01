#!/bin/sh
set -eu

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../../../.." && pwd)
TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/optware-daemon-controller.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

HELPER_SOURCE="$ROOT_DIR/trunk/user/scripts/files/sbin/optware_lifecycle_lock.sh"
TEST_HELPER_PATH="$TMP_DIR/optware_lifecycle_lock.sh"
TEST_LOCK_FILE="$TMP_DIR/optware-lifecycle.lock"
: > "$TEST_LOCK_FILE"
/bin/chmod 600 "$TEST_LOCK_FILE"

# Instrument only the leave function in a temporary copy. The actual locking,
# inherited-fd checks, and fd-0 handoff remain the production implementation.
awk '
  $0 == "optware_lifecycle_lock_leave_daemon_service()" {
    print
    if (getline <= 0) exit 2
    print
    print "\t[ -z \"${OPTWARE_TEST_LEAVE_MARKER:-}\" ] || printf \"leave\\n\" >> \"$OPTWARE_TEST_LEAVE_MARKER\""
    next
  }
  { print }
' "$HELPER_SOURCE" > "$TEST_HELPER_PATH"
/bin/chmod 755 "$TEST_HELPER_PATH"

fail()
{
  echo "optware daemon controller lock regression: $*" >&2
  exit 1
}

render_controller()
{
  controller_name=$1
  controller_source=$2
  controller_runner="$TMP_DIR/$controller_name.runner"
  dispatch="$TMP_DIR/$controller_name.dispatch"

  # Keep the real final dispatcher and lock API, but replace daemon actions
  # with deterministic functions so busy/stop-failure paths are observable.
  {
    cat <<'PRELUDE'
#!/bin/sh
func_start()
{
  printf '%s\n' start >> "$TEST_CALLS"
  [ -e "/proc/self/fd/0" ] || return 90
  [ ! -e "/proc/self/fd/9" ] || return 91
  return "${TEST_ACTION_STATUS:-0}"
}
func_stop()
{
  printf '%s\n' stop >> "$TEST_CALLS"
  [ -e "/proc/self/fd/0" ] || return 90
  [ ! -e "/proc/self/fd/9" ] || return 91
  return "${TEST_ACTION_STATUS:-0}"
}
func_reload()
{
  printf '%s\n' reload >> "$TEST_CALLS"
  [ -e "/proc/self/fd/0" ] || return 90
  [ ! -e "/proc/self/fd/9" ] || return 91
  return "${TEST_ACTION_STATUS:-0}"
}
func_restart()
{
  func_stop || return $?
  func_start
}

aria_status()
{
  printf '%s\n' status >> "$TEST_CALLS"
  [ -e "/proc/self/fd/0" ] || return 90
  [ ! -e "/proc/self/fd/9" ] || return 91
  return "${TEST_ACTION_STATUS:-0}"
}
func_status()
{
  printf '%s\n' status >> "$TEST_CALLS"
  [ -e "/proc/self/fd/0" ] || return 90
  [ ! -e "/proc/self/fd/9" ] || return 91
  return "${TEST_ACTION_STATUS:-0}"
}
PRELUDE
    awk '
      index($0, "case \"${1:-}\" in") {
        found = 1
        seen++
      }
      found { print }
      END { if (seen != 1) exit 2 }
    ' "$controller_source" > "$dispatch" || fail "$controller_name dispatcher not found exactly once"
    sed \
      -e "s|/sbin/optware_lifecycle_lock[.]sh|$TEST_HELPER_PATH|g" \
      -e 's|^aria_lifecycle_lock_file=/tmp/optware-lifecycle.lock$|aria_lifecycle_lock_file="$TEST_LOCK_FILE"|' \
      -e 's|^transmission_lifecycle_lock_file=/tmp/optware-lifecycle.lock$|transmission_lifecycle_lock_file="$TEST_LOCK_FILE"|' \
      "$dispatch"
  } > "$controller_runner"
  /bin/chmod 755 "$controller_runner"
  echo "$controller_runner"
}

run_controller()
{
  runner=$1
  action=$2
  action_status=$3
  calls=$4
  leave_marker=$5
  TEST_HELPER_PATH="$TEST_HELPER_PATH" \
  TEST_LOCK_FILE="$TEST_LOCK_FILE" \
  TEST_ACTION_STATUS="$action_status" \
  TEST_CALLS="$calls" \
  OPTWARE_TEST_LEAVE_MARKER="$leave_marker" \
    "$runner" "$action"
}

assert_lock_available()
{
  (
    . "$TEST_HELPER_PATH"
    optware_lifecycle_lock_try_acquire "$TEST_LOCK_FILE" || exit 1
    optware_lifecycle_lock_release
  ) || fail "controller retained the shared lock after returning"
}

for controller in aria2 transmission; do
  case "$controller" in
    aria2) source="$ROOT_DIR/trunk/user/aria2/aria.sh" ;;
    transmission) source="$ROOT_DIR/trunk/user/transmission/transmission.sh" ;;
  esac
  runner=$(render_controller "$controller" "$source")

  # A successful start must run while the lock is on fd 0 and fd 9 is free.
  calls="$TMP_DIR/$controller.calls"
  leave_marker="$TMP_DIR/$controller.leave"
  : > "$calls"
  : > "$leave_marker"
  run_controller "$runner" start 0 "$calls" "$leave_marker" || fail "$controller start failed"
  [ "$(cat "$calls")" = start ] || fail "$controller start action was not dispatched"
  [ "$(cat "$leave_marker")" = leave ] || fail "$controller start did not release fd 0"
  assert_lock_available

  # Stop failures must be returned unchanged and still run the lock leave path.
  : > "$calls"
  : > "$leave_marker"
  status=0
  run_controller "$runner" stop 1 "$calls" "$leave_marker" || status=$?
  [ "$status" -eq 1 ] || fail "$controller stop failure status was not preserved"
  [ "$(cat "$calls")" = stop ] || fail "$controller stop action was not dispatched"
  [ "$(cat "$leave_marker")" = leave ] || fail "$controller stop failure skipped lock release"
  assert_lock_available

  # Restart must not start after a failed stop, and must still release the lock.
  : > "$calls"
  : > "$leave_marker"
  status=0
  run_controller "$runner" restart 1 "$calls" "$leave_marker" || status=$?
  [ "$status" -eq 1 ] || fail "$controller restart failure status was not preserved"
  [ "$(cat "$calls")" = stop ] || fail "$controller restart started after a failed stop"
  [ "$(cat "$leave_marker")" = leave ] || fail "$controller restart failure skipped lock release"
  assert_lock_available

  # A competing owner must make the real controller return busy (status 2)
  # before any daemon action or leave function is invoked.
  ready="$TMP_DIR/$controller.owner-ready"
  release="$TMP_DIR/$controller.owner-release"
  : > "$calls"
  : > "$leave_marker"
  (
    . "$TEST_HELPER_PATH"
    optware_lifecycle_lock_acquire "$TEST_LOCK_FILE" || exit 71
    : > "$ready"
    while [ ! -e "$release" ]; do sleep 0.05; done
    optware_lifecycle_lock_release
  ) &
  owner_pid=$!
  tries=0
  while [ ! -e "$ready" ]; do
    tries=$((tries + 1))
    [ "$tries" -lt 100 ] || fail "$controller lock owner did not start"
    sleep 0.05
  done
  status=0
  run_controller "$runner" stop 0 "$calls" "$leave_marker" || status=$?
  [ "$status" -eq 2 ] || fail "$controller did not fail closed with status 2 while busy"
  [ ! -s "$calls" ] || fail "$controller dispatched stop while the lock was busy"
  [ ! -s "$leave_marker" ] || fail "$controller attempted leave without owning a lock"
  : > "$release"
  wait "$owner_pid"

  # Model the K95 wrapper: a parent owns fd 9 while the child controller
  # enters with that inherited descriptor. The child must release only its
  # fd-0 duplicate, leaving the parent's lock held until the parent exits.
  (
    . "$TEST_HELPER_PATH"
    optware_lifecycle_lock_acquire "$TEST_LOCK_FILE" || exit 81
    : > "$calls"
    : > "$leave_marker"
    status=0
    run_controller "$runner" stop 1 "$calls" "$leave_marker" || status=$?
    [ "$status" -eq 1 ] || exit 82
    [ "$(cat "$leave_marker")" = leave ] || exit 83
    optware_lifecycle_lock_is_inherited "$TEST_LOCK_FILE" || exit 84
    (
      exec 9>&-
      . "$TEST_HELPER_PATH"
      if optware_lifecycle_lock_try_acquire "$TEST_LOCK_FILE"; then
        optware_lifecycle_lock_release
        exit 85
      fi
    ) || exit $?
    optware_lifecycle_lock_release || exit 86
  ) || fail "$controller child released its K95 parent's fd-9 lock"
  assert_lock_available
done

echo "Optware Aria2/Transmission daemon controller fd-0 lock behavior: PASS"
