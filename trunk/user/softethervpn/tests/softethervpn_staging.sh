#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/softethervpn/softethervpn.sh"
MAKEFILE="$ROOT/trunk/user/softethervpn/Makefile"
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
    /^func_exec_dir_validate\(\)$/ || /^func_exec_dir_prepare\(\)$/ || /^func_install_exec_link\(\)$/ || /^func_copy_config_if_present\(\)$/ || /^func_cleanup_config_stage\(\)$/ || /^func_save_config_if_present\(\)$/ || /^func_start\(\)\{/ { capture = 1 }
    capture { print }
    capture && /^}$/ { capture = 0; found++ }
    END { if (found != 7) exit 1 }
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


# Persistent config saves must publish complete private copies and preserve the last-good file on errors.
vpn_conf="$TMP/persistent"
vpn_exec_dir="$TMP/runtime-config"
mkdir "$vpn_conf" "$vpn_exec_dir"
printf 'new-runtime-config\n' > "$vpn_exec_dir/vpn_client.config"
printf 'old-persistent-config\n' > "$vpn_conf/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_CP=0
SOFTETHERVPN_TEST_FAIL_CHMOD=0
SOFTETHERVPN_TEST_FAIL_MV=0
SOFTETHERVPN_TEST_STAGE_MODE_LOG="$TMP/config-stage-modes.log"
: > "$SOFTETHERVPN_TEST_STAGE_MODE_LOG"

cp()
{
	if [ "$SOFTETHERVPN_TEST_FAIL_CP" = "1" ]; then
		printf 'partial-copy\n' > "$3"
		return 81
	fi
	command cp "$@"
}
chmod()
{
	if [ "$SOFTETHERVPN_TEST_FAIL_CHMOD" = "1" ]; then
		return 82
	fi
	command chmod "$@"
}
mv()
{
	if [ "$SOFTETHERVPN_TEST_FAIL_MV" = "1" ]; then
		return 83
	fi
	command mv "$@"
}
mkdir()
{
	if command mkdir "$@"; then
		case "$1" in
			"$vpn_conf"/.vpn_client.config.save.*|"$vpn_exec_dir"/.vpn_client.config.start.*)
				if [ -n "$SOFTETHERVPN_TEST_STAGE_MODE_LOG" ]; then
					/usr/bin/stat -c '%a' "$1" >> "$SOFTETHERVPN_TEST_STAGE_MODE_LOG" || return $?
				fi
				;;
		esac
	else
		mkdir_status=$?
		return "$mkdir_status"
	fi
}

# Runtime executable installation must stage a new link before replacing the
# old file/link, preserving the working executable across ln and mv failures.
LINK_SOURCE="$TMP/softether-executable"
LINK_TARGET="$vpn_exec_dir/vpnclient"
printf 'new-runtime-executable\n' > "$LINK_SOURCE"
printf 'last-good-runtime-executable\n' > "$LINK_TARGET"
func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET" ||
	fail "atomic replacement of a regular runtime executable failed"
[ -L "$LINK_TARGET" ] || fail "runtime executable was not published as a symlink"
[ "$(readlink "$LINK_TARGET")" = "$LINK_SOURCE" ] ||
	fail "published runtime executable link has the wrong source"
[ ! -e "$vpn_exec_dir/.softethervpn-link.0" ] &&
[ ! -L "$vpn_exec_dir/.softethervpn-link.0" ] ||
	fail "temporary runtime executable link leaked after success"

# A planted temporary-link collision is skipped and never followed.
printf 'link-victim\n' > "$TMP/link-victim"
ln -s "$TMP/link-victim" "$vpn_exec_dir/.softethervpn-link.0"
func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET" ||
	fail "runtime executable link allocator did not skip a collision"
[ -L "$vpn_exec_dir/.softethervpn-link.0" ] ||
	fail "temporary-link collision was modified"
[ "$(cat "$TMP/link-victim")" = "link-victim" ] ||
	fail "temporary-link collision victim was modified"
[ ! -e "$vpn_exec_dir/.softethervpn-link.1" ] &&
[ ! -L "$vpn_exec_dir/.softethervpn-link.1" ] ||
	fail "temporary runtime executable link leaked after collision retry"
rm -f "$vpn_exec_dir/.softethervpn-link.0"

# Failure to create or publish the temporary link preserves the active link.
ln()
{
	return 86
}
if func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET"; then
	fail "accepted a temporary runtime ln failure"
fi
unset -f ln
[ "$(readlink "$LINK_TARGET")" = "$LINK_SOURCE" ] ||
	fail "ln failure destroyed the previous runtime executable link"

SOFTETHERVPN_TEST_FAIL_MV=1
if func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET"; then
	fail "accepted a runtime link publication failure"
fi
SOFTETHERVPN_TEST_FAIL_MV=0
[ "$(readlink "$LINK_TARGET")" = "$LINK_SOURCE" ] ||
	fail "mv failure destroyed the previous runtime executable link"
if find "$vpn_exec_dir" -mindepth 1 -maxdepth 1 -name '.softethervpn-link.*' -print | grep -q .; then
	fail "temporary runtime executable link leaked after failure"
fi

# Replacing a destination symlink must replace the link itself, not its victim.
rm -f "$LINK_TARGET"
ln -s "$TMP/link-victim" "$LINK_TARGET"
func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET" ||
	fail "atomic replacement of a runtime destination symlink failed"
[ "$(readlink "$LINK_TARGET")" = "$LINK_SOURCE" ] ||
	fail "destination symlink was not replaced by the new runtime link"
[ "$(cat "$TMP/link-victim")" = "link-victim" ] ||
	fail "old destination symlink victim was modified"

# Non-file targets fail closed and remain in place.
rm -f "$LINK_TARGET"
mkdir "$LINK_TARGET"
if func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET"; then
	fail "accepted a directory as a runtime executable target"
fi
[ -d "$LINK_TARGET" ] || fail "runtime target directory was replaced"
rmdir "$LINK_TARGET"

# mv treats a symlink-to-directory as a container, not as a file to replace.
mkdir "$TMP/link-directory-victim"
printf 'directory-sentinel\n' > "$TMP/link-directory-victim/sentinel"
ln -s "$TMP/link-directory-victim" "$LINK_TARGET"
if func_install_exec_link "$LINK_SOURCE" "$LINK_TARGET"; then
	fail "accepted a directory symlink as an executable target"
fi
[ -L "$LINK_TARGET" ] || fail "directory symlink target was replaced"
[ "$(readlink "$LINK_TARGET")" = "$TMP/link-directory-victim" ] ||
	fail "directory symlink target was redirected"
[ "$(cat "$TMP/link-directory-victim/sentinel")" = "directory-sentinel" ] ||
	fail "directory symlink victim was modified"
[ ! -e "$TMP/link-directory-victim/.softethervpn-link.0" ] &&
[ ! -L "$TMP/link-directory-victim/.softethervpn-link.0" ] ||
	fail "staged link was moved inside the directory symlink victim"
rm -f "$LINK_TARGET"

assert_no_config_stage()
{
	if find "$vpn_conf" -mindepth 1 -maxdepth 1 -type d -name '.vpn_client.config.save.*' -print | grep -q .; then
		fail "private persistent-configuration staging directory leaked"
	fi
}

func_save_config_if_present vpn_client.config || fail "atomic persistent-config save did not succeed"
[ "$(cat "$vpn_conf/vpn_client.config")" = "new-runtime-config" ] ||
	fail "successful save did not publish the runtime configuration"
[ "$(/usr/bin/stat -c '%a' "$vpn_conf/vpn_client.config")" = "600" ] ||
	fail "published persistent configuration is not mode 600"
assert_no_config_stage

# Simulate a partially written copy failure. The previous target must survive byte-for-byte.
printf 'last-good-after-copy-failure\n' > "$vpn_conf/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_CP=1
if func_save_config_if_present vpn_client.config; then
	fail "accepted a partially failed configuration copy"
fi
SOFTETHERVPN_TEST_FAIL_CP=0
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "new-runtime-config" ] ||
	fail "injected partial copy modified its source configuration"
[ "$(cat "$vpn_conf/vpn_client.config")" = "last-good-after-copy-failure" ] ||
	fail "copy failure destroyed the last-good persistent configuration"
assert_no_config_stage

# A protection failure must also leave the previous target untouched.
printf 'last-good-after-chmod-failure\n' > "$vpn_conf/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_CHMOD=1
if func_save_config_if_present vpn_client.config; then
	fail "accepted a persistent config chmod failure"
fi
SOFTETHERVPN_TEST_FAIL_CHMOD=0
[ "$(cat "$vpn_conf/vpn_client.config")" = "last-good-after-chmod-failure" ] ||
	fail "chmod failure destroyed the last-good persistent configuration"
assert_no_config_stage

# A failed final rename must not remove or truncate the last-good target.
printf 'last-good-after-rename-failure\n' > "$vpn_conf/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_MV=1
if func_save_config_if_present vpn_client.config; then
	fail "accepted a persistent config publication failure"
fi
SOFTETHERVPN_TEST_FAIL_MV=0
[ "$(cat "$vpn_conf/vpn_client.config")" = "last-good-after-rename-failure" ] ||
	fail "rename failure destroyed the last-good persistent configuration"
assert_no_config_stage

# An existing symlink target is rejected without following or replacing its victim.
printf 'persistent-symlink-victim\n' > "$TMP/persistent-victim"
rm -f "$vpn_conf/vpn_client.config"
ln -s "$TMP/persistent-victim" "$vpn_conf/vpn_client.config"
if func_save_config_if_present vpn_client.config; then
	fail "accepted a symlink persistent configuration target"
fi
[ -L "$vpn_conf/vpn_client.config" ] || fail "persistent symlink target was replaced"
[ "$(cat "$TMP/persistent-victim")" = "persistent-symlink-victim" ] ||
	fail "persistent symlink victim was modified"
rm -f "$vpn_conf/vpn_client.config"
assert_no_config_stage

# Missing runtime configuration remains a no-op and preserves the persistent copy.
printf 'last-good-without-runtime-source\n' > "$vpn_conf/vpn_client.config"
rm -f "$vpn_exec_dir/vpn_client.config"
func_save_config_if_present vpn_client.config || fail "missing runtime config was not treated as a no-op"
[ "$(cat "$vpn_conf/vpn_client.config")" = "last-good-without-runtime-source" ] ||
	fail "missing runtime config changed the persistent copy"
printf 'new-runtime-config\n' > "$vpn_exec_dir/vpn_client.config"
assert_no_config_stage

# Exhaustion of all 32 private stage names must fail closed without changing the target.
SOFTETHERVPN_TEST_STAGE_MODE_LOG=
printf 'last-good-after-stage-exhaustion\n' > "$vpn_conf/vpn_client.config"
attempt=0
while [ "$attempt" -lt 32 ]; do
	mkdir "$vpn_conf/.vpn_client.config.save.$attempt"
	attempt=$((attempt + 1))
done
if func_save_config_if_present vpn_client.config; then
	fail "allocated a configuration stage after all 32 names collided"
fi
[ "$(cat "$vpn_conf/vpn_client.config")" = "last-good-after-stage-exhaustion" ] ||
	fail "stage-name exhaustion changed the last-good configuration"
[ "$(find "$vpn_conf" -mindepth 1 -maxdepth 1 -type d -name '.vpn_client.config.save.*' | wc -l)" -eq 32 ] ||
	fail "stage-name exhaustion changed a pre-existing collision"
rm -rf "$vpn_conf"/.vpn_client.config.save.*

[ "$(wc -l < "$TMP/config-stage-modes.log")" -eq 4 ] ||
	fail "expected all four allocated config staging directories to be recorded"
if grep -v '^700$' "$TMP/config-stage-modes.log" >/dev/null; then
	fail "persistent configuration staging directory was not mode 700"
fi
assert_no_config_stage


# Startup staging must also preserve the previous runtime copy until the full
# persistent replacement is protected and atomically renamed into place.
printf 'new-persistent-config\n' > "$vpn_conf/vpn_client.config"
printf 'old-runtime-config\n' > "$vpn_exec_dir/vpn_client.config"
SOFTETHERVPN_TEST_STAGE_MODE_LOG="$TMP/runtime-config-stage-modes.log"
: > "$SOFTETHERVPN_TEST_STAGE_MODE_LOG"
func_copy_config_if_present vpn_client.config || fail "atomic runtime-config staging failed"
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "new-persistent-config" ] ||
	fail "runtime config did not receive the persistent source"
[ "$(/usr/bin/stat -c '%a' "$vpn_exec_dir/vpn_client.config")" = "600" ] ||
	fail "published runtime config is not mode 600"

assert_no_runtime_config_stage()
{
	if find "$vpn_exec_dir" -mindepth 1 -maxdepth 1 -type d -name '.vpn_client.config.start.*' -print | grep -q .; then
		fail "private runtime-configuration staging directory leaked"
	fi
}
assert_no_runtime_config_stage

printf 'last-good-runtime-after-copy-failure\n' > "$vpn_exec_dir/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_CP=1
if func_copy_config_if_present vpn_client.config; then
	fail "accepted a partially failed runtime configuration copy"
fi
SOFTETHERVPN_TEST_FAIL_CP=0
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "last-good-runtime-after-copy-failure" ] ||
	fail "runtime copy failure destroyed the last-good runtime configuration"
[ "$(cat "$vpn_conf/vpn_client.config")" = "new-persistent-config" ] ||
	fail "runtime copy failure modified its persistent source"
assert_no_runtime_config_stage

printf 'last-good-runtime-after-chmod-failure\n' > "$vpn_exec_dir/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_CHMOD=1
if func_copy_config_if_present vpn_client.config; then
	fail "accepted a runtime configuration chmod failure"
fi
SOFTETHERVPN_TEST_FAIL_CHMOD=0
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "last-good-runtime-after-chmod-failure" ] ||
	fail "runtime chmod failure destroyed the last-good runtime configuration"
assert_no_runtime_config_stage

printf 'last-good-runtime-after-rename-failure\n' > "$vpn_exec_dir/vpn_client.config"
SOFTETHERVPN_TEST_FAIL_MV=1
if func_copy_config_if_present vpn_client.config; then
	fail "accepted a runtime configuration publication failure"
fi
SOFTETHERVPN_TEST_FAIL_MV=0
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "last-good-runtime-after-rename-failure" ] ||
	fail "runtime rename failure destroyed the last-good runtime configuration"
assert_no_runtime_config_stage

[ "$(wc -l < "$TMP/runtime-config-stage-modes.log")" -eq 4 ] ||
	fail "expected all four runtime staging directories to be recorded"
if awk 'NF && $1 != 700 { invalid = 1 } END { exit invalid }' "$TMP/runtime-config-stage-modes.log"; then
	:
else
	fail "runtime configuration staging directory was not mode 700"
fi

# Existing runtime symlinks are rejected without following or replacing victims.
printf 'runtime-symlink-victim\n' > "$TMP/runtime-victim"
rm -f "$vpn_exec_dir/vpn_client.config"
ln -s "$TMP/runtime-victim" "$vpn_exec_dir/vpn_client.config"
if func_copy_config_if_present vpn_client.config; then
	fail "accepted a symlink runtime configuration target"
fi
[ -L "$vpn_exec_dir/vpn_client.config" ] || fail "runtime symlink target was replaced"
[ "$(cat "$TMP/runtime-victim")" = "runtime-symlink-victim" ] ||
	fail "runtime symlink victim was modified"
rm -f "$vpn_exec_dir/vpn_client.config"
assert_no_runtime_config_stage

# Stop/save must validate the same private directory before consuming files.
grep -F 'func_exec_dir_validate || return $?' "$SOURCE" >/dev/null ||
  fail "stop path does not validate runtime-directory ownership"
grep -F 'func_exec_dir_validate || return $?' "$SOURCE" >/dev/null ||
  fail "save path does not validate runtime-directory ownership"
grep -F 'func_exec_dir_prepare || return $?' "$SOURCE" >/dev/null ||
  fail "start path does not prepare a private runtime directory"
grep -F 'mkdir -p $vpn_exec_dir' "$SOURCE" >/dev/null &&
  fail "unsafe mkdir -p runtime staging remains"

# Each daemon stages only its own config; vpncmd stages neither.
SOFTETHERVPN_TEST_STAGE_MODE_LOG=
SOFTETHERVPN_START_LOG="$TMP/start.log"
export SOFTETHERVPN_START_LOG
vpn_ro_dir="$TMP/start-romfs"
mkdir "$vpn_ro_dir"
for executable in vpnserver vpnclient vpncmd; do
  cat > "$vpn_ro_dir/$executable" <<'EOF'
#!/bin/sh
printf '%s:%s\n' "${0##*/}" "$*" >> "$SOFTETHERVPN_START_LOG"
EOF
  chmod 755 "$vpn_ro_dir/$executable"
done
: > "$vpn_ro_dir/hamcore.se2"

vpn_conf="$TMP/start-server-persist"
vpn_exec_dir="$TMP/start-server-runtime"
mkdir "$vpn_conf" "$vpn_exec_dir"
chmod 700 "$vpn_exec_dir"
printf 'server-config\n' > "$vpn_conf/vpn_server.config"
printf 'client-runtime-keep\n' > "$vpn_exec_dir/vpn_client.config"
printf 'client-symlink-victim\n' > "$TMP/client-config-victim"
ln -s "$TMP/client-config-victim" "$vpn_conf/vpn_client.config"
func_start vpnserver || fail "server start depended on unrelated client config"
[ "$(cat "$vpn_exec_dir/vpn_server.config")" = "server-config" ] ||
  fail "server startup did not stage its own configuration"
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "client-runtime-keep" ] ||
  fail "server startup changed the live client's runtime configuration"
[ -L "$vpn_conf/vpn_client.config" ] &&
[ "$(cat "$TMP/client-config-victim")" = "client-symlink-victim" ] ||
  fail "server startup accessed the unrelated client config"

vpn_conf="$TMP/start-client-persist"
vpn_exec_dir="$TMP/start-client-runtime"
mkdir "$vpn_conf" "$vpn_exec_dir"
chmod 700 "$vpn_exec_dir"
printf 'client-config\n' > "$vpn_conf/vpn_client.config"
printf 'server-runtime-keep\n' > "$vpn_exec_dir/vpn_server.config"
printf 'server-symlink-victim\n' > "$TMP/server-config-victim"
ln -s "$TMP/server-config-victim" "$vpn_conf/vpn_server.config"
func_start vpnclient || fail "client start depended on unrelated server config"
[ "$(cat "$vpn_exec_dir/vpn_client.config")" = "client-config" ] ||
  fail "client startup did not stage its own configuration"
[ "$(cat "$vpn_exec_dir/vpn_server.config")" = "server-runtime-keep" ] ||
  fail "client startup changed the live server's runtime configuration"
[ -L "$vpn_conf/vpn_server.config" ] &&
[ "$(cat "$TMP/server-config-victim")" = "server-symlink-victim" ] ||
  fail "client startup accessed the unrelated server config"

vpn_conf="$TMP/start-cmd-persist"
vpn_exec_dir="$TMP/start-cmd-runtime"
mkdir "$vpn_conf" "$vpn_exec_dir"
chmod 700 "$vpn_exec_dir"
printf 'cmd-client-victim\n' > "$TMP/cmd-client-victim"
printf 'cmd-server-victim\n' > "$TMP/cmd-server-victim"
ln -s "$TMP/cmd-client-victim" "$vpn_conf/vpn_client.config"
ln -s "$TMP/cmd-server-victim" "$vpn_conf/vpn_server.config"
func_start vpncmd || fail "vpncmd depended on daemon configuration files"
[ ! -e "$vpn_exec_dir/vpn_client.config" ] &&
[ ! -e "$vpn_exec_dir/vpn_server.config" ] ||
  fail "vpncmd staged a daemon configuration"
[ "$(cat "$TMP/cmd-client-victim")" = "cmd-client-victim" ] &&
[ "$(cat "$TMP/cmd-server-victim")" = "cmd-server-victim" ] ||
  fail "vpncmd accessed daemon config symlink targets"

# The fallback source download must retain wget's certificate verification.
if grep -F -- '--no-check-certificate' "$MAKEFILE" >/dev/null; then
  fail "SoftEther source download disables TLS certificate validation"
fi
grep -F 'SRC_URL = https://' "$MAKEFILE" >/dev/null ||
  fail "SoftEther source archive is not fetched over HTTPS"
grep -F '$(THISDIR)/download_source.sh "$(SRC_NAME).tar.gz" "$(SRC_URL)"' "$MAKEFILE" >/dev/null ||
  fail "SoftEther source download no longer uses the atomic verified downloader"

sh -n "$SOURCE"
echo "SoftEther per-service config isolation, vpncmd independence, runtime staging, atomic publication and verified source download regression: PASS"
