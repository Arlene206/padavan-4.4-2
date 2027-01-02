#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/rwfs2ubi-status.XXXXXX")
real_rm=$(command -v rm)
real_mkdir=$(command -v mkdir)
original_path=$PATH
trap 'status=$?; "$real_rm" -rf "$sandbox"; exit "$status"' EXIT HUP INT TERM
rwfs2ubi_source="$repo_root/trunk/user/scripts/files/sbin/rwfs2ubi.sh"
grep -Fqx 'operation_lock_dir=/var/lock/rwfs2ubi' "$rwfs2ubi_source" || {
	echo "RWFS conversion must use its boot-provisioned private lock namespace" >&2
	exit 1
}
if grep -Fq 'operation_lock_dir=/tmp/.rwfs2ubi' "$rwfs2ubi_source"; then
	echo "RWFS conversion still creates its lock directory beneath sticky /tmp" >&2
	exit 1
fi

fail()
{
	echo "RWFS-to-UBI status regression: FAIL: $*" >&2
	exit 1
}

prepare_case()
{
	name=$1
	base="$sandbox/$name"
	"$real_mkdir" -p "$base/bin" "$base/sbin" "$base/proc" "$base/dev" "$base/private" "$base/sys/ubi"
	: > "$base/dev/mtd5"
	cat > "$base/proc/mtd" <<'EOF_MTD'
dev:    size   erasesize  name
mtd4: 00010000 00001000 "RWFS_BACKUP"
mtd5: 00010000 00001000 "RWFS"
EOF_MTD
	CALL_LOG="$base/calls.log"
	UBIDETACH_COUNT="$base/ubidetach.count"
	UBI_SYSFS_DIR="$base/sys/ubi"
	UBIATTACH_PUBLISH_ON_FAILURE=0
	UBIDETACH_KEEP_ATTACHED=0
	export CALL_LOG UBIDETACH_COUNT UBI_SYSFS_DIR UBIATTACH_PUBLISH_ON_FAILURE UBIDETACH_KEEP_ATTACHED
	: > "$CALL_LOG"
	: > "$UBIDETACH_COUNT"

	cat > "$base/bin/mount" <<'EOF_MOUNT'
#!/bin/sh
printf '%s\n' "${MOUNT_OUTPUT:-}"
exit "${MOUNT_STATUS:-0}"
EOF_MOUNT
	cat > "$base/bin/mtd_write" <<'EOF_MTD_WRITE'
#!/bin/sh
printf '%s\n' "mtd_write $*" >> "$CALL_LOG"
exit "${MTD_WRITE_STATUS:-0}"
EOF_MTD_WRITE
	cat > "$base/bin/flock" <<'EOF_FLOCK'
#!/bin/sh
printf '%s\n' "flock $*" >> "$CALL_LOG"
exit "${FLOCK_STATUS:-0}"
EOF_FLOCK
	cat > "$base/bin/nvram" <<'EOF_NVRAM'
#!/bin/sh
printf '%s\n' "nvram $*" >> "$CALL_LOG"
case "$1" in
	set) exit "${NVRAM_SET_STATUS:-0}" ;;
	commit) exit "${NVRAM_COMMIT_STATUS:-0}" ;;
	*) exit 64 ;;
esac
EOF_NVRAM
	cat > "$base/sbin/ubiattach" <<'EOF_UBI'
#!/bin/sh
tool=${0##*/}
printf '%s\n' "$tool $*" >> "$CALL_LOG"
case "$tool" in
	ubiformat) exit "${UBIFORMAT_STATUS:-0}" ;;
	ubiattach)
		attach_status=${UBIATTACH_STATUS:-0}
		attach_index=
		for argument do attach_index=$argument; done
		if [ "$attach_status" -eq 0 ] || [ "${UBIATTACH_PUBLISH_ON_FAILURE:-0}" -eq 1 ]; then
			mkdir -p "$UBI_SYSFS_DIR/ubi$attach_index" || exit 70
			printf '%s\n' "$attach_index" > "$UBI_SYSFS_DIR/ubi$attach_index/mtd_num" || exit 71
		fi
		exit "$attach_status"
		;;
	ubimkvol) exit "${UBIMKVOL_STATUS:-0}" ;;
	ubidetach)
		count=$(cat "$UBIDETACH_COUNT")
		count=$((count + 1))
		printf '%s\n' "$count" > "$UBIDETACH_COUNT"
		detach_status=${UBIDETACH_STATUS:-0}
		if [ "$detach_status" -eq 0 ] && [ "${UBIDETACH_KEEP_ATTACHED:-0}" -ne 1 ]; then
			target=${2##*/}
			target_index=${target#mtd}
			for ubi_path in "$UBI_SYSFS_DIR"/ubi[0-9]*; do
				[ -d "$ubi_path" ] || continue
				ubi_name=${ubi_path##*/}
				ubi_number=${ubi_name#ubi}
				case "$ubi_number" in ''|*[!0-9]*) continue ;; esac
				[ -r "$ubi_path/mtd_num" ] || continue
				IFS= read -r ubi_mtd < "$ubi_path/mtd_num" || continue
				if [ "$ubi_mtd" = "$target_index" ]; then
					rm -rf "$ubi_path"
				fi
			done
		fi
		exit "$detach_status"
		;;
esac
exit 64
EOF_UBI
	ln "$base/sbin/ubiattach" "$base/sbin/ubiformat"
	ln "$base/sbin/ubiattach" "$base/sbin/ubimkvol"
	ln "$base/sbin/ubiattach" "$base/sbin/ubidetach"
	chmod +x "$base/bin/mount" "$base/bin/mtd_write" "$base/bin/flock" "$base/bin/nvram" "$base/sbin/ubiattach"

	# Let BusyBox dispatch the cat applet by argv[0] for mocked commands.
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		[ -x "$BUSYBOX_BIN" ] || fail "BUSYBOX_BIN is not executable"
		ln -s "$BUSYBOX_BIN" "$base/bin/cat"
	fi

	sed \
		-e "s|^sbin_dir=.*|sbin_dir=\"$base/sbin\"|" \
		-e "s|^proc_mtd=.*|proc_mtd=\"$base/proc/mtd\"|" \
		-e "s|^dev_dir=.*|dev_dir=\"$base/dev\"|" \
		-e "s|^ubi_sysfs_dir=.*|ubi_sysfs_dir=\"$base/sys/ubi\"|" \
		-e "s|^operation_lock_dir=.*|operation_lock_dir=\"$base/private\"|" \
		"$repo_root/trunk/user/scripts/files/sbin/rwfs2ubi.sh" > "$base/rwfs2ubi.sh"

	PATH="$base/bin:$original_path"
	export PATH
	MOUNT_OUTPUT="/dev/root on / type rootfs (rw)"
	MOUNT_STATUS=0
	MTD_WRITE_STATUS=0
	FLOCK_STATUS=0
	UBIFORMAT_STATUS=0
	UBIATTACH_STATUS=0
	UBIMKVOL_STATUS=0
	UBIDETACH_STATUS=0
	UBIATTACH_PUBLISH_ON_FAILURE=0
	UBIDETACH_KEEP_ATTACHED=0
	NVRAM_SET_STATUS=0
	NVRAM_COMMIT_STATUS=0
	export MOUNT_OUTPUT MOUNT_STATUS MTD_WRITE_STATUS FLOCK_STATUS UBIFORMAT_STATUS
	export UBIATTACH_STATUS UBIMKVOL_STATUS UBIDETACH_STATUS
	export UBIATTACH_PUBLISH_ON_FAILURE UBIDETACH_KEEP_ATTACHED NVRAM_SET_STATUS NVRAM_COMMIT_STATUS
}

run_conversion()
{
	PATH="$base/bin:$original_path"
	export PATH
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		"$BUSYBOX_BIN" ash "$base/rwfs2ubi.sh"
	else
		sh "$base/rwfs2ubi.sh"
	fi
}

expect_failure()
{
	if run_conversion; then
		fail "injected $1 failure unexpectedly succeeded"
	fi
}

assert_logged()
{
	grep -Fqx -- "$1" "$CALL_LOG" || fail "missing command: $1"
}

assert_not_logged()
{
	if grep -Fqx -- "$1" "$CALL_LOG"; then
		fail "unexpected command after failed prerequisite: $1"
	fi
}

assert_no_flash_commands()
{
	if grep -Eq '^(mtd_write|ubiformat|ubiattach|ubimkvol|ubidetach|nvram) ' "$CALL_LOG"; then
		fail "a flash or NVRAM command ran after a failed precondition"
	fi
}

assert_no_erase_or_format()
{
	if grep -Eq '^(mtd_write|ubiformat|ubiattach|ubimkvol|nvram) ' "$CALL_LOG"; then
		fail "a destructive flash or NVRAM command ran after an unsafe UBI detach"
	fi
}

# Ignore an unrelated UBI MTD mapping. A missing attachment does not
# require an exploratory ubidetach call before the destructive operation.
prepare_case success
MOUNT_OUTPUT="/dev/ubi50_0 on /media/other type ubifs (rw)"
export MOUNT_OUTPUT
run_conversion || fail "valid conversion failed"
assert_logged "mtd_write erase $base/dev/mtd5"
assert_logged "ubiformat $base/dev/mtd5 -y -q"
assert_logged "ubiattach -p $base/dev/mtd5 -d 5"
assert_logged "ubimkvol $base/dev/ubi5 -m -N rwfs"
assert_logged "nvram set mtd_rwfs_mount=1"
assert_logged "nvram commit"
[ "$(grep -Fc 'ubidetach -p ' "$CALL_LOG")" -eq 1 ] || fail "unexpected detach without an existing UBI attachment"
awk '
	/mtd_write erase/ { erase = NR }
	/ubiformat / { format = NR }
	/^ubiattach / { attach = NR }
	/^ubimkvol / { volume = NR }
	/^nvram set / { setting = NR }
	/^nvram commit$/ { commit = NR }
	/^ubidetach / { detach = NR }
	END { exit !(erase < format && format < attach && attach < volume &&
		     volume < setting && setting < commit && commit < detach) }
' "$CALL_LOG" || fail "successful operation order changed"

# A concurrent conversion must fail before inspecting or changing the MTD.
prepare_case conversion-lock-contention
FLOCK_STATUS=1
export FLOCK_STATUS
expect_failure "conversion lock contention"
grep -Fqx 'flock -n 9' "$CALL_LOG"
assert_not_logged "mtd_write erase $base/dev/mtd5"

# Predictable lock paths must not follow a symlink into an unrelated file.
prepare_case symlink-lock-file
printf '%s\n' 'preserve lock target' > "$base/private/target"
ln -s "$base/private/target" "$base/private/.rwfs2ubi.lock"
expect_failure "symlink lock file"
assert_no_flash_commands
[ "$(cat "$base/private/target")" = "preserve lock target" ] ||
	fail "symlinked lock file target was modified"

prepare_case symlink-lock-directory
"$real_mkdir" -p "$base/private-target"
printf '%s\n' 'preserve directory target' > "$base/private-target/marker"
"$real_rm" -rf "$base/private"
ln -s "$base/private-target" "$base/private"
expect_failure "symlink lock directory"
assert_no_flash_commands
[ "$(cat "$base/private-target/marker")" = "preserve directory target" ] ||
	fail "symlinked lock directory target was modified"

# An existing UBI instance is identified by sysfs mtd_num, not its UBI id.
# A successful detach must precede any raw erase.
prepare_case existing-ubi
mkdir -p "$UBI_SYSFS_DIR/ubi57"
printf '5\n' > "$UBI_SYSFS_DIR/ubi57/mtd_num"
run_conversion || fail "conversion did not recover after detaching existing UBI instance"
assert_logged "ubidetach -p $base/dev/mtd5"
[ "$(grep -Fc 'ubidetach -p ' "$CALL_LOG")" -eq 2 ] || fail "expected existing and newly attached UBI detaches"
awk '
	/^ubidetach / && !detach { detach = NR }
	/mtd_write erase/ { erase = NR }
	END { exit !(detach > 0 && detach < erase) }
' "$CALL_LOG" || fail "existing UBI was not detached before raw erase"
[ ! -d "$UBI_SYSFS_DIR/ubi57" ] || fail "successful pre-format detach left the UBI instance present"

# A zero exit status is not enough; confirm that sysfs no longer reports attachment.
prepare_case attached-ubi-detach-noop
mkdir -p "$UBI_SYSFS_DIR/ubi57"
printf '5\n' > "$UBI_SYSFS_DIR/ubi57/mtd_num"
UBIDETACH_KEEP_ATTACHED=1
export UBIDETACH_KEEP_ATTACHED
expect_failure "ineffective UBI detach"
assert_logged "ubidetach -p $base/dev/mtd5"
assert_no_erase_or_format
[ -d "$UBI_SYSFS_DIR/ubi57" ] || fail "no-op detach fixture lost UBI sysfs state"

# A failed detach of a known attached device must stop before mtd_write/ubiformat.
prepare_case attached-ubi-detach-failure
mkdir -p "$UBI_SYSFS_DIR/ubi57"
printf '5\n' > "$UBI_SYSFS_DIR/ubi57/mtd_num"
UBIDETACH_STATUS=1
export UBIDETACH_STATUS
expect_failure "attached UBI detach failure"
assert_logged "ubidetach -p $base/dev/mtd5"
assert_no_erase_or_format
[ -d "$UBI_SYSFS_DIR/ubi57" ] || fail "failed detach unexpectedly removed UBI sysfs state"

# Missing or malformed mtd_num cannot be guessed; fail closed before flash commands.
prepare_case malformed-ubi-mtd-number
mkdir -p "$UBI_SYSFS_DIR/ubi57"
printf '5x\n' > "$UBI_SYSFS_DIR/ubi57/mtd_num"
expect_failure "malformed UBI mtd_num"
assert_no_flash_commands

prepare_case invalid-ubi-mtd-attribute
mkdir -p "$UBI_SYSFS_DIR/ubi57"
mkdir "$UBI_SYSFS_DIR/ubi57/mtd_num"
expect_failure "invalid UBI mtd_num attribute"
assert_no_flash_commands

prepare_case missing-ubi-sysfs
rmdir "$UBI_SYSFS_DIR"
expect_failure "missing UBI sysfs inventory"
assert_no_flash_commands

# An unrelated UBI instance backed by MTD 50 must not be confused with MTD 5.
prepare_case unrelated-ubi
mkdir -p "$UBI_SYSFS_DIR/ubi50"
printf '50\n' > "$UBI_SYSFS_DIR/ubi50/mtd_num"
run_conversion || fail "unrelated UBI blocked RWFS conversion"
[ "$(grep -Fc 'ubidetach -p ' "$CALL_LOG")" -eq 1 ] || fail "unrelated UBI instance was detached"

# Duplicate UBI devices claiming the RWFS MTD are ambiguous and fail closed.
prepare_case duplicate-ubi-mtd
mkdir -p "$UBI_SYSFS_DIR/ubi17" "$UBI_SYSFS_DIR/ubi57"
printf '5\n' > "$UBI_SYSFS_DIR/ubi17/mtd_num"
printf '5\n' > "$UBI_SYSFS_DIR/ubi57/mtd_num"
expect_failure "duplicate UBI MTD mapping"
assert_no_flash_commands

# Full decimal MTD indices must survive unchanged; mtd100 must not become mtd10.
prepare_case high-index-partition
rm -f "$base/dev/mtd5"
: > "$base/dev/mtd100"
cat > "$base/proc/mtd" <<'EOF_MTD_100'
dev:    size   erasesize  name
mtd4: 00010000 00001000 "RWFS_BACKUP"
mtd100: 00020000 00001000 "RWFS"
EOF_MTD_100
run_conversion || fail "high-index RWFS conversion failed"
assert_logged "mtd_write erase $base/dev/mtd100"
assert_logged "ubiformat $base/dev/mtd100 -y -q"
assert_logged "ubiattach -p $base/dev/mtd100 -d 100"
assert_logged "ubimkvol $base/dev/ubi100 -m -N rwfs"

# A real mounted RWFS volume is rejected before the first detach/erase.
prepare_case mounted-ubi
MOUNT_OUTPUT="/dev/ubi5_0 on /media/mtd_rwfs type ubifs (rw)"
export MOUNT_OUTPUT
expect_failure "mounted UBI"
assert_no_flash_commands
prepare_case mounted-ubi-after-unrelated
MOUNT_OUTPUT="$(printf '%s\n' \
	'/dev/ubi50_0 on /media/other type ubifs (rw)' \
	'/dev/ubi5_0 on /media/mtd_rwfs type ubifs (rw)')"
export MOUNT_OUTPUT
expect_failure "mounted UBI after unrelated mount"
assert_no_flash_commands

prepare_case mounted-ubiblock
MOUNT_OUTPUT="/dev/ubiblock5_0 on /media/mtd_rwfs type squashfs (ro)"
export MOUNT_OUTPUT
expect_failure "mounted ubiblock"
assert_no_flash_commands

prepare_case mounted-mtd
MOUNT_OUTPUT="/dev/mtdblock5 on /media/mtd_rwfs type jffs2 (rw)"
export MOUNT_OUTPUT
expect_failure "mounted MTD block"
assert_no_flash_commands

prepare_case mount-inventory-failure
MOUNT_STATUS=2
export MOUNT_STATUS
expect_failure "mount inventory"
assert_no_flash_commands

prepare_case malformed-mount-inventory
MOUNT_OUTPUT="malformed mount record"
export MOUNT_OUTPUT
expect_failure "malformed mount inventory"
assert_no_flash_commands

prepare_case empty-mount-inventory
MOUNT_OUTPUT=
export MOUNT_OUTPUT
expect_failure "empty mount inventory"
assert_no_flash_commands

prepare_case missing-rwfs
cat > "$base/proc/mtd" <<'EOF_MISSING'
dev:    size   erasesize  name
mtd4: 00010000 00001000 "RWFS_BACKUP"
EOF_MISSING
expect_failure "missing exact RWFS partition"
assert_no_flash_commands

prepare_case duplicate-rwfs
cat >> "$base/proc/mtd" <<'EOF_DUPLICATE'
mtd6: 00010000 00001000 "RWFS"
EOF_DUPLICATE
expect_failure "ambiguous RWFS partition"
assert_no_flash_commands

prepare_case erase-failure
MTD_WRITE_STATUS=1
export MTD_WRITE_STATUS
expect_failure "MTD erase"
assert_logged "mtd_write erase $base/dev/mtd5"
assert_not_logged "ubiformat $base/dev/mtd5 -y -q"
assert_not_logged "ubiattach -p $base/dev/mtd5 -d 5"

prepare_case format-failure
UBIFORMAT_STATUS=2
export UBIFORMAT_STATUS
expect_failure "UBI format"
assert_logged "ubiformat $base/dev/mtd5 -y -q"
assert_not_logged "ubiattach -p $base/dev/mtd5 -d 5"

prepare_case attach-failure
UBIATTACH_STATUS=3
export UBIATTACH_STATUS
expect_failure "UBI attach"
assert_logged "ubiattach -p $base/dev/mtd5 -d 5"
[ "$(grep -Fc 'ubidetach -p ' "$CALL_LOG")" -eq 0 ] || fail "attach failure without sysfs publication triggered unnecessary detach"
assert_not_logged "ubimkvol $base/dev/ubi5 -m -N rwfs"

prepare_case partial-attach-failure
UBIATTACH_STATUS=3
UBIATTACH_PUBLISH_ON_FAILURE=1
export UBIATTACH_STATUS UBIATTACH_PUBLISH_ON_FAILURE
expect_failure "partial UBI attach"
assert_logged "ubiattach -p $base/dev/mtd5 -d 5"
assert_logged "ubidetach -p $base/dev/mtd5"
assert_not_logged "ubimkvol $base/dev/ubi5 -m -N rwfs"
[ ! -d "$UBI_SYSFS_DIR/ubi5" ] || fail "partial attach cleanup left UBI attached"

prepare_case volume-failure
UBIMKVOL_STATUS=4
export UBIMKVOL_STATUS
expect_failure "UBI volume creation"
assert_logged "ubimkvol $base/dev/ubi5 -m -N rwfs"
assert_not_logged "nvram set mtd_rwfs_mount=1"
assert_not_logged "nvram commit"
assert_logged "ubidetach -p $base/dev/mtd5"

prepare_case nvram-set-failure
NVRAM_SET_STATUS=5
export NVRAM_SET_STATUS
expect_failure "NVRAM set"
assert_logged "nvram set mtd_rwfs_mount=1"
assert_not_logged "nvram commit"
assert_logged "ubidetach -p $base/dev/mtd5"

prepare_case nvram-commit-failure
NVRAM_COMMIT_STATUS=6
export NVRAM_COMMIT_STATUS
expect_failure "NVRAM commit"
assert_logged "nvram set mtd_rwfs_mount=1"
assert_logged "nvram commit"
assert_logged "ubidetach -p $base/dev/mtd5"

prepare_case final-detach-failure
UBIDETACH_STATUS=7
export UBIDETACH_STATUS
expect_failure "final detach"
assert_logged "nvram commit"

echo "RWFS-to-UBI flash, mount and NVRAM status regression: PASS"
