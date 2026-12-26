#!/bin/sh
set -eu

ROOT=$(CDPATH= cd "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/wg-quick/src/wg-quick.sh"
TEST_DIR=$(mktemp -d)
RESOLV_CONF="$TEST_DIR/resolv.conf"
EXTRACTED="$TEST_DIR/unset_dns.sh"
COLLISION_PREFIX="/tmp/wg-quick-dns.$$."
VICTIM="$TEST_DIR/sentinel"
TRY=0
LAST_DIE=""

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
    echo "unexpected pre-existing WireGuard DNS temp candidate: $candidate" >&2
    exit 1
  fi
  TRY=$((TRY + 1))
done

awk '
  /^unset_dns\(\) \{$/ { capturing = 1 }
  capturing { print }
  capturing && /^\}$/ { found = 1; exit }
  END { if (!found) exit 1 }
' "$SOURCE" > "$EXTRACTED"

if grep -F '/tmp/resolv.tmp.conf' "$EXTRACTED" >/dev/null; then
  echo "WireGuard DNS cleanup still uses the predictable shared /tmp path" >&2
  exit 1
fi
grep -F 'umask 077' "$EXTRACTED" >/dev/null
grep -F 'mkdir "$TMP_DIR"' "$EXTRACTED" >/dev/null
grep -F 'chmod 700 "$TMP_DIR"' "$EXTRACTED" >/dev/null
grep -F '$2 == dns_items[i]' "$EXTRACTED" >/dev/null
grep -F '$field == search_items[i]' "$EXTRACTED" >/dev/null
grep -F 'RESOLV_CONF_FILE="${1:-/etc/resolv.conf}"' "$EXTRACTED" >/dev/null

die() {
  LAST_DIE=$*
  return 1
}

DNS="1.1.1.1#8.8.8.8"
DNS_SEARCH="example.test#corp.test"
. "$EXTRACTED"

cat > "$RESOLV_CONF" <<'EOF'
nameserver 1.1.1.1
nameserver 1.1.1.10
nameserver 8.8.8.8
nameserver 9.9.9.9
search example.test corp.test keep.test example.test.evil
options timeout:2
EOF
printf 'sentinel\n' > "$VICTIM"
ln -s "$VICTIM" "${COLLISION_PREFIX}0"
umask 0022
unset_dns "$RESOLV_CONF"
grep -Fx 'nameserver 9.9.9.9' "$RESOLV_CONF" >/dev/null
grep -Fx 'nameserver 1.1.1.10' "$RESOLV_CONF" >/dev/null
grep -Fx 'search keep.test example.test.evil' "$RESOLV_CONF" >/dev/null
grep -Fx 'options timeout:2' "$RESOLV_CONF" >/dev/null
! grep -Fx 'nameserver 1.1.1.1' "$RESOLV_CONF" >/dev/null
! grep -Fx 'nameserver 8.8.8.8' "$RESOLV_CONF" >/dev/null
awk '
  $1 == "search" {
    for (i = 2; i <= NF; i++)
      if ($i == "example.test" || $i == "corp.test")
        exit 1
  }
' "$RESOLV_CONF"
[ ! -e "${COLLISION_PREFIX}1" ]
[ -L "${COLLISION_PREFIX}0" ]
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

cp "$RESOLV_CONF" "$TEST_DIR/before"
TRY=1
while [ "$TRY" -lt 32 ]; do
  ln -s "$VICTIM" "${COLLISION_PREFIX}${TRY}"
  TRY=$((TRY + 1))
done
LAST_DIE=""
if unset_dns "$RESOLV_CONF"; then
  echo "WireGuard DNS cleanup did not fail closed after all private temp names collided" >&2
  exit 1
fi
[ -n "$LAST_DIE" ]
cmp -s "$TEST_DIR/before" "$RESOLV_CONF"
[ "$(cat "$VICTIM")" = "sentinel" ]
[ "$(umask)" = "0022" ]

echo "WireGuard DNS private staging, resolver filtering and symlink-collision regression: PASS"
