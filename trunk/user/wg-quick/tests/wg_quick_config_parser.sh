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

if ! awk '
  /^parse_options\(\) \{$/ { capturing = 1 }
  /^read_bool\(\) \{$/ { capturing = 1 }
  /^ip_ro_line\(\)[[:space:]]*\{$/ { capturing = 1 }
  /^get_min_rule_pref\(\)[[:space:]]*\{$/ { capturing = 1 }
  /^get_dev_ip\(\)[[:space:]]*\{$/ { capturing = 1 }
  /^get_ro_table_fwmark\(\)[[:space:]]*\{$/ { capturing = 1 }
  /^is_wg_interface[[:space:]]*\(\)[[:space:]]*\{$/ { capturing = 1 }
  /^set_dns[[:space:]]*\(\)[[:space:]]*\{$/ { capturing = 1 }
  capturing { print }
  capturing && /^\}$/ { found++; capturing = 0 }
  END { if (found != 8) exit 1 }
' "$SOURCE" > "$EXTRACTED"; then
  fail "could not extract parser, route helpers, DNS writer and exact interface predicate from production source"
fi

bash -n "$EXTRACTED" || fail "extracted parser has invalid shell syntax"
if grep -Eq 'eval[[:space:]]+"\$BNAME"|eval[[:space:]]+echo' "$EXTRACTED"; then
  fail "config option names or values are still reparsed as shell code"
fi
grep -F 'NAME=$(printf' "$EXTRACTED" >/dev/null || fail "config key parsing is not safely quoted"
grep -F 'VAL=${LINE_#*=}' "$EXTRACTED" >/dev/null || fail "config value parsing is not safe"
grep -F 'done < "$CONFIG_FILE"' "$EXTRACTED" >/dev/null || fail "config file redirection is not quoted"
if grep -Eq '^[[:space:]]*cmd[[:space:]]' "$EXTRACTED"; then
  fail "parser, DNS or route helpers still route data through the eval command executor"
fi
grep -F 'true) SAVE_CONFIG=1' "$EXTRACTED" >/dev/null || fail "SaveConfig=true behavior missing"
grep -F 'false) SAVE_CONFIG=0' "$EXTRACTED" >/dev/null || fail "SaveConfig=false behavior missing"

if grep -Eq 'eval' "$EXTRACTED"; then
  fail "route and config parsing still re-evaluates untrusted data"
fi

printf 'untouched\n' > "$SENTINEL"
{
  printf '[Interface]\n'
  printf 'Address = 10.7.0.2/24\n'
  printf 'SaveConfig = false\n'
  printf 'DNS = 1.1.1.1, 2001:db8::1, example.com\n'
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
LAST_DIE=""
die() {
  LAST_DIE=$*
  return 1
}
. "$EXTRACTED"
if ! parse_options "$TEST_DIR/wg0.conf"; then
  fail "valid fixture was rejected: $LAST_DIE"
fi

[ "$INTERFACE" = "wg0" ] || fail "interface name changed unexpectedly: $INTERFACE"
[ "$ADDRESSES" = "10.7.0.2/24" ] || fail "interface address was not parsed"
[ "$SAVE_CONFIG" -eq 0 ] || fail "SaveConfig=false compatibility changed"
[ "$DNS" = "1.1.1.1#2001:db8::1" ] || fail "IPv4/IPv6 DNS server classification failed: $DNS"
[ "$DNS_SEARCH" = "example.com" ] || fail "DNS search-domain classification failed: $DNS_SEARCH"
[ "$(cat "$SENTINEL")" = "untouched" ] || fail "config field executed injected shell redirection"
case "$WG_CONFIG" in
  *UnknownOption*) ;;
  *) fail "unknown peer setting was not preserved for wg setconf" ;;
esac

# Paths may contain whitespace even when the interface basename is valid.
SPACE_DIR="$TEST_DIR/config path with spaces"
mkdir "$SPACE_DIR"
cp "$TEST_DIR/wg0.conf" "$SPACE_DIR/wg0.conf"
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
LAST_DIE=""
if ! parse_options "$SPACE_DIR/wg0.conf"; then
  fail "valid config beneath a space-containing directory was rejected: $LAST_DIE"
fi
[ "$INTERFACE" = "wg0" ] || fail "space-containing path changed the parsed interface"
[ "$ADDRESSES" = "10.7.0.2/24" ] || fail "space-containing path lost the configured Address"
[ "$SAVE_CONFIG" -eq 0 ] || fail "space-containing path changed SaveConfig behavior"

cp "$TEST_DIR/wg0.conf" "$TEST_DIR/wg+1.conf"
if ! parse_options "$TEST_DIR/wg+1.conf"; then
  fail "upstream-compatible plus character was rejected: $LAST_DIE"
fi
[ "$INTERFACE" = "wg+1" ] || fail "plus-compatible interface name parsed incorrectly"

# A dot is legal inside a Linux interface name; strip only the .conf suffix.
cp "$TEST_DIR/wg0.conf" "$TEST_DIR/wg.foo.conf"
if ! parse_options "$TEST_DIR/wg.foo.conf"; then
  fail "interface name containing an internal dot was rejected: $LAST_DIE"
fi
[ "$INTERFACE" = "wg.foo" ] || fail "internal dot in interface name was truncated: $INTERFACE"

cat > "$TEST_DIR/bad;touch.conf" <<'EOF'
[Interface]
PrivateKey = dGVzdC1rZXk=
EOF
LAST_DIE=""
if parse_options "$TEST_DIR/bad;touch.conf"; then
  fail "shell metacharacters in the interface filename were accepted"
fi
[ -n "$LAST_DIE" ] || fail "invalid interface rejection did not report an error"
[ "$INTERFACE" = "bad;touch" ] || fail "invalid interface filename was not parsed before rejection"
[ "$(cat "$SENTINEL")" = "untouched" ] || fail "interface filename reached a shell command"

: > "$TEST_DIR/abcdefghijklmnop.conf"
LAST_DIE=""
if parse_options "$TEST_DIR/abcdefghijklmnop.conf"; then
  fail "interface name longer than 15 bytes was accepted"
fi
[ -n "$LAST_DIE" ] || fail "overlength interface rejection did not report an error"

ROUTE_SENTINEL="$TEST_DIR/route-sentinel"
route_payload='$(touch${IFS}'"$ROUTE_SENTINEL"')'
ip_ro_line "10.20.0.0/16 via 192.0.2.1 dev eth0 metric 42 proto static"
[ "$NET" = "10.20.0.0/16" ] || fail "route network parse failed"
[ "$VIA" = "192.0.2.1" ] || fail "route gateway parse failed"
[ "$DEV" = "eth0" ] || fail "route device parse failed"
[ "$METRIC" = "42" ] || fail "route metric parse failed"

ip_ro_line "203.0.113.0/24 dev $route_payload metric 7"
[ "$DEV" = "$route_payload" ] || fail "route device token was not preserved as inert data"
[ ! -e "$ROUTE_SENTINEL" ] || fail "route parser executed shell syntax from route output"

# Interface names permit '.' and '+', so they must be matched as literal,
# complete tokens rather than as unanchored grep regular expressions.
WG_TEST_INTERFACES="wgXfoo"
wg() {
  [ "$1" = "show" ] && [ "$2" = "interfaces" ] || return 2
  printf '%s\n' "$WG_TEST_INTERFACES"
}
if is_wg_interface "wg.foo"; then
  fail "dotted interface matched a different interface name"
fi
WG_TEST_INTERFACES="wgggg1"
if is_wg_interface "wg+1"; then
  fail "plus interface matched a different interface name"
fi
WG_TEST_INTERFACES="wg.foo wg+1 wg0"
is_wg_interface "wg.foo" || fail "exact dotted interface name was not found"
is_wg_interface "wg+1" || fail "exact plus interface name was not found"
if is_wg_interface "wg"; then
  fail "interface substring was accepted as an exact name"
fi
WG_TEST_INTERFACES=""
if is_wg_interface "wg0"; then
  fail "empty interface inventory was treated as a match"
fi
wg() { return 1; }
if is_wg_interface "wg0"; then
  fail "failed wg interface inventory was treated as a match"
fi

# DNS configuration is data, not shell syntax: publish it through a
# caller-supplied test path, and preserve metacharacters literally.
RESOLV_TEST="$TEST_DIR/resolv.conf"
: > "$RESOLV_TEST"
DNS="1.1.1.1#2001:db8::1"
DNS_SEARCH="example.com"
set_dns "$RESOLV_TEST" || fail "safe DNS resolver publication failed"
printf 'nameserver 1.1.1.1\nnameserver 2001:db8::1\nsearch example.com\n' > "$TEST_DIR/resolv.expected"
cmp -s "$TEST_DIR/resolv.expected" "$RESOLV_TEST" || fail "DNS server/search resolver lines differ"

DNS=""
DNS_SEARCH="example.net\"; : > $SENTINEL; : \""
: > "$RESOLV_TEST"
set_dns "$RESOLV_TEST" || fail "literal DNS search data was rejected"
[ "$(cat "$SENTINEL")" = "untouched" ] || fail "DNS search data executed shell syntax"
grep -Fqx "search $DNS_SEARCH" "$RESOLV_TEST" || fail "DNS search data was not written literally"

echo "WireGuard parser, DNS publication, route data and exact interface identity regressions: PASS"
