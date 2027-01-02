#!/bin/sh
# Host regression for FRP's private runtime directory and config publication.
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-config-test.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM

# Import only the production helpers. Do not execute the ROMFS script's
# NVRAM lookups, killall, or daemon launch in this host-only test.
tr -d '\r' < "$repo_root/trunk/user/frp/frp_script.sh" |
	sed -n \
	-e '/^frp_read_enable_selectors()$/,/^}/p' \
	-e '/^frp_validate_credentials()$/,/^}/p' \
	-e '/^frp_prepare_runtime_dir()$/,/^}/p' \
	-e '/^frp_create_private_stage_dir()$/,/^}/p' \
	-e '/^frp_validate_config_target()$/,/^}/p' \
	-e '/^frp_validate_published_config()$/,/^}/p' \
	-e '/^frp_stage_client_config()$/,/^}/p' \
	-e '/^frp_stage_server_config()$/,/^}/p' \
	-e '/^frp_publish_staged_config()$/,/^}/p' \
	-e '/^frp_rollback_config_pair()$/,/^}/p' \
	-e '/^frp_publish_enabled_configs()$/,/^}/p' \
	-e '/^frp_cleanup_config_stages()$/,/^}/p' > "$test_root/helpers.sh"
. "$test_root/helpers.sh"

TEST_NVRAM_SNAPSHOT='MQ==:MA=='
TEST_NVRAM_SNAPSHOT_FAIL=0
TEST_NVRAM_READ_LOG="$test_root/nvram-reads"
: > "$TEST_NVRAM_READ_LOG"
nvram()
{
	[ "${1:-}" = get_snapshot_checked ] && [ "${2:-}" = -- ] &&
		[ "$#" -eq 4 ] && [ "$3" = frpc_enable ] &&
		[ "$4" = frps_enable ] || return 2
	printf '%s %s\n' "$3" "$4" >> "$TEST_NVRAM_READ_LOG"
	[ "$TEST_NVRAM_SNAPSHOT_FAIL" = 0 ] || return 73
	printf '%s\n' "$TEST_NVRAM_SNAPSHOT"
}

fail() { echo "FRP config regression: FAIL: $*" >&2; exit 1; }
expect_mode() {
	actual=$(stat -c '%a' "$1") || fail "cannot stat $1"
	[ "$actual" = "$2" ] || fail "$1 mode is $actual, expected $2"
}

# Both role selectors must arrive in one exact, transaction-backed response.
TEST_NVRAM_SNAPSHOT='MQ==:MA=='
: > "$TEST_NVRAM_READ_LOG"
frp_read_enable_selectors || fail "valid client-only snapshot was rejected"
[ "$frpc_enable" = 1 ] && [ "$frps_enable" = 0 ] || fail "client-only snapshot was decoded incorrectly"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
	fail "role selectors were not read in exactly one atomic snapshot"

TEST_NVRAM_SNAPSHOT='MA==:MQ=='
: > "$TEST_NVRAM_READ_LOG"
frp_read_enable_selectors || fail "valid server-only snapshot was rejected"
[ "$frpc_enable" = 0 ] && [ "$frps_enable" = 1 ] || fail "server-only snapshot was decoded incorrectly"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
	fail "server-only selectors were not read in one transaction"

TEST_NVRAM_SNAPSHOT_FAIL=1
: > "$TEST_NVRAM_READ_LOG"
if frp_read_enable_selectors; then fail "NVRAM snapshot transaction failure was accepted"; else status=$?; fi
[ "$status" -eq 73 ] || fail "atomic snapshot read failure status was lost"
[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
	fail "failed role snapshot was retried as separate key reads"
TEST_NVRAM_SNAPSHOT_FAIL=0

for invalid_snapshot in 'MQ==:-' 'MQ==:Mg==' 'MQ==:MA==:extra'; do
	TEST_NVRAM_SNAPSHOT=$invalid_snapshot
	: > "$TEST_NVRAM_READ_LOG"
	if frp_read_enable_selectors; then
		fail "malformed or missing-key selector snapshot was accepted: $invalid_snapshot"
	else
		status=$?
	fi
	[ "$status" -eq 1 ] || fail "malformed snapshot returned unexpected status"
	[ "$(cat "$TEST_NVRAM_READ_LOG")" = "frpc_enable frps_enable" ] ||
		fail "invalid selector snapshot caused additional NVRAM reads"
done
echo "FRP role selectors use one atomic NVRAM snapshot and reject invalid fields: PASS"

frpc_enable=1
frps_enable=1
frp_token='0123456789abcdef0123456789abcdef'
frp_dashboard_user='frp_operator'
frp_dashboard_password='A9b2C4d6E8f0G1h3J5k7'
frp_client_tmp=
frp_server_tmp=
frp_client_stage_dir=
frp_server_stage_dir=
frp_backup_dir=
frp_client_backup=
frp_server_backup=
frp_client_published=0
frp_server_published=0
frp_pair_transaction_active=0
frp_preserve_config_backups=0
frp_runtime_dir="$test_root/runtime"

# Reject the example/default credentials before creating any config.
frp_token='CHANGE_ME_TO_A_UNIQUE_RANDOM_TOKEN'
if frp_validate_credentials; then fail "example token was accepted"; fi
frp_token='0123456789abcdef0123456789abcdef'
frp_dashboard_user='admin'
if frp_validate_credentials; then fail "default Dashboard user was accepted"; fi
frp_dashboard_user='frp_operator'
frp_dashboard_password='CHANGE_ME_TO_A_UNIQUE_PASSWORD'
if frp_validate_credentials; then fail "example Dashboard password was accepted"; fi
frp_dashboard_password='A9b2C4d6E8f0G1h3J5k7'
frp_validate_credentials || fail "valid strong credentials were rejected"

# Directory must be real, root-owned in production, and private before staging.
mkdir "$frp_runtime_dir"
chmod 0777 "$frp_runtime_dir"
frp_prepare_runtime_dir "$frp_runtime_dir" "$(id -u)" ||
	fail "owned runtime directory was rejected"
expect_mode "$frp_runtime_dir" 700

mkdir "$test_root/real-dir"
ln -s "$test_root/real-dir" "$test_root/link-dir"
if frp_prepare_runtime_dir "$test_root/link-dir" "$(id -u)"; then
	fail "symlink runtime directory was accepted"
fi
[ -d "$test_root/real-dir" ] || fail "symlink referent was damaged"

# The numeric owner field is checked rather than assuming every existing
# directory under /tmp is safe just because it is a directory.
ls() {
	case "$2" in
		/tmp) printf 'drwxrwxrwt 12 0 0 4096 Jan 1 00:00 /tmp\n' ;;
		*) printf 'drwx------ 2 424242 424242 4096 Jan 1 00:00 %s\n' "$2" ;;
	esac
}
mkdir "$test_root/wrong-owner"
if frp_prepare_runtime_dir "$test_root/wrong-owner" "$(id -u)"; then
	fail "non-owner runtime directory was accepted"
fi
unset -f ls

# Exclusive mkdir allocation retries collisions, rejects unsafe prefixes, and
# creates a private directory without depending on BusyBox CONFIG_MKTEMP.
frp_collision_dir="$frp_runtime_dir/.frp-test-stage.${$}.0"
mkdir "$frp_collision_dir" || fail "could not prepare allocator collision"
frp_allocated_dir=$(frp_create_private_stage_dir "$frp_runtime_dir" "frp-test-stage") ||
	fail "private directory allocation failed after a name collision"
[ "$frp_allocated_dir" = "$frp_runtime_dir/.frp-test-stage.${$}.1" ] ||
	fail "allocator did not advance past its occupied first candidate"
expect_mode "$frp_allocated_dir" 700
rmdir "$frp_allocated_dir" "$frp_collision_dir"
if frp_create_private_stage_dir "$frp_runtime_dir" "../unsafe"; then
	fail "unsafe stage prefix was accepted"
fi

# Stage both enabled configs before publishing either one. Each file is 0600
# and is held inside its own mode-0700 private staging directory.
frp_prepare_runtime_dir "$frp_runtime_dir" "$(id -u)" ||
	fail "runtime directory was not reusable"
frp_stage_client_config || fail "client config staging failed"
frp_stage_server_config || fail "server config staging failed"
expect_mode "$frp_client_tmp" 600
expect_mode "$frp_server_tmp" 600
grep -Fqx "token = $frp_token" "$frp_client_tmp" ||
	fail "client token was not substituted into the staged config"
grep -Fqx "dashboard_user = $frp_dashboard_user" "$frp_server_tmp" ||
	fail "Dashboard user was not substituted into the staged config"
grep -Fqx "dashboard_pwd = $frp_dashboard_password" "$frp_server_tmp" ||
	fail "Dashboard password was not substituted into the staged config"

# launch mode accepts only private, owner-pinned, single-link regular config files.
frp_published_fixture="$frp_runtime_dir/myfrpc.ini"
printf 'published config\n' > "$frp_published_fixture"
chmod 0600 "$frp_published_fixture"
frp_validate_published_config "$frp_published_fixture" "$(id -u)" ||
	fail "valid private published config was rejected"
chmod 0644 "$frp_published_fixture"
if frp_validate_published_config "$frp_published_fixture" "$(id -u)"; then
	fail "world-readable published config was accepted"
fi
chmod 0600 "$frp_published_fixture"
ln "$frp_published_fixture" "$frp_runtime_dir/published-hardlink"
if frp_validate_published_config "$frp_published_fixture" "$(id -u)"; then
	fail "hard-linked published config was accepted"
fi
rm -f "$frp_runtime_dir/published-hardlink"
mv "$frp_published_fixture" "$frp_runtime_dir/published-target"
ln -s "$frp_runtime_dir/published-target" "$frp_published_fixture"
if frp_validate_published_config "$frp_published_fixture" "$(id -u)"; then
	fail "symlink published config was accepted"
fi
rm -f "$frp_published_fixture"
mv "$frp_runtime_dir/published-target" "$frp_published_fixture"
echo "FRP launch mode revalidates config ownership, privacy and link count: PASS"

# Same-directory rename replaces each complete config and keeps mode 0600.
printf 'old client config\n' > "$frp_runtime_dir/myfrpc.ini"
printf 'old server config\n' > "$frp_runtime_dir/myfrps.ini"
frp_publish_staged_config "$frp_client_tmp" "$frp_runtime_dir/myfrpc.ini" ||
	fail "client config publish failed"
frp_client_tmp=
frp_publish_staged_config "$frp_server_tmp" "$frp_runtime_dir/myfrps.ini" ||
	fail "server config publish failed"
frp_server_tmp=
expect_mode "$frp_runtime_dir/myfrpc.ini" 600
expect_mode "$frp_runtime_dir/myfrps.ini" 600
grep -Fqx "token = $frp_token" "$frp_runtime_dir/myfrpc.ini" ||
	fail "published client config is incomplete"
grep -Fqx "dashboard_pwd = $frp_dashboard_password" "$frp_runtime_dir/myfrps.ini" ||
	fail "published server config is incomplete"
frp_cleanup_config_stages
[ -z "$frp_client_stage_dir" ] && [ -z "$frp_server_stage_dir" ] ||
	fail "successful config publication leaked private staging directories"

# A destination directory can appear after pair preflight. Plain mv would
# treat it as a container and report successful publication; rollback must
# also refuse to move a recovery file into that directory.
printf 'last-good client before destination race\n' > "$frp_runtime_dir/myfrpc.ini"
printf 'last-good server before destination race\n' > "$frp_runtime_dir/myfrps.ini"
frp_client_tmp=
frp_server_tmp=
frp_stage_client_config || fail "destination-race client staging failed"
frp_stage_server_config || fail "destination-race server staging failed"
FRP_RACE_TARGET="$frp_runtime_dir/myfrps.ini"
MV_RACE_CREATED=0
mv()
{
	mv_destination=
	for mv_arg do mv_destination=$mv_arg; done
	if [ "$mv_destination" = "$FRP_RACE_TARGET" ] &&
	   [ "$MV_RACE_CREATED" -eq 0 ]; then
		command mkdir "$FRP_RACE_TARGET" || return $?
		printf 'raced destination directory\n' > "$FRP_RACE_TARGET/race-marker"
		MV_RACE_CREATED=1
	fi
	command mv "$@"
}
if frp_publish_enabled_configs; then
	fail "paired config publication accepted a destination directory created after preflight"
fi
unset -f mv
[ "$MV_RACE_CREATED" -eq 1 ] || fail "destination-directory race was not injected"
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client before destination race" ] ||
	fail "rollback did not restore the first config after the second destination race"
[ -d "$FRP_RACE_TARGET" ] || fail "raced destination directory was replaced"
[ "$(cat "$FRP_RACE_TARGET/race-marker")" = "raced destination directory" ] ||
	fail "raced destination directory contents were modified"
[ -f "$frp_server_backup" ] ||
	fail "failed rollback discarded the only previous server config"
[ "$(cat "$frp_server_backup")" = "last-good server before destination race" ] ||
	fail "failed rollback changed the retained server recovery config"
[ "$frp_preserve_config_backups" = "1" ] ||
	fail "failed rollback did not retain its private recovery directory"
frp_recovery_backup="$frp_server_backup"
frp_recovery_dir="$frp_backup_dir"
frp_cleanup_config_stages
[ -f "$frp_recovery_backup" ] ||
	fail "stage cleanup removed the only server recovery config"
rm -f "$FRP_RACE_TARGET/race-marker"
rmdir "$FRP_RACE_TARGET" || fail "could not remove injected destination directory"
command mv -fT "$frp_recovery_backup" "$FRP_RACE_TARGET" ||
	fail "manual recovery could not restore the retained server config"
[ "$(cat "$FRP_RACE_TARGET")" = "last-good server before destination race" ] ||
	fail "manual recovery restored incorrect server config"
rm -rf "$frp_recovery_dir"
frp_backup_dir=
frp_client_backup=
frp_server_backup=
frp_preserve_config_backups=0
frp_client_tmp=
frp_server_tmp=
frpc_enable=1
frps_enable=1
echo "FRP config publication rejects destination-directory races and preserves rollback backup: PASS"

# A private-directory allocation failure must preserve the last-good config.
printf 'last-good client config\n' > "$frp_runtime_dir/myfrpc.ini"
mkdir()
{
	case "$1" in
		"$frp_runtime_dir"/.frp-client-stage.*) return 1 ;;
	esac
	command mkdir "$@"
}
if frp_stage_client_config; then fail "private staging allocation failure was ignored"; fi
unset -f mkdir
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client config" ] ||
	fail "failed private allocation damaged last-good client config"
[ -z "$frp_client_tmp" ] && [ -z "$frp_client_stage_dir" ] ||
	fail "failed private allocation retained a staging path"

# A chmod failure discards its stage and leaves the live config untouched.
chmod() { return 1; }
if frp_stage_client_config; then fail "staged config chmod failure was ignored"; fi
unset -f chmod
frp_cleanup_config_stages
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client config" ] ||
	fail "chmod failure damaged last-good client config"
[ -z "$frp_client_tmp" ] && [ -z "$frp_client_stage_dir" ] ||
	fail "chmod failure retained a private staging path"

# A failed final rename preserves the existing live file.
frp_stage_client_config || fail "rename-failure fixture staging failed"
mv() { return 1; }
if frp_publish_staged_config "$frp_client_tmp" "$frp_runtime_dir/myfrpc.ini"; then
	fail "rename failure was reported as success"
fi
unset -f mv
frp_cleanup_config_stages
frp_client_tmp=
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client config" ] ||
	fail "failed rename damaged last-good client config"

# Paired backup allocation failure must not move either last-good config.
printf 'last-good client before backup failure\n' > "$frp_runtime_dir/myfrpc.ini"
printf 'last-good server before backup failure\n' > "$frp_runtime_dir/myfrps.ini"
frp_client_tmp=
frp_server_tmp=
frp_stage_client_config || fail "backup-allocation client staging failed"
frp_stage_server_config || fail "backup-allocation server staging failed"
mkdir()
{
	case "$1" in
		"$frp_runtime_dir"/.frp-config-backup.*) return 1 ;;
	esac
	command mkdir "$@"
}
if frp_publish_enabled_configs; then fail "paired backup allocation failure was ignored"; fi
unset -f mkdir
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client before backup failure" ] ||
	fail "backup allocation failure moved or changed the client config"
[ "$(cat "$frp_runtime_dir/myfrps.ini")" = "last-good server before backup failure" ] ||
	fail "backup allocation failure moved or changed the server config"
frp_cleanup_config_stages
echo "FRP private backup allocation failure preserves both live configs: PASS"

# A missing staged file rejected during preflight must not start rollback.
# Cover the missing client stage and missing server stage independently.
# Once the transaction flag is set, rollback treats an absent stage as a
# possibly consumed publication and can remove the corresponding live target.
for frp_missing_stage_role in client server; do
	printf 'last-good client before invalid stage (%s)\n' "$frp_missing_stage_role" > "$frp_runtime_dir/myfrpc.ini"
	printf 'last-good server before invalid stage (%s)\n' "$frp_missing_stage_role" > "$frp_runtime_dir/myfrps.ini"
	frp_client_tmp=
	frp_server_tmp=
	frp_stage_client_config || fail "invalid-stage client fixture staging failed"
	frp_stage_server_config || fail "invalid-stage server fixture staging failed"
	case "$frp_missing_stage_role" in
		client) rm -f "$frp_client_tmp" ;;
		server) rm -f "$frp_server_tmp" ;;
	esac
	if frp_publish_enabled_configs; then
		fail "missing $frp_missing_stage_role stage was reported as a successful pair publication"
	fi
	precleanup_transaction_active=$frp_pair_transaction_active
	frp_cleanup_config_stages
	[ -f "$frp_runtime_dir/myfrpc.ini" ] &&
		[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client before invalid stage ($frp_missing_stage_role)" ] ||
		fail "missing $frp_missing_stage_role stage caused cleanup to delete or change the last-good client config"
	[ -f "$frp_runtime_dir/myfrps.ini" ] &&
		[ "$(cat "$frp_runtime_dir/myfrps.ini")" = "last-good server before invalid stage ($frp_missing_stage_role)" ] ||
		fail "missing $frp_missing_stage_role stage caused cleanup to delete or change the last-good server config"
	[ "$precleanup_transaction_active" = "0" ] ||
		fail "missing $frp_missing_stage_role stage activated rollback before preflight completed"
done
echo "FRP invalid paired-stage preflight preserves both last-good configs: PASS"

# A failure of the second publish rename must restore both last-good files.
printf 'last-good client pair\n' > "$frp_runtime_dir/myfrpc.ini"
printf 'last-good server pair\n' > "$frp_runtime_dir/myfrps.ini"
frp_client_tmp=
frp_server_tmp=
frp_stage_client_config || fail "paired client staging failed"
frp_stage_server_config || fail "paired server staging failed"
MV_CALLS=0
mv()
{
	MV_CALLS=$((MV_CALLS + 1))
	if [ "$MV_CALLS" -eq 4 ]; then
		return 1
	fi
	command mv "$@"
}
if frp_publish_enabled_configs; then
	fail "second config rename failure was reported as success"
fi
unset -f mv
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "last-good client pair" ] ||
	fail "second rename failure did not restore the client config"
[ "$(cat "$frp_runtime_dir/myfrps.ini")" = "last-good server pair" ] ||
	fail "second rename failure did not restore the server config"
[ "$frp_preserve_config_backups" = "0" ] ||
	fail "successful rollback incorrectly retained recovery backups"
frp_cleanup_config_stages

# A failed restoration must retain the private old-config backup for manual recovery.
printf 'recoverable client pair\n' > "$frp_runtime_dir/myfrpc.ini"
printf 'recoverable server pair\n' > "$frp_runtime_dir/myfrps.ini"
chmod 0600 "$frp_runtime_dir/myfrpc.ini" "$frp_runtime_dir/myfrps.ini"
frp_client_tmp=
frp_server_tmp=
frp_stage_client_config || fail "recovery-failure client staging failed"
frp_stage_server_config || fail "recovery-failure server staging failed"
MV_CALLS=0
mv()
{
	MV_CALLS=$((MV_CALLS + 1))
	# Fail the second publication and then fail restoring the old client file.
	if [ "$MV_CALLS" -eq 4 ] || [ "$MV_CALLS" -eq 5 ]; then
		return 1
	fi
	command mv "$@"
}
if frp_publish_enabled_configs; then
	fail "incomplete pair rollback was reported as success"
fi
unset -f mv
[ "$frp_preserve_config_backups" = "1" ] ||
	fail "failed rollback did not request backup preservation"
[ "$frp_pair_transaction_active" = "0" ] ||
	fail "failed rollback left the transaction marked active"
[ -f "$frp_client_backup" ] ||
	fail "failed client restoration lost its private recovery backup"
[ "$(cat "$frp_client_backup")" = "recoverable client pair" ] ||
	fail "failed client restoration changed the recovery backup"
[ -d "$frp_backup_dir" ] ||
	fail "failed rollback removed the private backup directory"
[ "$(cat "$frp_runtime_dir/myfrps.ini")" = "recoverable server pair" ] ||
	fail "rollback did not continue restoring the independent server backup"
frp_recovery_backup="$frp_client_backup"
frp_recovery_dir="$frp_backup_dir"
frp_cleanup_config_stages
[ -f "$frp_recovery_backup" ] ||
	fail "EXIT cleanup deleted the only recoverable old client config"
[ ! -e "$frp_server_tmp" ] ||
	fail "EXIT cleanup leaked the unconsumed server stage"
# Complete manual recovery so later cases start from a clean fixture.
command mv "$frp_recovery_backup" "$frp_runtime_dir/myfrpc.ini" ||
	fail "manual recovery fixture could not restore the retained backup"
rm -rf "$frp_recovery_dir"
frp_backup_dir=
frp_preserve_config_backups=0


# When neither old file existed, failed publication must remove the new file.
rm -f "$frp_runtime_dir/myfrpc.ini" "$frp_runtime_dir/myfrps.ini"
frp_stage_client_config || fail "absent-pair client staging failed"
frp_stage_server_config || fail "absent-pair server staging failed"
MV_CALLS=0
mv()
{
	MV_CALLS=$((MV_CALLS + 1))
	if [ "$MV_CALLS" -eq 2 ]; then
		return 1
	fi
	command mv "$@"
}
if frp_publish_enabled_configs; then
	fail "second rename failure for absent pair was reported as success"
fi
unset -f mv
[ ! -e "$frp_runtime_dir/myfrpc.ini" ] ||
	fail "rollback left a newly-created client config"
[ ! -e "$frp_runtime_dir/myfrps.ini" ] ||
	fail "rollback left a newly-created server config"
frp_cleanup_config_stages

# EXIT cleanup restores a backup when a signal interrupts publication.
rm -f "$frp_runtime_dir/myfrpc.ini" "$frp_runtime_dir/myfrps.ini"
frp_backup_dir="$frp_runtime_dir/.frp-config-backup-test"
mkdir "$frp_backup_dir"
printf 'recover-after-interrupt\n' > "$frp_backup_dir/client.previous"
chmod 0600 "$frp_backup_dir/client.previous"
frp_client_backup="$frp_backup_dir/client.previous"
frp_server_backup="$frp_backup_dir/server.previous"
frp_client_tmp="$frp_runtime_dir/.missing-client-stage"
frp_server_tmp=
frp_client_published=0
frp_server_published=0
frp_pair_transaction_active=1
frp_preserve_config_backups=1
frp_cleanup_config_stages
[ "$(cat "$frp_runtime_dir/myfrpc.ini")" = "recover-after-interrupt" ] ||
	fail "EXIT cleanup did not restore the interrupted config backup"
[ ! -e "$frp_backup_dir" ] || fail "successful interrupt recovery left its backup directory"

# Refuse a symlink or non-regular live config target without touching its referent.
rm -f "$frp_runtime_dir/myfrpc.ini"
printf 'untouched referent\n' > "$test_root/referent"
ln -s "$test_root/referent" "$frp_runtime_dir/myfrpc.ini"
if frp_validate_config_target "$frp_runtime_dir/myfrpc.ini"; then
	fail "symlink config target was accepted"
fi
[ "$(cat "$test_root/referent")" = "untouched referent" ] ||
	fail "symlink target referent was modified"
rm -f "$frp_runtime_dir/myfrpc.ini"
mkdir "$frp_runtime_dir/myfrpc.ini"
if frp_validate_config_target "$frp_runtime_dir/myfrpc.ini"; then
	fail "directory config target was accepted"
fi

frp_cleanup_config_stages
echo "FRP private runtime directory and credential config publication: PASS"
echo "FRP paired second-rename failure restores existing last-good configs: PASS"
echo "FRP paired second-rename failure removes originally absent configs: PASS"
echo "FRP failed rollback retains private recovery backups: PASS"
echo "FRP interrupted publication restores private backup on EXIT: PASS"
echo "FRP failed staging/rename preserves last-good config: PASS"
echo "FRP rejects symlink and non-regular runtime paths: PASS"
