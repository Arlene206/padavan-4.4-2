#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/mtd-storage-restore.XXXXXX")
# Firmware BusyBox is built without CONFIG_MKTEMP; production paths must not use it.
mktemp()
{
	echo "unexpected mktemp use in MTD storage regression" >&2
	return 127
}

rstats_daemon_pid_file="$sandbox/rstats-daemon.pid"
cleanup()
{
	if [ -s "$rstats_daemon_pid_file" ]; then
		daemon_pid=$(/bin/cat "$rstats_daemon_pid_file")
		case "$daemon_pid" in
			''|*[!0-9]*) ;;
			*) kill "$daemon_pid" 2>/dev/null || : ;;
		esac
	fi
	rm -rf "$sandbox"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

real_tar=$(command -v tar)
real_bzcat=$(command -v bzcat)
mkdir -p "$sandbox/storage" "$sandbox/private" "$sandbox/incoming" "$sandbox/bin"
printf '%s\n' 'old=preserve-me' > "$sandbox/storage/original.conf"
printf '%s\n' '#!/bin/sh' > "$sandbox/incoming/start_script.sh"
printf '%s\n' 'new=restored-value' > "$sandbox/incoming/new.conf"
chmod 755 "$sandbox/incoming/start_script.sh"
printf '%s\n' 'dev:    size   erasesize  name' 'mtd5: 00010000 00010000 "Storage"' > "$sandbox/proc-mtd"
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
# Keep an independent backup/download artifact present throughout restore.
printf '%s\n' 'existing backup archive' > "$sandbox/private/storage.tar.bz2"

# Redirect firmware paths into the fixture and replace only the service
# launcher. The restore function itself remains the production implementation.
sed \
  -e "s|^dir_storage=.*|dir_storage=\"$sandbox/storage\"|" \
  -e "s|^slk=.*|slk=\"$sandbox/private/storage_locked\"|" \
  -e "s|^lock_dir=.*|lock_dir=\"$sandbox/private\"|" \
  -e "s|^tmp=.*|tmp=\"$sandbox/private/storage.tar\"|" \
  -e "s|^rtbz=.*|rtbz=\"$sandbox/private/storage-restore.tar.bz2\"|" \
  -e "s|proc_root=\"/proc\"|proc_root=\"$sandbox/proc\"|" \
  -e "s|tmp_storage=\"/tmp/.httpd-private/storage-restore\"|tmp_storage=\"$sandbox/restore\"|" \
  -e "s|/sbin/rstats|$sandbox/bin/rstats|" \
  -e "s|/proc/mtd|$sandbox/proc-mtd|g" \
  "$repo_root/trunk/user/scripts/files/sbin/mtd_storage.sh" > "$sandbox/mtd_storage.sh"
chmod +x "$sandbox/mtd_storage.sh"

# Model firmware ash built without CONFIG_ASH_CMDCMD. Override the optional
# command builtin only inside the generated production-script copy; external
# applets (including the BusyBox PID-scoped kill below) remain executable.
{
	IFS= read -r mtd_shebang
	printf '%s\n' "$mtd_shebang" 'command() { return 127; }'
	sed '1d' "$sandbox/mtd_storage.sh"
} < "$sandbox/mtd_storage.sh" > "$sandbox/mtd_storage.no-command.sh"
chmod +x "$sandbox/mtd_storage.no-command.sh"
mv "$sandbox/mtd_storage.no-command.sh" "$sandbox/mtd_storage.sh"

# The direct identity assertion below must exercise the production function,
# not an undefined helper in this test shell. Extract only that function from
# the path-rewritten fixture so /proc and /sbin/rstats resolve to sandbox data.
if ! sed -n '/^func_rstats_identity()/,/^}/p' "$sandbox/mtd_storage.sh" > "$sandbox/rstats_identity.sh" ||
   ! grep -Fq 'func_rstats_identity()' "$sandbox/rstats_identity.sh"; then
	echo "cannot extract production rstats identity helper from restore fixture" >&2
	exit 1
fi
. "$sandbox/rstats_identity.sh"

cat > "$sandbox/bin/cat" <<'EOF'
#!/bin/sh
if [ "$#" -eq 1 ] && [ "$1" = "/proc/mtd" ]; then
	exec /bin/cat "$PROC_MTD"
fi
exec /bin/cat "$@"
EOF
cat > "$sandbox/bin/tar" <<'EOF'
#!/bin/sh
if [ -n "${BUSYBOX_BIN:-}" ]; then
	exec "$BUSYBOX_BIN" tar "$@"
fi
exec "$REAL_TAR" "$@"
EOF
cat > "$sandbox/bin/bzcat" <<'EOF'
#!/bin/sh
[ "${RESTORE_FAIL_BZCAT:-0}" != 1 ] || exit 1
if [ -n "${BUSYBOX_BIN:-}" ]; then
	exec "$BUSYBOX_BIN" bzcat "$@"
fi
exec "$REAL_BZCAT" "$@"
EOF
cat > "$sandbox/bin/cp" <<'EOF'
#!/bin/sh
[ "${RESTORE_FAIL_CP:-0}" != 1 ] || exit 1
exec /bin/cp "$@"
EOF
cat > "$sandbox/bin/rm" <<'EOF'
#!/bin/sh
for path do
	[ "${RESTORE_FAIL_RM_PATH:-}" != "$path" ] || exit 1
done
exec /bin/rm "$@"
EOF
cat > "$sandbox/bin/touch" <<'EOF'
#!/bin/sh
for path do
	[ "${RESTORE_FAIL_TOUCH_PATH:-}" != "$path" ] || exit 1
done
exec /bin/touch "$@"
EOF
cat > "$sandbox/bin/mv" <<'EOF'
#!/bin/sh
count=0
[ -f "$MV_COUNT_FILE" ] && count=$(/bin/cat "$MV_COUNT_FILE")
count=$((count + 1))
printf '%s\n' "$count" > "$MV_COUNT_FILE"
destination=
for argument do destination=$argument; done
if [ -n "${RESTORE_MV_RACE_DEST:-}" ] && [ "$destination" = "$RESTORE_MV_RACE_DEST" ]; then
	/bin/mkdir "$destination" || exit $?
	printf '%s\n' "preserve raced restore destination" > "$destination/marker"
	unset RESTORE_MV_RACE_DEST
fi
case ",${RESTORE_FAIL_MV_AT:-}," in
	*,"$count",*) exit 1 ;;
esac
exec /bin/mv "$@"
EOF
cat > "$sandbox/bin/busybox" <<'EOF'
#!/bin/sh
[ "$1" = "kill" ] || exit 99
shift
printf '%s %s\n' "$1" "$2" >> "$RSTAT_KILL_LOG"
[ "${RSTAT_STOP_FAIL:-0}" != 1 ] || exit 1
[ "$1" = "-TERM" ] || exit 2
rm -rf "$RSTAT_PROC_ROOT/$2"
EOF
cat > "$sandbox/bin/sleep" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$sandbox/bin/logger" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$sandbox/bin/rstats" <<'EOF'
#!/bin/sh
[ "${RSTAT_START_FAIL:-0}" != 1 ] || exit 1
if [ "${RSTAT_START_WITHOUT_PROCESS:-0}" = 1 ]; then
	printf '%s\n' launched-without-daemon >> "$RSTAT_LOG"
	exit 0
fi
printf '%s\n' started >> "$RSTAT_LOG"
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) S 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/321/exe"
if [ "${RSTAT_DAEMON_TEST:-0}" = 1 ]; then
	# Mimic the long-lived rstats daemon retaining inherited non-stdio FDs.
	/bin/sleep 30 </dev/null >/dev/null 2>&1 &
	echo "$!" > "$RSTAT_DAEMON_PID"
fi
EOF
cat > "$sandbox/bin/not-rstats" <<'EOF'
#!/bin/sh
exit 0
EOF
chmod +x "$sandbox/bin/"*
RSTAT_EXPECTED_EXE=$(readlink -f "$sandbox/bin/rstats")
RSTAT_OTHER_EXE=$(readlink -f "$sandbox/bin/not-rstats")
export RSTAT_EXPECTED_EXE RSTAT_OTHER_EXE

export REAL_TAR="$real_tar" REAL_BZCAT="$real_bzcat"
export PATH="$sandbox/bin:$PATH"
export PROC_MTD="$sandbox/proc-mtd"
export MV_COUNT_FILE="$sandbox/mv-count"
export RSTAT_LOG="$sandbox/rstats-starts"
export RSTAT_PROC_ROOT="$sandbox/proc"
export RSTAT_KILL_LOG="$sandbox/rstats-kill.log"
export RSTAT_DAEMON_PID="$rstats_daemon_pid_file"
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) S 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/321/exe"
mkdir -p "$RSTAT_PROC_ROOT/322"
printf '%s\n' '322 (rstats) S 1 322 322 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12346' > "$RSTAT_PROC_ROOT/322/stat"
ln -sf "$RSTAT_OTHER_EXE" "$RSTAT_PROC_ROOT/322/exe"
: > "$MV_COUNT_FILE"
: > "$RSTAT_LOG"
: > "$RSTAT_KILL_LOG"

run_restore()
{
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		"$BUSYBOX_BIN" ash "$sandbox/mtd_storage.sh" restore >/dev/null 2>&1
	else
		"$sandbox/mtd_storage.sh" restore >/dev/null 2>&1
	fi
}

assert_restore_scratch_clean()
{
	[ ! -e "$sandbox/restore" ] || {
		echo "failed restore left extraction scratch behind" >&2
		return 1
	}
	set -- "$sandbox"/private/storage-restore.tar.bz2.expanded.stage.*
	[ ! -e "$1" ] && [ ! -L "$1" ] || {
		echo "failed restore left decompression stage behind: $1" >&2
		return 1
	}
}

# Restore must establish the same save barrier used by the save command before
# inspecting the archive or touching the live tree.
if RESTORE_FAIL_TOUCH_PATH="$sandbox/private/storage_locked" run_restore; then
	echo "restore lock creation failure unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
grep -Fqx 'existing backup archive' "$sandbox/private/storage.tar.bz2"
test ! -e "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"

# A dangling save-lock symlink must not create its target or mutate live storage.
ln -s "$sandbox/private/missing-save-lock-target" "$sandbox/private/storage_locked"
if run_restore; then
	echo "restore followed a dangling save-lock symlink" >&2
	exit 1
fi
test -L "$sandbox/private/storage_locked"
test ! -e "$sandbox/private/missing-save-lock-target"
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -s "$sandbox/private/storage-restore.tar.bz2"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
rm "$sandbox/private/storage_locked"

# A sub-64 KiB compressed upload must not expand without bound into tmpfs.
mkdir -p "$sandbox/oversized"
cp "$sandbox/incoming/start_script.sh" "$sandbox/oversized/start_script.sh"
dd if=/dev/zero of="$sandbox/oversized/expanded.bin" bs=1048576 count=9 2>/dev/null
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/oversized" .
compressed_size=$(stat -c %s "$sandbox/private/storage-restore.tar.bz2")
[ "$compressed_size" -lt 65536 ] || {
	echo "decompression-bomb fixture is not below the MTD input limit" >&2
	exit 1
}
: > "$MV_COUNT_FILE"
: > "$RSTAT_KILL_LOG"
if run_restore; then
	echo "oversized decompressed restore archive unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
assert_restore_scratch_clean

# A decompressor error also removes its partial private output without
# stopping rstats or changing the live settings directory.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
: > "$MV_COUNT_FILE"
: > "$RSTAT_KILL_LOG"
if RESTORE_FAIL_BZCAT=1 run_restore; then
	echo "injected BZ2 decompression failure unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
assert_restore_scratch_clean

# Rebuild the ordinary archive for the remaining restore failure cases.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
rm -rf "$sandbox/oversized"

if RESTORE_FAIL_CP=1 run_restore; then
	echo "injected restore staging-copy failure unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test ! -e "$sandbox/storage/new.conf"
test -f "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
# The marker created by restore must make a concurrent MTD save fail before
# it reads or writes the flash partition.
if sh "$sandbox/mtd_storage.sh" save; then
	echo "MTD save ignored the restore save barrier" >&2
	exit 1
fi
test ! -s "$MV_COUNT_FILE"

# An incomplete procfs inventory is UNKNOWN, not ABSENT; do not signal or
# replace the live storage directory when any numeric process entry is unreadable.
# PID 321 is a valid rstats entry and sorts before this malformed PID 999.
# The scan must finish the full inventory instead of returning on the first match.
mkdir -p "$RSTAT_PROC_ROOT/999"
printf '%s\n' 'malformed stat record' > "$RSTAT_PROC_ROOT/999/stat"
: > "$MV_COUNT_FILE"
if run_restore; then
	echo "incomplete procfs inventory unexpectedly authorized storage restore" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
rm -rf "$RSTAT_PROC_ROOT/999"

# A matching comm string is not enough: reject truncated proc stat records
# before signalling a process or replacing the live settings tree.
mkdir -p "$RSTAT_PROC_ROOT/998"
printf '%s\\n' '998 (rstats) S 1 998' > "$RSTAT_PROC_ROOT/998/stat"
: > "$MV_COUNT_FILE"
if run_restore; then
	echo "truncated rstats stat record unexpectedly authorized restore" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
rm -rf "$RSTAT_PROC_ROOT/998"

# A zero-only field 22 is malformed even when the comm and executable match.
# It makes the complete inventory UNKNOWN before any signal or storage change.
mkdir -p "$RSTAT_PROC_ROOT/997"
printf '%s\n' '997 (rstats) S 1 997 997 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0' > "$RSTAT_PROC_ROOT/997/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/997/exe"
: > "$RSTAT_KILL_LOG"
: > "$MV_COUNT_FILE"
if run_restore; then
	echo "zero-generation rstats process unexpectedly authorized storage restore" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
rm -rf "$RSTAT_PROC_ROOT/997"
echo "RStats zero process generation is UNKNOWN and cannot be signalled: PASS"

# A failed PID-scoped stop must not authorize directory replacement. The
# same-comm wrong-executable process must not receive the signal.
: > "$MV_COUNT_FILE"
if RSTAT_STOP_FAIL=1 run_restore; then
	echo "failed rstats stop unexpectedly authorized storage restore" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test -f "$sandbox/proc/321/stat"
grep -Fqx -- '-TERM 321' "$RSTAT_KILL_LOG"
! grep -Fqx -- '-TERM 322' "$RSTAT_KILL_LOG"
test -f "$RSTAT_PROC_ROOT/322/stat"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -s "$MV_COUNT_FILE"

: > "$MV_COUNT_FILE"
rm -rf "$RSTAT_PROC_ROOT/322"
if RESTORE_FAIL_MV_AT=2 run_restore; then
	echo "injected restore install-rename failure unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-me' "$sandbox/storage/original.conf"
test ! -e "$sandbox/storage/new.conf"
test -f "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
set -- "$sandbox"/storage.rollback.*
test ! -e "$1"

# If publishing the new tree and restoring the prior tree both fail, the
# previous settings remain in the rollback directory. Never restart rstats
# against a missing /etc/storage tree.
: > "$MV_COUNT_FILE"
: > "$RSTAT_LOG"
if RESTORE_FAIL_MV_AT="2,3" run_restore; then
	echo "double restore rename failure unexpectedly succeeded" >&2
	exit 1
fi
test ! -e "$sandbox/storage"
set -- "$sandbox"/storage.rollback.*
test -d "$1"
grep -Fqx 'old=preserve-me' "$1/original.conf"
test ! -e "$RSTAT_PROC_ROOT/321/stat"
test ! -s "$RSTAT_LOG"
test -f "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
set -- "$sandbox"/storage.restore.*
test ! -e "$1"
rm -rf "$sandbox"/storage.rollback.*

# Recreate a live source tree after the deliberate double-rename failure.
mkdir -p "$sandbox/storage"
printf '%s\n' "old=preserve-race" > "$sandbox/storage/original.conf"
printf '%s\n' "#!/bin/sh" > "$sandbox/storage/start_script.sh"
chmod 755 "$sandbox/storage/start_script.sh"

# A directory appearing after the old-tree rename must not receive the new tree.
: > "$MV_COUNT_FILE"
RESTORE_MV_RACE_DEST="$sandbox/storage"
export RESTORE_MV_RACE_DEST
if run_restore; then
	echo "MTD restore published into a raced destination directory" >&2
	exit 1
fi
unset RESTORE_MV_RACE_DEST
test -d "$sandbox/storage"
test "$(cat "$sandbox/storage/marker")" = "preserve raced restore destination"
test ! -e "$sandbox/storage/new.conf"
set -- "$sandbox"/storage.rollback.*
[ "$#" -eq 1 ] && [ -d "$1" ]
grep -Fqx "old=preserve-race" "$1/original.conf"
test -f "$sandbox/private/storage_locked"
test ! -s "$RSTAT_LOG"
test ! -e "$sandbox"/storage.restore.*
/bin/rm -rf "$sandbox/storage"
/bin/mv -T "$1" "$sandbox/storage"
# A symlink to an existing executable satisfies -f, but must not be
# published as /etc/storage/start_script.sh and executed at the next boot.
mkdir -p "$sandbox/symlink-incoming"
ln -s /bin/sh "$sandbox/symlink-incoming/start_script.sh"
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/symlink-incoming" .
mkdir -p "$sandbox/storage"
printf '%s\n' 'old=preserve-after-symlink' > "$sandbox/storage/original.conf"
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) S 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/321/exe"
: > "$RSTAT_KILL_LOG"
: > "$MV_COUNT_FILE"
if run_restore; then
	echo "symlinked restore startup script unexpectedly succeeded" >&2
	exit 1
fi
grep -Fqx 'old=preserve-after-symlink' "$sandbox/storage/original.conf"
test -f "$RSTAT_PROC_ROOT/321/stat"
test ! -s "$RSTAT_KILL_LOG"
test ! -s "$MV_COUNT_FILE"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -e "$sandbox/restore"

# A failed rstats restart must not be reported as a successful restore.
# Keep the save barrier, restore archive and previous tree so the failure can
# be diagnosed/retried without losing the rollback snapshot.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) S 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/321/exe"
: > "$RSTAT_LOG"
: > "$RSTAT_KILL_LOG"
: > "$MV_COUNT_FILE"
if RSTAT_START_FAIL=1 run_restore; then
	echo "failed rstats restart unexpectedly reported a successful restore" >&2
	exit 1
fi
grep -Fqx 'new=restored-value' "$sandbox/storage/new.conf"
set -- "$sandbox"/storage.rollback.*
test -d "$1"
grep -Fqx 'old=preserve-after-symlink' "$1/original.conf"
test -f "$sandbox/private/storage_locked"
test -s "$sandbox/private/storage-restore.tar.bz2"
test ! -s "$RSTAT_LOG"
rm -rf "$sandbox"/storage.rollback.*

# A launcher that exits zero but never leaves a visible daemon must also
# fail the restore postcondition. Keep the rollback snapshot and save barrier.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) S 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
ln -sf "$RSTAT_EXPECTED_EXE" "$RSTAT_PROC_ROOT/321/exe"
: > "$RSTAT_LOG"
: > "$RSTAT_KILL_LOG"
: > "$MV_COUNT_FILE"
if RSTAT_START_WITHOUT_PROCESS=1 run_restore; then
	echo "rstats launcher without a live daemon unexpectedly reported success" >&2
	exit 1
fi
grep -Fqx 'launched-without-daemon' "$RSTAT_LOG"
grep -Fqx 'new=restored-value' "$sandbox/storage/new.conf"
set -- "$sandbox"/storage.rollback.*
test -d "$1"
# The preceding failed-start case left the restored tree live after its
# rollback snapshot was discarded; preserve that active tree on this retry.
grep -Fqx 'new=restored-value' "$1/new.conf"
test ! -e "$1/original.conf"
test -f "$sandbox/private/storage_locked"
test -s "$sandbox/private/storage-restore.tar.bz2"
rm -rf "$sandbox"/storage.rollback.*

# A failed input-archive cleanup must not release the save barrier or discard
# the rollback snapshot, even though the restored tree is already active.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
: > "$MV_COUNT_FILE"
if RESTORE_FAIL_RM_PATH="$sandbox/private/storage-restore.tar.bz2" run_restore; then
	echo "restore archive cleanup failure unexpectedly reported success" >&2
	exit 1
fi
grep -Fqx 'new=restored-value' "$sandbox/storage/new.conf"
test -s "$sandbox/private/storage-restore.tar.bz2"
test -f "$sandbox/private/storage_locked"
test ! -e "$sandbox/restore"
set -- "$sandbox"/storage.rollback.*
test "$#" -eq 1 && [ -d "$1" ]
grep -Fqx 'new=restored-value' "$1/new.conf"
rm -rf "$sandbox"/storage.rollback.*

# Failure to remove the extracted private tree also retains the save lock and
# rollback snapshot; the test removes the injected leftover via absolute rm.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
: > "$MV_COUNT_FILE"
if RESTORE_FAIL_RM_PATH="$sandbox/restore" run_restore; then
	echo "restore extraction cleanup failure unexpectedly reported success" >&2
	exit 1
fi
grep -Fqx 'new=restored-value' "$sandbox/storage/new.conf"
test ! -e "$sandbox/private/storage-restore.tar.bz2"
test -d "$sandbox/restore"
test -f "$sandbox/private/storage_locked"
set -- "$sandbox"/storage.rollback.*
test "$#" -eq 1 && [ -d "$1" ]
grep -Fqx 'new=restored-value' "$1/new.conf"
rm -rf "$sandbox"/storage.rollback.*
/bin/rm -rf "$sandbox/restore"

# Rebuild the ordinary archive before the existing successful restore case.
"$real_tar" -cjf "$sandbox/private/storage-restore.tar.bz2" -C "$sandbox/incoming" .
# A zombie rstats entry must count as absent; do not call killall or delay
# recovery while the kernel/init reaps an already-dead task.
mkdir -p "$RSTAT_PROC_ROOT/321"
printf '%s\n' '321 (rstats) Z 1 321 321 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 12345' > "$RSTAT_PROC_ROOT/321/stat"
: > "$RSTAT_KILL_LOG"
: > "$MV_COUNT_FILE"
RSTAT_DAEMON_TEST=1
export RSTAT_DAEMON_TEST
run_restore
unset RSTAT_DAEMON_TEST
test -s "$RSTAT_DAEMON_PID"
daemon_pid=$(/bin/cat "$RSTAT_DAEMON_PID")
kill -0 "$daemon_pid" 2>/dev/null || {
	echo "rstats daemon fixture exited before lock inheritance check" >&2
	exit 1
}
if (exec 8>>"$sandbox/private/.mtd_storage.lock"; flock -n 8); then
	:
else
	echo "rstats daemon inherited the MTD operation lock" >&2
	exit 1
fi
kill "$daemon_pid" 2>/dev/null || :
test ! -e "$sandbox/storage/original.conf"
grep -Fqx 'new=restored-value' "$sandbox/storage/new.conf"
test -f "$sandbox/storage/start_script.sh"
test ! -s "$RSTAT_KILL_LOG"
test ! -e "$sandbox/private/storage-restore.tar.bz2"
grep -Fqx 'existing backup archive' "$sandbox/private/storage.tar.bz2"
test ! -e "$sandbox/private/storage_locked"
set -- "$sandbox"/storage.rollback.*
test ! -e "$1"
test -s "$RSTAT_LOG"

echo "MTD storage restore staging and rollback regression: PASS"
