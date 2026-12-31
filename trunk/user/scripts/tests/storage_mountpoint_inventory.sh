#!/bin/sh
set -eu

automount="$(dirname "$0")/../files/sbin/automount.sh"
tmpdir=$(mktemp -d /tmp/padavan-mount-owner.XXXXXX)
trap 'rm -rf "$tmpdir"' 0 HUP INT TERM

# Host workspace setup is complete. Model the missing firmware applet now.
mktemp()
{
	echo "unexpected mktemp use in automount regression" >&2
	return 127
}
AUTOMOUNT_TEST_STAGE_ATTEMPTS="$tmpdir/stage-attempts"
AUTOMOUNT_TEST_FAIL_STAGE=0
AUTOMOUNT_TEST_FAIL_FIRST_STAGE=0
AUTOMOUNT_TEST_FAIL_MV=0
AUTOMOUNT_TEST_RACE_MV_TARGET=
: > "$AUTOMOUNT_TEST_STAGE_ATTEMPTS"
mkdir()
{
	for automount_test_arg do
		case "$automount_test_arg" in
			*.stage.*)
				printf '%s\n' "$automount_test_arg" >> "$AUTOMOUNT_TEST_STAGE_ATTEMPTS" || return 1
				if [ "$AUTOMOUNT_TEST_FAIL_STAGE" -ne 0 ] ||
				   { [ "$AUTOMOUNT_TEST_FAIL_FIRST_STAGE" -ne 0 ] &&
				     [ "$(wc -l < "$AUTOMOUNT_TEST_STAGE_ATTEMPTS")" -eq 1 ]; }; then
					return 1
				fi
				;;
		esac
	done
	command mkdir "$@"
}

mv()
{
	if [ "$AUTOMOUNT_TEST_FAIL_MV" -ne 0 ]; then
		return 74
	fi
	if [ -n "$AUTOMOUNT_TEST_RACE_MV_TARGET" ]; then
		command mkdir "$AUTOMOUNT_TEST_RACE_MV_TARGET" || return 1
		AUTOMOUNT_TEST_RACE_MV_TARGET=
	fi
	command mv "$@"
}

sed -n '/^mount_from_device()/,/^}/p' "$automount" > "$tmpdir/mount-function.sh"
[ -s "$tmpdir/mount-function.sh" ]
. "$tmpdir/mount-function.sh"

sed -n '/^automount_prepare_mountpoint()$/,/^}/p' "$automount" > "$tmpdir/mountpoint-function.sh"
[ -s "$tmpdir/mountpoint-function.sh" ]
. "$tmpdir/mountpoint-function.sh"

sed -n \
	-e '/^automount_cleanup_private_log()$/,/^}/p' \
	-e '/^automount_create_private_log()$/,/^}/p' \
	-e '/^automount_publish_private_log()$/,/^}/p' \
	"$automount" > "$tmpdir/private-log-function.sh"
[ -s "$tmpdir/private-log-function.sh" ]
. "$tmpdir/private-log-function.sh"

# A predictable result-name symlink in sticky /tmp must never be followed.
log_root="$tmpdir/logs"
mkdir "$log_root"
protected_file="$tmpdir/protected"
printf '%s' 'keep-this-content' > "$protected_file"
private_log="$log_root/fsck.fat_result_sda1"
ln -s "$protected_file" "$private_log"
# A one-time allocation collision/failure must advance to a fresh candidate.
: > "$AUTOMOUNT_TEST_STAGE_ATTEMPTS"
AUTOMOUNT_TEST_FAIL_FIRST_STAGE=1
log_tmp=$(automount_create_private_log "$private_log")
AUTOMOUNT_TEST_FAIL_FIRST_STAGE=0
[ "$(wc -l < "$AUTOMOUNT_TEST_STAGE_ATTEMPTS")" -eq 2 ]
chmod 600 "$log_tmp"
printf '%s' 'safe checker output' > "$log_tmp"
automount_publish_private_log "$log_tmp" "$private_log"
[ "$(find "$log_root" -type d -name 'fsck.fat_result_sda1.stage.*' | wc -l)" -eq 0 ]
[ ! -L "$private_log" ]
[ -f "$private_log" ]
[ "$(stat -c %a "$private_log")" = "600" ]
grep -Fqx 'safe checker output' "$private_log"
grep -Fqx 'keep-this-content' "$protected_file"

# A failed publication must preserve the last-good diagnostic snapshot.
last_good_log="$log_root/last_good_result"
printf '%s\n' 'previous successful fsck log' > "$last_good_log"
log_tmp=$(automount_create_private_log "$last_good_log")
chmod 600 "$log_tmp"
printf '%s\n' 'new partial fsck log' > "$log_tmp"
AUTOMOUNT_TEST_FAIL_MV=1
if automount_publish_private_log "$log_tmp" "$last_good_log"; then
	echo "private log publisher reported success after mv failure" >&2
	exit 1
fi
AUTOMOUNT_TEST_FAIL_MV=0
[ "$(cat "$last_good_log")" = "previous successful fsck log" ]
[ -f "$log_tmp" ]
automount_cleanup_private_log "$log_tmp"

# A symlink to a directory is not a replaceable regular-file destination:
# mv would otherwise copy the staged log into the linked directory.
directory_target="$tmpdir/directory-target"
directory_link="$log_root/directory-link"
mkdir "$directory_target"
ln -s "$directory_target" "$directory_link"
log_tmp=$(automount_create_private_log "$directory_link")
chmod 600 "$log_tmp"
printf '%s\n' 'must-not-enter-directory' > "$log_tmp"
if automount_publish_private_log "$log_tmp" "$directory_link"; then
	echo "private log publisher accepted a directory symlink destination" >&2
	exit 1
fi
[ -L "$directory_link" ] && [ -d "$directory_link" ]
[ ! -e "$directory_target/file" ]
automount_cleanup_private_log "$log_tmp"

# Close the preflight-to-rename race: create a directory only after
# automount_publish_private_log() checked the final name. BusyBox mv -T must
# fail the direct rename rather than placing the staged log inside it.
racing_target="$log_root/racing-result"
log_tmp=$(automount_create_private_log "$racing_target")
chmod 600 "$log_tmp"
printf '%s\n' 'must-remain-in-private-stage' > "$log_tmp"
AUTOMOUNT_TEST_RACE_MV_TARGET="$racing_target"
if automount_publish_private_log "$log_tmp" "$racing_target"; then
	echo "private log publisher followed a directory created during mv dispatch" >&2
	exit 1
fi
[ -d "$racing_target" ]
[ ! -e "$racing_target/file" ]
[ -f "$log_tmp" ]
automount_cleanup_private_log "$log_tmp"
rmdir "$racing_target"

# An attacker-created directory at the final name is also rejected. Without
# this check mv could treat the directory as a container and change semantics.
mkdir "$log_root/chkntfs_result_sda1"
log_tmp=$(automount_create_private_log "$log_root/chkntfs_result_sda1")
chmod 600 "$log_tmp"
printf '%s' 'ntfs output' > "$log_tmp"
if automount_publish_private_log "$log_tmp" "$log_root/chkntfs_result_sda1"; then
	echo "private log publisher accepted a directory destination" >&2
	exit 1
fi
[ -d "$log_root/chkntfs_result_sda1" ]
automount_cleanup_private_log "$log_tmp"
[ "$(find "$log_root" -type d -name 'chkntfs_result_sda1.stage.*' | wc -l)" -eq 0 ]

# Allocator failure is bounded and cannot leave a partial result file.
: > "$AUTOMOUNT_TEST_STAGE_ATTEMPTS"
AUTOMOUNT_TEST_FAIL_STAGE=1
if automount_create_private_log "$log_root/exhausted_result"; then
	echo "automount accepted exhausted staging allocation" >&2
	exit 1
fi
AUTOMOUNT_TEST_FAIL_STAGE=0
[ "$(wc -l < "$AUTOMOUNT_TEST_STAGE_ATTEMPTS")" -eq 16 ]
[ "$(find "$log_root" -type d -name 'exhausted_result.stage.*' | wc -l)" -eq 0 ]

# An unmounted placeholder stays private even when the caller has umask 0000.
media_root="$tmpdir/media"
mkdir "$media_root"
mount_path="$media_root/usb-label"
saved_umask=$(umask)
umask 000
test_umask=$(umask)
automount_prepare_mountpoint "$media_root" "$mount_path"
[ "$(stat -c %a "$mount_path")" = "700" ]
[ "$(umask)" = "$test_umask" ]

# Upgrade a stale world-writable placeholder left by an older release or a
# failed best-effort rmdir after unmount.
chmod 777 "$mount_path"
automount_prepare_mountpoint "$media_root" "$mount_path"
[ "$(stat -c %a "$mount_path")" = "700" ]

# A mountpoint symlink must never redirect a privileged mount operation.
symlink_target="$tmpdir/symlink-target"
mkdir "$symlink_target"
chmod 755 "$symlink_target"
ln -s "$symlink_target" "$media_root/link"
if automount_prepare_mountpoint "$media_root" "$media_root/link"; then
	echo "automount accepted a symlink mountpoint" >&2
	exit 1
fi
[ "$(stat -c %a "$symlink_target")" = "755" ]
[ ! -e "$symlink_target/created" ]

# Reject non-directories, nested paths and untrusted media roots.
: > "$media_root/not-a-directory"
if automount_prepare_mountpoint "$media_root" "$media_root/not-a-directory"; then
	echo "automount accepted a non-directory mountpoint" >&2
	exit 1
fi
if automount_prepare_mountpoint "$media_root" "$media_root/nested/child"; then
	echo "automount accepted a nested mountpoint path" >&2
	exit 1
fi
ln -s "$media_root" "$tmpdir/media-link"
if automount_prepare_mountpoint "$tmpdir/media-link" "$tmpdir/media-link/redirected"; then
	echo "automount accepted a symlink media root" >&2
	exit 1
fi
[ ! -e "$media_root/nested" ]
umask "$saved_umask"

dev_full=/dev/sda1
mounts="$tmpdir/mounts"

expect_status()
{
	expected=$1
	shift
	if mount_from_device "$@"; then
		actual=0
	else
		actual=$?
	fi
	if [ "$actual" -ne "$expected" ]; then
		echo "mount_from_device returned $actual, expected $expected" >&2
		exit 1
	fi
}

# Only an exact device/source match is safe to unmount and replace.
printf '/dev/sda1 /media/usb ext4 rw 0 0\n' > "$mounts"
expect_status 0 /media/usb "$mounts"

# A confirmed different source is the sole condition that permits legacy fallback.
printf '/dev/sdb1 /media/usb ext4 rw 0 0\n' > "$mounts"
expect_status 1 /media/usb "$mounts"

# Multiple records with conflicting sources must never be treated as owned.
printf '/dev/sda1 /media/usb ext4 rw 0 0\n/dev/sdb1 /media/usb ext4 rw 0 0\n' > "$mounts"
expect_status 1 /media/usb "$mounts"

# An empty procfs snapshot cannot prove that the mountpoint is absent.
: > "$mounts"
expect_status 3 /media/usb "$mounts"

# An unreadable inventory is UNKNOWN, not an absent mountpoint.
mkdir "$tmpdir/not-a-mount-table"
expect_status 3 /media/usb "$tmpdir/not-a-mount-table"

# A truncated/malformed procfs record must also fail closed.
printf '/dev/sda1 /media/usb ext4 rw\n' > "$mounts"
expect_status 3 /media/usb "$mounts"

# Extra columns are malformed too; accepting a prefix can authorize an
# unmount based on an incomplete or shifted mount-table record.
printf '/dev/sda1 /media/usb ext4 rw 0 0 unexpected\n' > "$mounts"
expect_status 3 /media/usb "$mounts"

# A six-column row is not valid unless all mount metadata fields are present
# and dump/pass columns are numeric. An unrelated malformed row invalidates
# the complete snapshot even when the requested device appears to be mounted.
printf '/dev/sda1 /media/usb ext4 rw 0 0\n/dev/sdb1 /mnt/other ext4 rw invalid 0\n' > "$mounts"
expect_status 3 /media/usb "$mounts"
printf '/dev/sda1 /media/usb ext4 rw 0 0\n/dev/sdb1 /mnt/other ext4 rw 0 invalid\n' > "$mounts"
expect_status 3 /media/usb "$mounts"

# A blank row in a nonempty snapshot is malformed too. The reader must
# preserve the original final newline without appending another one itself.
printf '/dev/sda1 /media/usb ext4 rw 0 0\n\n' > "$mounts"
expect_status 3 /media/usb "$mounts"

# A complete-looking six-column final row without a newline is truncated.
# Command substitution must not manufacture the missing procfs terminator.
printf '%s' '/dev/sda1 /media/usb ext4 rw 0 0' > "$mounts"
expect_status 3 /media/usb "$mounts"
echo "Automount mount ownership rejects malformed, blank and unterminated rows: PASS"


# Swap activation must distinguish an active device, a fully inventoried
# inactive device, and an unreadable or malformed /proc/swaps snapshot.
sed -n '/^automount_swap_status()$/,/^}/p' "$automount" > "$tmpdir/swap-function.sh"
[ -s "$tmpdir/swap-function.sh" ]
. "$tmpdir/swap-function.sh"

expect_swap_status()
{
	expected=$1
	device=$2
	swap_file=$3
	if automount_swap_status "$device" "$swap_file"; then
		actual=0
	else
		actual=$?
	fi
	if [ "$actual" -ne "$expected" ]; then
		echo "automount_swap_status returned $actual, expected $expected for $device" >&2
		exit 1
	fi
}

swaps="$tmpdir/swaps"
cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used Priority
/dev/sdb1 partition 1024 0 -2
EOF_SWAPS
expect_swap_status 1 /dev/sda1 "$swaps"
expect_swap_status 0 /dev/sdb1 "$swaps"

# Exact path matching must not treat /dev/sda10 as /dev/sda1.
cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used Priority
/dev/sda10 partition 1024 0 -2
EOF_SWAPS
expect_swap_status 1 /dev/sda1 "$swaps"

# Every row is validated, including unrelated active swap devices.
cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used Priority
/dev/sdb1 partition 1024 0
EOF_SWAPS
expect_swap_status 2 /dev/sda1 "$swaps"

cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used
/dev/sdb1 partition 1024 0 -2
EOF_SWAPS
expect_swap_status 2 /dev/sda1 "$swaps"

cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used Priority
/dev/sdb1 partition invalid 0 -2
EOF_SWAPS
expect_swap_status 2 /dev/sda1 "$swaps"

# A blank row after the required header makes the complete /proc/swaps
# snapshot UNKNOWN, even when a later unrelated row is otherwise valid.
cat > "$swaps" <<'EOF_SWAPS'
Filename Type Size Used Priority

/dev/sdb1 partition 1024 0 -2
EOF_SWAPS
expect_swap_status 2 /dev/sda1 "$swaps"
echo "Automount swap inventory rejects blank rows: PASS"

# Command substitution must not manufacture a missing procfs record terminator.
printf 'Filename Type Size Used Priority' > "$swaps"
expect_swap_status 2 /dev/sda1 "$swaps"
printf 'Filename Type Size Used Priority\n/dev/sdb1 partition 1024 0 -2' > "$swaps"
expect_swap_status 2 /dev/sda1 "$swaps"

: > "$swaps"
expect_swap_status 2 /dev/sda1 "$swaps"
expect_swap_status 2 /dev/sda1 "$tmpdir/missing-swaps"
mkdir "$tmpdir/swaps-is-directory"
expect_swap_status 2 /dev/sda1 "$tmpdir/swaps-is-directory"

# Only a fully parsed inventory proving absence may reach swapon.
python3 - "$automount" <<'PY'
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text()
start = source.index('if [ "$ID_FS_TYPE" == "swap" ] ; then')
end = source.index('\n\t# always return !=0 for swap', start)
block = source[start:end]
assert block.index("automount_acquire_mountpoint_lock") < block.index(
    'automount_swap_status "$dev_full" /proc/swaps'
)
case_start = block.index('case "$swap_status" in')
case_end = block.index("\n\tesac", case_start)
dispatch = block[case_start:case_end]
active = dispatch.split("0)", 1)[1].split("1)", 1)[0]
inactive = dispatch.split("1)", 1)[1].split("*)", 1)[0]
unknown = dispatch.split("*)", 1)[1]
assert 'swapon "$dev_full"' not in active
assert 'swapon "$dev_full"' in inactive
assert 'swapon "$dev_full"' not in unknown
assert "refusing to activate" in unknown
assert "Unable to activate swap partition" in inactive
print("Automount swap activation fail-closed caller contract: PASS")
PY

if grep -Fq 'mktemp' "$automount"; then
	echo "automount still depends on disabled BusyBox mktemp" >&2
	exit 1
fi
echo "Automount private-log staging with BusyBox mkdir (mktemp disabled): PASS"
echo "Automount mount ownership tri-state inventory policy: PASS"
# The lock helper is shared with swap activation. Verify private creation,
# umask restoration and exclusion of a competing worker.
sed -e "s|/tmp/automount_mountpoint.lock|$tmpdir/automount.lock|g" \
	-n -e '/^func_validate_lock_file()/,/^)$/p' \
	-e '/^automount_acquire_mountpoint_lock()$/,/^}$/p' "$automount" > "$tmpdir/lock-function.sh"
[ -s "$tmpdir/lock-function.sh" ]
(umask 077; : > "$tmpdir/automount.lock")
logger() { :; }
. "$tmpdir/lock-function.sh"
saved_umask=$(umask)
automount_acquire_mountpoint_lock
[ "$(umask)" = "$saved_umask" ]
[ "$(stat -c %a "$tmpdir/automount.lock")" = 600 ]
if (
	exec 9>>"$tmpdir/automount.lock"
	flock -n 9
); then
	echo "automount mountpoint lock allowed a competing holder" >&2
	exec 8>&-
	exit 1
fi
exec 8>&-

# The runtime helper must reject symlinks even if the pre-boot provisioner is
# bypassed or the /tmp entry is unexpectedly replaced.
sed -e "s|/tmp/automount_mountpoint.lock|$tmpdir/unsafe-lock|g" \
	-n -e '/^func_validate_lock_file()/,/^)$/p' \
	-e '/^automount_acquire_mountpoint_lock()$/,/^}$/p' "$automount" > "$tmpdir/unsafe-lock-function.sh"
ln -s "$tmpdir/target" "$tmpdir/unsafe-lock"
if (
	logger() { :; }
	. "$tmpdir/unsafe-lock-function.sh"
	automount_acquire_mountpoint_lock
); then
	echo "automount lock helper followed a symlink" >&2
	exit 1
fi

# Swap activation must take the same lock before swapon runs.
lock_line=$(grep -nF 'if ! automount_acquire_mountpoint_lock; then' "$automount" | head -n 1 | cut -d: -f1)
swapon_line=$(grep -nF 'if swapon "$dev_full"; then' "$automount" | cut -d: -f1)
[ -n "$lock_line" ] && [ -n "$swapon_line" ] && [ "$lock_line" -lt "$swapon_line" ]

