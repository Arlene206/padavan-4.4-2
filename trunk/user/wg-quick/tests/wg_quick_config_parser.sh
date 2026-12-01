#!/bin/bash
set -u

ROOT=$(CDPATH= cd "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/wg-quick/src/wg-quick.sh"
TEST_DIR=$(mktemp -d)
CONFIG_FILE="$TEST_DIR/wg0.conf"
EXTRACTED="$TEST_DIR/parser.sh"
SENTINEL="$TEST_DIR/sentinel"
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM

fail() {
  echo "WireGuard config parser injection regression: FAIL: $*" >&2
  exit 1
}

awk '
  /^parse_options\(\) \{$/ { capturing = 1 }
  /^read_bool\(\) \{$/ { capturing = 1 }
  capturing { print }
  capturing && /^\}$/ { found++; capturing = 0 }
  END { if (found != 2) exit 1 }
' "$SOURCE" > "$EXTRACTED"

bash -n "$EXTRACTED" || fail "extracted parser has invalid shell syntax"
if grep -Eq 'eval[[:space:]]+"\$BNAME"|eval[[:space:]]+echo' "$EXTRACTED"; then
  fail "config option names or values are still reparsed as shell code"
fi
grep -F 'NAME=$(printf' "$EXTRACTED" >/dev/null || fail "config key parsing is not safely quoted"
grep -F 'VAL=${LINE_#*=}' "$EXTRACTED" >/dev/null || fail "config value parsing is not safe"
grep -F 'true) SAVE_CONFIG=1' "$EXTRACTED" >/dev/null || fail "SaveConfig=true behavior missing"
grep -F 'false) SAVE_CONFIG=0' "$EXTRACTED" >/dev/null || fail "SaveConfig=false behavior missing"

printf 'untouched\n' > "$SENTINEL"
{
  printf '[Interface]\n'
  printf 'Address = 10.7.0.2/24\n'
  printf 'SaveConfig = false\n'
  printf '[Peer]\n'
  printf 'PublicKey = dGVzdC1wZWVyLWtleQ==\n'
  printf 'AllowedIPs = 0.0.0.0/0\n'
  printf 'UnknownOption = "; : > %s; : "\n' "$SENTINEL"
} > "$CONFIG_FILE"

WG_CONFIG=""
INTERFACE=""
ADDRESSES=""
MTU=""
DNS=""
DNS_SEARCH=""
TABLE=""
PRE_UP=""
POST_UP=""
PRE_DOWN=""
POST_DOWN=""
SAVE_CONFIG=1
CONFIG_FILE=""
die() {
  fail "parser rejected the fixture: $*"
}
. "$EXTRACTED"
parse_options "$TEST_DIR/wg0.conf"

[ "$INTERFACE" = "wg0" ] || fail "interface name changed unexpectedly: $INTERFACE"
[ "$ADDRESSES" = "10.7.0.2/24" ] || fail "interface address was not parsed"
[ "$SAVE_CONFIG" -eq 0 ] || fail "SaveConfig=false compatibility changed"
[ "$(cat "$SENTINEL")" = "untouched" ] || fail "config field executed injected shell redirection"
case "$WG_CONFIG" in
  *UnknownOption*) ;;
  *) fail "unknown peer setting was not preserved for wg setconf" ;;
esac

cat > "$TEST_DIR/bad;touch.conf" <<'EOF'
[Interface]
PrivateKey = dGVzdC1rZXk=
EOF
if parse_options "$TEST_DIR/bad;touch.conf"; then
  fail "shell metacharacters in the interface filename were accepted"
fi
[ "$INTERFACE" = "bad;touch" ] || fail "invalid interface filename was not parsed before rejection"
[ "$(cat "$SENTINEL")" = "untouched" ] || fail "interface filename reached a shell command"

echo "WireGuard config parser rejects shell-controlled interface names: PASS"
