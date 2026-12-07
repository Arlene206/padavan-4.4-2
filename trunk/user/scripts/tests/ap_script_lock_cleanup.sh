#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
SOURCE="$ROOT/trunk/user/scripts/files/usr/bin/ap_script.sh"
SCAN_SOURCE="$ROOT/trunk/user/scripts/files/usr/bin/sh_ezscript.sh"

# The same NVRAM toggle controls blacklist filtering and offline-AP recording.
if grep -Fq 'if [ "$apblack" = "1" ]' "$SCAN_SOURCE" ||
   [ "$(grep -Fc 'if [ "$ap_black" = "1" ]' "$SCAN_SOURCE")" -ne 2 ]; then
	echo "AP blacklist toggle must guard both candidate filtering and offline recording" >&2
	exit 1
fi

# Each band must inspect and refresh its own survey snapshot for both retries.
if grep -Fq 'echo "$wds_aplist"| grep "get_site_survey:No BssInfo"' "$SCAN_SOURCE" ||
   grep -Fq '&& wds_aplist="$(iwpriv $radio_main get_site_survey)"' "$SCAN_SOURCE" ||
   [ "$(grep -Fc 'echo "$wds_aplist2g"| grep "get_site_survey:No BssInfo"' "$SCAN_SOURCE")" -ne 2 ] ||
   [ "$(grep -Fc 'echo "$wds_aplist5g"| grep "get_site_survey:No BssInfo"' "$SCAN_SOURCE")" -ne 2 ] ||
   [ "$(grep -Fc 'wds_aplist2g="$(iwpriv $radio_main get_site_survey)"' "$SCAN_SOURCE")" -ne 3 ] ||
   [ "$(grep -Fc 'wds_aplist5g="$(iwpriv $radio_main get_site_survey)"' "$SCAN_SOURCE")" -ne 3 ]; then
	echo "AP survey retry must inspect and update the matching 2G/5G result variable" >&2
	exit 1
fi

TMP_DIR=$(mktemp -d "${TMPDIR:-/tmp}/ap-script-lock-test.XXXXXX")
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM
MONITOR_WRITE_HELPER="$TMP_DIR/ap-monitor-write-helper.sh"
sed -n '/^ap_monitor_script_write_succeeded()$/,/^}/p' "$SOURCE" > "$MONITOR_WRITE_HELPER"
[ -s "$MONITOR_WRITE_HELPER" ] || { echo "missing AP monitor write-status helper" >&2; exit 1; }
# sh_ezscript.sh sources ap_script.sh to import its shared helpers. The
# configuration/bootstrap body must not run when ap_script.sh is sourced.
if ! grep -Fq 'if [ "${0##*/}" = "ap_script.sh" ]; then' "$SOURCE" ||
   [ "$(tail -n 1 "$SOURCE")" != "fi" ]; then
	echo "AP startup body is not guarded from sourced helper imports" >&2
	exit 1
fi
if ! sh -n "$SOURCE"; then
	echo "AP script source guard broke shell syntax" >&2
	exit 1
fi

# Execute a relocated copy in a disposable filesystem namespace to prove
# sourcing imports helper functions without replaying NVRAM/bootstrap work.
SOURCE_SANDBOX_DIR="$TMP_DIR/ap-script-source-sandbox"
mkdir -p "$SOURCE_SANDBOX_DIR/home-root" "$SOURCE_SANDBOX_DIR/etc-storage"
chmod 1777 "$SOURCE_SANDBOX_DIR"
SOURCE_SANDBOX="$TMP_DIR/ap_script_source_sandbox.sh"
sed -e "s|/tmp|$SOURCE_SANDBOX_DIR|g" \
    -e "s|/home/root|$SOURCE_SANDBOX_DIR/home-root|g" \
    -e "s|/etc/storage|$SOURCE_SANDBOX_DIR/etc-storage|g" \
    "$SOURCE" > "$SOURCE_SANDBOX"
AP_SOURCE_SIDE_EFFECTS="$TMP_DIR/ap-script-source-effects.log"
(
	nvram() {
		case "${1:-}" in
			set) printf '%s\\n' "$*" >> "$AP_SOURCE_SIDE_EFFECTS" ;;
			get) printf '0\\n' ;;
		esac
	}
	ps() { printf '%s\\n' "123 sh_apauto.sh"; }
	logger() { :; }
	sleep() { :; }
	. "$SOURCE_SANDBOX"
	[ ! -s "$AP_SOURCE_SIDE_EFFECTS" ] || {
		echo "sourcing ap_script.sh replayed NVRAM initialization" >&2
		exit 1
	}
	command -v ap_prepare_private_tmp_config_destination >/dev/null 2>&1
	command -v ap_publish_tmp_config >/dev/null 2>&1
)
printf '%s\\n' "AP helper source import side-effect regression: PASS"
. "$MONITOR_WRITE_HELPER"
ap_monitor_script_write_succeeded 0 || { echo "successful monitor write was rejected" >&2; exit 1; }
if ap_monitor_script_write_succeeded 1; then
	echo "failed monitor write was accepted" >&2
	exit 1
fi
if ! awk '
/cat > "\$ap_auto_script" <<-/ { writer=NR }
/_ap_auto_script_write_status=\$\?/ { saved=NR }
/if ! ap_monitor_script_write_succeeded/ { guard=NR }
/rm -f "\$ap_auto_script"/ { if (guard && !cleanup) cleanup=NR }
/rmdir "\$ap_auto_dir"/ { if (guard && !cleanup_dir) cleanup_dir=NR }
/elif chmod 700 "\$ap_auto_script"; then/ { chmod_line=NR }
/if ! ap_start_auto_monitor/ { launch=NR }
END { if (writer && saved>writer && guard>saved && cleanup>guard && cleanup_dir>cleanup && chmod_line>cleanup_dir && launch>chmod_line) exit 0; exit 1 }
' "$SOURCE"; then
	echo "AP monitor starts before its complete script write is verified" >&2
	exit 1
fi

# Host workspace setup is complete. Model firmware BusyBox without mktemp.
mktemp()
{
	echo "unexpected mktemp use in AP relay regression" >&2
	return 127
}
AP_TEST_STAGE_ATTEMPTS="$TMP_DIR/stage-attempts"
AP_TEST_FAIL_FIRST_STAGE=0
AP_TEST_FAIL_ALL_STAGES=0
: > "$AP_TEST_STAGE_ATTEMPTS"
mkdir()
{
	for ap_test_arg do
		case "$ap_test_arg" in
			"$TMP_DIR"/.ap-script-config.stage.*)
				printf '%s\n' "$ap_test_arg" >> "$AP_TEST_STAGE_ATTEMPTS" || return 1
				if [ "$AP_TEST_FAIL_ALL_STAGES" -ne 0 ] ||
				   { [ "$AP_TEST_FAIL_FIRST_STAGE" -ne 0 ] &&
				     [ "$(wc -l < "$AP_TEST_STAGE_ATTEMPTS")" -eq 1 ]; }; then
					return 1
				fi
				;;
		esac
	done
	command mkdir "$@"
}

AP_TEST_FAIL_PUBLISH_MOVE=0
mv()
{
	if [ "$AP_TEST_FAIL_PUBLISH_MOVE" -ne 0 ]; then
		return 1
	fi
	command mv "$@"
}

chmod 1777 "$TMP_DIR"
[ -r "$SOURCE" ] || { echo "AP monitor source missing" >&2; exit 1; }
sed -n \
	-e '/^ap_cleanup_private_config_stage_file()$/,/^}/p' \
	-e '/^ap_create_private_config_stage_file()$/,/^}/p' \
	-e '/^ap_prepare_private_tmp_config_destination()$/,/^)/p' \
	-e '/^ap_publish_tmp_config()$/,/^)$/{p;}' \
	"$SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" > "$TMP_DIR/publish-function.sh"
[ -s "$TMP_DIR/publish-function.sh" ] || {
	echo "could not extract private AP config publisher" >&2
	exit 1
}
logger() { :; }
. "$TMP_DIR/publish-function.sh"
# A transient staging collision retries with a different private directory.
: > "$AP_TEST_STAGE_ATTEMPTS"
AP_TEST_FAIL_FIRST_STAGE=1
printf 'retry profile\n' | ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt"
AP_TEST_FAIL_FIRST_STAGE=0
[ "$(wc -l < "$AP_TEST_STAGE_ATTEMPTS")" -eq 2 ]
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "retry profile" ]
[ "$(find "$TMP_DIR" -type d -name '.ap-script-config.stage.*' | wc -l)" -eq 0 ]

# Cleanup must only accept stage names minted by this process and attempts 0-15.
if ap_cleanup_private_config_stage_file "/tmp/.ap-script-config.stage.$.16/file"; then
	echo "AP cleanup accepted an out-of-range staging attempt" >&2
	exit 1
fi
if ap_cleanup_private_config_stage_file "/tmp/.ap-script-config.stage.2147483647.0/file"; then
	echo "AP cleanup accepted a foreign process staging path" >&2
	exit 1
fi


# Exhaustion is bounded and must not disturb an existing published config.
: > "$AP_TEST_STAGE_ATTEMPTS"
AP_TEST_FAIL_ALL_STAGES=1
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'must not publish\n'; then
	echo "AP publisher accepted exhausted private staging allocation" >&2
	exit 1
fi
AP_TEST_FAIL_ALL_STAGES=0
[ "$(wc -l < "$AP_TEST_STAGE_ATTEMPTS")" -eq 16 ]
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "retry profile" ]
[ "$(find "$TMP_DIR" -type d -name '.ap-script-config.stage.*' | wc -l)" -eq 0 ]

# The exhaustion case intentionally preserves its known-good target. Start
# separate successful publication cycles only after removing this test-owned file.
rm -f "$TMP_DIR/ap2g5g.txt"
ap_prepare_private_tmp_config_destination "$TMP_DIR/ap2g5g.txt"
[ -f "$TMP_DIR/ap2g5g.txt" ] && [ ! -L "$TMP_DIR/ap2g5g.txt" ]
[ "$(stat -c %a "$TMP_DIR/ap2g5g.txt")" = 600 ]
[ "$(stat -c %u "$TMP_DIR/ap2g5g.txt")" = "$(id -u)" ]
printf 'first profile\n' | ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt"
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "first profile" ]
# The generated daemon refreshes this profile every 15 seconds. A previously
# published regular file must be atomically replaced rather than rejected.
ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'refreshed profile\n'
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "refreshed profile" ]
[ -f "$TMP_DIR/ap2g5g.txt" ] && [ ! -L "$TMP_DIR/ap2g5g.txt" ]
[ "$(stat -c %a "$TMP_DIR/ap2g5g.txt")" = 600 ]
[ "$(stat -c %u "$TMP_DIR/ap2g5g.txt")" = "$(id -u)" ]

# A failed atomic replacement preserves the last known-good profile and
# removes the private stage directory.
AP_TEST_FAIL_PUBLISH_MOVE=1
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'must not replace\n'; then
	echo "AP publisher accepted an injected atomic-replace failure" >&2
	exit 1
fi
AP_TEST_FAIL_PUBLISH_MOVE=0
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "refreshed profile" ]
[ "$(find "$TMP_DIR" -type d -name '.ap-script-config.stage.*' | wc -l)" -eq 0 ]
[ "$(stat -c %a "$TMP_DIR/ap2g5g.txt")" = 600 ]

# A destination swapped to a symlink after staging must fail closed and
# release the private stage without following or removing the symlink.
printf 'protected publish target\n' > "$TMP_DIR/protected"
ap_test_swap_publish_destination()
{
	rm -f "$TMP_DIR/ap2g5g.txt"
	ln -s "$TMP_DIR/protected" "$TMP_DIR/ap2g5g.txt"
	printf 'unsafe staged profile\n'
}
rm -f "$TMP_DIR/ap2g5g.txt"
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" ap_test_swap_publish_destination; then
	echo "publisher accepted a destination swapped to a symlink after staging" >&2
	exit 1
fi
[ -L "$TMP_DIR/ap2g5g.txt" ]
[ "$(cat "$TMP_DIR/protected")" = "protected publish target" ]
[ "$(find "$TMP_DIR" -type d -name '.ap-script-config.stage.*' | wc -l)" -eq 0 ]
rm -f "$TMP_DIR/ap2g5g.txt" "$TMP_DIR/protected"

rm -f "$TMP_DIR/ap2g5g.txt"
printf 'second profile\n' | ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt"
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "second profile" ]
ap_publish_tmp_config "$TMP_DIR/ap2g5g" printf 'filtered profile\n'
[ "$(cat "$TMP_DIR/ap2g5g")" = "filtered profile" ]
[ "$(stat -c %a "$TMP_DIR/ap2g5g")" = 600 ]
chmod 700 "$TMP_DIR"
if ap_publish_scan_config; then
	echo "AP scan-config publisher accepted a non-sticky temporary directory" >&2
	exit 1
fi
chmod 1777 "$TMP_DIR"
printf '# comment only\n\n' > "$TMP_DIR/comment-only"
rm -f "$TMP_DIR/ap2g5g"
ap_publish_tmp_config "$TMP_DIR/ap2g5g" awk '!/^#/ && !/^$/' "$TMP_DIR/comment-only"
[ -f "$TMP_DIR/ap2g5g" ] && [ ! -s "$TMP_DIR/ap2g5g" ]
if ap_publish_tmp_config "$TMP_DIR/outside" printf 'bad\n'; then
	echo "publisher accepted a destination outside its allowlist" >&2
	exit 1
fi
printf 'protected target\n' > "$TMP_DIR/protected"
# Remove the previously published regular config before planting the symlink.
rm -f "$TMP_DIR/ap2g5g.txt"
ln -s "$TMP_DIR/protected" "$TMP_DIR/ap2g5g.txt"
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'overwrite\n'; then
	echo "publisher followed a planted AP config symlink" >&2
	exit 1
fi
[ "$(cat "$TMP_DIR/protected")" = "protected target" ]
[ -L "$TMP_DIR/ap2g5g.txt" ]
rm -f "$TMP_DIR/ap2g5g.txt"

ln -s "$TMP_DIR/missing-config-target" "$TMP_DIR/ap2g5g.txt"
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'dangling overwrite\n'; then
	echo "publisher accepted a dangling AP config symlink" >&2
	exit 1
fi
[ -L "$TMP_DIR/ap2g5g.txt" ] && [ ! -e "$TMP_DIR/missing-config-target" ]
rm -f "$TMP_DIR/ap2g5g.txt"

chmod 700 "$TMP_DIR"
if ap_prepare_private_tmp_config_destination "$TMP_DIR/ap2g5g.txt"; then
	echo "publisher accepted a non-sticky temporary directory" >&2
	exit 1
fi
chmod 1777 "$TMP_DIR"

printf 'foreign config contents\n' > "$TMP_DIR/ap2g5g.txt"
AP_TEST_FAKE_CONFIG_OWNER=0
stat()
{
	if [ "$AP_TEST_FAKE_CONFIG_OWNER" -ne 0 ] &&
	   [ "$1" = "-c" ] && [ "$2" = "%u" ]; then
		printf '%s\n' "$AP_TEST_FAKE_CONFIG_OWNER"
	else
		command stat "$@"
	fi
}
CURRENT_UID=$(id -u)
AP_TEST_FAKE_CONFIG_OWNER=$((CURRENT_UID + 1))
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'foreign overwrite\n'; then
	echo "publisher replaced a config owned by another uid" >&2
	exit 1
fi
AP_TEST_FAKE_CONFIG_OWNER=0
[ "$(cat "$TMP_DIR/ap2g5g.txt")" = "foreign config contents" ]
rm -f "$TMP_DIR/ap2g5g.txt"

mkdir "$TMP_DIR/ap2g5g.txt"
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" printf 'overwrite\n'; then
	echo "publisher accepted a directory config destination" >&2
	exit 1
fi
rmdir "$TMP_DIR/ap2g5g.txt"
if ap_publish_tmp_config "$TMP_DIR/ap2g5g.txt" false; then
	echo "publisher accepted a failed content producer" >&2
	exit 1
fi
[ ! -e "$TMP_DIR/ap2g5g.txt" ]
[ "$(find "$TMP_DIR" -type d -name '.ap-script-config.stage.*' | wc -l)" -eq 0 ]
[ "$(find "$TMP_DIR" -type f -name '.ap-script-config.*' | wc -l)" -eq 0 ]
if [ "$(grep -Fc 'ap_prepare_private_tmp_config_destination "$_ap_publish_destination"' "$SOURCE")" -lt 6 ]; then
	echo "both AP config publisher copies must validate destination ownership" >&2
	exit 1
fi
if [ "$(grep -Fc '[ ! -k /tmp ]' "$SOURCE")" -lt 4 ]; then
	echo "both AP config stage allocators/cleanups must require sticky /tmp" >&2
	exit 1
fi
printf '%s\n' "AP relay private config publication, atomic refresh and symlink rejection: PASS"

SNIPPET=$(awk '
 /^ap_refresh_scan_process_counts\(\) \{$/ { if (found != 0) exit 1; found=1; capture=1 }
 capture { print }
 capture && /^}$/ { complete=1; exit }
 END { if (found != 1 || complete != 1) exit 1 }
' "$SOURCE") || { echo "could not extract AP process snapshot helper" >&2; exit 1; }
printf '%s\n' "$SNIPPET" | grep -Fq 'if ap_process_snapshot=$(ps); then' || {
 echo "AP monitor must check the process snapshot command status" >&2; exit 1;
}
printf '%s\n' "$SNIPPET" | grep -Fq '[ -e /tmp/apc.lock ] || [ -L /tmp/apc.lock ]' || {
 echo "AP monitor must capture lock presence before checking processes" >&2; exit 1;
}
[ "$(printf '%s\n' "$SNIPPET" | grep -Fc 'rm -f /tmp/apc.lock')" -eq 1 ] || {
 echo "AP lock removal must remain a single guarded operation" >&2; exit 1;
}
[ "$(printf '%s\n' "$SNIPPET" | grep -Fc '$(ps)')" -eq 1 ] || {
 echo "AP monitor must use one process snapshot for both worker counts" >&2; exit 1;
}
SNIPPET=$(printf '%s\n' "$SNIPPET" | sed 's|rm -f /tmp/apc.lock|rm -f "$APC_LOCK_FILE"|')
run_case()
{
 state=$1; expected=$2; initial_lock=${3:-present}; lock_file="$TMP_DIR/$state.lock"
 [ "$initial_lock" = "present" ] && : > "$lock_file"
 ps_calls_file="$TMP_DIR/$state.ps.calls"
 : > "$ps_calls_file"
 APC_LOCK_FILE="$lock_file" MOCK_PS_STATE="$state" MOCK_PS_CALLS_FILE="$ps_calls_file" AP_MONITOR_LOCK_SNIPPET="$SNIPPET" bash -c '
  ps()
  {
   printf "x" >> "$MOCK_PS_CALLS_FILE"
   case "$MOCK_PS_STATE" in
    script_only) printf "%s\n" "123 ap_script.sh" ;;
    helper_only) printf "%s\n" "124 sh_ezscript.sh connAPSite_scan" ;;
    both) printf "%s\n" "123 ap_script.sh"; printf "%s\n" "124 sh_ezscript.sh connAPSite_scan" ;;
    none) : ;;
    ps_failure) printf "%s\n" "124 sh_ezscript.sh connAPSite_scan"; return 2 ;;
    late_lock) (set -C; : > "$APC_LOCK_FILE") 2>/dev/null || : ;;
    *) return 2 ;;
   esac
  }
  eval "$AP_MONITOR_LOCK_SNIPPET"
  ap_refresh_scan_process_counts
 ' || { echo "AP lock gate failed for state: $state" >&2; exit 1; }
 [ "$(wc -c < "$ps_calls_file")" -eq 1 ] || {
  echo "AP monitor did not use exactly one ps snapshot: $state" >&2; exit 1;
 }
 case "$expected" in
  keep) [ -f "$lock_file" ] || { echo "lock removed unexpectedly: $state" >&2; exit 1; } ;;
  remove) [ ! -e "$lock_file" ] || { echo "stale lock retained after both processes exited" >&2; exit 1; } ;;
  *) exit 1 ;;
 esac
}
run_case script_only keep
run_case helper_only keep
run_case both keep
run_case none remove
run_case ps_failure keep
run_case late_lock keep absent
printf '%s\n' "AP relay lock cleanup uses one checked snapshot and preserves live locks: PASS"

# Exercise the firmware worker's scan-config publisher and exclusive lock
# acquisition with an isolated /tmp tree; never touch the host's real paths.
sed -n '/^ap_publish_scan_config()$/,/^)/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" > "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_acquire_scan_lock()$/,/^)/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_create_scan_work_dir()$/,/^}/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_cleanup_scan_work_dir()$/,/^}/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_prepare_blacklist_path()$/,/^)/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_snapshot_blacklist()$/,/^)/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
sed -n '/^ap_append_blacklist_entry()$/,/^)/p' "$SCAN_SOURCE" |
	sed "s|/tmp|$TMP_DIR|g" >> "$TMP_DIR/scan-config-functions.sh"
[ -s "$TMP_DIR/scan-config-functions.sh" ] || {
	echo "could not extract AP scan-config and lock helpers" >&2
	exit 1
}
. "$TMP_DIR/scan-config-functions.sh"

printf '%s\n' '# scan config' '' '2@4@1@router@secret' > "$TMP_DIR/ap2g5g.txt"
rm -f "$TMP_DIR/ap2g5g"
ap_publish_scan_config
[ "$(cat "$TMP_DIR/ap2g5g")" = "2@4@1@router@secret" ]
[ "$(stat -c %a "$TMP_DIR/ap2g5g")" = 600 ]

rm -f "$TMP_DIR/ap2g5g"
ln -s "$TMP_DIR/missing-target" "$TMP_DIR/ap2g5g"
if ap_publish_scan_config; then
	echo "AP publisher followed a dangling scan-config symlink" >&2
	exit 1
fi
[ -L "$TMP_DIR/ap2g5g" ] && [ ! -e "$TMP_DIR/missing-target" ]
rm -f "$TMP_DIR/ap2g5g"

printf '%s\n' 'protected config' > "$TMP_DIR/protected-config"
cp "$TMP_DIR/protected-config" "$TMP_DIR/protected-before"
ln -s "$TMP_DIR/protected-config" "$TMP_DIR/ap2g5g"
if ap_publish_scan_config; then
	echo "AP publisher followed a scan-config symlink" >&2
	exit 1
fi
cmp "$TMP_DIR/protected-before" "$TMP_DIR/protected-config"
[ -L "$TMP_DIR/ap2g5g" ]
rm -f "$TMP_DIR/ap2g5g"

mkdir "$TMP_DIR/ap2g5g"
if ap_publish_scan_config; then
	echo "AP publisher accepted a directory scan-config destination" >&2
	exit 1
fi
[ -d "$TMP_DIR/ap2g5g" ]
rmdir "$TMP_DIR/ap2g5g"

mv "$TMP_DIR/ap2g5g.txt" "$TMP_DIR/ap2g5g.txt.saved"
if ap_publish_scan_config; then
	echo "AP publisher accepted a missing scan-config source" >&2
	exit 1
fi
mv "$TMP_DIR/ap2g5g.txt.saved" "$TMP_DIR/ap2g5g.txt"
printf '%s\n' 'linked source' > "$TMP_DIR/ap2g5g.txt.link"
mv "$TMP_DIR/ap2g5g.txt" "$TMP_DIR/ap2g5g.txt.regular"
ln -s "$TMP_DIR/ap2g5g.txt.link" "$TMP_DIR/ap2g5g.txt"
if ap_publish_scan_config; then
	echo "AP publisher followed a symlinked scan-config source" >&2
	exit 1
fi
rm -f "$TMP_DIR/ap2g5g.txt"
mv "$TMP_DIR/ap2g5g.txt.regular" "$TMP_DIR/ap2g5g.txt"
rm -f "$TMP_DIR/ap2g5g.txt.link"

if ! ap_publish_scan_config; then
	echo "AP scan-config publisher did not restore a valid profile before lock tests" >&2
	exit 1
fi
ap_acquire_scan_lock
[ "$(stat -c %a "$TMP_DIR/apc.lock")" = 600 ]
cp "$TMP_DIR/apc.lock" "$TMP_DIR/lock-before"
if ap_acquire_scan_lock; then
	echo "AP scan lock acquired twice" >&2
	exit 1
fi
cmp "$TMP_DIR/lock-before" "$TMP_DIR/apc.lock"
rm -f "$TMP_DIR/apc.lock"
chmod 700 "$TMP_DIR"
if ap_acquire_scan_lock; then
	echo "AP scan lock accepted a non-sticky temporary directory" >&2
	exit 1
fi
[ ! -e "$TMP_DIR/apc.lock" ]
chmod 1777 "$TMP_DIR"

ln -s "$TMP_DIR/lock-target-missing" "$TMP_DIR/apc.lock"
if ap_acquire_scan_lock; then
	echo "AP lock acquisition followed a dangling symlink" >&2
	exit 1
fi
[ -L "$TMP_DIR/apc.lock" ] && [ ! -e "$TMP_DIR/lock-target-missing" ]
rm -f "$TMP_DIR/apc.lock"

printf '%s\n' 'protected lock' > "$TMP_DIR/lock-protected"
cp "$TMP_DIR/lock-protected" "$TMP_DIR/lock-protected-before"
ln -s "$TMP_DIR/lock-protected" "$TMP_DIR/apc.lock"
if ap_acquire_scan_lock; then
	echo "AP lock acquisition followed a symlink" >&2
	exit 1
fi
cmp "$TMP_DIR/lock-protected-before" "$TMP_DIR/lock-protected"
[ -L "$TMP_DIR/apc.lock" ]
rm -f "$TMP_DIR/apc.lock"

mkdir "$TMP_DIR/apc.lock"
if ap_acquire_scan_lock; then
	echo "AP lock acquisition accepted a directory" >&2
	exit 1
fi
[ -d "$TMP_DIR/apc.lock" ]
rmdir "$TMP_DIR/apc.lock"

rm -f "$TMP_DIR/apc.lock"
mv "$TMP_DIR/ap2g5g" "$TMP_DIR/ap2g5g.saved"
if ap_acquire_scan_lock; then
	echo "AP lock acquired without a scan configuration" >&2
	exit 1
fi
[ ! -e "$TMP_DIR/apc.lock" ]
mv "$TMP_DIR/ap2g5g.saved" "$TMP_DIR/ap2g5g"

rm -f "$TMP_DIR/apc.lock"
(
	. "$TMP_DIR/scan-config-functions.sh"
	if ap_acquire_scan_lock; then printf '%s\n' acquired; else printf '%s\n' busy; fi
) > "$TMP_DIR/race-one" &
race_one_pid=$!
(
	. "$TMP_DIR/scan-config-functions.sh"
	if ap_acquire_scan_lock; then printf '%s\n' acquired; else printf '%s\n' busy; fi
) > "$TMP_DIR/race-two" &
race_two_pid=$!
wait "$race_one_pid"
wait "$race_two_pid"
acquired_count=$(awk '$1 == "acquired" { count++ } END { print count+0 }' "$TMP_DIR/race-one" "$TMP_DIR/race-two")
busy_count=$(awk '$1 == "busy" { count++ } END { print count+0 }' "$TMP_DIR/race-one" "$TMP_DIR/race-two")
[ "$acquired_count" -eq 1 ] && [ "$busy_count" -eq 1 ]
[ "$(stat -c %a "$TMP_DIR/apc.lock")" = 600 ]
if [ "$(grep -Fc '[ ! -k /tmp ]' "$SCAN_SOURCE")" -lt 3 ] ||
   ! grep -Fq '[ -d /tmp ] && [ -k /tmp ] || exit 1' "$SCAN_SOURCE" ||
   ! grep -Fq '[ -d /tmp ] && [ -k /tmp ] || return 1' "$SCAN_SOURCE"; then
	echo "AP worker paths must require sticky /tmp" >&2
	exit 1
fi
if [ "$(grep -Fc 'ap_prepare_private_tmp_config_destination /tmp/ap2g5g' "$SCAN_SOURCE")" -lt 2 ]; then
	echo "AP scan-config publisher must validate source and destination ownership" >&2
	exit 1
fi
printf '%s\n' "AP scan-config symlink and concurrent lock regression: PASS"

# AP scan matching uses a mode-0700 private directory so concurrent or
# unprivileged processes cannot plant links at the worker's scratch files.
AP_SCAN_WORK_DIR=
chmod 700 "$TMP_DIR"
if ap_create_scan_work_dir; then
	echo "AP scan workspace accepted a non-sticky temporary directory" >&2
	exit 1
fi
[ -z "$AP_SCAN_WORK_DIR" ]
chmod 1777 "$TMP_DIR"
protected_scan_dir="$TMP_DIR/protected-scan-dir"
mkdir "$protected_scan_dir"
first_scan_candidate="$TMP_DIR/.ap-ezscript-scan.$$".0
ln -s "$protected_scan_dir" "$first_scan_candidate"
ap_create_scan_work_dir
owned_scan_dir=$AP_SCAN_WORK_DIR
[ -d "$owned_scan_dir" ] && [ ! -L "$owned_scan_dir" ]
[ "$owned_scan_dir" != "$first_scan_candidate" ]
[ -L "$first_scan_candidate" ]
[ "$(stat -c %a "$owned_scan_dir")" = 700 ]
[ "$(stat -c %a "$owned_scan_dir/site_survey")" = 600 ]
[ "$(stat -c %a "$owned_scan_dir/apc")" = 600 ]
printf '%s\n' 'private scratch' > "$owned_scan_dir/site_survey"
[ ! -e "$protected_scan_dir/site_survey" ]
chmod 700 "$TMP_DIR"
if ap_cleanup_scan_work_dir; then
	echo "AP scan cleanup accepted a non-sticky temporary directory" >&2
	exit 1
fi
[ -d "$owned_scan_dir" ]
chmod 1777 "$TMP_DIR"
ap_cleanup_scan_work_dir
[ -z "$AP_SCAN_WORK_DIR" ]
[ ! -e "$owned_scan_dir" ]
AP_SCAN_WORK_DIR="$protected_scan_dir"
if ap_cleanup_scan_work_dir; then
	echo "AP cleanup accepted a workspace outside its PID-owned path" >&2
	exit 1
fi
[ -d "$protected_scan_dir" ]
AP_SCAN_WORK_DIR=
[ -d "$protected_scan_dir" ]
rm -f "$first_scan_candidate"
rmdir "$protected_scan_dir"
if grep -Fq '/tmp/ap2g5g_site_survey' "$SCAN_SOURCE" ||
   grep -Fq '/tmp/ap2g5g_apc' "$SCAN_SOURCE"; then
	echo "AP worker still uses globally predictable scan scratch files" >&2
	exit 1
fi
if grep -Fq 'rm -rf "$AP_SCAN_WORK_DIR"' "$SCAN_SOURCE"; then
	echo "AP workspace cleanup still uses recursive path deletion" >&2
	exit 1
fi
if ! grep -Fq '/tmp/.ap-ezscript-scan.$$.$attempt' "$SCAN_SOURCE"; then
	echo "AP workspace allocation is not scoped to the worker PID" >&2
	exit 1
fi
if ! grep -Fq "trap 'ap_cleanup_scan_work_dir' 0" "$SCAN_SOURCE"; then
	echo "AP worker does not clean its private scan directory on exit" >&2
	exit 1
fi
printf '%s\n' "AP scan scratch isolation and exit cleanup regression: PASS"

# The blacklist path must remain owned by the worker uid in sticky /tmp.
chmod 1777 "$TMP_DIR"
# A missing global list is claimed exclusively, and the resulting regular file
# is private and owned by the current worker.
AP_SCAN_WORK_DIR=
ap_create_scan_work_dir
rm -f "$TMP_DIR/apblack.txt"
ap_prepare_blacklist_path
[ -f "$TMP_DIR/apblack.txt" ] && [ ! -L "$TMP_DIR/apblack.txt" ]
[ "$(stat -c %a "$TMP_DIR/apblack.txt")" = 600 ]
[ "$(stat -c %u "$TMP_DIR/apblack.txt")" = "$(id -u)" ]
ap_cleanup_scan_work_dir
[ -z "$AP_SCAN_WORK_DIR" ]

# Snapshot and atomic blacklist replacement preserve the existing list while
# never appending through a predictable /tmp symlink.
AP_SCAN_WORK_DIR=
ap_create_scan_work_dir
rm -f "$TMP_DIR/apblack.txt"
ap_snapshot_blacklist
[ -f "$AP_SCAN_WORK_DIR/blacklist" ] && [ ! -s "$AP_SCAN_WORK_DIR/blacklist" ]
[ "$(stat -c %a "$AP_SCAN_WORK_DIR/blacklist")" = 600 ]
ap_append_blacklist_entry "first blacklist record"
[ "$(cat "$TMP_DIR/apblack.txt")" = "first blacklist record" ]
ap_append_blacklist_entry "second blacklist record"
[ "$(cat "$TMP_DIR/apblack.txt")" = "$(printf '%s\n%s' 'first blacklist record' 'second blacklist record')" ]
[ "$(stat -c %a "$TMP_DIR/apblack.txt")" = 600 ]

# A failed atomic rename must preserve the old published blacklist.
cp "$TMP_DIR/apblack.txt" "$TMP_DIR/apblack.before"
AP_TEST_FAIL_PUBLISH_MOVE=1
if ap_append_blacklist_entry "must not be published"; then
	echo "AP blacklist accepted an injected rename failure" >&2
	exit 1
fi
AP_TEST_FAIL_PUBLISH_MOVE=0
cmp "$TMP_DIR/apblack.before" "$TMP_DIR/apblack.txt"

# Existing and dangling symlinks, plus non-regular destinations, fail closed.
printf '%s\n' 'protected blacklist target' > "$TMP_DIR/blacklist-protected"
cp "$TMP_DIR/blacklist-protected" "$TMP_DIR/blacklist-protected.before"
rm -f "$TMP_DIR/apblack.txt"
ln -s "$TMP_DIR/blacklist-protected" "$TMP_DIR/apblack.txt"
if ap_snapshot_blacklist; then
	echo "AP blacklist snapshot accepted a planted symlink" >&2
	exit 1
fi
if ap_append_blacklist_entry "symlink attempt"; then
	echo "AP blacklist append accepted a planted symlink" >&2
	exit 1
fi
cmp "$TMP_DIR/blacklist-protected.before" "$TMP_DIR/blacklist-protected"
[ -L "$TMP_DIR/apblack.txt" ]
rm -f "$TMP_DIR/apblack.txt"

ln -s "$TMP_DIR/blacklist-missing" "$TMP_DIR/apblack.txt"
if ap_snapshot_blacklist; then
	echo "AP blacklist snapshot accepted a dangling symlink" >&2
	exit 1
fi
if ap_append_blacklist_entry "dangling attempt"; then
	echo "AP blacklist append accepted a dangling symlink" >&2
	exit 1
fi
[ -L "$TMP_DIR/apblack.txt" ] && [ ! -e "$TMP_DIR/blacklist-missing" ]
rm -f "$TMP_DIR/apblack.txt"

mkdir "$TMP_DIR/apblack.txt"
if ap_snapshot_blacklist; then
	echo "AP blacklist snapshot accepted a directory" >&2
	exit 1
fi
if ap_append_blacklist_entry "directory attempt"; then
	echo "AP blacklist append accepted a directory" >&2
	exit 1
fi
[ -d "$TMP_DIR/apblack.txt" ]
rmdir "$TMP_DIR/apblack.txt"

# Operator reset remains supported: the empty regular file yields an empty
# snapshot and the next append starts a fresh list.
: > "$TMP_DIR/apblack.txt"
ap_snapshot_blacklist
[ ! -s "$AP_SCAN_WORK_DIR/blacklist" ]
ap_append_blacklist_entry "after operator reset"
[ "$(cat "$TMP_DIR/apblack.txt")" = "after operator reset" ]

# An ordinary non-sticky temp directory is not safe for a root-owned pathname.
chmod 700 "$TMP_DIR"
if ap_prepare_blacklist_path; then
	echo "AP blacklist accepted a non-sticky shared directory" >&2
	exit 1
fi
chmod 1777 "$TMP_DIR"

ap_cleanup_scan_work_dir
[ -z "$AP_SCAN_WORK_DIR" ]
[ ! -e "$TMP_DIR/apblack-work" ]
rm -f "$TMP_DIR/apblack.txt" "$TMP_DIR/apblack.before" "$TMP_DIR/blacklist-protected" "$TMP_DIR/blacklist-protected.before"
if grep -Fq '本次忽略现有黑名单' "$SCAN_SOURCE"; then
	echo "AP worker still scans after an unsafe blacklist snapshot" >&2
	exit 1
fi
if ! grep -Fq 'ap_prepare_blacklist_path || exit 1' "$SCAN_SOURCE"; then
	echo "AP blacklist does not validate the shared path before access" >&2
	exit 1
fi
if grep -Fq '>> /tmp/apblack.txt' "$SCAN_SOURCE" ||
   grep -Fq 'grep "【SSID:$rtwlt_sta_bssid" /tmp/apblack.txt' "$SCAN_SOURCE"; then
	echo "AP worker still reads or appends directly to the global blacklist" >&2
	exit 1
fi
printf '%s\n' "AP blacklist snapshot and atomic append regression: PASS"

# Guard the caller contract too: a lock loser must return before the owner-only
# cleanup path at the bottom of connAPSite.
if grep -Fq 'touch /tmp/apc.lock' "$SCAN_SOURCE"; then
	echo "AP worker still uses non-exclusive lock creation" >&2
	exit 1
fi
if grep -Fq 'cat /tmp/ap2g5g.txt | grep' "$SCAN_SOURCE"; then
	echo "AP worker still redirects into the predictable scan-config path" >&2
	exit 1
fi
if ! grep -Fq 'if ! ap_acquire_scan_lock; then' "$SCAN_SOURCE"; then
	echo "AP worker does not fail closed when another scan owns the lock" >&2
	exit 1
fi

# Existing monitors are hot-reconfigured through the published profile. Do
# not SIGTERM them: the shell may still be waiting for a long child sleep when
# ps is sampled, and an immediate sample used to suppress the replacement.
if grep -Fq 'killall sh_apauto.sh' "$SOURCE"; then
	echo "AP monitor restart still uses process-name-wide killall" >&2
	exit 1
fi
if ! grep -Fq 'ap_start_auto_monitor "$ap_auto_script" "$1"' "$SOURCE"; then
	echo "AP monitor startup does not use the tested lifecycle helper" >&2
	exit 1
fi
sed -n '/^ap_start_auto_monitor()$/,/^}/p' "$SOURCE" > "$TMP_DIR/ap-auto-start-function.sh"
[ -s "$TMP_DIR/ap-auto-start-function.sh" ] || {
	echo "could not extract AP monitor lifecycle helper" >&2
	exit 1
}
AP_AUTO_START_HELPER="$TMP_DIR/ap-auto-start-function.sh"
AP_MONITOR_LAUNCH_LOG="$TMP_DIR/ap-auto-launch.log"
export AP_MONITOR_LAUNCH_LOG

(
	. "$AP_AUTO_START_HELPER"
	ps()
	{
		printf '%s\n' "123 /home/root/.sh_apauto.1.0/sh_apauto.sh"
	}
	existing_dir="$TMP_DIR/existing-monitor"
	mkdir "$existing_dir"
	existing_script="$existing_dir/sh_apauto.sh"
	printf '%s\n' '#!/bin/sh' 'exit 0' > "$existing_script"
	chmod 700 "$existing_script"
	ap_start_auto_monitor "$existing_script" replacement
	[ ! -e "$existing_script" ] || {
		echo "AP monitor created a duplicate while an existing monitor was present" >&2
		exit 1
	}
	[ ! -e "$AP_MONITOR_LAUNCH_LOG" ] || {
		echo "AP monitor launched a duplicate while an existing monitor was present" >&2
		exit 1
	}
	[ ! -e "$existing_dir" ] || {
		echo "AP monitor did not clean its discarded private script directory" >&2
		exit 1
	}
)

(
	. "$AP_AUTO_START_HELPER"
	ps() { :; }
	new_dir="$TMP_DIR/new-monitor"
	mkdir "$new_dir"
	new_script="$new_dir/sh_apauto.sh"
	cat > "$new_script" <<'EOF'
#!/bin/sh
printf '%s\n' "$1" > "$AP_MONITOR_LAUNCH_LOG"
EOF
	chmod 700 "$new_script"
	ap_start_auto_monitor "$new_script" fresh-start
	wait
	[ "$(cat "$AP_MONITOR_LAUNCH_LOG")" = "fresh-start" ] || {
		echo "AP monitor did not launch when no existing monitor was present" >&2
		exit 1
	}
	rm -f "$new_script"
	rmdir "$new_dir"
)

# A process scanner can emit partial output and still fail. That result is
# UNKNOWN, so retain the staged replacement without starting a duplicate.
(
	. "$AP_AUTO_START_HELPER"
	ps()
	{
		printf '%s\n' "123 /home/root/.sh_apauto.1.0/sh_apauto.sh"
		return 1
	}
	rm -f "$AP_MONITOR_LAUNCH_LOG"
	failed_dir="$TMP_DIR/unknown-monitor-state"
	mkdir "$failed_dir"
	failed_script="$failed_dir/sh_apauto.sh"
	printf '%s\n' '#!/bin/sh' 'exit 0' > "$failed_script"
	chmod 700 "$failed_script"
	if ap_start_auto_monitor "$failed_script" uncertain-scan; then
		echo "AP monitor launched while process enumeration failed" >&2
		exit 1
	fi
	[ -f "$failed_script" ] || {
		echo "AP monitor discarded the staged replacement after a failed process scan" >&2
		exit 1
	}
	[ -d "$failed_dir" ] || {
		echo "AP monitor removed the private stage directory after a failed process scan" >&2
		exit 1
	}
	[ ! -e "$AP_MONITOR_LAUNCH_LOG" ] || {
		echo "AP monitor launched a duplicate after a failed process scan" >&2
		exit 1
	}
	rm -f "$failed_script"
	rmdir "$failed_dir"
)
printf '%s\n' "AP monitor preserves running instance, fails closed on scan errors and starts only when absent: PASS"

