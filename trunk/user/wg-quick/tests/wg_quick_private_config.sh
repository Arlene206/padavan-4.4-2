#!/bin/sh
set -eu

ROOT=$(CDPATH= cd "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/wg-quick/src/wg-quick.sh"
BUSYBOX_CONFIG="$ROOT/trunk/configs/boards/busybox.config"
TEST_DIR=$(mktemp -d)
COLLISION_PREFIX="/tmp/wg-quick.$$."
VICTIM="$TEST_DIR/sentinel"
EXTRACTED="$TEST_DIR/set_config.sh"
TRY=0

cleanup() {
  index=0
  while [ "$index" -lt 32 ]; do
    candidate="${COLLISION_PREFIX}${index}"
    if [ -L "$candidate" ] || [ -f "$candidate" ]; then
      rm -f "$candidate"
    elif [ -d "$candidate" ]; then
      rm -rf "$candidate"
    fi
    index=$((index + 1))
  done
  rm -rf "$TEST_DIR"
}
trap cleanup 0 HUP INT TERM

while [ "$TRY" -lt 32 ]; do
  candidate="${COLLISION_PREFIX}${TRY}"
  if [ -e "$candidate" ] || [ -L "$candidate" ]; then
    echo "unexpected pre-existing WireGuard temp candidate: $candidate" >&2
    exit 1
  fi
  TRY=$((TRY + 1))
done

grep -q '^# CONFIG_MKTEMP is not set$' "$BUSYBOX_CONFIG" || {
  echo "test assumption changed: target BusyBox now enables mktemp" >&2
  exit 1
}

awk '
  /^set_config\(\) \{$/ { capturing = 1 }
  capturing { print }
  capturing && /^\}$/ { found = 1; exit }
  END { if (!found) exit 1 }
' "$SOURCE" > "$EXTRACTED"

if grep -Eq '(^|[[:space:]])mktemp([[:space:]]|$)|/tmp/\$\{INTERFACE\}\.tmp\.conf' "$EXTRACTED"; then
  echo "WireGuard private config staging still uses an unsafe/predictable temp path" >&2
  exit 1
fi
grep -F 'umask 077' "$EXTRACTED" >/dev/null
grep -F 'mkdir "$TMP_DIR"' "$EXTRACTED" >/dev/null
grep -F 'chmod 700 "$TMP_DIR"' "$EXTRACTED" >/dev/null
grep -F 'chmod 600 "$TMP"' "$EXTRACTED" >/dev/null

CMD_STATUS=0
LAST_FILE=""
LAST_DIR=""
LAST_FILE_MODE=""
LAST_DIR_MODE=""
LAST_DIE=""

cmd() {
  eval "set -- $1"
  [ "$#" -eq 4 ] || return 90
  [ "$1" = "wg" ] && [ "$2" = "setconf" ] && [ "$3" = "wg0" ] || return 91
  LAST_FILE=$4
  LAST_DIR=${LAST_FILE%/*}
  LAST_FILE_MODE=$(stat -c '%a' "$LAST_FILE") || return 92
  LAST_DIR_MODE=$(stat -c '%a' "$LAST_DIR") || return 93
  grep -F "PrivateKey = fixture-secret" "$LAST_FILE" >/dev/null || return 94
  [ ! -L "$LAST_FILE" ] || return 95
  return "$CMD_STATUS"
}

die() {
  LAST_DIE=$*
  return 1
}

INTERFACE=wg0
WG_CONFIG='[Interface]\nPrivateKey = fixture-secret'
. "$EXTRACTED"

printf 'sentinel\n' > "$VICTIM"
ln -s "$VICTIM" "${COLLISION_PREFIX}0"
umask 0022
set_config
[ "$LAST_DIR" = "${COLLISION_PREFIX}1" ]
[ "$LAST_FILE_MODE" = "600" ]
[ "$LAST_DIR_MODE" = "700" ]
[ ! -e "$LAST_FILE" ] && [ ! -e "$LAST_DIR" ]
[ -L "${COLLISION_PREFIX}0" ]
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

CMD_STATUS=37
LAST_FILE=""
LAST_DIR=""
LAST_DIE=""
if set_config; then
  echo "set_config ignored a failed wg setconf" >&2
  exit 1
fi
[ "$LAST_DIE" != "" ]
[ -n "$LAST_FILE" ]
[ ! -e "$LAST_FILE" ] && [ ! -e "$LAST_DIR" ]
[ "$(umask)" = "0022" ]
CMD_STATUS=0

TRY=1
while [ "$TRY" -lt 32 ]; do
  ln -s "$VICTIM" "${COLLISION_PREFIX}${TRY}"
  TRY=$((TRY + 1))
done
LAST_DIE=""
if set_config; then
  echo "set_config did not fail closed after all exclusive temp names collided" >&2
  exit 1
fi
[ "$LAST_DIE" != "" ]
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

echo "WireGuard private config staging, symlink collision and cleanup regression: PASS"
