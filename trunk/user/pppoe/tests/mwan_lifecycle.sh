#!/usr/bin/env bash
set -euo pipefail
ROOT=${1:?repository root required}
SCRIPT="$ROOT/trunk/user/pppoe/mwan.sh"
T=$(mktemp -d "${TMPDIR:-/tmp}/mwan-lifecycle.XXXXXX")
trap 'rm -rf "$T"' EXIT HUP INT TERM
fail() { echo "FAIL: $*" >&2; exit 1; }
BIN="$T/bin"; OPTIONS="$T/ppp"; SYS_NET="$T/sys/class/net"
LOG="$T/commands.log"; NVRAM_LOG="$T/nvram.log"; RUN_SCRIPT="$T/mwan-test.sh"
EXPECTED_MWAN_SNAPSHOT="pppoesync_enable pppoe_num vlan_filter vlan_vid_cpu wan_pppoe_username wan_pppoe_passwd wan_pppoe_mtu wan_pppoe_mru"
mkdir -p "$BIN" "$OPTIONS" "$SYS_NET/eth3"
printf 'aa:bb:cc:dd:ee:ff\n' > "$SYS_NET/eth3/address"
cat > "$BIN/nvram" <<'MOCK'
#!/bin/sh
[ "$1" = get_snapshot_checked ] || exit 90
[ "$2" = "--" ] || exit 89
shift 2
[ "$#" -eq 8 ] || exit 88
printf '%s\n' "$*" >> "$NVRAM_LOG"
if [ "${TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED:-0}" = 1 ]; then
  printf '%s\n' "${TEST_SNAPSHOT_OUTPUT_OVERRIDE-}"
  exit 0
fi
snapshot_output=
for key do
  [ "${FAIL_NVRAM:-}" != "$key" ] || exit "${FAIL_NVRAM_STATUS:-53}"
  case "$key" in
    pppoesync_enable) value=${TEST_SYNC:-0} ;;
    pppoe_num) value=${TEST_PPP_NUM:-2} ;;
    vlan_filter) value=${TEST_VLAN_ENABLE:-0} ;;
    vlan_vid_cpu) value=${TEST_VLAN_ID:-35} ;;
    wan_pppoe_username) value=${TEST_USER:-normal-user} ;;
    wan_pppoe_passwd) value=${TEST_PASS:-normal-pass} ;;
    wan_pppoe_mtu) value=${TEST_MTU:-1492} ;;
    wan_pppoe_mru) value=${TEST_MRU:-1492} ;;
    *) exit 91 ;;
  esac
  case "$value" in
    "") encoded=- ;;
    *) encoded="$(printf '%s' "$value" | base64 | tr -d '\n')" || exit 92 ;;
  esac
  if [ -n "$snapshot_output" ]; then
    snapshot_output="$snapshot_output:$encoded"
  else
    snapshot_output=$encoded
  fi
done
printf '%s\n' "$snapshot_output"
MOCK
cat > "$BIN/ip" <<'MOCK'
#!/bin/sh
printf 'ip %s\n' "$*" >> "$LOG"
if [ "$1" = -d ] && [ "$2" = link ] && [ "$3" = show ] && [ "$4" = dev ]; then
  name=$5
  [ -d "$SYS_NET/$name" ] || exit 36
  if [ "$(cat "$SYS_NET/$name/kind" 2>/dev/null)" = macvlan ]; then
    printf '7: %s@eth3: <BROADCAST,MULTICAST,UP> mtu 1500 qdisc noqueue state UP\n    link/ether aa:bb:cc:dd:ee:12 brd ff:ff:ff:ff:ff:ff\n    macvlan mode bridge\n' "$name"
  else
    printf '7: %s: <BROADCAST,MULTICAST> mtu 1500 qdisc noop state DOWN\n    link/ether aa:bb:cc:dd:ee:12 brd ff:ff:ff:ff:ff:ff\n' "$name"
  fi
  exit 0
fi
if [ "$1" = link ] && [ "$2" = del ]; then
  [ "$FAIL_IP_DELETE" != "$3" ] || exit 33
  rm -f "$SYS_NET/$3/ifalias" "$SYS_NET/$3/kind"
  rmdir "$SYS_NET/$3" 2>/dev/null || exit 34
  if [ "$RECREATE_RESERVED_AFTER_DELETE" = "$3" ]; then
    mkdir "$SYS_NET/macvlan1" || exit 37
    printf 'ethernet\n' > "$SYS_NET/macvlan1/kind"
    : > "$SYS_NET/macvlan1/ifalias"
  fi
  exit 0
fi
if [ "$1" = link ] && [ "$2" = add ]; then
  [ "$FAIL_IP_ADD" != "$5" ] || exit 31
  mkdir "$SYS_NET/$5" || exit 35
  printf 'macvlan\n' > "$SYS_NET/$5/kind"
  if [ "$FAIL_IFALIAS" != "$5" ]; then
    : > "$SYS_NET/$5/ifalias"
  else
    ln -s /dev/null "$SYS_NET/$5/ifalias"
  fi
  exit 0
fi
exit 0
MOCK
cat > "$BIN/ifconfig" <<'MOCK'
#!/bin/sh
printf 'ifconfig %s\n' "$*" >> "$LOG"
[ "${FAIL_IFCONFIG:-}" != "$1:$2" ] || exit 32
exit 0
MOCK
cat > "$BIN/pppd" <<'MOCK'
#!/bin/sh
printf 'pppd %s\n' "$*" >> "$LOG"
[ "$1" = file ] || exit 90
file=${2##*/}
[ "${FAIL_PPPD_FILE:-}" != "$file" ] || exit 42
exit 0
MOCK
cat > "$BIN/logger" <<'MOCK'
#!/bin/sh
exit 0
MOCK
chmod +x "$BIN"/*
! grep -Eq '^[[:space:]]*command[[:space:]]+-v([[:space:]]|$)' "$SCRIPT" || fail "production helper still depends on optional ash command builtin"
grep -q 'mwan_command_available()' "$SCRIPT" || fail "PATH-based required applet validation is missing"
grep -Fq 'nvram get_snapshot_checked -- pppoesync_enable pppoe_num vlan_filter vlan_vid_cpu wan_pppoe_username wan_pppoe_passwd wan_pppoe_mtu wan_pppoe_mru' "$SCRIPT" || fail "startup configuration does not use one ordered eight-key snapshot"
! grep -Eq 'nvram[[:space:]]+get_checked[[:space:]]+(pppoesync_enable|pppoe_num|vlan_filter|vlan_vid_cpu|wan_pppoe_username|wan_pppoe_passwd|wan_pppoe_mtu|wan_pppoe_mru)' "$SCRIPT" || fail "startup configuration still performs independent scalar reads"

# Exercise every production invocation with ash's optional command
# builtin unavailable (the firmware build omits CONFIG_ASH_CMDCMD).
{
  IFS= read -r mwan_shebang
  printf '%s\\n' "$mwan_shebang" 'command() { return 127; }'
  sed -e "s|/tmp/ppp|$OPTIONS|g" -e "s|/sys/class/net|$SYS_NET|g" -e "s|/usr/sbin/pppd|$BIN/pppd|g" "$SCRIPT" | sed '1d'
} < "$SCRIPT" > "$RUN_SCRIPT"
export PATH="$BIN:$PATH" LOG NVRAM_LOG SYS_NET
reset() {
  # Restore the private options directory after clean-boot tests deliberately
  # remove it; each reset starts from a normal pre-existing-session fixture.
  mkdir -p "$OPTIONS"
  rm -f "$OPTIONS"/options.wan* "$OPTIONS"/.options.wan*
  rm -rf "$SYS_NET"/macvlan*
  printf 'aa:bb:cc:dd:ee:ff\n' > "$SYS_NET/eth3/address"
  : > "$LOG"; : > "$NVRAM_LOG"
  unset FAIL_NVRAM FAIL_NVRAM_STATUS FAIL_IP_ADD FAIL_IP_DELETE FAIL_IFCONFIG FAIL_PPPD_FILE FAIL_IFALIAS RECREATE_RESERVED_AFTER_DELETE || true
  export TEST_SYNC=0 TEST_PPP_NUM=2 TEST_VLAN_ENABLE=0 TEST_VLAN_ID=35 TEST_IPV6CP=1
  export TEST_USER=normal-user TEST_PASS=normal-pass TEST_MTU=1492 TEST_MRU=1492
}
fixture_macvlan() {
  fixture_name=$1
  mkdir -p "$SYS_NET/$fixture_name"
  printf 'macvlan\n' > "$SYS_NET/$fixture_name/kind"
  : > "$SYS_NET/$fixture_name/ifalias"
}
fixture_other_link() {
  fixture_name=$1
  mkdir -p "$SYS_NET/$fixture_name"
  printf 'ethernet\n' > "$SYS_NET/$fixture_name/kind"
  : > "$SYS_NET/$fixture_name/ifalias"
}
fixture_owned_macvlan() {
  fixture_macvlan "$1"
  printf 'padavan-pppoe-mwan-v1:%s\n' "$1" > "$SYS_NET/$1/ifalias"
}
fixture_legacy_options() {
  fixture_name=$1
  fixture_unit=$2
  printf 'nic-%s\n' "$fixture_name" > "$OPTIONS/options.wan$fixture_unit"
  chmod 600 "$OPTIONS/options.wan$fixture_unit"
}
run() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked 1 "$TEST_IPV6CP"; RC=$?; set -e; }
run_cleanup() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked --cleanup; RC=$?; set -e; }
run_preflight() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked --preflight; RC=$?; set -e; }
run_preflight_with_path() { set +e; env PATH="$1" /bin/sh "$RUN_SCRIPT" --rc-lifecycle-locked --preflight; RC=$?; set -e; }
run_with_path() { set +e; env PATH="$1" /bin/sh "$RUN_SCRIPT" --rc-lifecycle-locked 1 "$TEST_IPV6CP"; RC=$?; set -e; }
run_missing_generation() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked; RC=$?; set -e; }
run_invalid_generation() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked 01 1; RC=$?; set -e; }
run_missing_ipv6cp() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked 1; RC=$?; set -e; }
run_invalid_ipv6cp() { set +e; sh "$RUN_SCRIPT" --rc-lifecycle-locked 1 yes; RC=$?; set -e; }

reset; run_missing_generation
[ "$RC" -ne 0 ] || fail "startup accepted a missing PPP callback generation"
[ ! -s "$LOG" ] && [ ! -s "$NVRAM_LOG" ] || fail "missing callback generation reached side effects"
reset; run_invalid_generation
[ "$RC" -eq 2 ] || fail "startup accepted a non-canonical callback generation"
[ ! -s "$LOG" ] && [ ! -s "$NVRAM_LOG" ] || fail "invalid callback generation reached side effects"
echo 'PPPoE-MWAN enforces callback generation argument before side effects: PASS'
reset; run_missing_ipv6cp
[ "$RC" -ne 0 ] || fail "startup accepted a missing IPv6CP selector"
[ ! -s "$LOG" ] && [ ! -s "$NVRAM_LOG" ] || fail "missing IPv6CP selector reached side effects"
reset; run_invalid_ipv6cp
[ "$RC" -eq 2 ] || fail "startup accepted a non-canonical IPv6CP selector"
[ ! -s "$LOG" ] && [ ! -s "$NVRAM_LOG" ] || fail "invalid IPv6CP selector reached side effects"
echo 'PPPoE-MWAN validates IPv6CP selector before side effects: PASS'

# On a clean boot RC has not created /tmp/ppp until after callback
# fencing. Dependency-only preflight must not require or create the directory.
reset
rm -rf "$OPTIONS"
run_preflight
[ "$RC" -eq 0 ] || fail "preflight required a not-yet-created PPP directory (status $RC)"
[ ! -e "$OPTIONS" ] || fail "preflight created the private PPP directory"
[ ! -s "$LOG" ] || fail "clean-boot preflight ran network commands"
[ "$(cat "$NVRAM_LOG")" = "$EXPECTED_MWAN_SNAPSHOT" ] || fail "clean-boot preflight did not validate all checked NVRAM inputs"
# Restore the normal harness fixture for the following startup test cases.
mkdir -p "$OPTIONS"
echo 'PPPoE-MWAN read-only configuration preflight works before the private PPP directory exists: PASS'

# RC's read-only configuration preflight may read NVRAM and the parent MAC,
# but must preserve existing interfaces, options, and runtime state.
reset
fixture_owned_macvlan macvlan7
printf '%s\n' 'preserve-preflight-state' > "$OPTIONS/options.wan7"
run_preflight
[ "$RC" -eq 0 ] || fail "read-only preflight returned $RC"
! grep -Eq '^ip link (add|del) |^ifconfig |^pppd ' "$LOG" || fail "read-only preflight changed network or launched PPPD"
grep -Fq 'ip -d link show dev macvlan7' "$LOG" || fail "read-only preflight skipped reserved-name ownership inspection"
[ "$(cat "$NVRAM_LOG")" = "$EXPECTED_MWAN_SNAPSHOT" ] || fail "read-only preflight did not validate all checked NVRAM inputs"
[ -d "$SYS_NET/macvlan7" ] || fail "read-only preflight removed an existing interface"
[ "$(cat "$OPTIONS/options.wan7")" = 'preserve-preflight-state' ] || fail "read-only preflight removed existing PPP options"
echo 'PPPoE-MWAN read-only configuration preflight preserves old interfaces and credentials: PASS'

# Missing required applets must be discovered before RC tears down an active
# PPP session. Deliberately omit nvram from this restricted PATH.
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-missing-applet-state' > "$OPTIONS/options.wan7"
PREFLIGHT_BIN="$T/preflight-bin"
mkdir -p "$PREFLIGHT_BIN"
for preflight_command in ip ifconfig cat awk chmod mv rm stat base64; do
  if [ "$preflight_command" = ip ] || [ "$preflight_command" = ifconfig ]; then
    preflight_source="$BIN/$preflight_command"
  else
    preflight_source="$(type -P "$preflight_command" || true)"
  fi
  [ -n "$preflight_source" ] || fail "cannot locate preflight test dependency $preflight_command"
  ln -s "$preflight_source" "$PREFLIGHT_BIN/$preflight_command"
done
run_preflight_with_path "$PREFLIGHT_BIN"
[ "$RC" -eq 127 ] || fail "preflight accepted a missing required applet (status $RC)"
[ ! -s "$LOG" ] || fail "missing-applet preflight ran network or launch commands"
[ ! -s "$NVRAM_LOG" ] || fail "missing-applet preflight read NVRAM"
[ -d "$SYS_NET/macvlan7" ] || fail "missing-applet preflight removed an existing interface"
[ "$(cat "$OPTIONS/options.wan7")" = 'preserve-missing-applet-state' ] || fail "missing-applet preflight removed existing PPP options"
echo 'PPPoE-MWAN preflight-only mode rejects missing required applets before state changes: PASS'

# The decoder is a required applet: without it, reject configuration before
# invoking NVRAM or disturbing existing sessions.
NO_BASE64_BIN="$T/no-base64-bin"
mkdir -p "$NO_BASE64_BIN"
for preflight_command in nvram ip ifconfig cat awk chmod mv rm stat; do
  if [ "$preflight_command" = nvram ] || [ "$preflight_command" = ip ] || [ "$preflight_command" = ifconfig ]; then
    preflight_source="$BIN/$preflight_command"
  else
    preflight_source="$(type -P "$preflight_command" || true)"
  fi
  [ -n "$preflight_source" ] || fail "cannot locate no-base64 test dependency $preflight_command"
  ln -s "$preflight_source" "$NO_BASE64_BIN/$preflight_command"
done
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-no-base64-state' > "$OPTIONS/options.wan7"
run_preflight_with_path "$NO_BASE64_BIN"
[ "$RC" -eq 127 ] || fail "preflight accepted a missing base64 applet (status $RC)"
[ ! -s "$NVRAM_LOG" ] && [ ! -s "$LOG" ] || fail "missing base64 preflight read NVRAM or changed runtime state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-no-base64-state' ] || fail "missing base64 preflight damaged old session state"
echo 'PPPoE-MWAN requires base64 before reading startup state: PASS'

# An absent PPPD must be rejected before NVRAM reads or stale-session cleanup.
reset
fixture_owned_macvlan macvlan7
printf '%s\n' 'preserve-old-session' > "$OPTIONS/options.wan7"
mv "$BIN/pppd" "$BIN/pppd.disabled"
run
[ "$RC" -eq 127 ] || fail "missing PPPD executable status $RC"
[ ! -s "$LOG" ] || fail "missing PPPD reached network or launch side effects"
[ ! -s "$NVRAM_LOG" ] || fail "missing PPPD was checked after NVRAM reads"
[ -d "$SYS_NET/macvlan7" ] || fail "missing PPPD check ran after stale interface cleanup"
[ "$(cat "$OPTIONS/options.wan7")" = 'preserve-old-session' ] || fail "missing PPPD check removed old PPP options"

# Teardown is allowed to proceed without a PPPD executable once RC has
# stopped the sessions and requests cleanup-only mode.
: > "$LOG"; : > "$NVRAM_LOG"
run_cleanup
[ "$RC" -eq 0 ] || fail "cleanup-only mode required an absent PPPD executable"
[ ! -e "$SYS_NET/macvlan7" ] || fail "cleanup-only mode did not remove the managed interface without PPPD"
[ ! -e "$OPTIONS/options.wan7" ] || fail "cleanup-only mode did not remove stale options without PPPD"
[ ! -s "$NVRAM_LOG" ] || fail "cleanup-only mode read NVRAM without PPPD"
! grep -q '^pppd ' "$LOG" || fail "cleanup-only mode attempted a PPPD launch"
mv "$BIN/pppd.disabled" "$BIN/pppd"
echo 'PPPoE-MWAN validates absolute PPPD executable before NVRAM reads or stale-session cleanup: PASS'
echo 'PPPoE-MWAN cleanup-only mode remains operational without the PPPD executable: PASS'

# -x alone also accepts an executable directory; require a regular file.
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-old-session' > "$OPTIONS/options.wan7"
mv "$BIN/pppd" "$BIN/pppd.real"
mkdir "$BIN/pppd"
run
[ "$RC" -eq 127 ] || fail "directory at PPPD path status $RC"
rmdir "$BIN/pppd"
mv "$BIN/pppd.real" "$BIN/pppd"
[ ! -s "$LOG" ] || fail "non-regular PPPD path reached network or launch side effects"
[ ! -s "$NVRAM_LOG" ] || fail "non-regular PPPD path was checked after NVRAM reads"
[ -d "$SYS_NET/macvlan7" ] || fail "non-regular PPPD path check ran after stale interface cleanup"
[ "$(cat "$OPTIONS/options.wan7")" = 'preserve-old-session' ] || fail "non-regular PPPD path removed old PPP options"
echo 'PPPoE-MWAN rejects a non-regular PPPD path before session cleanup: PASS'

reset; run
[ "$RC" -eq 0 ] || fail "normal start status $RC"
[ "$(cat "$NVRAM_LOG")" = "$EXPECTED_MWAN_SNAPSHOT" ] || fail "successful startup did not read all eight PPPoE-MWAN values in one ordered NVRAM snapshot"
[ -f "$OPTIONS/options.wan0" ] && [ -f "$OPTIONS/options.wan1" ] || fail "per-session files missing"
[ "$(stat -c '%a' "$OPTIONS/options.wan0")" = 600 ] || fail "options.wan0 mode not 0600"
[ "$(stat -c '%a' "$OPTIONS/options.wan1")" = 600 ] || fail "options.wan1 mode not 0600"
grep -Fqx 'ipparam 1' "$OPTIONS/options.wan0" || fail "options.wan0 callback generation missing"
grep -Fqx 'ipparam 1' "$OPTIONS/options.wan1" || fail "options.wan1 callback generation missing"
grep -Fqx '+ipv6' "$OPTIONS/options.wan0" || fail "enabled IPv6CP option missing"
grep -Fqx '+ipv6' "$OPTIONS/options.wan1" || fail "enabled IPv6CP option missing from second session"

grep -Fqx 'linkname wan1' "$OPTIONS/options.wan1" || fail "second PPPoE-MWAN link identity missing"
grep -Fqx "user 'normal-user'" "$OPTIONS/options.wan0" || fail "username quoting missing"
grep -Fqx "password 'normal-pass'" "$OPTIONS/options.wan0" || fail "password quoting missing"
[ "$(grep -c '^pppd file ' "$LOG")" -eq 2 ] || fail "expected two PPPD launches"
echo 'PPPoE-MWAN writes private per-session option files: PASS'
reset; export TEST_IPV6CP=0; run
[ "$RC" -eq 0 ] || fail "IPv6CP-disabled start status $RC"
! grep -Fqx '+ipv6' "$OPTIONS/options.wan0" || fail "disabled IPv6CP emitted in options.wan0"
! grep -Fqx '+ipv6' "$OPTIONS/options.wan1" || fail "disabled IPv6CP emitted in options.wan1"
echo 'PPPoE-MWAN omits IPv6CP when the checked WAN policy disables it: PASS'


# Split PATH components individually even when a trailing empty entry exists.
reset
mkdir "$T/empty-path-component"
HOST_PATH=$PATH
run_with_path "$T/empty-path-component:$BIN:$HOST_PATH:"
[ "$RC" -eq 0 ] || fail "multi-component trailing-colon PATH status $RC"
[ "$(grep -c '^pppd file ' "$LOG")" -eq 2 ] || fail "trailing-colon PATH did not resolve every required command"
echo 'PPPoE-MWAN resolves every PATH component with a trailing empty entry: PASS'

reset
fixture_macvlan macvlan3
fixture_legacy_options macvlan3 2
fixture_macvlan macvlan4
fixture_legacy_options macvlan4 3
fixture_macvlan macvlan5
fixture_legacy_options macvlan5 4
fixture_owned_macvlan macvlan255
fixture_legacy_options macvlan255 254
printf '%s\n' 'stale-password' >> "$OPTIONS/options.wan254"
printf '%s\n' 'interrupted-password' > "$OPTIONS/.options.wan254.98765"
export TEST_PPP_NUM=2
run
[ "$RC" -eq 0 ] || fail "reduced PPP-count reconciliation status $RC"
for stale in macvlan3 macvlan4 macvlan5 macvlan255; do
  [ ! -e "$SYS_NET/$stale" ] || fail "stale interface survived reduced-count reconciliation: $stale"
done
[ ! -e "$OPTIONS/options.wan254" ] || fail "stale PPP credentials survived normal startup reconciliation"
[ ! -e "$OPTIONS/.options.wan254.98765" ] || fail "interrupted PPP staging file survived normal startup reconciliation"
[ "$(grep -c '^ip link del macvlan' "$LOG")" -eq 4 ] || fail "not every stale reserved interface was deleted"
first_add=$(grep -n '^ip link add ' "$LOG" | head -n 1 | cut -d: -f1)
last_delete=$(grep -n '^ip link del ' "$LOG" | tail -n 1 | cut -d: -f1)
[ "$last_delete" -lt "$first_add" ] || fail "new macvlan created before stale cleanup"
echo 'PPPoE-MWAN removes stale high-index interfaces when PPP count shrinks: PASS'

reset
fixture_owned_macvlan macvlan7
fixture_macvlan macvlan255
fixture_legacy_options macvlan255 254
printf '%s\n' 'password-to-remove' > "$OPTIONS/options.wan0"
printf '%s\n' 'password-to-remove-high-index' > "$OPTIONS/options.wan255"
printf '%s\n' 'password-to-remove-legacy-high-index' >> "$OPTIONS/options.wan254"
printf '%s\n' 'interrupted-password' > "$OPTIONS/.options.wan254.4242"
printf '%s\n' 'preserve symlink target' > "$T/options-target"
ln -s "$T/options-target" "$OPTIONS/options.wan1"
chmod 600 "$OPTIONS/options.wan0" "$OPTIONS/options.wan255" "$OPTIONS/.options.wan254.4242"
run_cleanup
[ "$RC" -eq 0 ] || fail "cleanup-only mode status $RC"
[ ! -s "$NVRAM_LOG" ] || fail "cleanup-only mode read NVRAM"
! grep -q '^pppd ' "$LOG" || fail "cleanup-only mode launched PPPD"
[ ! -e "$SYS_NET/macvlan7" ] && [ ! -e "$SYS_NET/macvlan255" ] || fail "cleanup-only mode left managed interfaces"
[ "$(grep -c '^ip link del macvlan' "$LOG")" -eq 2 ] || fail "cleanup-only mode did not delete every managed interface"
[ ! -e "$OPTIONS/options.wan0" ] || fail "cleanup-only mode retained primary PPP credentials"
[ ! -e "$OPTIONS/options.wan255" ] || fail "cleanup-only mode retained the highest WAN credential file"
[ ! -e "$OPTIONS/.options.wan254.4242" ] || fail "cleanup-only mode retained interrupted credential staging"
[ ! -L "$OPTIONS/options.wan1" ] || fail "cleanup-only mode retained a credential-file symlink"
[ "$(cat "$T/options-target")" = 'preserve symlink target' ] || fail "cleanup-only mode followed a credential-file symlink"
echo 'PPPoE-MWAN cleanup-only mode removes interfaces and stopped PPP credentials without NVRAM or PPPD: PASS'

reset
fixture_owned_macvlan macvlan7
fixture_owned_macvlan macvlan255
export FAIL_IP_DELETE=macvlan7
run
[ "$RC" -eq 33 ] || fail "macvlan cleanup failure status $RC"
[ -d "$SYS_NET/macvlan7" ] || fail "failed interface deletion was hidden"
[ ! -e "$SYS_NET/macvlan255" ] || fail "cleanup stopped after first deletion failure"
! grep -q '^ip link add ' "$LOG" || fail "new interface created after cleanup failure"
! grep -q '^pppd file ' "$LOG" || fail "PPPD launched after cleanup failure"
echo 'PPPoE-MWAN fails closed on stale interface deletion errors: PASS'

# A private, exact nic association preserves clean-boot legacy sessions in preflight.
reset
fixture_macvlan macvlan9
fixture_legacy_options macvlan9 8
run_preflight
[ "$RC" -eq 0 ] || fail "private exact legacy association failed read-only preflight"
[ -d "$SYS_NET/macvlan9" ] && [ -f "$OPTIONS/options.wan8" ] || fail "legacy preflight changed existing session state"
! grep -Eq '^ip link (add|del) |^ifconfig |^pppd ' "$LOG" || fail "legacy preflight performed a mutating command"
echo 'PPPoE-MWAN read-only preflight accepts a private exact legacy macvlan association: PASS'

# A foreign alias blocks RC teardown even if a same-index file is present.
reset
fixture_macvlan macvlan10
printf 'foreign-owner\n' > "$SYS_NET/macvlan10/ifalias"
fixture_legacy_options macvlan10 9
run_preflight
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan10" ] || fail "preflight accepted a foreign alias collision"
! grep -Eq '^ip link (add|del) |^ifconfig |^pppd ' "$LOG" || fail "foreign collision preflight changed live state"
echo 'PPPoE-MWAN preflight preserves and rejects foreign interface aliases: PASS'

# A non-macvlan link at a reserved name is never accepted as a legacy device.
reset
fixture_other_link macvlan11
fixture_legacy_options macvlan11 10
run_preflight
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan11" ] || fail "preflight accepted a non-macvlan collision"
! grep -Eq '^ip link (add|del) |^ifconfig |^pppd ' "$LOG" || fail "non-macvlan preflight changed live state"
echo 'PPPoE-MWAN preflight rejects non-macvlan reserved-name collisions: PASS'

# A reserved name can reappear after the cleanup scan; it must not be reused.
reset
fixture_owned_macvlan macvlan7
export TEST_PPP_NUM=2 RECREATE_RESERVED_AFTER_DELETE=macvlan7
run
[ "$RC" -ne 0 ] || fail "startup ignored a reserved slot recreated after cleanup"
[ -d "$SYS_NET/macvlan1" ] || fail "post-cleanup collision fixture was not recreated"
! grep -q '^ip link add ' "$LOG" || fail "new interfaces were added after the slot collision"
! grep -q '^ifconfig ' "$LOG" || fail "interface was configured after the slot collision"
! grep -q '^pppd file ' "$LOG" || fail "PPPD launched after the slot collision"
echo 'PPPoE-MWAN checks configured slots again after old-interface cleanup: PASS'

# New devices receive and read back the helper tag before MAC configuration.
reset
export TEST_PPP_NUM=1
run
[ "$RC" -eq 0 ] || fail "new macvlan tagged startup status $RC"
[ "$(cat "$SYS_NET/macvlan1/ifalias")" = 'padavan-pppoe-mwan-v1:macvlan1' ] || fail "new helper macvlan alias missing"
grep -q '^pppd file .*options.wan0' "$LOG" || fail "PPPD did not launch after verified alias"
echo 'PPPoE-MWAN tags new macvlans before configuration and PPPD: PASS'

# Failed alias readback rolls back only the exact link created by this attempt.
reset
export TEST_PPP_NUM=1 FAIL_IFALIAS=macvlan1
run
[ "$RC" -ne 0 ] || fail "startup accepted a new macvlan with invalid alias readback"
[ ! -e "$SYS_NET/macvlan1" ] || fail "unverified new macvlan was not rolled back"
! grep -q '^ifconfig macvlan1 ' "$LOG" || fail "unverified macvlan was configured"
! grep -q '^pppd file ' "$LOG" || fail "PPPD launched for unverified macvlan"
grep -Fqx 'ip link del macvlan1' "$LOG" || fail "alias failure did not delete the newly created link"
echo 'PPPoE-MWAN rolls back new macvlans when alias readback fails: PASS'

# An exact alias and kernel kind authorize deletion.
reset
fixture_owned_macvlan macvlan12
run_cleanup
[ "$RC" -eq 0 ] && [ ! -e "$SYS_NET/macvlan12" ] || fail "tag-owned interface cleanup failed"
echo 'PPPoE-MWAN cleanup removes an exactly tagged macvlan: PASS'

# Legacy association is accepted only with exact nic and private file metadata.
reset
fixture_macvlan macvlan13
fixture_legacy_options macvlan13 12
run_cleanup
[ "$RC" -eq 0 ] && [ ! -e "$SYS_NET/macvlan13" ] || fail "verified legacy interface cleanup failed"
echo 'PPPoE-MWAN cleanup removes legacy macvlan with exact private nic association: PASS'

# A non-empty foreign alias always overrides an otherwise matching old file.
reset
fixture_macvlan macvlan14
printf 'foreign-owner\n' > "$SYS_NET/macvlan14/ifalias"
fixture_legacy_options macvlan14 13
run_cleanup
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan14" ] || fail "cleanup deleted a foreign-aliased macvlan"
! grep -Fqx 'ip link del macvlan14' "$LOG" || fail "foreign alias reached delete"
echo 'PPPoE-MWAN cleanup preserves macvlans carrying foreign aliases: PASS'

# Unassociated or mismatched nic records never prove ownership.
reset
fixture_macvlan macvlan15
printf 'nic-eth3\n' > "$OPTIONS/options.wan14"
chmod 600 "$OPTIONS/options.wan14"
run_cleanup
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan15" ] || fail "cleanup accepted a mismatched nic association"
! grep -Fqx 'ip link del macvlan15' "$LOG" || fail "mismatched nic association reached delete"
echo 'PPPoE-MWAN cleanup preserves untagged macvlans with mismatched nic association: PASS'

# Group/world-readable PPP credential files are not valid legacy ownership proof.
reset
fixture_macvlan macvlan16
fixture_legacy_options macvlan16 15
chmod 644 "$OPTIONS/options.wan15"
run_cleanup
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan16" ] || fail "cleanup accepted an insecure legacy options file"
! grep -Fqx 'ip link del macvlan16' "$LOG" || fail "insecure options association reached delete"
echo 'PPPoE-MWAN cleanup preserves untagged macvlans with insecure options files: PASS'

# A same-name ethernet device is preserved even if the options file looks right.
reset
fixture_other_link macvlan17
fixture_legacy_options macvlan17 16
run_cleanup
[ "$RC" -ne 0 ] && [ -d "$SYS_NET/macvlan17" ] || fail "cleanup deleted a non-macvlan collision"
! grep -Fqx 'ip link del macvlan17' "$LOG" || fail "non-macvlan collision reached delete"
echo 'PPPoE-MWAN cleanup preserves non-macvlan reserved-name collisions: PASS'

reset
printf 'aa:bb:cc:dd:ee:11\n' > "$SYS_NET/eth3/address"
run
[ "$RC" -eq 0 ] || fail "parent-MAC collision avoidance status $RC"
grep -Fqx 'ifconfig macvlan1 hw ether aa:bb:cc:dd:ee:12' "$LOG" || fail "first macvlan reused parent MAC"
grep -Fqx 'ifconfig macvlan2 hw ether aa:bb:cc:dd:ee:13' "$LOG" || fail "second macvlan suffix was not kept unique"
echo 'PPPoE-MWAN avoids reusing a parent MAC suffix: PASS'

reset
printf 'aa:bb:cc:dd:ee:10\n' > "$SYS_NET/eth3/address"
run
[ "$RC" -eq 0 ] || fail "reserved-suffix parent status $RC"
grep -Fqx 'ifconfig macvlan1 hw ether aa:bb:cc:dd:ee:11' "$LOG" || fail "reserved parent suffix changed the base sequence"
grep -Fqx 'ifconfig macvlan2 hw ether aa:bb:cc:dd:ee:12' "$LOG" || fail "reserved parent suffix caused duplicate allocation"
echo 'PPPoE-MWAN preserves the virtual MAC sequence for an unused parent suffix: PASS'

reset; export TEST_USER="edison'lab\wan" TEST_PASS="pass with\slash"; run
[ "$RC" -eq 0 ] || fail "quoted credential status $RC"
grep -Fqx "user 'edison\\'lab\\\\wan'" "$OPTIONS/options.wan0" || fail "username escaping incorrect"
grep -Fqx "password 'pass with\\\\slash'" "$OPTIONS/options.wan0" || fail "password escaping incorrect"
echo 'PPPoE-MWAN quotes PPP credentials without altering their value: PASS'

reset; export TEST_USER=$'invalid\nplugin bad'; run
[ "$RC" -ne 0 ] || fail "newline credential accepted"
! grep -q '^pppd file ' "$LOG" || fail "PPPD launched after newline rejection"
[ ! -e "$OPTIONS/options.wan0" ] || fail "options published after invalid credential"
echo 'PPPoE-MWAN rejects line-injected PPP credentials before launch: PASS'

reset; export TEST_PASS=$'invalid\tcontrol'; run
[ "$RC" -ne 0 ] || fail "control password accepted"
! grep -q '^pppd file ' "$LOG" || fail "PPPD launched after control rejection"
echo 'PPPoE-MWAN rejects control-character credentials: PASS'

reset; export FAIL_PPPD_FILE=options.wan0; run
[ "$RC" -eq 42 ] || fail "first PPPD failure masked ($RC)"
[ "$(grep -c '^pppd file ' "$LOG")" -eq 2 ] || fail "later PPPD was not attempted"
echo 'PPPoE-MWAN preserves first PPPD launch failure after later success: PASS'

reset; export FAIL_IP_ADD=macvlan1; run
[ "$RC" -eq 31 ] || fail "macvlan creation status $RC"
! grep -q 'ifconfig macvlan1 ' "$LOG" || fail "ifconfig ran after create failure"
! grep -q 'pppd file .*options.wan0' "$LOG" || fail "PPPD launched for uncreated macvlan"
grep -q 'pppd file .*options.wan1' "$LOG" || fail "second interface not attempted"
echo 'PPPoE-MWAN gates dependent setup and preserves interface failure: PASS'

reset; export FAIL_IFCONFIG=macvlan1:up; run
[ "$RC" -eq 32 ] || fail "ifconfig status $RC"
! grep -q 'pppd file .*options.wan0' "$LOG" || fail "PPPD launched after interface-up failure"
echo 'PPPoE-MWAN does not launch PPPD on a failed macvlan: PASS'

check_nvram_failure() {
  local key=$1 status=$2
  reset
  mkdir -p "$SYS_NET/macvlan7"
  printf '%s\n' 'preserve-nvram-failure-state' > "$OPTIONS/options.wan7"
  export FAIL_NVRAM="$key" FAIL_NVRAM_STATUS="$status"
  run_preflight
  [ "$RC" -eq "$status" ] || fail "preflight snapshot read failed with $RC, expected $status for $key"
  [ "$(cat "$NVRAM_LOG")" = "$EXPECTED_MWAN_SNAPSHOT" ] || fail "preflight $key failure did not use exactly one ordered snapshot"
  [ ! -s "$LOG" ] || fail "preflight $key read failure reached network or PPPD side effects: $(cat "$LOG")"
  [ -d "$SYS_NET/macvlan7" ] || fail "preflight $key read failure removed an existing interface"
  [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-nvram-failure-state' ] || fail "preflight $key read failure removed existing PPP options"

  reset
  mkdir -p "$SYS_NET/macvlan7"
  printf '%s\n' 'preserve-launch-snapshot-failure' > "$OPTIONS/options.wan7"
  export FAIL_NVRAM="$key" FAIL_NVRAM_STATUS="$status"
  run
  [ "$RC" -eq "$status" ] || fail "$key snapshot read returned $RC, expected $status"
  [ "$(cat "$NVRAM_LOG")" = "$EXPECTED_MWAN_SNAPSHOT" ] || fail "$key failure did not use exactly one ordered snapshot"
  [ ! -s "$LOG" ] || fail "$key read failure reached network or PPPD side effects: $(cat "$LOG")"
  [ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-launch-snapshot-failure' ] || fail "$key snapshot read failure damaged existing session state"
  [ ! -e "$OPTIONS/options.wan0" ] && [ ! -e "$OPTIONS/options.wan1" ] || fail "$key read failure published PPP options"
}
check_nvram_failure pppoesync_enable 41
check_nvram_failure pppoe_num 42
check_nvram_failure vlan_filter 43
check_nvram_failure vlan_vid_cpu 44
check_nvram_failure wan_pppoe_username 45
check_nvram_failure wan_pppoe_passwd 46
check_nvram_failure wan_pppoe_mtu 47
check_nvram_failure wan_pppoe_mru 48
echo "PPPoE-MWAN preflight and startup checked NVRAM failures preserve prior sessions and fail closed: PASS"

check_malformed_snapshot() {
  local snapshot=$1
  reset
  mkdir -p "$SYS_NET/macvlan7"
  printf '%s\n' 'preserve-malformed-snapshot-state' > "$OPTIONS/options.wan7"
  export TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=1 TEST_SNAPSHOT_OUTPUT_OVERRIDE="$snapshot"
  run_preflight
  [ "$RC" -eq 2 ] || fail "preflight accepted malformed NVRAM snapshot: $snapshot"
  [ ! -s "$LOG" ] || fail "malformed preflight snapshot reached network side effects"
  [ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-malformed-snapshot-state' ] || fail "malformed preflight snapshot damaged existing session state"

  reset
  mkdir -p "$SYS_NET/macvlan7"
  printf '%s\n' 'preserve-malformed-launch-snapshot' > "$OPTIONS/options.wan7"
  export TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED=1 TEST_SNAPSHOT_OUTPUT_OVERRIDE="$snapshot"
  run
  [ "$RC" -eq 2 ] || fail "startup accepted malformed NVRAM snapshot: $snapshot"
  [ ! -s "$LOG" ] || fail "malformed startup snapshot reached network or PPPD side effects"
  [ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-malformed-launch-snapshot' ] || fail "malformed startup snapshot damaged existing session state"
  [ ! -e "$OPTIONS/options.wan0" ] && [ ! -e "$OPTIONS/options.wan1" ] || fail "malformed startup snapshot published PPP options"
  unset TEST_SNAPSHOT_OUTPUT_OVERRIDE_ENABLED TEST_SNAPSHOT_OUTPUT_OVERRIDE
}
check_malformed_snapshot '-:-'
check_malformed_snapshot '!:-:-:-:-:-:-:-'
check_malformed_snapshot '-:::-:-:-:-:-'
check_malformed_snapshot '-:-:-:-:-:-:-:-:-'
echo 'PPPoE-MWAN rejects truncated, invalid-base64, empty-field and extra-field snapshots before side effects: PASS'

reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-invalid-count-state' > "$OPTIONS/options.wan7"
export TEST_PPP_NUM=not-a-number
run_preflight
[ "$RC" -eq 2 ] || fail "preflight accepted invalid PPP count (status $RC)"
[ ! -s "$LOG" ] || fail "invalid PPP count preflight changed network state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-invalid-count-state' ] || fail "invalid PPP count preflight damaged old session state"
echo 'PPPoE-MWAN preflight rejects invalid PPP count before replacing existing sessions: PASS'

reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-invalid-user-state' > "$OPTIONS/options.wan7"
export TEST_USER=$'invalid\nplugin bad'
run_preflight
[ "$RC" -eq 2 ] || fail "preflight accepted line-injected PPP username (status $RC)"
[ ! -s "$LOG" ] || fail "invalid username preflight changed network state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-invalid-user-state' ] || fail "invalid username preflight damaged old session state"
echo 'PPPoE-MWAN preflight rejects unsafe credentials before replacing existing sessions: PASS'

# A line-injected PPP password must be rejected just like a username before
# the current session's interface and options file are replaced.
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-invalid-password-state' > "$OPTIONS/options.wan7"
TEST_PASS="$(printf 'invalid\nplugin bad')"
export TEST_PASS
run_preflight
[ "$RC" -eq 2 ] || fail "preflight accepted line-injected PPP password (status $RC)"
[ ! -s "$LOG" ] || fail "invalid password preflight changed network state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-invalid-password-state' ] || fail "invalid password preflight damaged old session state"
echo 'PPPoE-MWAN preflight rejects unsafe password before replacing existing sessions: PASS'

# Invalid VLAN selection must fail before replacing an existing session.
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-invalid-vlan-state' > "$OPTIONS/options.wan7"
export TEST_VLAN_ENABLE=1 TEST_VLAN_ID=../bad
run_preflight
[ "$RC" -eq 2 ] || fail "preflight accepted invalid VLAN selector (status $RC)"
[ ! -s "$LOG" ] || fail "invalid VLAN preflight changed network state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-invalid-vlan-state' ] || fail "invalid VLAN preflight damaged old session state"
echo 'PPPoE-MWAN preflight rejects invalid VLAN selector before replacing existing sessions: PASS'

# A missing selected parent-interface MAC must also preserve the old session.
reset
mkdir -p "$SYS_NET/macvlan7"
printf '%s\n' 'preserve-parent-mac-state' > "$OPTIONS/options.wan7"
rm -f "$SYS_NET/eth3/address"
run_preflight
[ "$RC" -ne 0 ] || fail "preflight accepted a missing parent-interface MAC"
[ ! -s "$LOG" ] || fail "missing parent MAC preflight changed network state"
[ -d "$SYS_NET/macvlan7" ] && [ "$(cat "$OPTIONS/options.wan7")" = 'preserve-parent-mac-state' ] || fail "missing parent MAC preflight damaged old session state"
echo 'PPPoE-MWAN preflight rejects missing parent MAC before replacing existing sessions: PASS'

# Retain the original normal-start invalid-count regression as a separate case.
reset; export TEST_PPP_NUM=not-a-number; run
[ "$RC" -eq 2 ] || fail "invalid PPP count status $RC"
! grep -q '^ip link add ' "$LOG" || fail "interface changed with invalid count"
echo 'PPPoE-MWAN validates PPP count before interface changes: PASS'

reset; export TEST_VLAN_ENABLE=1 TEST_VLAN_ID=../bad; run
[ "$RC" -eq 2 ] || fail "invalid VLAN status $RC"
! grep -q '^ip link add ' "$LOG" || fail "interface changed with invalid VLAN"
echo 'PPPoE-MWAN validates VLAN interface input: PASS'

reset; export TEST_SYNC=1 TEST_PPP_NUM=1; run
[ "$RC" -eq 0 ] || fail "sync PPP status $RC"
grep -Fqx 'syncppp 1' "$OPTIONS/options.wan0" || fail "syncppp option missing"
grep -Fqx 'linkname wan0' "$OPTIONS/options.wan0" || fail "linkname mismatch"
grep -Fqx 'ipparam 1' "$OPTIONS/options.wan0" || fail "sync PPP callback generation missing"
echo 'PPPoE-MWAN sync mode keeps per-session link identity: PASS'

reset
printf '%s\n' 'do not follow this symlink' > "$T/victim"
ln -s "$T/victim" "$OPTIONS/options.wan0"
run
[ "$RC" -eq 0 ] || fail "startup did not reconcile a stale symlink options path"
[ ! -L "$OPTIONS/options.wan0" ] || fail "startup retained a stale credential-file symlink"
[ -f "$OPTIONS/options.wan0" ] || fail "startup did not publish a regular replacement options file"
[ "$(cat "$T/victim")" = 'do not follow this symlink' ] || fail "startup cleanup followed a credential-file symlink"
grep -q 'pppd file .*options.wan0' "$LOG" || fail "PPPD did not launch with the replacement regular options file"
echo 'PPPoE-MWAN unlinks stale credential symlinks without following targets before replacement: PASS'
# Startup reconciliation fails closed on a stale non-regular credential path:
# do not create any new macvlans or launch any PPPD until it is removed.
reset
mkdir "$OPTIONS/options.wan0"
run
[ "$RC" -ne 0 ] || fail "startup accepted a directory at the managed options path"
[ -d "$OPTIONS/options.wan0" ] || fail "startup removed or replaced a non-regular options directory"
[ -z "$(find "$OPTIONS/options.wan0" -mindepth 1 -print -quit)" ] || fail "startup wrote credentials inside the directory"
! grep -q '^ip link add ' "$LOG" || fail "startup created macvlans before stale credential cleanup completed"
! grep -q '^pppd file ' "$LOG" || fail "startup launched PPPD after stale credential cleanup failed"
echo 'PPPoE-MWAN fails closed on stale non-regular credential paths before creating interfaces or launching PPPD: PASS'

# Keep removing other files even when one managed path is unsafe.
rmdir "$OPTIONS/options.wan0" || fail "previous path-safety test did not leave its empty directory"
reset
mkdir "$OPTIONS/options.wan0"
printf '%s\n' 'independent-password' > "$OPTIONS/options.wan1"
run_cleanup
[ "$RC" -ne 0 ] || fail "cleanup-only mode accepted a directory as a credential file"
[ -d "$OPTIONS/options.wan0" ] || fail "cleanup-only mode removed a non-regular options directory"
[ ! -e "$OPTIONS/options.wan1" ] || fail "cleanup-only mode skipped an independent regular credential file"
[ ! -s "$NVRAM_LOG" ] || fail "non-regular cleanup path caused an NVRAM read"
! grep -q '^pppd ' "$LOG" || fail "non-regular cleanup path launched PPPD"
echo 'PPPoE-MWAN credential cleanup refuses non-regular paths and continues independent removals: PASS'
