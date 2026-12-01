#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/softethervpn/softethervpn.sh"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/softethervpn-stage.XXXXXX")
HELPERS="$TMP/helpers.sh"
trap 'rm -rf "$TMP"' EXIT HUP INT TERM

fail()
{
  echo "SoftEther runtime staging regression: FAIL: $*" >&2
  exit 1
}

extract_helpers()
{
  awk '
    /^func_exec_dir_validate\(\)$/ || /^func_exec_dir_prepare\(\)$/ { capture = 1 }
    capture { print }
    capture && /^}$/ { capture = 0; found++ }
    END { if (found != 2) exit 1 }
  ' "$SOURCE" > "$HELPERS" || fail "could not extract runtime-directory helpers"
}

func_log()
{
  printf '%s\n' "$1" >> "$TMP/log"
}

# The CI runner is unprivileged; simulate only the ownership fields while
# retaining the real mode from stat. Production always uses the real stat.
SOFTETHERVPN_TEST_OWNER=0:0
stat()
{
  if [ "$1" = "-c" ] && [ "$2" = "%u:%g:%a" ] &&
     [ "$3" = "$vpn_exec_dir" ]; then
    actual_mode=$(/usr/bin/stat -c '%a' "$3") || return $?
    printf '%s:%s\n' "$SOFTETHERVPN_TEST_OWNER" "$actual_mode"
    return 0
  fi
  command stat "$@"
}

extract_helpers
. "$HELPERS"

# A newly created runtime directory is private from its first inode.
vpn_exec_dir="$TMP/runtime"
func_exec_dir_prepare || fail "could not create a fresh runtime directory"
[ -d "$vpn_exec_dir" ] || fail "runtime directory was not created"
[ ! -L "$vpn_exec_dir" ] || fail "fresh runtime directory became a symlink"
[ "$(/usr/bin/stat -c '%a' "$vpn_exec_dir")" = "700" ] ||
  fail "fresh runtime directory is not mode 700"

# Upgrade compatibility: the old launcher created root-owned 0755 paths.
rm -rf "$vpn_exec_dir"
mkdir "$vpn_exec_dir"
chmod 755 "$vpn_exec_dir"
func_exec_dir_prepare || fail "safe legacy root-owned directory was not tightened"
[ "$(/usr/bin/stat -c '%a' "$vpn_exec_dir")" = "700" ] ||
  fail "legacy runtime directory was not reduced to mode 700"

# Never take over an attacker-owned directory, even when it is mode 0700.
rm -rf "$vpn_exec_dir"
mkdir "$vpn_exec_dir"
chmod 700 "$vpn_exec_dir"
SOFTETHERVPN_TEST_OWNER=1000:1000
if func_exec_dir_prepare; then
  fail "accepted a non-root-owned runtime directory"
fi
[ "$(/usr/bin/stat -c '%a' "$vpn_exec_dir")" = "700" ] ||
  fail "ownership rejection changed the attacker-owned directory"
SOFTETHERVPN_TEST_OWNER=0:0

# A root-owned but group/other-writable directory is not safe to adopt.
rm -rf "$vpn_exec_dir"
mkdir "$vpn_exec_dir"
chmod 777 "$vpn_exec_dir"
if func_exec_dir_prepare; then
  fail "accepted a writable runtime directory"
fi
[ "$(/usr/bin/stat -c '%a' "$vpn_exec_dir")" = "777" ] ||
  fail "writable-directory rejection changed permissions"

# A symlink planted in /tmp must not be followed or chmodded.
rm -rf "$vpn_exec_dir"
mkdir "$TMP/victim"
printf 'sentinel\n' > "$TMP/victim/sentinel"
ln -s "$TMP/victim" "$vpn_exec_dir"
if func_exec_dir_prepare; then
  fail "accepted a pre-existing runtime-directory symlink"
fi
[ -L "$vpn_exec_dir" ] || fail "symlink fixture was unexpectedly replaced"
[ "$(cat "$TMP/victim/sentinel")" = "sentinel" ] ||
  fail "symlink target was modified"
[ "$(/usr/bin/stat -c '%a' "$TMP/victim")" = "755" ] ||
  fail "symlink target permissions were modified"

# A regular file occupying the runtime path also fails closed.
rm -f "$vpn_exec_dir"
printf 'sentinel-file\n' > "$vpn_exec_dir"
if func_exec_dir_prepare; then
  fail "accepted a regular file at the runtime-directory path"
fi
[ "$(cat "$vpn_exec_dir")" = "sentinel-file" ] ||
  fail "non-directory path was modified"

# Stop/save must validate the same private directory before consuming files.
grep -F 'func_exec_dir_validate || return $?' "$SOURCE" >/dev/null ||
  fail "stop path does not validate runtime-directory ownership"
grep -F 'func_exec_dir_validate || return $?' "$SOURCE" >/dev/null ||
  fail "save path does not validate runtime-directory ownership"
grep -F 'func_exec_dir_prepare || return $?' "$SOURCE" >/dev/null ||
  fail "start path does not prepare a private runtime directory"
grep -F 'mkdir -p $vpn_exec_dir' "$SOURCE" >/dev/null &&
  fail "unsafe mkdir -p runtime staging remains"

sh -n "$SOURCE"
echo "SoftEther runtime symlink, ownership, permission and lifecycle staging regression: PASS"
