#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
helper="$script_dir/../files/sbin/optware_lifecycle_lock.sh"
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/padavan-optware-startup.XXXXXX")
cleanup()
{
	optware_lifecycle_lock_release 2>/dev/null || :
	rm -rf "$tmpdir"
}
trap cleanup 0 HUP INT TERM
# Generate child fixtures with the same shell interpreter as this regression.
mock_shell=${OPTWARE_TEST_SHELL:-/bin/sh}
case "$mock_shell" in
	/*) ;;
	*) echo "OPTWARE_TEST_SHELL must be an absolute path" >&2; exit 1 ;;
esac
[ -x "$mock_shell" ] || {
	echo "OPTWARE_TEST_SHELL is not executable: $mock_shell" >&2
	exit 1
}
write_mock()
{
	mock_path=$1
	{
		printf '#!%s\n' "$mock_shell"
		cat
	} > "$mock_path"
	chmod +x "$mock_path"
}

mkdir -p "$tmpdir/bin" "$tmpdir/services-ok" "$tmpdir/services-fail" "$tmpdir/services-empty"
write_mock "$tmpdir/bin/logger" <<'MOCK'
exit 0
MOCK
chmod +x "$tmpdir/bin/logger"
PATH="$tmpdir/bin:$PATH"
export PATH

. "$helper"
lock_file="$tmpdir/optware-lifecycle.lock"
(umask 077; : > "$lock_file")
[ "$(stat -c %a "$lock_file")" = 600 ]
optware_lifecycle_lock_acquire "$lock_file"

EVENTS_FILE="$tmpdir/events"
export EVENTS_FILE

write_mock "$tmpdir/services-ok/S01-first" <<'HOOK'
case "$1" in
start)
	printf 'S01-first start\n' >> "$EVENTS_FILE"
	if flock -n 9 2>/dev/null; then
		echo "startup hook inherited lifecycle lock fd 9" >&2
		exit 90
	fi
	;;
stop) printf 'S01-first stop\n' >> "$EVENTS_FILE" ;;
*) exit 2 ;;
esac
HOOK
write_mock "$tmpdir/services-ok/S02 with space" <<'HOOK'
case "$1" in
start)
	printf 'S02 with space start\n' >> "$EVENTS_FILE"
	if flock -n 9 2>/dev/null; then
		echo "startup hook with spaces inherited lifecycle lock fd 9" >&2
		exit 90
	fi
	;;
stop) printf 'S02 with space stop\n' >> "$EVENTS_FILE" ;;
*) exit 2 ;;
esac
HOOK
write_mock "$tmpdir/services-ok/S03-not-executable" <<'HOOK'
printf 'non-executable hook ran\n' >> "$EVENTS_FILE"
HOOK
chmod +x "$tmpdir/services-ok/S01-first" "$tmpdir/services-ok/S02 with space"
chmod 644 "$tmpdir/services-ok/S03-not-executable"

if ! optware_lifecycle_start_services "$tmpdir/services-ok"; then
	echo "valid startup hooks unexpectedly failed" >&2
	exit 1
fi
expected=$(printf 'S01-first start\nS02 with space start')
[ "$(cat "$EVENTS_FILE")" = "$expected" ] || {
	echo "startup order, pathname quoting, or non-executable filtering failed" >&2
	exit 1
}

: > "$EVENTS_FILE"
write_mock "$tmpdir/services-fail/S01-first" <<'HOOK'
case "$1" in
start) printf 'S01-first start\n' >> "$EVENTS_FILE" ;;
stop) printf 'S01-first stop\n' >> "$EVENTS_FILE" ;;
*) exit 2 ;;
esac
HOOK
write_mock "$tmpdir/services-fail/S02 failing hook" <<'HOOK'
case "$1" in
start) printf 'S02 failing hook start\n' >> "$EVENTS_FILE"; exit 1 ;;
stop) printf 'S02 failing hook stop\n' >> "$EVENTS_FILE"; exit 1 ;;
*) exit 2 ;;
esac
HOOK
write_mock "$tmpdir/services-fail/S03-not-started" <<'HOOK'
printf 'S03 should not start\n' >> "$EVENTS_FILE"
exit 0
HOOK
chmod +x "$tmpdir/services-fail"/S??*
if optware_lifecycle_start_services "$tmpdir/services-fail"; then
	echo "a failed service start was reported as success" >&2
	exit 1
fi
expected=$(printf 'S01-first start\nS02 failing hook start\nS02 failing hook stop\nS01-first stop')
[ "$(cat "$EVENTS_FILE")" = "$expected" ] || {
	echo "partial-start rollback did not stop failed/started hooks in reverse order" >&2
	exit 1
}

if optware_lifecycle_start_services "$tmpdir/missing"; then# In-tree symlinked hooks are supported, but links escaping /opt must
# not execute host-root files during either startup or teardown.
checked_hooks_root="$tmpdir/checked-hooks-opt"
checked_hooks_dir="$checked_hooks_root/etc/init.d"
checked_hooks_log="$tmpdir/checked-hooks-events"
mkdir -p "$checked_hooks_dir" "$checked_hooks_root/bin"
write_mock "$checked_hooks_root/bin/internal hook" <<'HOOK'
case "$1" in
start) printf 'inside start\\n' >> "$HOOK_EVENTS_FILE" ;;
stop) printf 'inside stop\\n' >> "$HOOK_EVENTS_FILE" ;;
*) exit 2 ;;
esac
HOOK
write_mock "$tmpdir/outside-hook" <<'HOOK'
printf 'outside %s\\n' "$1" >> "$HOOK_EVENTS_FILE"
HOOK
ln -s "$checked_hooks_root/bin/internal hook" "$checked_hooks_dir/S01-internal"
ln -s "$tmpdir/outside-hook" "$checked_hooks_dir/S02-external"
HOOK_EVENTS_FILE="$checked_hooks_log"
export HOOK_EVENTS_FILE

if optware_lifecycle_run_services_checked "$checked_hooks_root" "$checked_hooks_dir" start; then
	echo "Optware startup accepted a service symlink escaping the mounted tree" >&2
	exit 1
fi
expected=$(printf 'inside start\\ninside stop')
[ "$(cat "$HOOK_EVENTS_FILE")" = "$expected" ] || {
	echo "Optware startup failed to roll back the in-tree hook or executed an external target" >&2
	exit 1
}

: > "$HOOK_EVENTS_FILE"
if optware_lifecycle_run_services_checked "$checked_hooks_root" "$checked_hooks_dir" stop; then
	echo "Optware teardown accepted a service symlink escaping the mounted tree" >&2
	exit 1
fi
[ "$(cat "$HOOK_EVENTS_FILE")" = "inside stop" ] || {
	echo "Optware teardown failed to stop the in-tree hook or executed an external target" >&2
	exit 1
}
echo "Optware service hooks accept in-tree symlinks and reject external targets: PASS"


	echo "missing service directory was treated as successful startup" >&2
	exit 1
fi
if ! optware_lifecycle_start_services "$tmpdir/services-empty"; then
	echo "empty service directory was treated as failed startup" >&2
	exit 1
fi

# Checked NVRAM reads must preserve backend errors and missing-key semantics.
NVRAM_TEST_MODE_FILE="$tmpdir/nvram-test-mode"
export NVRAM_TEST_MODE_FILE
write_mock "$tmpdir/bin/nvram" <<'MOCK'
if [ "$1" = "settmp" ]; then
	[ "$2" = "usb_opt_start=1" ] || exit 64
	case "$(cat "$NVRAM_TEST_MODE_FILE")" in
		set-success) exit 0 ;;
		set-failure) exit 41 ;;
		*) exit 65 ;;
	esac
fi
[ "$1" = "get_checked" ] && [ "$2" = "optw_enable" ] || exit 64
case "$(cat "$NVRAM_TEST_MODE_FILE")" in
	mode1) printf '1\n' ;;
	mode2) printf '2\n' ;;
	missing) exit 0 ;;
	failure) exit 37 ;;
	*) exit 65 ;;
esac
MOCK
printf '%s\n' mode1 > "$NVRAM_TEST_MODE_FILE"
optware_lifecycle_read_enable_mode > "$tmpdir/nvram-mode"
[ "$(cat "$tmpdir/nvram-mode")" = "1" ] || {
	echo "checked Optware selector read lost mode 1" >&2
	exit 1
}
printf '%s\n' mode2 > "$NVRAM_TEST_MODE_FILE"
optware_lifecycle_read_enable_mode > "$tmpdir/nvram-mode"
[ "$(cat "$tmpdir/nvram-mode")" = "2" ] || {
	echo "checked Optware selector read lost mode 2" >&2
	exit 1
}
printf '%s\n' missing > "$NVRAM_TEST_MODE_FILE"
optware_lifecycle_read_enable_mode > "$tmpdir/nvram-mode"
[ ! -s "$tmpdir/nvram-mode" ] || {
	echo "missing Optware selector did not remain empty" >&2
	exit 1
}
printf '%s\n' failure > "$NVRAM_TEST_MODE_FILE"
if optware_lifecycle_read_enable_mode > "$tmpdir/nvram-mode"; then
	echo "NVRAM backend failure was reported as a successful Optware selector read" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 37 ] || {
	echo "Optware NVRAM read error status was not preserved: $nvram_status" >&2
	exit 1
}
if optware_lifecycle_read_enable_mode unexpected; then
	echo "Optware selector helper accepted unexpected arguments" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 2 ] || {
	echo "Optware selector helper returned incorrect argument error: $nvram_status" >&2
exit 1
}
echo "Optware startup distinguishes missing selector from NVRAM backend failure: PASS"

printf '%s\n' set-success > "$NVRAM_TEST_MODE_FILE"
optware_lifecycle_request_mount_start || {
	echo "successful Optware mount-start notification was reported as failure" >&2
	exit 1
}
printf '%s\n' set-failure > "$NVRAM_TEST_MODE_FILE"
if optware_lifecycle_request_mount_start; then
	echo "failed Optware mount-start notification was reported as success" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 41 ] || {
	echo "Optware mount-start NVRAM error status was not preserved: $nvram_status" >&2
	exit 1
}
if optware_lifecycle_request_mount_start unexpected; then
	echo "Optware mount-start helper accepted unexpected arguments" >&2
	exit 1
else
	nvram_status=$?
fi
[ "$nvram_status" -eq 2 ] || {
	echo "Optware mount-start helper returned incorrect argument error: $nvram_status" >&2
	exit 1
}
echo "Optware mount-start NVRAM marker propagates set errors: PASS"

# Removable media must not redirect the /opt bind mount through a symlink.
mkdir -p "$tmpdir/opt-source-real"
: > "$tmpdir/opt-source-file"
ln -s "$tmpdir/opt-source-real" "$tmpdir/opt-source-link"
ln -s "$tmpdir/opt-source-missing" "$tmpdir/opt-source-dangling"
optware_lifecycle_check_opt_source "$tmpdir/opt-source-real" || {
	echo "real Optware source directory was rejected" >&2
	exit 1
}
if optware_lifecycle_check_opt_source "$tmpdir/opt-source-link"; then
	echo "symbolic-link Optware source directory was accepted" >&2
	exit 1
else
	opt_source_status=$?
fi
[ "$opt_source_status" -eq 3 ] || {
	echo "symbolic-link Optware source returned unexpected status: $opt_source_status" >&2
	exit 1
}
if optware_lifecycle_check_opt_source "$tmpdir/opt-source-dangling"; then
	echo "dangling symbolic-link Optware source directory was accepted" >&2
	exit 1
else
	opt_source_status=$?
fi
[ "$opt_source_status" -eq 3 ] || {
	echo "dangling symbolic-link Optware source returned unexpected status: $opt_source_status" >&2
	exit 1
}
optware_lifecycle_check_opt_source "$tmpdir/opt-source-file" && {
	echo "non-directory Optware source was accepted" >&2
	exit 1
}
opt_source_status=$?
[ "$opt_source_status" -eq 1 ] || {
	echo "non-directory Optware source returned unexpected status: $opt_source_status" >&2
	exit 1
}
optware_lifecycle_check_opt_source "$tmpdir/opt-source-missing" && {
	echo "missing Optware source was accepted" >&2
	exit 1
}
opt_source_status=$?
[ "$opt_source_status" -eq 1 ] || {
	echo "missing Optware source returned unexpected status: $opt_source_status" >&2
	exit 1
}
optware_lifecycle_check_opt_source && {
	echo "Optware source helper accepted missing arguments" >&2
	exit 1
}
opt_source_status=$?
[ "$opt_source_status" -eq 2 ] || {
	echo "Optware source helper returned unexpected argument status: $opt_source_status" >&2
	exit 1
}
echo "Optware mount rejects symlinked /opt sources: PASS"

# Every existing component under the external /opt tree must be a real
# directory, and every existing file destination must be a regular file.
opt_tree="$tmpdir/opt-tree"
opt_external="$tmpdir/opt-external"
mkdir -p "$opt_tree" "$opt_external"
optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/etc/profile" file
mkdir "$opt_tree/etc"
printf 'outside opt tree sentinel\n' > "$opt_external/profile"
ln -s "$opt_external" "$opt_tree/etc-link"
rmdir "$opt_tree/etc"
ln -s "$opt_external" "$opt_tree/etc"
if optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/etc/profile" file; then
	echo "Optware accepted a symlinked parent directory" >&2
	exit 1
fi
[ "$(cat "$opt_external/profile")" = "outside opt tree sentinel" ]
rm "$opt_tree/etc"
mkdir "$opt_tree/etc"
ln -s "$opt_external/missing-profile" "$opt_tree/etc/profile"
if optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/etc/profile" file; then
	echo "Optware accepted a dangling file symlink" >&2
	exit 1
fi
[ ! -e "$opt_external/missing-profile" ]
rm "$opt_tree/etc/profile"
printf 'existing profile\n' > "$opt_tree/etc/profile"
optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/etc/profile" file

# Entware's generic setup may point /opt/etc/localtime back to /etc/localtime.
# Never re-export a removable-media symlink through the host timezone path.
ln -s /etc/localtime "$opt_tree/etc/localtime"
if optware_lifecycle_localtime_source_state "$opt_tree" "$opt_tree/etc/localtime"; then
	echo "Optware accepted a symlink for host localtime publication" >&2
	exit 1
else
	localtime_state=$?
fi
[ "$localtime_state" -eq 2 ] || {
	echo "Optware host-localtime symlink returned unexpected state: $localtime_state" >&2
	exit 1
}
[ -L "$opt_tree/etc/localtime" ]
rm "$opt_tree/etc/localtime"

# A symlink to an unrelated host file is also left inside the removable tree;
# the caller must not publish it as the host's /etc/localtime target.
printf 'outside timezone sentinel\n' > "$opt_external/localtime"
ln -s "$opt_external/localtime" "$opt_tree/etc/localtime"
if optware_lifecycle_localtime_source_state "$opt_tree" "$opt_tree/etc/localtime"; then
	echo "Optware accepted an external localtime symlink for host publication" >&2
	exit 1
else
	localtime_state=$?
fi
[ "$localtime_state" -eq 2 ]
[ "$(cat "$opt_external/localtime")" = "outside timezone sentinel" ]
rm "$opt_tree/etc/localtime"

mkdir "$opt_tree/etc/localtime"
if optware_lifecycle_localtime_source_state "$opt_tree" "$opt_tree/etc/localtime"; then
	echo "Optware accepted a non-regular localtime source" >&2
	exit 1
else
	localtime_state=$?
fi
[ "$localtime_state" -eq 1 ]
rmdir "$opt_tree/etc/localtime"
printf 'regular timezone data\n' > "$opt_tree/etc/localtime"
optware_lifecycle_localtime_source_state "$opt_tree" "$opt_tree/etc/localtime"
rm "$opt_tree/etc/localtime"
# Preserve legacy behavior for an absent optional timezone file.
optware_lifecycle_localtime_source_state "$opt_tree" "$opt_tree/etc/localtime"
# The host link must be replaced by a same-directory staged symlink.
host_localtime_source="$tmpdir/host-localtime-source"
host_localtime_dest="$tmpdir/host-localtime-dest"
printf 'new timezone data\n' > "$host_localtime_source"
# Preserve the exact original symlink object across a complete host-link cycle.
host_localtime_saved="$tmpdir/host-localtime-saved"
host_localtime_saved_target="$tmpdir/host-localtime-original-target"
printf "original host timezone\n" > "$host_localtime_saved_target"
ln -s "$host_localtime_saved_target" "$host_localtime_saved"
optware_lifecycle_save_host_localtime "$host_localtime_saved"
[ ! -e "$host_localtime_saved" ] && [ ! -L "$host_localtime_saved" ]
[ -L "$host_localtime_saved.optware-backup" ]
optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_saved"
optware_lifecycle_restore_host_localtime "$host_localtime_saved"
[ -L "$host_localtime_saved" ] && [ "$(cat "$host_localtime_saved")" = "original host timezone" ]
[ ! -e "$host_localtime_saved.optware-backup" ] && [ ! -L "$host_localtime_saved.optware-backup" ]
echo "Optware host localtime rollback restores the original symlink object: PASS"

# An originally absent host path is represented explicitly and remains absent after restore.
host_localtime_absent="$tmpdir/host-localtime-absent"
optware_lifecycle_save_host_localtime "$host_localtime_absent"
[ -f "$host_localtime_absent.optware-absent" ] && [ ! -L "$host_localtime_absent.optware-absent" ]
optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_absent"
optware_lifecycle_restore_host_localtime "$host_localtime_absent"
[ ! -e "$host_localtime_absent" ] && [ ! -L "$host_localtime_absent" ]
[ ! -e "$host_localtime_absent.optware-absent" ] && [ ! -L "$host_localtime_absent.optware-absent" ]
echo "Optware host localtime rollback preserves prior absence: PASS"


printf 'old timezone data\n' > "$host_localtime_dest"
optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_dest"
[ -L "$host_localtime_dest" ] && [ "$(readlink "$host_localtime_dest")" = "$host_localtime_source" ]
# Exercise the same atomic publisher with a directory-valued home target.
host_home_source="$tmpdir/host-home-source"
host_home_dest="$tmpdir/host-home-dest"
mkdir "$host_home_source"
printf "old home target\n" > "$tmpdir/old-home-target"
ln -s "$tmpdir/old-home-target" "$host_home_dest"
optware_lifecycle_publish_host_link "$host_home_source" "$host_home_dest"
[ -L "$host_home_dest" ] && [ "$(readlink "$host_home_dest")" = "$host_home_source" ]
echo "Optware /home/admin publication uses the atomic host-link helper: PASS"


# A directory raced into the private stage name must not become an ln container.
host_stage_race_dest="$tmpdir/host-stage-race-dest"
host_stage_race_stage="${host_stage_race_dest}.optware-link.$$"
ln()
{
	ln_destination=
	for ln_arg do ln_destination=$ln_arg; done
	if [ "$ln_destination" = "$host_stage_race_stage" ]; then
		mkdir "$host_stage_race_stage" || return $?
	fi
	command ln "$@"
}
if optware_lifecycle_publish_host_link "$host_localtime_source" "$host_stage_race_dest"; then
	echo "Optware host-link publisher followed a raced stage directory" >&2
	exit 1
fi
unset -f ln
[ -d "$host_stage_race_stage" ] && [ -z "$(ls -A "$host_stage_race_stage")" ]
[ ! -e "$host_stage_race_dest" ] && [ ! -L "$host_stage_race_dest" ]
rmdir "$host_stage_race_stage"
echo "Optware host-link publisher rejects a raced staging directory: PASS"

# A stale process-global staging name must not block a new publication.
host_localtime_collision_dest="$tmpdir/host-localtime-collision"
host_localtime_legacy_stage="${host_localtime_collision_dest}.optware-link.$"
printf 'stale shared stage sentinel\n' > "$host_localtime_legacy_stage"
optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_collision_dest"
[ -L "$host_localtime_collision_dest" ] &&
[ "$(readlink "$host_localtime_collision_dest")" = "$host_localtime_source" ]
[ "$(cat "$host_localtime_legacy_stage")" = "stale shared stage sentinel" ]
rm -f "$host_localtime_legacy_stage"
echo "Optware host-link staging is PID-scoped and ignores stale shared names: PASS"

# A rename failure must preserve the previous host timezone file and clean staging.
host_localtime_fail="$tmpdir/host-localtime-fail"
printf 'last-good timezone data\n' > "$host_localtime_fail"
if (
	mv() { return 74; }
	optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_fail"
); then
	echo "Optware localtime publisher accepted a failed rename" >&2
	exit 1
fi
[ -f "$host_localtime_fail" ] && [ "$(cat "$host_localtime_fail")" = "last-good timezone data" ]
host_localtime_fail_stage="${host_localtime_fail}.optware-link.$$"
[ ! -e "$host_localtime_fail_stage" ] && [ ! -L "$host_localtime_fail_stage" ]

# Inject a directory at the destination after the staging symlink is created.
host_localtime_race="$tmpdir/host-localtime-race"
host_localtime_race_created=0
mv()
{
	mv_destination=
	for mv_arg do mv_destination=$mv_arg; done
	if [ "$mv_destination" = "$host_localtime_race" ] &&
	   [ "$host_localtime_race_created" -eq 0 ]; then
		mkdir "$host_localtime_race" || return $?
		printf 'raced destination directory\n' > "$host_localtime_race/race-marker"
		host_localtime_race_created=1
	fi
	command mv "$@"
}
if optware_lifecycle_publish_host_link "$host_localtime_source" "$host_localtime_race"; then
	echo "Optware localtime publisher followed a raced destination directory" >&2
	exit 1
fi
unset -f mv
[ "$host_localtime_race_created" -eq 1 ]
[ -d "$host_localtime_race" ] && [ "$(cat "$host_localtime_race/race-marker")" = "raced destination directory" ]
host_localtime_race_stage="${host_localtime_race}.optware-link.$$"
[ ! -e "$host_localtime_race_stage" ] && [ ! -L "$host_localtime_race_stage" ]
rm -f "$host_localtime_race/race-marker"
rmdir "$host_localtime_race"
echo "Optware host-link publication is atomic and rejects directory races: PASS"

echo "Optware localtime source preserves managed symlinks and rejects non-regular leaves: PASS"

if optware_lifecycle_validate_opt_path "$opt_tree" "$tmpdir/outside-profile" file; then
	echo "Optware accepted a path outside its root" >&2
	exit 1
fi
if optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/etc/../outside" file; then
	echo "Optware accepted a parent traversal path" >&2
	exit 1
fi
ln -s "$opt_external" "$opt_tree/bin"
if optware_lifecycle_validate_opt_path "$opt_tree" "$opt_tree/bin" directory; then
	echo "Optware accepted a symlinked directory leaf" >&2
	exit 1
fi
[ ! -e "$opt_external/created" ]

assert_no_default_stage()
{
	for staged_path in "$1".optware-default.*; do
		if [ -e "$staged_path" ] || [ -L "$staged_path" ]; then
			echo "Optware default-hook staging directory leaked: $staged_path" >&2
			exit 1
		fi
	done
}
# Generated hooks must be completely staged, executable and non-destructive.
default_root="$tmpdir/default-hook-root"
mkdir -p "$default_root/etc/init.d" "$default_root/bin"
default_file="$default_root/etc/init.d/S01system"
optware_lifecycle_create_default_file "$default_root" "$default_file" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo generated-default
DEFAULT_HOOK
[ "$(cat "$default_file")" = "$(printf '%s\n' '#!/bin/sh' 'echo generated-default')" ]
[ "$(stat -c %a "$default_file")" = 755 ]

# Secure defaults may request owner-only permissions for SSH credentials.
secure_default="$default_root/home/admin/.ssh/authorized_keys"
mkdir -p "$default_root/home/admin/.ssh"
optware_lifecycle_create_default_file "$default_root" "$secure_default" 600 <<'DEFAULT_KEYS'
ssh-ed25519 TEST_ONLY_NOT_A_REAL_PUBLIC_KEY
DEFAULT_KEYS
[ "$(cat "$secure_default")" = "ssh-ed25519 TEST_ONLY_NOT_A_REAL_PUBLIC_KEY" ]
[ "$(stat -c %a "$secure_default")" = 600 ]
assert_no_default_stage "$secure_default"

# A stale candidate from a prior interrupted mount must not block startup.
stale_target="$default_root/bin/stale-collision.sh"
stale_stage="${stale_target}.optware-default.$$.0"
mkdir "$stale_stage"
	printf '%s\n' 'preserve stale stage' > "$stale_stage/sentinel"
optware_lifecycle_create_default_file "$default_root" "$stale_target" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo recovered-after-stale-stage
DEFAULT_HOOK
[ "$(cat "$stale_target")" = "$(printf '%s\n' '#!/bin/sh' 'echo recovered-after-stale-stage')" ]
[ "$(cat "$stale_stage/sentinel")" = "preserve stale stage" ]
rm -f "$stale_stage/sentinel"
rmdir "$stale_stage"
assert_no_default_stage "$stale_target"
# Inject a directory at each exclusive mkdir attempt so the helper exhausts
# all 16 candidates without depending on a hard-coded process id.
collision_target="$default_root/bin/collision-exhausted.sh"
collision_log="$tmpdir/collision-stage-log"
: > "$collision_log"
mkdir()
{
	case "${1:-}" in
		"$collision_target".optware-default.*)
			command mkdir "$1" || return $?
			printf '%s\n' 'preserve-stage' > "$1/sentinel"
			printf '%s\n' "$1" >> "$collision_log"
			return 1
			;;
	esac
	command mkdir "$@"
}
if optware_lifecycle_create_default_file "$default_root" "$collision_target" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo must-not-publish
DEFAULT_HOOK
then
	echo "Optware default publisher used a stage directory after all 16 names collided" >&2
	exit 1
fi
unset -f mkdir
[ ! -e "$collision_target" ]
[ "$(wc -l < "$collision_log")" -eq 16 ]
while IFS= read -r collision_stage; do
	[ "$(cat "$collision_stage/sentinel")" = "preserve-stage" ]
	[ ! -e "$collision_stage/content" ]
	rm -f "$collision_stage/sentinel"
	rmdir "$collision_stage"
done < "$collision_log"
assert_no_default_stage "$collision_target"
# An existing regular file is a user-owned hook, not a template to truncate.
printf '%s\n' 'custom-user-hook' > "$default_file"
optware_lifecycle_create_default_file "$default_root" "$default_file" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo must-not-replace-custom
DEFAULT_HOOK
[ "$(cat "$default_file")" = "custom-user-hook" ]

# Failed write, mode change or exclusive publication leaves no partial file.
failed_write="$default_root/bin/write-failed.sh"

if (
	cat() { return 74; }
	optware_lifecycle_create_default_file "$default_root" "$failed_write" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo partial
DEFAULT_HOOK
); then
	echo "Optware default hook accepted a failed staged write" >&2
	exit 1
fi
 [ ! -e "$failed_write" ] && [ ! -L "$failed_write" ]
assert_no_default_stage "$failed_write"

failed_chmod="$default_root/bin/chmod-failed.sh"

if (
	chmod() { return 74; }
	optware_lifecycle_create_default_file "$default_root" "$failed_chmod" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo not-published
DEFAULT_HOOK
); then
	echo "Optware default hook accepted a failed chmod" >&2
	exit 1
fi
 [ ! -e "$failed_chmod" ] && [ ! -L "$failed_chmod" ]
assert_no_default_stage "$failed_chmod"

failed_publish="$default_root/bin/publish-failed.sh"

if (
	ln() { return 74; }
	optware_lifecycle_create_default_file "$default_root" "$failed_publish" 755 <<'DEFAULT_HOOK'
#!/bin/sh
echo not-published
DEFAULT_HOOK
); then
	echo "Optware default hook accepted a failed atomic publish" >&2
	exit 1
fi
 [ ! -e "$failed_publish" ] && [ ! -L "$failed_publish" ]
assert_no_default_stage "$failed_publish"

# S10iptables must not replace an existing regular hook or custom symlink.
iptables_target="$default_root/bin/update_iptables.sh"
printf '%s\n' '#!/bin/sh' 'echo generated-target' > "$iptables_target"
chmod 755 "$iptables_target"
service_link="$default_root/etc/init.d/S10iptables"
printf '%s\n' 'custom-iptables-hook' > "$service_link"
optware_lifecycle_ensure_service_link "$default_root" "$service_link" "$iptables_target"
[ ! -L "$service_link" ] && [ "$(cat "$service_link")" = "custom-iptables-hook" ]

custom_link_target="$default_root/bin/custom-iptables.sh"
printf '%s\n' 'custom-link-target' > "$custom_link_target"
rm -f "$service_link"
ln -s "$custom_link_target" "$service_link"
optware_lifecycle_ensure_service_link "$default_root" "$service_link" "$iptables_target"
[ -L "$service_link" ] && [ "$(readlink "$service_link")" = "$custom_link_target" ]

# A missing destination is linked without clobbering; directory and symlinked
# parent destinations fail closed instead of becoming container paths.
new_service_link="$default_root/etc/init.d/S11iptables"
optware_lifecycle_ensure_service_link "$default_root" "$new_service_link" "$iptables_target"
[ -L "$new_service_link" ] && [ "$(readlink "$new_service_link")" = "$iptables_target" ]
blocked_service="$default_root/etc/init.d/S20blocked"
mkdir "$blocked_service"
if optware_lifecycle_ensure_service_link "$default_root" "$blocked_service" "$iptables_target"; then
	echo "Optware service-link publisher accepted a directory destination" >&2
	exit 1
fi
[ -d "$blocked_service" ] && [ -z "$(ls -A "$blocked_service")" ]
external_service_dir="$tmpdir/external-service-dir"
mkdir "$external_service_dir"
ln -s "$external_service_dir" "$default_root/etc/init.d-link"
if optware_lifecycle_ensure_service_link "$default_root" "$default_root/etc/init.d-link/S30outside" "$iptables_target"; then
	echo "Optware service-link publisher followed a symlinked parent" >&2
	exit 1
fi
[ -z "$(ls -A "$external_service_dir")" ]

echo "Optware generated hooks publish atomically and preserve user-owned files: PASS"
echo "Optware service links preserve custom hooks and reject directory races: PASS"
echo "Optware bind tree rejects symlinked path components and output leaves: PASS"

# A setup failure after a successful bind must release any active swap before
# unmounting /opt, then restore the host links. If either release is uncertain,
# keep /opt mounted and preserve its links so no live dependency is detached.
opt_mount="$script_dir/../../optware/opt-mount.sh"
sed -n \
	-e '/^optware_release_lifecycle_lock()/,/^}/p' \
	-e '/^optware_abort_mount()/,/^}/p' \
	"$opt_mount" > "$tmpdir/optware-abort-functions.sh"
# The extracted firmware functions normally run with opt-mount.sh's globals.
self_name="opt-mount.sh"
. "$tmpdir/optware-abort-functions.sh"
MOCK_SWAPOFF_STATUS=0
MOCK_UMOUNT_STATUS=0
optware_lifecycle_swapoff_file()
{
	printf 'swapoff %s\n' "$1" >> "$EVENTS_FILE"
	return "$MOCK_SWAPOFF_STATUS"
}
optware_lifecycle_umount_opt()
{
	printf 'umount /opt\n' >> "$EVENTS_FILE"
	return "$MOCK_UMOUNT_STATUS"
}
optware_lifecycle_lock_release()
{
	printf 'release lock\n' >> "$EVENTS_FILE"
}
abort_root="$tmpdir/abort"
mkdir -p "$abort_root/opt/home/admin" "$abort_root/opt/etc" "$abort_root/home" "$abort_root/etc"
abort_home_link="$abort_root/home/admin"
abort_home_target="$abort_root/home/root"
abort_localtime_link="$abort_root/etc/localtime"
recreate_abort_links()
{
	rm -f "$abort_home_link" "$abort_localtime_link" "$abort_localtime_link.optware-backup" "$abort_localtime_link.optware-absent"
	ln -s "$abort_root/opt/home/admin" "$abort_home_link"
	printf "original abort timezone\n" > "$abort_localtime_link"
	optware_lifecycle_save_host_localtime "$abort_localtime_link"
	ln -s "$abort_root/opt/etc/localtime" "$abort_localtime_link"
}
recreate_abort_links
: > "$EVENTS_FILE"
optware_lifecycle_locked=1
optware_mount_owned=1
optware_home_link_changed=1
optware_localtime_link_changed=1
optware_abort_mount "$abort_home_link" "$abort_home_target" "$abort_localtime_link"
[ "$optware_mount_owned" = 0 ] && [ "$optware_lifecycle_locked" = 0 ]
[ -L "$abort_home_link" ] && [ "$(readlink "$abort_home_link")" = "$abort_home_target" ]
[ -f "$abort_localtime_link" ] && [ "$(cat "$abort_localtime_link")" = "original abort timezone" ]
[ ! -e "$abort_localtime_link.optware-backup" ] && [ ! -L "$abort_localtime_link.optware-backup" ]
[ "$(cat "$EVENTS_FILE")" = "$(printf 'swapoff /opt/.swap\numount /opt\nrelease lock')" ]

recreate_abort_links
: > "$EVENTS_FILE"
MOCK_SWAPOFF_STATUS=74
optware_lifecycle_locked=1
optware_mount_owned=1
optware_home_link_changed=1
optware_localtime_link_changed=1
if optware_abort_mount "$abort_home_link" "$abort_home_target" "$abort_localtime_link"; then
	echo "Optware rollback unmounted with uncertain swap inventory" >&2
	exit 1
fi
[ "$optware_mount_owned" = 1 ] && [ "$optware_lifecycle_locked" = 0 ]
[ -L "$abort_home_link" ] && [ -L "$abort_localtime_link" ]
[ -f "$abort_localtime_link.optware-backup" ] && [ "$(cat "$abort_localtime_link.optware-backup")" = "original abort timezone" ]
[ "$(cat "$EVENTS_FILE")" = "$(printf 'swapoff /opt/.swap\nrelease lock')" ]

: > "$EVENTS_FILE"
MOCK_SWAPOFF_STATUS=0
MOCK_UMOUNT_STATUS=74
optware_lifecycle_locked=1
optware_mount_owned=1
optware_home_link_changed=1
optware_localtime_link_changed=1
if optware_abort_mount "$abort_home_link" "$abort_home_target" "$abort_localtime_link"; then
	echo "Optware rollback discarded links after an unmount failure" >&2
	exit 1
fi
[ "$optware_mount_owned" = 1 ] && [ "$optware_lifecycle_locked" = 0 ]
[ -L "$abort_home_link" ] && [ -L "$abort_localtime_link" ]
[ -f "$abort_localtime_link.optware-backup" ] && [ "$(cat "$abort_localtime_link.optware-backup")" = "original abort timezone" ]
[ "$(cat "$EVENTS_FILE")" = "$(printf 'swapoff /opt/.swap\numount /opt\nrelease lock')" ]

: > "$EVENTS_FILE"
MOCK_UMOUNT_STATUS=0
optware_lifecycle_locked=1
if ! optware_abort_mount "$abort_home_link" "$abort_home_target" "$abort_localtime_link"; then
	echo "Optware rollback did not recover after transient unmount failure" >&2
	exit 1
fi
[ "$optware_mount_owned" = 0 ] && [ "$optware_lifecycle_locked" = 0 ]
[ -L "$abort_home_link" ] && [ "$(readlink "$abort_home_link")" = "$abort_home_target" ]
[ -f "$abort_localtime_link" ] && [ "$(cat "$abort_localtime_link")" = "original abort timezone" ]
[ ! -e "$abort_localtime_link.optware-backup" ] && [ ! -L "$abort_localtime_link.optware-backup" ]
[ "$(cat "$EVENTS_FILE")" = "$(printf 'swapoff /opt/.swap\numount /opt\nrelease lock')" ]
recreate_abort_links
: > "$EVENTS_FILE"
MOCK_SWAPOFF_STATUS=0
MOCK_UMOUNT_STATUS=0
optware_lifecycle_locked=1
optware_mount_owned=1
optware_home_link_changed=1
optware_localtime_link_changed=1
mv()
{
	return 74
}
if optware_abort_mount "$abort_home_link" "$abort_home_target" "$abort_localtime_link"; then
	echo "Optware rollback accepted a failed atomic home-link restore" >&2
	exit 1
fi
unset -f mv
[ "$optware_mount_owned" = 0 ] && [ "$optware_lifecycle_locked" = 0 ]
[ "$optware_home_link_changed" = 1 ]
[ -L "$abort_home_link" ] && [ "$(readlink "$abort_home_link")" = "$abort_root/opt/home/admin" ]
[ -L "$abort_localtime_link" ]
[ -f "$abort_localtime_link.optware-backup" ] && [ "$(cat "$abort_localtime_link.optware-backup")" = "original abort timezone" ]
abort_home_stage="${abort_home_link}.optware-link.$$"
[ ! -e "$abort_home_stage" ] && [ ! -L "$abort_home_stage" ]
[ "$(cat "$EVENTS_FILE")" = "$(printf "swapoff /opt/.swap\numount /opt\nrelease lock")" ]
echo "Optware home-link rollback preserves the live link when atomic restore fails: PASS"
. "$helper"
echo "Optware failed-setup rollback preserves swap, mount and host-link invariants: PASS"

# Package updaters must run without inheriting the lock and their failures
# must remain visible to opt-start.sh instead of being converted to success.
write_mock "$tmpdir/bin/updater-success" <<'MOCK'
[ ! -e "/proc/self/fd/9" ] || exit 90
exit 0
MOCK
write_mock "$tmpdir/bin/updater-fail" <<'MOCK'
[ ! -e "/proc/self/fd/9" ] || exit 90
exit 23
MOCK
optware_lifecycle_run_package_updater "$tmpdir/bin/updater-success" || {
	echo "successful package updater was reported as failure" >&2
	exit 1
}
if optware_lifecycle_run_package_updater "$tmpdir/bin/updater-fail"; then
	echo "failed package updater was reported as success" >&2
	exit 1
else
	updater_status=$?
fi
[ "$updater_status" -eq 23 ] || {
	echo "package updater exit status was not preserved: $updater_status" >&2
	exit 1
}
if optware_lifecycle_run_package_updater; then
	echo "package updater accepted a missing command" >&2
	exit 1
else
	updater_status=$?
fi
[ "$updater_status" -eq 2 ] || {
	echo "invalid updater arguments returned an unexpected status: $updater_status" >&2
	exit 1
}
echo "Optware package updater preserves failure status and closes lifecycle fd: PASS"

optware_lifecycle_lock_release
echo "Optware startup preserves hook pathnames, closes inherited lock fd, and rolls back partial startup: PASS"
