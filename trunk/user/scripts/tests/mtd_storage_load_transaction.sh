#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/mtd-storage-load.XXXXXX")
# Firmware BusyBox is built without CONFIG_MKTEMP; production paths must not use it.
mktemp()
{
	echo "unexpected mktemp use in MTD storage regression" >&2
	return 127
}

real_rm=$(command -v rm)
trap 'status=$?; "$real_rm" -rf "$sandbox"; exit "$status"' EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM
mkdir -p "$sandbox/etc/storage" "$sandbox/private" "$sandbox/bin" "$sandbox/archive"
printf '%s\n' 'mtd100: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
printf '%s\n' 'previous configuration' > "$sandbox/etc/storage/previous.conf"
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
# Simulated 64 KiB flash starts in the erased 0xff state.
dd if=/dev/zero bs=65536 count=1 2>/dev/null | tr '\000' '\377' > "$sandbox/mtdblock100"
printf '%s\n' 'new configuration' > "$sandbox/archive/config.conf"
printf '%s\n' 'second entry' > "$sandbox/archive/secondary.conf"
printf '%s\n' '#!/bin/sh' > "$sandbox/archive/start_script.sh"
chmod 755 "$sandbox/archive/start_script.sh"
real_tar=$(command -v tar)
"$real_tar" -cf "$sandbox/full.tar" -C "$sandbox/archive" config.conf secondary.conf start_script.sh
sed \
  -e "s|^dir_storage=.*|dir_storage=\"$sandbox/etc/storage\"|" \
  -e "s|^slk=.*|slk=\"$sandbox/private/.storage_locked\"|" \
  -e "s|^lock_dir=.*|lock_dir=\"$sandbox/private\"|" \
  -e "s|^tmp=.*|tmp=\"$sandbox/private/storage.tar\"|" \
  -e "s|^hsh=.*|hsh=\"$sandbox/private/storage_md5\"|" \
  -e "s|/dev/mtdblock|$sandbox/mtdblock|g" \
  -e "s|/proc/mtd|$sandbox/proc-mtd|g" \
  "$repo_root/trunk/user/scripts/files/sbin/mtd_storage.sh" > "$sandbox/mtd_storage.sh"

cat > "$sandbox/bin/logger" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$sandbox/bin/rm" <<'EOF_RM'
#!/bin/sh
for arg do
	[ "${FAIL_RM_PATH:-}" != "$arg" ] || exit 1
done
exec "$REAL_RM" "$@"
EOF_RM
cat > "$sandbox/bin/bzcat" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$BZCAT_LOG"
if [ "${BZCAT_OVERSIZE:-0}" = 1 ]; then
	dd if=/dev/zero bs=8388609 count=1 2>/dev/null
	exit $?
fi
[ "${BZCAT_EMPTY:-0}" = 1 ] || cat "$BZCAT_FIXTURE"
exit "${BZCAT_STATUS:-0}"
EOF
cat > "$sandbox/bin/tar" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$TAR_LOG"
printf '%s\n' "$(ulimit -f)" >> "$TAR_LIMIT_LOG"
if [ "${TAR_OVERSIZE:-0}" = 1 ]; then
	target=
	want_target=0
	for arg do
		if [ "$want_target" = 1 ]; then target=$arg; want_target=0
		elif [ "$arg" = "-C" ]; then want_target=1
		fi
	done
	[ -n "$target" ] || exit 99
	printf '%s\n' '#!/bin/sh' > "$target/start_script.sh"
	chmod 755 "$target/start_script.sh" || exit 98
	dd if=/dev/zero of="$target/oversized.conf" bs=8388609 count=1 2>/dev/null
	exit $?
fi
if [ "${TAR_FAIL:-0}" = 1 ]; then
	target=
	want_target=0
	for arg do
		if [ "$want_target" = 1 ]; then target=$arg; want_target=0
		elif [ "$arg" = "-C" ]; then want_target=1
		fi
	done
	[ -n "$target" ] || exit 99
	printf '%s\n' 'partial extraction must not be published' > "$target/partial-extract.conf"
	exit 2
fi
exec "$REAL_TAR" "$@"
EOF
cat > "$sandbox/bin/mv" <<'EOF'
#!/bin/sh
count=0
[ ! -f "$MV_COUNT_FILE" ] || count=$(/bin/cat "$MV_COUNT_FILE")
count=$((count + 1))
printf '%s\n' "$count" > "$MV_COUNT_FILE"
destination=
for argument do destination=$argument; done
if [ -n "${MV_RACE_DEST:-}" ] && [ "$destination" = "$MV_RACE_DEST" ]; then
	/bin/mkdir "$destination" || exit $?
	printf '%s\n' "preserve raced storage directory" > "$destination/marker"
	unset MV_RACE_DEST
fi
[ "${MV_FAIL_AT:-0}" != "$count" ] || exit 1
exec /bin/mv "$@"
EOF
chmod +x "$sandbox/bin/logger" "$sandbox/bin/rm" "$sandbox/bin/bzcat" "$sandbox/bin/tar" "$sandbox/bin/mv"
export REAL_RM="$real_rm" PATH="$sandbox/bin:$PATH" BZCAT_FIXTURE="$sandbox/full.tar"
export TAR_LOG="$sandbox/tar.log" TAR_LIMIT_LOG="$sandbox/tar-limit.log" REAL_TAR="$real_tar" MV_COUNT_FILE="$sandbox/mv-count"
export BZCAT_LOG="$sandbox/bzcat.log"
: > "$BZCAT_LOG"
: > "$TAR_LIMIT_LOG"

run_load()
{
	if [ -n "${BUSYBOX_BIN:-}" ]; then "$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" load
	else sh "$sandbox/mtd_storage.sh" load
	fi
}
run_fill()
{
	if [ -n "${BUSYBOX_BIN:-}" ]; then "$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" fill
	else sh "$sandbox/mtd_storage.sh" fill
	fi
}
expect_load_status()
{
	expected_status=$1
	if run_load; then
		actual_status=0
	else
		actual_status=$?
	fi
	if [ "$actual_status" -ne "$expected_status" ]; then
		echo "expected MTD load status $expected_status, got $actual_status" >&2
		exit 1
	fi
}

assert_old_storage()
{
	[ "$(cat "$sandbox/etc/storage/previous.conf")" = "previous configuration" ] || exit 1
	[ ! -e "$sandbox/etc/storage/partial-extract.conf" ] || exit 1
	[ "$(cat "$sandbox/private/storage_md5")" = "previous-checkpoint" ] || exit 1
	[ -f "$sandbox/private/.storage_locked" ] || exit 1
	for scratch in "$sandbox/etc"/.storage.load.* "$sandbox/etc"/.storage.load-backup.*; do
		[ ! -e "$scratch" ] || { echo "failed load left scratch data: $scratch" >&2; exit 1; }
	done
}

# Exact partition lookup must reject missing, malformed, or duplicate labels
# before reading from a device node.
printf '%s\n' 'mtd9: 00010000 00010000 "StorageBackup"' > "$sandbox/proc-mtd"
: > "$BZCAT_LOG"
if run_load; then echo "missing exact Storage partition unexpectedly succeeded" >&2; exit 1; fi
[ ! -s "$BZCAT_LOG" ] || { echo "missing partition reached bzcat" >&2; exit 1; }

printf '%s\n' 'mtd100: 00010000 00010000 "Storage"' 'mtd101: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
: > "$BZCAT_LOG"
if run_load; then echo "duplicate Storage partitions unexpectedly succeeded" >&2; exit 1; fi
[ ! -s "$BZCAT_LOG" ] || { echo "ambiguous partition reached bzcat" >&2; exit 1; }

printf '%s\n' 'mtdbad: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
: > "$BZCAT_LOG"
if run_load; then echo "malformed Storage MTD record unexpectedly succeeded" >&2; exit 1; fi
[ ! -s "$BZCAT_LOG" ] || { echo "malformed partition reached bzcat" >&2; exit 1; }

printf '%s\n' 'mtd100: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
: > "$BZCAT_LOG"
export BZCAT_STATUS=2 TAR_FAIL=0 MV_FAIL_AT=0 BZCAT_EMPTY=1
# Corrupt non-empty flash can make bzcat fail before emitting any bytes.
printf '\000' | dd of="$sandbox/mtdblock100" bs=1 count=1 conv=notrunc 2>/dev/null
if run_load; then echo "corrupt non-empty MTD unexpectedly loaded" >&2; exit 1; fi
assert_old_storage
[ ! -s "$TAR_LOG" ] || { echo "tar ran for corrupt empty-output MTD data" >&2; exit 1; }

# Restore the full erased-flash pattern; only this exact state may release the lock.
dd if=/dev/zero bs=65536 count=1 2>/dev/null | tr '\000' '\377' > "$sandbox/mtdblock100"
: > "$BZCAT_LOG"
: > "$TAR_LOG"
expect_load_status 2
[ ! -s "$TAR_LOG" ] || { echo "tar ran after blank MTD decompression failed" >&2; exit 1; }
[ "$(cat "$sandbox/etc/storage/previous.conf")" = "previous configuration" ] || exit 1
[ ! -e "$sandbox/etc/storage/partial-extract.conf" ] || exit 1
[ ! -e "$sandbox/private/storage_md5" ] || exit 1
[ ! -e "$sandbox/private/.storage_locked" ] || exit 1

# Bound decompression bombs before they can exhaust the RAM-backed tmpfs.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_EMPTY=0 BZCAT_STATUS=0 BZCAT_OVERSIZE=1
if run_load; then echo "oversized MTD decompression unexpectedly succeeded" >&2; exit 1; fi
assert_old_storage
[ ! -e "$sandbox/private/storage.tar" ] || {
	echo "oversized MTD decompression left its partial scratch file" >&2
	exit 1
}
unset BZCAT_OVERSIZE
# A blank partition must remain save-locked if its stale hash cannot be removed.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_STATUS=2 BZCAT_EMPTY=1 FAIL_RM_PATH="$sandbox/private/storage_md5"
expect_load_status 1
assert_old_storage
unset FAIL_RM_PATH

# A nominally successful empty stream is still not a valid storage archive.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_STATUS=0 BZCAT_EMPTY=1
expect_load_status 2
[ ! -e "$sandbox/private/storage_md5" ] || exit 1
[ ! -e "$sandbox/private/.storage_locked" ] || exit 1

# The same hash-removal failure must retain the lock when bzcat returns zero.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_STATUS=0 BZCAT_EMPTY=1 FAIL_RM_PATH="$sandbox/private/storage_md5"
expect_load_status 1
assert_old_storage
unset FAIL_RM_PATH

# A proven blank partition is still an error if its save barrier cannot be removed.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_STATUS=2 BZCAT_EMPTY=1 FAIL_RM_PATH="$sandbox/private/.storage_locked"
expect_load_status 1
[ "$(cat "$sandbox/etc/storage/previous.conf")" = "previous configuration" ] || exit 1
[ ! -e "$sandbox/private/storage_md5" ] || exit 1
[ -f "$sandbox/private/.storage_locked" ] || exit 1
unset FAIL_RM_PATH

# A nonempty failed stream is corruption, not an erase: retain old state.
printf '%s\n' 'previous-checkpoint' > "$sandbox/private/storage_md5"
: > "$sandbox/private/.storage_locked"
export BZCAT_STATUS=2 BZCAT_EMPTY=0
if run_load; then echo "partial decompression failure unexpectedly succeeded" >&2; exit 1; fi
[ ! -s "$TAR_LOG" ] || { echo "tar ran after decompression failed" >&2; exit 1; }
assert_old_storage

export BZCAT_STATUS=0 TAR_FAIL=1
if run_load; then echo "partial extraction unexpectedly succeeded" >&2; exit 1; fi
assert_old_storage

export TAR_FAIL=0 MV_FAIL_AT=2
: > "$MV_COUNT_FILE"
if run_load; then echo "injected storage publish failure unexpectedly succeeded" >&2; exit 1; fi
assert_old_storage

# A valid tar that omits the mandatory startup script must not replace storage.
mkdir -p "$sandbox/missing-start"
printf '%s\n' 'new=must-not-publish-without-start-script' > "$sandbox/missing-start/config.conf"
"$real_tar" -cf "$sandbox/missing-start.tar" -C "$sandbox/missing-start" .
export BZCAT_FIXTURE="$sandbox/missing-start.tar"
if run_load; then echo "MTD archive without start_script.sh unexpectedly loaded" >&2; exit 1; fi
assert_old_storage

# A symlink to an existing executable is not a regular startup script.
mkdir -p "$sandbox/symlink-start"
ln -s /bin/sh "$sandbox/symlink-start/start_script.sh"
"$real_tar" -cf "$sandbox/symlink-start.tar" -C "$sandbox/symlink-start" .
export BZCAT_FIXTURE="$sandbox/symlink-start.tar"
if run_load; then echo "MTD archive with symlinked start_script.sh unexpectedly loaded" >&2; exit 1; fi
assert_old_storage

export BZCAT_FIXTURE="$sandbox/full.tar"
# A tiny archive can declare a regular file larger than the decompressed tar.
# The extraction child must inherit the same 8 MiB RLIMIT_FSIZE as HTTP restore.
export TAR_FAIL=0 TAR_OVERSIZE=1 BZCAT_STATUS=0 BZCAT_EMPTY=0
if run_load; then
	echo "MTD load extracted a tar member larger than the per-file limit" >&2
	exit 1
fi
assert_old_storage
unset TAR_OVERSIZE

# A storage directory reappearing at publish time must not capture the extracted tree.
: > "$MV_COUNT_FILE"
MV_RACE_DEST="$sandbox/etc/storage"
export MV_RACE_DEST
if run_load; then
	echo "MTD load published into a raced destination directory" >&2
	exit 1
fi
unset MV_RACE_DEST
test -d "$sandbox/etc/storage"
test "$(cat "$sandbox/etc/storage/marker")" = "preserve raced storage directory"
test ! -e "$sandbox/etc/storage/config.conf"
set -- "$sandbox/etc"/.storage.load-backup.*
[ "$#" -eq 1 ] && [ -d "$1" ]
[ "$(cat "$1/previous.conf")" = "previous configuration" ]
for scratch in "$sandbox/etc"/.storage.load.*; do [ ! -e "$scratch" ] || exit 1; done
"$real_rm" -rf "$sandbox/etc/storage"
/bin/mv -T "$1" "$sandbox/etc/storage"
assert_old_storage
export MV_FAIL_AT=0
: > "$MV_COUNT_FILE"
if ! run_load; then echo "valid storage load unexpectedly failed" >&2; exit 1; fi
[ "$(cat "$sandbox/etc/storage/config.conf")" = "new configuration" ] || exit 1
[ "$(cat "$sandbox/etc/storage/secondary.conf")" = "second entry" ] || exit 1
[ ! -e "$sandbox/etc/storage/previous.conf" ] || exit 1
[ -s "$sandbox/private/storage_md5" ] || exit 1
[ ! -e "$sandbox/private/.storage_locked" ] || exit 1
for scratch in "$sandbox/etc"/.storage.load.* "$sandbox/etc"/.storage.load-backup.*; do
	[ ! -e "$scratch" ] || { echo "successful load left scratch data: $scratch" >&2; exit 1; }
done
[ -s "$BZCAT_LOG" ] || { echo "MTD load did not read the selected partition" >&2; exit 1; }
mtd_read_seen=0
while IFS= read -r mtd_read_arg; do
	if [ "$mtd_read_arg" = "$sandbox/mtdblock100" ]; then
		mtd_read_seen=1
	fi
	if [ "$mtd_read_arg" = "$sandbox/mtdblock10" ]; then
		echo "MTD load selected truncated /dev/mtdblock10" >&2
		exit 1
	fi
done < "$BZCAT_LOG"
[ "$mtd_read_seen" -eq 1 ] || {
	echo "MTD index >=100 was truncated: $(cat "$BZCAT_LOG")" >&2
	exit 1
}
[ -s "$TAR_LIMIT_LOG" ] || {
	echo "MTD tar extraction did not record its inherited file-size limit" >&2
	exit 1
}
while IFS= read -r tar_file_limit; do
	[ "$tar_file_limit" = "16384" ] || {
		echo "MTD tar extraction inherited unexpected file-size limit: $tar_file_limit" >&2
		exit 1
	}
done < "$TAR_LIMIT_LOG"
# A symlinked /etc/storage path must not redirect privileged fill writes.
mkdir -p "$sandbox/outside-storage"
"$real_rm" -rf "$sandbox/etc/storage"
ln -s "$sandbox/outside-storage" "$sandbox/etc/storage"
if run_fill; then
	echo "MTD storage fill followed a symlinked storage directory" >&2
	exit 1
fi
[ -z "$(find "$sandbox/outside-storage" -mindepth 1 -print -quit)" ] || {
	echo "MTD storage fill wrote through the storage symlink" >&2
	exit 1
}
[ -L "$sandbox/etc/storage" ] || {
	echo "MTD storage fill replaced the symlink unexpectedly" >&2
	exit 1
}

# A non-directory storage path must also propagate failure instead of
# continuing into func_fill() and returning a misleading success status.
"$real_rm" -f "$sandbox/etc/storage"
printf '%s\n' 'not a directory' > "$sandbox/etc/storage"
if run_fill; then
	echo "MTD storage fill accepted a non-directory storage path" >&2
	exit 1
fi
[ "$(cat "$sandbox/etc/storage")" = "not a directory" ] || {
	echo "MTD storage fill modified a non-directory storage path" >&2
	exit 1
}

echo "MTD storage load and fill path policy regression: PASS"
