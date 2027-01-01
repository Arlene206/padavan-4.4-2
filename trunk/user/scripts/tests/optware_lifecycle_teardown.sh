#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
helper="$script_dir/../files/sbin/optware_lifecycle_lock.sh"
tmpdir=$(mktemp -d "/tmp/padavan-optware-teardown.XXXXXX")
cleanup()
{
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

mkdir -p "$tmpdir/bin" "$tmpdir/services-fail" "$tmpdir/services-ok"

write_mock "$tmpdir/bin/logger" <<'MOCK'
exit 0
MOCK
write_mock "$tmpdir/bin/sleep" <<'MOCK'
exit 0
MOCK
write_mock "$tmpdir/bin/umount" <<'MOCK'
count=0
[ ! -f "$UMOUNT_LOG" ] || count=$(cat "$UMOUNT_LOG")
count=$((count + 1))
printf '%s\n' "$count" > "$UMOUNT_LOG"
case "$UMOUNT_MODE:$count" in
	success:*) exit 0 ;;
	retry:1) exit 1 ;;
	retry:*) exit 0 ;;
	fail:*) exit 1 ;;
	*) exit 2 ;;
esac
MOCK
write_mock "$tmpdir/bin/swapoff" <<'MOCK'
[ "$1" = "/opt/.swap" ] || exit 2
if flock -n 9 2>/dev/null; then
	echo "swapoff inherited Optware lifecycle lock fd 9" >&2
	exit 90
fi
printf '%s\n' "$1" >> "$SWAPOFF_LOG"
case "$SWAPOFF_MODE" in
	success)
		printf 'Filename Type Size Used Priority\n' > "$SWAPS_FILE"
		exit 0
		;;
	fail)
		exit 1
		;;
	remain)
		exit 0
		;;
	*)
		exit 2
		;;
esac
MOCK
chmod +x "$tmpdir/bin/logger" "$tmpdir/bin/sleep" "$tmpdir/bin/umount" "$tmpdir/bin/swapoff"
PATH="$tmpdir/bin:$PATH"
export PATH

write_mock "$tmpdir/services-fail/S01-first" <<'MOCK'
printf 'S01-first\n' >> "$SERVICE_LOG"
exit 0
MOCK
write_mock "$tmpdir/services-fail/S02 fail with space" <<'MOCK'
printf 'S02 fail with space\n' >> "$SERVICE_LOG"
exit 1
MOCK
write_mock "$tmpdir/services-fail/S03-last" <<'MOCK'
printf 'S03-last\n' >> "$SERVICE_LOG"
exit 0
MOCK
write_mock "$tmpdir/services-ok/S01-first" <<'MOCK'
printf 'S01-first\n' >> "$SERVICE_LOG"
exit 0
MOCK
write_mock "$tmpdir/services-ok/S02 last with space" <<'MOCK'
printf 'S02 last with space\n' >> "$SERVICE_LOG"
exit 0
MOCK
chmod +x "$tmpdir"/services-fail/S??* "$tmpdir"/services-ok/S??*

. "$helper"

# The source device and mountpoint must match one exact /proc/mounts row.
# In particular, /dev/sda10 must never be treated as /dev/sda1.
MOUNTS_FILE="$tmpdir/proc-mounts"
expect_mount_status()
{
	_expected=$3
	if optware_lifecycle_mount_matches "$1" "$2" "$MOUNTS_FILE"; then
		_actual=0
	else
		_actual=$?
	fi
	[ "$_actual" -eq "$_expected" ] || {
		echo "mount match [$1] [$2] returned $_actual, expected $_expected" >&2
		exit 1
	}
}

printf '%s\n' '/dev/sda10 /opt ext4 rw,relatime 0 0' > "$MOUNTS_FILE"
expect_mount_status /dev/sda10 /opt 0
expect_mount_status /dev/sda1 /opt 1
expect_mount_status /dev/sda10 /mnt/share 1
expect_mount_status /dev/sda11 /opt 1

# Incomplete, duplicated, empty, or unreadable inventories are UNKNOWN.
printf '%s\n' '/dev/sda10 /opt ext4 rw,relatime 0' > "$MOUNTS_FILE"
expect_mount_status /dev/sda10 /opt 2
printf '%s\n' '/dev/sda10 /opt ext4 rw,relatime 0 0' '/dev/sda10 /opt ext4 rw,relatime 0 0' > "$MOUNTS_FILE"
expect_mount_status /dev/sda10 /opt 2
: > "$MOUNTS_FILE"
expect_mount_status /dev/sda10 /opt 2
rm -f "$MOUNTS_FILE"
expect_mount_status /dev/sda10 /opt 2
expect_mount_status "" /opt 2

LOCK_FILE="$tmpdir/optware-lifecycle.lock"
(umask 077; : > "$LOCK_FILE")
[ "$(stat -c %a "$LOCK_FILE")" = 600 ]
optware_lifecycle_lock_acquire "$LOCK_FILE"

SERVICE_LOG="$tmpdir/service.log"
export SERVICE_LOG
if optware_lifecycle_stop_services "$tmpdir/services-fail"; then
	echo "service stop failure was not propagated" >&2
	exit 1
fi
expected=$(printf 'S03-last\nS02 fail with space\nS01-first')
[ "$(cat "$SERVICE_LOG")" = "$expected" ] || {
	echo "failed service did not preserve reverse order / continue attempts" >&2
	exit 1
}

: > "$SERVICE_LOG"
if ! optware_lifecycle_stop_services "$tmpdir/services-ok"; then
	echo "successful service stop set returned failure" >&2
	exit 1
fi
expected=$(printf 'S02 last with space\nS01-first')
[ "$(cat "$SERVICE_LOG")" = "$expected" ] || {
	echo "successful service stop order mismatch" >&2
	exit 1
}

UMOUNT_LOG="$tmpdir/umount.calls"
export UMOUNT_LOG
run_umount_test()
{
	UMOUNT_MODE=$1
	expected_status=$2
	expected_calls=$3
	export UMOUNT_MODE
	: > "$UMOUNT_LOG"
	if optware_lifecycle_umount_opt; then
		actual_status=0
	else
		actual_status=$?
	fi
	[ "$actual_status" -eq "$expected_status" ] || {
		echo "umount mode $UMOUNT_MODE returned $actual_status, expected $expected_status" >&2
		exit 1
	}
	actual_calls=$(cat "$UMOUNT_LOG")
	[ "$actual_calls" -eq "$expected_calls" ] || {
		echo "umount mode $UMOUNT_MODE made $actual_calls attempts, expected $expected_calls" >&2
		exit 1
	}
}

run_umount_test success 0 1
run_umount_test retry 0 2
run_umount_test fail 1 2

# Swap release is based on an exact /proc/swaps entry, not file existence or
# a path prefix. Unknown or malformed inventory and failed swapoff are fatal.
SWAPS_FILE="$tmpdir/proc-swaps"
SWAPOFF_LOG="$tmpdir/swapoff.log"
export SWAPS_FILE SWAPOFF_LOG
swap_header='Filename Type Size Used Priority'
: > "$SWAPOFF_LOG"
printf '%s\n' "$swap_header" > "$SWAPS_FILE"
SWAPOFF_MODE=fail
export SWAPOFF_MODE
if ! optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "inactive swap file was treated as a teardown failure" >&2
	exit 1
fi
[ ! -s "$SWAPOFF_LOG" ] || {
	echo "inactive swap file unexpectedly invoked swapoff" >&2
	exit 1
}

printf '%s\n' "$swap_header" '/opt/.swap.old file 1024 0 -2' > "$SWAPS_FILE"
if ! optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "swap path prefix was mistaken for the exact swap file" >&2
	exit 1
fi
[ ! -s "$SWAPOFF_LOG" ] || {
	echo "prefix-only swap entry unexpectedly invoked swapoff" >&2
	exit 1
}

printf '%s\n' "$swap_header" '/opt/.swap file 1024 1 -2' > "$SWAPS_FILE"
SWAPOFF_MODE=success
export SWAPOFF_MODE
if ! optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "successful swapoff and inactive postcondition were rejected" >&2
	exit 1
fi
[ "$(wc -l < "$SWAPOFF_LOG")" -eq 1 ] || {
	echo "active swap was not released exactly once" >&2
	exit 1
}
[ "$(cat "$SWAPS_FILE")" = "$swap_header" ] || {
	echo "successful swapoff mock did not publish the inactive inventory" >&2
	exit 1
}

: > "$SWAPOFF_LOG"
printf '%s\n' "$swap_header" '/opt/.swap file 1024 1 -2' > "$SWAPS_FILE"
SWAPOFF_MODE=fail
export SWAPOFF_MODE
if optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "swapoff command failure was reported as success" >&2
	exit 1
fi
[ "$(wc -l < "$SWAPOFF_LOG")" -eq 1 ] || {
	echo "active swapoff failure was not attempted exactly once" >&2
	exit 1
}

: > "$SWAPOFF_LOG"
printf '%s\n' "$swap_header" '/opt/.swap file 1024 1 -2' > "$SWAPS_FILE"
SWAPOFF_MODE=remain
export SWAPOFF_MODE
if optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "swap remaining active after a successful command was accepted" >&2
	exit 1
fi

: > "$SWAPOFF_LOG"
rm -f "$SWAPS_FILE"
SWAPOFF_MODE=success
export SWAPOFF_MODE
if optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "unreadable swap inventory was treated as inactive" >&2
	exit 1
fi
[ ! -s "$SWAPOFF_LOG" ] || {
	echo "swapoff was attempted without a readable inventory" >&2
	exit 1
}

printf '%s\n' "$swap_header" '/opt/.swap file invalid used -2' > "$SWAPS_FILE"
if optware_lifecycle_swapoff_file /opt/.swap "$SWAPS_FILE"; then
	echo "malformed swap inventory was treated as inactive" >&2
	exit 1
fi
[ ! -s "$SWAPOFF_LOG" ] || {
	echo "swapoff was attempted with a malformed inventory" >&2
	exit 1
}

# Missing service directories fail closed, while an existing empty init.d
# directory is a valid installation with no registered services.
if optware_lifecycle_stop_services "$tmpdir/missing"; then
	echo "missing service directory was treated as a successful stop" >&2
	exit 1
fi
mkdir -p "$tmpdir/services-empty"
if ! optware_lifecycle_stop_services "$tmpdir/services-empty"; then
	echo "empty service directory was treated as a failed stop" >&2
	exit 1
fi

# A valid-looking init.d leaf is unsafe when an ancestor redirects the path
# outside the mounted tree. Reject it before either start or stop hooks execute.
checked_root="$tmpdir/checked-opt"
checked_outside="$tmpdir/checked-outside"
checked_log="$tmpdir/checked-service.log"
mkdir -p "$checked_root" "$checked_outside/init.d"
ln -s "$checked_outside" "$checked_root/etc"
write_mock "$checked_outside/init.d/S01-escaped" <<'MOCK'
printf 'escaped hook ran\n' >> "$SERVICE_LOG"
exit 0
MOCK
SERVICE_LOG="$checked_log"
export SERVICE_LOG
: > "$SERVICE_LOG"
for checked_action in start stop; do
	if optware_lifecycle_run_services_checked \
		"$checked_root" "$checked_root/etc/init.d" "$checked_action"; then
		echo "Optware service runner accepted a symlinked ancestor for $checked_action" >&2
		exit 1
	fi
done
[ ! -s "$SERVICE_LOG" ] || {
	echo "Optware service runner executed a hook outside the mounted tree" >&2
	exit 1
}
echo "Optware checked service runner rejects symlinked ancestors before hooks: PASS"

# A missing final init.d directory is permitted by ancestry-only validation
# as a prospective path, but teardown must reject it before treating it as an
# empty service set or allowing swapoff/unmount to proceed.
checked_missing_root="$tmpdir/checked-missing-opt"
mkdir -p "$checked_missing_root/etc"
if optware_lifecycle_run_services_checked \
	"$checked_missing_root" "$checked_missing_root/etc/init.d" stop; then
	echo "Optware teardown accepted a missing required init.d directory" >&2
	exit 1
fi
echo "Optware checked service runner rejects a missing init.d directory: PASS"

# The teardown caller must keep host links intact until its unmount has
# succeeded. Exercise the extracted restoration helper with isolated paths.
opt_umount="$script_dir/../../optware/opt-umount.sh"
sed -n '/^optware_restore_host_links()/,/^}/p' "$opt_umount" > "$tmpdir/optware-restore-host-links.sh"
sed -n '/^optware_recover_unmounted_host_links()/,/^}/p' "$opt_umount" >> "$tmpdir/optware-restore-host-links.sh"
self_name="opt-umount.sh"
. "$tmpdir/optware-restore-host-links.sh"
host_root="$tmpdir/host"
opt_root="$tmpdir/opt"
mkdir -p "$host_root/home" "$host_root/etc" "$opt_root/home/admin" "$opt_root/etc"
home_link="$host_root/home/admin"
home_target="$host_root/home/root"
localtime_link="$host_root/etc/localtime"
ln -s "$opt_root/home/admin" "$home_link"
printf "original host timezone\n" > "$localtime_link"
optware_lifecycle_save_host_localtime "$localtime_link"
ln -s "$opt_root/etc/localtime" "$localtime_link"
optware_restore_host_links "$home_link" "$home_target" "$localtime_link"
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "$home_target" ]
[ -f "$localtime_link" ] && [ "$(cat "$localtime_link")" = "original host timezone" ]
[ ! -e "$localtime_link.optware-backup" ] && [ ! -L "$localtime_link.optware-backup" ]
echo "Optware localtime original host entry is restored on teardown: PASS"

# With no Optware backup state, teardown must leave an untouched host entry alone.
unmanaged_target="$host_root/etc/unmanaged-timezone"
unmanaged_link="$host_root/etc/unmanaged-localtime"
printf "unmanaged timezone\n" > "$unmanaged_target"
ln -s "$unmanaged_target" "$unmanaged_link"
optware_lifecycle_restore_host_localtime "$unmanaged_link"
[ -L "$unmanaged_link" ] && [ "$(cat "$unmanaged_link")" = "unmanaged timezone" ]
echo "Optware teardown leaves unmanaged localtime entries untouched: PASS"

# If host localtime was absent before Optware, restore that absence.
absent_link="$host_root/etc/absent-localtime"
optware_lifecycle_save_host_localtime "$absent_link"
ln -s "$opt_root/etc/localtime" "$absent_link"
optware_lifecycle_restore_host_localtime "$absent_link"
[ ! -e "$absent_link" ] && [ ! -L "$absent_link" ]
[ ! -e "$absent_link.optware-absent" ] && [ ! -L "$absent_link.optware-absent" ]
echo "Optware localtime absence is restored on teardown: PASS"

# A failed home-path update must not continue deleting the localtime link.
blocked_home="$host_root/home/blocked-admin"
mkdir "$blocked_home"
printf "original host timezone\n" > "$localtime_link"
optware_lifecycle_save_host_localtime "$localtime_link"
ln -s "$opt_root/etc/localtime" "$localtime_link"
if optware_restore_host_links "$blocked_home" "$home_target" "$localtime_link" 2>/dev/null; then
	echo "Optware host-link restoration accepted a real directory destination" >&2
	exit 1
fi
[ -d "$blocked_home" ] && [ -L "$localtime_link" ]
[ -f "$localtime_link.optware-backup" ] && [ "$(cat "$localtime_link.optware-backup")" = "original host timezone" ]

# If the atomic rename fails, retain the original Optware link and localtime.
rm -f "$home_link"
ln -s /opt/home/admin "$home_link"
home_link_tmp="${home_link}.optware-restore.$$"
if (
	mv()
	{
		return 74
	}
	optware_restore_host_links "$home_link" "$home_target" "$localtime_link"
) 2>/dev/null; then
	echo "Optware home-link restoration accepted a failed atomic rename" >&2
	exit 1
fi
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "/opt/home/admin" ]
[ -L "$localtime_link" ]
[ -f "$localtime_link.optware-backup" ] && [ "$(cat "$localtime_link.optware-backup")" = "original host timezone" ]
[ ! -e "$home_link_tmp" ] && [ ! -L "$home_link_tmp" ]

# The first unmount succeeded but host-link publication failed. A later eject
# retry must enter the no-/opt recovery path and finish both pending restores.
optware_recover_unmounted_host_links "$home_link" "$home_target" "$localtime_link"
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "$home_target" ]
[ -f "$localtime_link" ] && [ "$(cat "$localtime_link")" = "original host timezone" ]
[ ! -e "$localtime_link.optware-backup" ] && [ ! -L "$localtime_link.optware-backup" ]
echo "Optware unmounted retry repairs stale home and localtime links: PASS"

# Fail only the localtime backup rename after the home link has been restored.
rm -f "$home_link"
ln -s /opt/home/admin "$home_link"
printf '%s\n' 'original host timezone' > "$localtime_link"
optware_lifecycle_save_host_localtime "$localtime_link"
ln -s "$opt_root/etc/localtime" "$localtime_link"
mv()
{
	mv_destination=
	for mv_arg do mv_destination=$mv_arg; done
	if [ "$mv_destination" = "$localtime_link" ]; then
		return 74
	fi
	command mv "$@"
}
if optware_restore_host_links "$home_link" "$home_target" "$localtime_link" 2>/dev/null; then
	echo "Optware teardown accepted a failed localtime backup restore" >&2
	exit 1
fi
unset -f mv
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "$home_target" ]
[ -L "$localtime_link" ]
[ -f "$localtime_link.optware-backup" ] && [ "$(cat "$localtime_link.optware-backup")" = "original host timezone" ]
optware_recover_unmounted_host_links "$home_link" "$home_target" "$localtime_link"
[ -f "$localtime_link" ] && [ "$(cat "$localtime_link")" = "original host timezone" ]
[ ! -e "$localtime_link.optware-backup" ] && [ ! -L "$localtime_link.optware-backup" ]
echo "Optware localtime restoration remains retryable after /opt is unmounted: PASS"

# An occupied recovery stage must be preserved while a new sibling name is used.
rm -f "$home_link"
ln -s /opt/home/admin "$home_link"
occupied_stage="${home_link}.optware-restore"
printf %s 'pre-existing stage' > "$occupied_stage"
optware_recover_unmounted_host_links "$home_link" "$home_target" "$localtime_link"
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "$home_target" ]
[ -f "$occupied_stage" ] && [ "$(cat "$occupied_stage")" = "pre-existing stage" ]
rm -f "$occupied_stage"
echo "Optware recovery avoids clobbering an occupied staging path: PASS"

# A custom host home link must not be mistaken for Optware's managed link.
custom_home_target="$host_root/home/custom-admin"
printf %s 'custom home target' > "$custom_home_target"
rm -f "$home_link"
ln -s "$custom_home_target" "$home_link"
optware_recover_unmounted_host_links "$home_link" "$home_target" "$localtime_link"
[ -L "$home_link" ] && [ "$(readlink "$home_link")" = "$custom_home_target" ]
echo "Optware unmounted recovery preserves unrelated host home links: PASS"

echo "Optware host-link replacement remains atomic on rename failure: PASS"
echo "Optware host links are restored only after a confirmed /opt unmount: PASS"

optware_lifecycle_lock_release
echo "Optware exact mount ownership, teardown, swap inventory, and fail-closed swapoff policy: PASS"
