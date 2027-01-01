#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/mtd-storage-retry.XXXXXX")
# Firmware BusyBox is built without CONFIG_MKTEMP; production paths must not use it.
mktemp()
{
	echo "unexpected mktemp use in MTD storage regression" >&2
	return 127
}

real_stat=$(command -v stat)
trap 'rm -rf "$sandbox"' EXIT HUP INT TERM
mkdir -p "$sandbox/storage" "$sandbox/private" "$sandbox/bin"
printf '%s\n' 'mtd5: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
printf '%s\n' 'value=one' > "$sandbox/storage/config.conf"
sed \
  -e "s|dir_storage=\"/etc/storage\"|dir_storage=\"$sandbox/storage\"|" \
  -e "s|slk=\"/tmp/.httpd-private/.storage_locked\"|slk=\"$sandbox/private/.storage_locked\"|" \
  -e "s|^lock_dir=.*|lock_dir=\"$sandbox/private\"|" \
  -e "s|tmp=\"/tmp/.httpd-private/storage.tar\"|tmp=\"$sandbox/private/storage.tar\"|" \
  -e "s|hsh=\"/tmp/.httpd-private/storage_md5\"|hsh=\"$sandbox/private/storage_md5\"|" \
  -e "s|/proc/mtd|$sandbox/proc-mtd|g" \
  "$repo_root/trunk/user/scripts/files/sbin/mtd_storage.sh" > "$sandbox/mtd_storage.sh"
cat > "$sandbox/bin/logger" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$sandbox/bin/mtd_write" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$MTD_WRITE_LOG"
[ "${MTD_WRITE_FAIL:-0}" != 1 ]
EOF
cat > "$sandbox/bin/stat" <<'EOF_STAT'
#!/bin/sh
if [ -n "${FAKE_LOCK_DIR_OWNER:-}" ] &&
   [ "${1:-}" = "-c" ] && [ "${2:-}" = "%u" ] &&
   [ "${3:-}" = "$MTD_STORAGE_LOCK_DIR" ]; then
	printf '%s\n' "$FAKE_LOCK_DIR_OWNER"
	exit 0
fi
exec "$REAL_STAT" "$@"
EOF_STAT
chmod +x "$sandbox/bin/logger" "$sandbox/bin/mtd_write" "$sandbox/bin/stat"
if [ -n "${BUSYBOX_BIN:-}" ]; then
	ln -s "$BUSYBOX_BIN" "$sandbox/bin/flock"
fi
export PATH="$sandbox/bin:$PATH"
export REAL_STAT="$real_stat"
export MTD_STORAGE_LOCK_DIR="$sandbox/private"
export MTD_WRITE_LOG="$sandbox/mtd-write.log"
run_mtd()
{
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		"$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" "$1"
	else
		sh "$sandbox/mtd_storage.sh" "$1"
	fi
}
# A dangling symlink and a directory are both present lock markers.
# The legacy -f test missed both and could flash storage during a save barrier.
ln -s "$sandbox/private/missing-lock-target" "$sandbox/private/.storage_locked"
if run_mtd save; then
	echo "dangling storage save-lock symlink was ignored" >&2
	exit 1
fi
[ -L "$sandbox/private/.storage_locked" ] || {
	echo "save-lock symlink was unexpectedly changed" >&2
	exit 1
}
[ ! -s "$MTD_WRITE_LOG" ] || {
	echo "dangling save-lock symlink reached flash write" >&2
	exit 1
}
rm -f "$sandbox/private/.storage_locked"

mkdir "$sandbox/private/.storage_locked"
if run_mtd save; then
	echo "directory storage save-lock marker was ignored" >&2
	exit 1
fi
[ -d "$sandbox/private/.storage_locked" ] || {
	echo "save-lock directory was unexpectedly changed" >&2
	exit 1
}
[ ! -s "$MTD_WRITE_LOG" ] || {
	echo "directory save-lock marker reached flash write" >&2
	exit 1
}
rmdir "$sandbox/private/.storage_locked"

MTD_WRITE_FAIL=0 run_mtd save
[ -s "$sandbox/private/storage_md5" ] || { echo "initial hash checkpoint missing" >&2; exit 1; }

# chmod 700 does not change ownership. A foreign-owned /tmp lock directory
# must be rejected before lock acquisition or any flash-side effect.
current_uid=$(id -u)
foreign_uid=$((current_uid + 1))
writes_before=$(wc -l < "$MTD_WRITE_LOG")
if FAKE_LOCK_DIR_OWNER="$foreign_uid" run_mtd save; then
	echo "foreign-owned MTD lock directory unexpectedly accepted" >&2
	exit 1
fi
writes_after=$(wc -l < "$MTD_WRITE_LOG")
[ "$writes_after" -eq "$writes_before" ] || {
	echo "foreign-owned MTD lock directory reached flash write" >&2
	exit 1
}

# A process holding the operation lock excludes every concurrent MTD command.
(
	exec 8>"$sandbox/private/.mtd_storage.lock"
	flock -n 8
	if run_mtd save; then
		echo "concurrent MTD save bypassed the operation lock" >&2
		exit 1
	fi
)
[ "$(wc -l < "$MTD_WRITE_LOG")" -eq 1 ]

printf '%s\n' 'value=two' > "$sandbox/storage/config.conf"
if MTD_WRITE_FAIL=1 run_mtd save; then
	echo "injected MTD failure unexpectedly succeeded" >&2
	exit 1
fi
MTD_WRITE_FAIL=0 run_mtd save
write_count=$(wc -l < "$MTD_WRITE_LOG")
[ "$write_count" -eq 3 ] || { echo "expected three MTD attempts, got $write_count" >&2; exit 1; }
MTD_WRITE_FAIL=0 run_mtd save
write_count=$(wc -l < "$MTD_WRITE_LOG")
[ "$write_count" -eq 3 ] || { echo "unchanged save unexpectedly flashed again: $write_count" >&2; exit 1; }
echo "MTD storage save retry regression: PASS"
