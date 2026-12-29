#!/bin/sh
set -eu

script=${1:-trunk/user/scripts/files/sbin/spindown.sh}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0 HUP INT TERM

sed -n '/^spindown_partition_suffix_is_valid() {$/,/^# Refuse to spin down/{ /^# Refuse to spin down/d; p; }' "$script" > "$tmp/mount-function.sh"
[ -s "$tmp/mount-function.sh" ] || {
	echo "could not extract spindown_mount_status" >&2
	exit 1
}
. "$tmp/mount-function.sh"

for suffix in 1 9 10 1p2 1p2p3; do
	spindown_partition_suffix_is_valid "$suffix" || {
		echo "valid nested partition suffix was rejected: $suffix" >&2
		exit 1
	}
done
for suffix in '' 0 01 1p0 1p02 1pp2 1p 0p2 -1 1x2; do
	if spindown_partition_suffix_is_valid "$suffix"; then
		echo "invalid nested partition suffix was accepted: $suffix" >&2
		exit 1
	fi
done


cat > "$tmp/mounts" <<'EOF'
/dev/sda /mnt/usb ext4 rw 0 0
/dev/sda1 /mnt/usb/data ext4 rw 0 0
/dev/sda1p2 /mnt/usb/odd ext4 rw 0 0
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 0 ]

spindown_mount_status sda1 "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 0 ]

# A nested partition remains part of its parent disk's active mount inventory.
printf '/dev/sda1p2 /mnt/nested ext4 rw 0 0\n' > "$tmp/nested-mounts"
spindown_mount_status sda "$tmp/nested-mounts" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_mount_status sda1 "$tmp/nested-mounts" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_mount_status sdb "$tmp/nested-mounts" && status=0 || status=$?
[ "$status" -eq 1 ]

# A /dev/disk/by-uuid source must be compared with the target block node.
mkdir -p "$tmp/dev/disk/by-uuid" "$tmp/stat-bin"
touch "$tmp/dev/sda" "$tmp/dev/sda1" "$tmp/dev/sda1p2" "$tmp/dev/sdb" "$tmp/dev/sdb1"
touch "$tmp/dev/mmcblk0" "$tmp/dev/mmcblk0p1"
ln -s "$tmp/dev/sda1" "$tmp/dev/disk/by-uuid/sda-volume"
ln -s "$tmp/dev/sda1p2" "$tmp/dev/disk/by-uuid/sda-nested-volume"
ln -s "$tmp/dev/sdb1" "$tmp/dev/disk/by-uuid/sdb-volume"
ln -s "$tmp/dev/mmcblk0p1" "$tmp/dev/disk/by-uuid/mmc-volume"
cat > "$tmp/stat-bin/stat" <<'EOF_SPINDOWN_STAT'
#!/bin/sh
[ "${1:-}" = "-L" ] && [ "${2:-}" = "-c" ] && [ "${3:-}" = "%F:%t:%T" ] || exit 1
case "${4:-}" in
	"$SPINDOWN_TEST_DEVICE_ROOT/sda") printf 'block special file:8:0\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/sda1"|"$SPINDOWN_TEST_DEVICE_ROOT/disk/by-uuid/sda-volume") printf 'block special file:8:1\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/sda1p2"|"$SPINDOWN_TEST_DEVICE_ROOT/disk/by-uuid/sda-nested-volume") printf 'block special file:8:2\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/sdb") printf 'block special file:8:16\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/sdb1"|"$SPINDOWN_TEST_DEVICE_ROOT/disk/by-uuid/sdb-volume") printf 'block special file:8:17\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/mmcblk0") printf 'block special file:179:0\n' ;;
	"$SPINDOWN_TEST_DEVICE_ROOT/mmcblk0p1"|"$SPINDOWN_TEST_DEVICE_ROOT/disk/by-uuid/mmc-volume") printf 'block special file:179:1\n' ;;
	*) exit 1 ;;
esac
EOF_SPINDOWN_STAT
chmod 755 "$tmp/stat-bin/stat"
spindown_test_mount_status()
{
	(
		PATH="$tmp/stat-bin:$PATH"
		SPINDOWN_TEST_DEVICE_ROOT="$tmp/dev"
		export PATH SPINDOWN_TEST_DEVICE_ROOT
		spindown_mount_status "$@"
	)
}
spindown_test_swap_status()
{
	(
		PATH="$tmp/stat-bin:$PATH"
		SPINDOWN_TEST_DEVICE_ROOT="$tmp/dev"
		export PATH SPINDOWN_TEST_DEVICE_ROOT
		spindown_swap_status "$@"
	)
}
printf '%s /mnt/usb ext4 rw 0 0\n' "$tmp/dev/disk/by-uuid/sda-volume" > "$tmp/alias-mounts"
spindown_test_mount_status sda "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_mount_status sdb "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 1 ]
printf '%s /mnt/nested ext4 rw 0 0\n' "$tmp/dev/disk/by-uuid/sda-nested-volume" > "$tmp/alias-mounts"
spindown_test_mount_status sda1 "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_mount_status sda "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_mount_status sdb "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 1 ]
printf '%s /mnt/mmc ext4 rw 0 0\n' "$tmp/dev/disk/by-uuid/mmc-volume" > "$tmp/alias-mounts"
spindown_test_mount_status mmcblk0 "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
ln -s "$tmp/dev/missing" "$tmp/dev/disk/by-uuid/broken"
printf '%s /mnt/broken ext4 rw 0 0\n' "$tmp/dev/disk/by-uuid/broken" > "$tmp/alias-mounts"
spindown_test_mount_status sda "$tmp/alias-mounts" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 2 ]
echo "spindown device symlink aliases resolve to backing disk: PASS"
echo "spindown nested partition aliases protect parent disks: PASS"

# /proc/swaps can retain a /dev/disk symlink path for an active partition.
cat > "$tmp/alias-swaps" <<EOF_ALIAS_SWAPS
Filename Type Size Used Priority
$tmp/dev/disk/by-uuid/sda-volume partition 1024 0 -2
EOF_ALIAS_SWAPS
spindown_test_swap_status sda "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_swap_status sdb "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 1 ]
cat > "$tmp/alias-swaps" <<EOF_ALIAS_SWAPS
Filename Type Size Used Priority
$tmp/dev/disk/by-uuid/mmc-volume partition 1024 0 -2
EOF_ALIAS_SWAPS
spindown_test_swap_status mmcblk0 "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
cat > "$tmp/alias-swaps" <<EOF_ALIAS_SWAPS
Filename Type Size Used Priority
$tmp/dev/disk/by-uuid/broken partition 1024 0 -2
EOF_ALIAS_SWAPS
spindown_test_swap_status sda "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 2 ]
echo "spindown active swap symlink aliases resolve to backing disk: PASS"
# A nested partition swap alias must keep both its parent partition and disk active.
cat > "$tmp/alias-swaps" <<EOF_ALIAS_SWAPS
Filename Type Size Used Priority
$tmp/dev/disk/by-uuid/sda-nested-volume partition 1024 0 -2
EOF_ALIAS_SWAPS
spindown_test_swap_status sda "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_swap_status sda1 "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 0 ]
spindown_test_swap_status sdb "$tmp/alias-swaps" "$tmp/dev" && status=0 || status=$?
[ "$status" -eq 1 ]
echo "spindown nested swap aliases protect parent disks: PASS"


cat > "$tmp/mounts" <<'EOF'
/dev/sdaa /mnt/other ext4 rw 0 0
/dev/sdafoo /mnt/not-a-partition ext4 rw 0 0
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 1 ]

# A malformed/truncated record makes the inventory UNKNOWN, even if no
# row names the target disk. It must not be accepted as proof of absence.
cat > "$tmp/mounts" <<'EOF'
/dev/sdb1 /mnt/other ext4 rw 0 0
/dev/sdc1 /mnt/truncated ext4 rw
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 2 ]

# Extra fields are not a complete /proc/mounts record. Do not accept the
# first six columns and spin a disk from a malformed inventory.
cat > "$tmp/mounts" <<'EOF'
/dev/sdb1 /mnt/other ext4 rw 0 0 /dev/sda
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 2 ]

# Six columns alone do not prove a valid procfs row. Validate dump/pass
# metadata even on unrelated mounts before authorizing a disk spindown.
cat > "$tmp/mounts" <<'EOF'
/dev/sdb1 /mnt/other ext4 rw 0 0
/dev/sdc1 /mnt/bad-dump ext4 rw invalid 0
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 2 ]
cat > "$tmp/mounts" <<'EOF'
/dev/sdb1 /mnt/other ext4 rw 0 0
/dev/sdc1 /mnt/bad-pass ext4 rw 0 invalid
EOF
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 2 ]

# A blank row also makes the complete mount inventory UNKNOWN.
printf '/dev/sdb1 /mnt/other ext4 rw 0 0\n\n' > "$tmp/mounts"
spindown_mount_status sda "$tmp/mounts" && status=0 || status=$?
[ "$status" -eq 2 ]

# A blank row after the required header is not a complete /proc/swaps
# inventory; it must not be interpreted as proof that the disk has no swap.
printf 'Filename Type Size Used Priority\n\n' > "$tmp/swaps"
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]

# A successfully read but empty mount inventory is incomplete, not proof
# that no filesystems are mounted.
: > "$tmp/empty"
spindown_mount_status sda "$tmp/empty" && status=0 || status=$?
[ "$status" -eq 2 ]

# A six-column final row without its terminating newline may be a truncated
# read; do not interpret that snapshot as proof that the target disk is absent.
printf '/dev/sdb1 /mnt/other ext4 rw 0 0' > "$tmp/missing-mount-newline"
spindown_mount_status sda "$tmp/missing-mount-newline" && status=0 || status=$?
[ "$status" -eq 2 ]
echo "spindown mount inventory requires trailing newline: PASS"

# /proc/mounts does not include swap partitions. Validate the separate
# swap inventory and reject active, malformed, empty and unreadable tables.
cat > "$tmp/swaps" <<'EOF_SWAP'
Filename Type Size Used Priority
/dev/sdb1 partition 1024 0 -2
EOF_SWAP
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 1 ]
cat > "$tmp/swaps" <<'EOF_SWAP'
Filename Type Size Used Priority
/dev/sda2 partition 1024 0 -2
EOF_SWAP
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 0 ]
cat > "$tmp/swaps" <<'EOF_SWAP'
Filename Type Size Used
EOF_SWAP
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]
cat > "$tmp/swaps" <<'EOF_SWAP'
Filename Type Size Used Priority
/dev/sdb1 partition 1024 0
EOF_SWAP
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]
# Command substitution must preserve the source's final newline.
printf 'Filename Type Size Used Priority' > "$tmp/swaps"
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]
printf 'Filename Type Size Used Priority\n/dev/sdb1 partition 1024 0 -2' > "$tmp/swaps"
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]
: > "$tmp/swaps"
spindown_swap_status sda "$tmp/swaps" && status=0 || status=$?
[ "$status" -eq 2 ]
spindown_swap_status sda "$tmp/missing-swaps" && status=0 || status=$?
[ "$status" -eq 2 ]

# A missing/unreadable mount table is not evidence that the disk is unused.
spindown_mount_status sda "$tmp/missing" && status=0 || status=$?
[ "$status" -eq 2 ]
mkdir "$tmp/not-a-file"
spindown_mount_status sda "$tmp/not-a-file" && status=0 || status=$?
[ "$status" -eq 2 ]

grep -Fq 'mount_status=$?' "$script"
grep -Fq '*) exit 1 ;; # cannot prove the disk is unused' "$script"
echo "spindown mount-table fail-closed guard: PASS"

# Exercise the real entry point against a disposable mount table. The script
# must share automount.sh's lock across both its inventory check and hdparm.
real_flock=$(command -v flock) || {
	echo "flock is required for the mount/spindown serialization regression" >&2
	exit 1
}
real_stat=$(command -v stat) || {
	echo "stat is required for the mount/spindown lock ownership regression" >&2
	exit 1
}
export SPINDOWN_REAL_STAT="$real_stat"
mkdir -p "$tmp/bin" "$tmp/sys/block/sda"
printf '0\n' > "$tmp/sys/block/sda/removable"
cat > "$tmp/bin/hdparm" <<'EOF_HDPARM'
#!/bin/sh
printf '%s\n' "$*" >> "$HDPARM_LOG"
exit "${HDPARM_STATUS:-0}"
EOF_HDPARM
cat > "$tmp/bin/flock" <<'EOF_FLOCK'
#!/bin/sh
: > "$FLOCK_ATTEMPT_MARKER"
exec "$FLOCK_REAL" "$@"
EOF_FLOCK
cat > "$tmp/bin/stat" <<'EOF_STAT'
#!/bin/sh
if [ "${1:-}" = "-c" ] && [ "${3:-}" = "$SPINDOWN_LOCK_FILE" ]; then
	case "$2" in
		%u) printf '%s\n' "$SPINDOWN_LOCK_OWNER"; exit 0 ;;
		%h) printf '%s\n' "$SPINDOWN_LOCK_LINKS"; exit 0 ;;
	esac
fi
exec "$SPINDOWN_REAL_STAT" "$@"
EOF_STAT
chmod 755 "$tmp/bin/hdparm" "$tmp/bin/flock" "$tmp/bin/stat"
sed \
	-e "s|/sbin/hdparm|$tmp/bin/hdparm|g" \
	-e "s|/proc/mounts|$tmp/mounts|g" \
	-e "s|/proc/swaps|$tmp/swaps|g" \
	-e "s|/sys/block|$tmp/sys/block|g" \
	-e "s|/tmp/automount_mountpoint.lock|$tmp/mountpoint.lock|g" \
	"$script" > "$tmp/spindown.sh"
chmod 755 "$tmp/spindown.sh"
(umask 077; : > "$tmp/mountpoint.lock")
spindown_lock_owner_regression()
{
	env PATH="$tmp/bin:$PATH" SPINDOWN_REAL_STAT="$real_stat" \
		SPINDOWN_LOCK_FILE="$tmp/mountpoint.lock" \
		SPINDOWN_LOCK_OWNER="${SPINDOWN_LOCK_OWNER:-$(id -u)}" \
		SPINDOWN_LOCK_LINKS="${SPINDOWN_LOCK_LINKS:-1}" \
		FLOCK_REAL="$real_flock" FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" \
		HDPARM_LOG="$tmp/hdparm.log" sh "$tmp/spindown.sh" sda
}
# Foreign ownership and multiple hard links must fail before flock/hdparm.
rm -f "$tmp/flock-attempted"
: > "$tmp/hdparm.log"
foreign_uid=$(($(id -u) + 1))
if SPINDOWN_LOCK_OWNER="$foreign_uid" spindown_lock_owner_regression; then
	echo "spindown accepted a foreign-owned mountpoint lock" >&2
	exit 1
fi
[ ! -e "$tmp/flock-attempted" ]
[ ! -s "$tmp/hdparm.log" ]
if SPINDOWN_LOCK_LINKS=2 spindown_lock_owner_regression; then
	echo "spindown accepted a multiply-linked mountpoint lock" >&2
	exit 1
fi
[ ! -e "$tmp/flock-attempted" ]
[ ! -s "$tmp/hdparm.log" ]
echo "spindown lock ownership and hard-link rejection: PASS"

# A complete non-empty mount table with only another disk proves sda is unused.
printf '/dev/sdb1 /mnt/other ext4 rw 0 0\n' > "$tmp/mounts"
cat > "$tmp/swaps" <<'EOF_SWAP'
Filename Type Size Used Priority
EOF_SWAP
: > "$tmp/hdparm.log"
env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda
grep -Fqx -- '-y /dev/sda' "$tmp/hdparm.log"
echo "spindown valid mount inventory allows eligible disk: PASS"

# A malformed row with extra columns is UNKNOWN and must never authorize
# hdparm, even when the first six fields name another disk.
printf '/dev/sdb1 /mnt/other ext4 rw 0 0 /dev/sda\n' > "$tmp/mounts"
: > "$tmp/hdparm.log"
if env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda; then
	echo "spindown accepted an extra-column mount record" >&2
	exit 1
fi
[ ! -s "$tmp/hdparm.log" ]
echo "spindown extra-column mount inventory fails closed: PASS"

# Restore a valid complete inventory before testing the hdparm exit path.
printf '/dev/sdb1 /mnt/other ext4 rw 0 0\n' > "$tmp/mounts"

# A failed hdparm operation is reported to the caller, not hidden by the
# script's final success exit.
: > "$tmp/hdparm.log"
if env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	HDPARM_STATUS=37 sh "$tmp/spindown.sh" sda; then
	echo "spindown hid the hdparm failure status" >&2
	exit 1
else
	hdparm_status=$?
fi
[ "$hdparm_status" -eq 37 ]
grep -Fqx -- '-y /dev/sda' "$tmp/hdparm.log"
echo "spindown hdparm failure status propagation: PASS"

# Removable media is intentionally skipped, but missing/malformed sysfs
# state is unknown and must fail closed without calling hdparm.
: > "$tmp/hdparm.log"
printf '1\n' > "$tmp/sys/block/sda/removable"
env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda
[ ! -s "$tmp/hdparm.log" ]
printf 'invalid\n' > "$tmp/sys/block/sda/removable"
if env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda; then
	echo "spindown accepted malformed removable state" >&2
	exit 1
fi
[ ! -s "$tmp/hdparm.log" ]
rm -f "$tmp/sys/block/sda/removable"
if env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda; then
	echo "spindown accepted missing removable state" >&2
	exit 1
fi
[ ! -s "$tmp/hdparm.log" ]
printf '0\n' > "$tmp/sys/block/sda/removable"
echo "spindown removable-state validation: PASS"

# Hold the same lock automount holds, start spindown while blocked, then add
# a mount record before releasing the lock. A stale pre-lock snapshot would
# incorrectly call hdparm; a correct implementation sees the new mount.
: > "$tmp/hdparm.log"
cat > "$tmp/mounts" <<'EOF_MOUNT'
/dev/root /rom squashfs ro 0 0
EOF_MOUNT
rm -f "$tmp/holder-ready" "$tmp/release-holder" "$tmp/flock-attempted"
(
	exec 8>>"$tmp/mountpoint.lock"
	"$real_flock" 8
	: > "$tmp/holder-ready"
	while [ ! -e "$tmp/release-holder" ]; do sleep 0.01; done
) &
holder_pid=$!
attempts=0
while [ ! -e "$tmp/holder-ready" ] && [ "$attempts" -lt 200 ]; do
	sleep 0.01
	attempts=$((attempts + 1))
done
[ -e "$tmp/holder-ready" ] || {
	echo "could not acquire automount lock in regression fixture" >&2
	touch "$tmp/release-holder"
	wait "$holder_pid" || :
	exit 1
}
env PATH="$tmp/bin:$PATH" FLOCK_REAL="$real_flock" \
	FLOCK_ATTEMPT_MARKER="$tmp/flock-attempted" HDPARM_LOG="$tmp/hdparm.log" \
	sh "$tmp/spindown.sh" sda > "$tmp/spindown.out" 2>&1 &
spindown_pid=$!
attempts=0
while [ ! -e "$tmp/flock-attempted" ] && [ "$attempts" -lt 200 ]; do
	sleep 0.01
	attempts=$((attempts + 1))
done
[ -e "$tmp/flock-attempted" ] || {
	echo "spindown did not attempt the shared automount lock" >&2
	touch "$tmp/release-holder"
	wait "$holder_pid" || :
	wait "$spindown_pid" || :
	exit 1
}
sleep 0.05
[ ! -s "$tmp/hdparm.log" ] || {
	echo "spindown ran hdparm before acquiring the mount lock" >&2
	touch "$tmp/release-holder"
	wait "$holder_pid" || :
	wait "$spindown_pid" || :
	exit 1
}
printf '/dev/sda1 /mnt/usb ext4 rw 0 0\n' > "$tmp/mounts"
: > "$tmp/release-holder"
wait "$holder_pid"
if wait "$spindown_pid"; then
	echo "spindown accepted a disk mounted while it waited for the lock" >&2
	exit 1
fi
[ ! -s "$tmp/hdparm.log" ] || {
	echo "spindown issued hdparm after a concurrent mount" >&2
	exit 1
}
echo "spindown and automount shared-lock race regression: PASS"
