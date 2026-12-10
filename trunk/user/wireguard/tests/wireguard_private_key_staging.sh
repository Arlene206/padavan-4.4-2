#!/bin/sh
set -eu

ROOT=$(CDPATH= cd "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/wireguard/wireguard.sh"
BUSYBOX_CONFIG="$ROOT/trunk/configs/boards/busybox.config"
TEST_DIR=$(mktemp -d)
COLLISION_PREFIX="/tmp/wireguard-privatekey.$$."
VICTIM="$TEST_DIR/sentinel"
EXTRACTED="$TEST_DIR/private_key_helpers.sh"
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
    echo "unexpected pre-existing WireGuard key candidate: $candidate" >&2
    exit 1
  fi
  TRY=$((TRY + 1))
done

grep -q '^# CONFIG_MKTEMP is not set$' "$BUSYBOX_CONFIG" || {
  echo "test assumption changed: target BusyBox now enables mktemp" >&2
  exit 1
}
grep -F 'require_commands nvram ip wg iptables chmod rm mkdir rmdir' "$SOURCE" >/dev/null || {
  echo "WireGuard startup command preflight does not include its secure staging dependencies" >&2
  exit 1
}
if grep -F 'command -v' "$SOURCE" >/dev/null; then
  echo "WireGuard command preflight depends on the optional ash command builtin" >&2
  exit 1
fi
grep -F 'wg_command_available()' "$SOURCE" >/dev/null || {
  echo "WireGuard startup is missing its builtin-independent PATH lookup" >&2
  exit 1
}
if grep -Eq 'mktemp[[:space:]]+/tmp/wireguard-privatekey|require_commands[^[:cntrl:]]*mktemp' "$SOURCE"; then
  echo "WireGuard startup still depends on the unavailable mktemp applet" >&2
  exit 1
fi

awk '
  /^cleanup_private_key\(\)$/ { capturing = 1 }
  /^create_private_key_file\(\)$/ { capturing = 1 }
  capturing { print }
  capturing && /^\}$/ { found++; capturing = 0 }
  END { if (found != 2) exit 1 }
' "$SOURCE" > "$EXTRACTED"

log() { :; }
WG_KEY_FILE=
WG_KEY_DIR=
. "$EXTRACTED"

printf 'sentinel\n' > "$VICTIM"
ln -s "$VICTIM" "${COLLISION_PREFIX}0"
umask 0022
create_private_key_file
[ "$WG_KEY_DIR" = "${COLLISION_PREFIX}1" ]
[ "$(stat -c '%a' "$WG_KEY_DIR")" = "700" ]
[ "$(stat -c '%a' "$WG_KEY_FILE")" = "600" ]
printf 'fixture-private-key\n' > "$WG_KEY_FILE"
cleanup_private_key
[ -z "$WG_KEY_FILE" ]
[ -z "$WG_KEY_DIR" ]
[ ! -e "${COLLISION_PREFIX}1" ]
[ -L "${COLLISION_PREFIX}0" ]
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

TRY=1
while [ "$TRY" -lt 32 ]; do
  ln -s "$VICTIM" "${COLLISION_PREFIX}${TRY}"
  TRY=$((TRY + 1))
done
if create_private_key_file; then
  echo "WireGuard key staging did not fail closed after all candidate names collided" >&2
  exit 1
fi
[ -z "$WG_KEY_FILE" ]
[ -z "$WG_KEY_DIR" ]
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

echo "WireGuard launcher private-key staging, BusyBox compatibility and symlink collision regression: PASS"
