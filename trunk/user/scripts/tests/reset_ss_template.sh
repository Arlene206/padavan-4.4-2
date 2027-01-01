#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
sandbox=$(mktemp -d "${TMPDIR:-/tmp}/reset-ss-template.XXXXXX")
# The test harness may use host mktemp for its sandbox, production may not.
mktemp()
{
	echo "unexpected mktemp use in reset_ss regression" >&2
	return 127
}

real_rm=$(command -v rm)
real_mkdir=$(command -v mkdir)
real_mv=$(command -v mv)
trap '"$real_rm" -rf "$sandbox"' EXIT HUP INT TERM

fail()
{
	echo "reset_ss template regression: FAIL: $*" >&2
	exit 1
}

prepare_script()
{
	storage_dir=$1
	"$real_mkdir" -p "$storage_dir"
	sed "s|^script_dir=/etc/storage$|script_dir=$storage_dir|" \
		"$repo_root/trunk/user/scripts/files/sbin/reset_ss.sh" > "$sandbox/reset_ss.sh"
	sh -n "$sandbox/reset_ss.sh" || fail "reset_ss.sh has invalid shell syntax"
}

run_generator()
{
	if [ -n "${BUSYBOX_BIN:-}" ]; then
		"$BUSYBOX_BIN" ash "$sandbox/reset_ss.sh" generate
	else
		sh "$sandbox/reset_ss.sh" generate
	fi
}

# Keep runtime substitutions in the generated file.
prepare_script "$sandbox/storage"
device=must-not-be-expanded-now
export device
run_generator || fail "failed to generate start_script.sh"
generated="$sandbox/storage/start_script.sh"
[ -f "$generated" ] || fail "start_script.sh was not published"
[ ! -L "$generated" ] || fail "published start_script.sh is a symlink"
[ "$(stat -c %a "$generated")" = 755 ] || fail "published start_script.sh mode is not 755"
grep -Fqx '    for device in $(ls /sys/class/net); do' "$generated" ||
	fail "runtime interface enumeration was expanded during generation"
grep -Fqx '        echo f >/sys/class/net/$device/queues/rx-0/rps_cpus' "$generated" ||
	fail "runtime device variable was expanded during generation"
grep -Fqx 'case $1 in' "$generated" ||
	fail "runtime argument was expanded during generation"
grep -Fq '$(cat /sys/class/net/$device/queues/rx-0/rps_cpus)' "$generated" ||
	fail "runtime sysfs reads were expanded during generation"
if grep -Fq 'must-not-be-expanded-now' "$generated"; then
	fail "outer environment leaked into generated script"
fi
sh -n "$generated" || fail "generated start_script.sh has invalid shell syntax"

# Replacing a stale symlink must not write through to its target.
prepare_script "$sandbox/storage-symlink"
printf '%s\n' 'preserve symlink target' > "$sandbox/target"
ln -s "$sandbox/target" "$sandbox/storage-symlink/start_script.sh"
run_generator || fail "failed to replace stale symlink"
[ ! -L "$sandbox/storage-symlink/start_script.sh" ] ||
	fail "start_script.sh symlink was retained"
[ "$(cat "$sandbox/target")" = "preserve symlink target" ] ||
	fail "start script generation overwrote symlink target"

# A failed final rename leaves the previous startup script intact.
prepare_script "$sandbox/storage-mv-failure"
printf '%s\n' 'previous startup script' > "$sandbox/storage-mv-failure/start_script.sh"
"$real_mkdir" -p "$sandbox/bin"
cat > "$sandbox/bin/mv" <<'EOF_MV'
#!/bin/sh
exit 1
EOF_MV
chmod +x "$sandbox/bin/mv"
if PATH="$sandbox/bin:$PATH" sh "$sandbox/reset_ss.sh" generate; then
	fail "injected publication failure unexpectedly succeeded"
fi
[ "$(cat "$sandbox/storage-mv-failure/start_script.sh")" = "previous startup script" ] ||
	fail "failed publication modified the previous script"
for scratch in "$sandbox/storage-mv-failure"/.start_script.sh.*; do
	[ ! -e "$scratch" ] || fail "failed publication leaked staging file: $scratch"
done

# A destination directory created at rename dispatch must not capture the staged file.
prepare_script "$sandbox/storage-directory-race"
"$real_mkdir" -p "$sandbox/race-bin"
cat > "$sandbox/race-bin/mv" <<'EOF_RACE_MV'
#!/bin/sh
destination=
for argument do destination=$argument; done
if [ "$destination" = "$RESET_SS_MV_RACE_TARGET" ]; then
	"$RESET_SS_REAL_MKDIR" "$destination" || exit $?
	printf "%s\n" "preserve raced directory" > "$destination/marker"
fi
exec "$RESET_SS_REAL_MV" "$@"
EOF_RACE_MV
chmod 755 "$sandbox/race-bin/mv"
race_target="$sandbox/storage-directory-race/start_script.sh"
if RESET_SS_REAL_MV="$real_mv" RESET_SS_REAL_MKDIR="$real_mkdir" RESET_SS_MV_RACE_TARGET="$race_target" PATH="$sandbox/race-bin:$PATH" run_generator; then
	fail "start-script publication accepted a destination-directory race"
fi
[ -d "$race_target" ] || fail "raced destination directory was replaced"
[ "$(cat "$race_target/marker")" = "preserve raced directory" ] || fail "raced directory marker was modified"
[ ! -e "$race_target/file" ] || fail "staged start script was moved inside the raced directory"
for scratch in "$sandbox/storage-directory-race"/.start_script.sh.*; do
	[ ! -e "$scratch" ] || fail "directory-race failure leaked staging: $scratch"
done
# A directory target must not be treated as a destination container.
prepare_script "$sandbox/storage-directory-target"
"$real_mkdir" -p "$sandbox/storage-directory-target/start_script.sh"
printf '%s\n' 'preserve directory target' > "$sandbox/storage-directory-target/start_script.sh/marker"
if run_generator; then
	fail "directory start_script.sh target unexpectedly succeeded"
fi
[ -d "$sandbox/storage-directory-target/start_script.sh" ] ||
	fail "directory start_script.sh target was replaced"
[ "$(cat "$sandbox/storage-directory-target/start_script.sh/marker")" = "preserve directory target" ] ||
	fail "directory target contents were modified"

# A symlink to a directory must also be rejected, not followed by mv.
prepare_script "$sandbox/storage-directory-symlink"
"$real_mkdir" -p "$sandbox/directory-target"
printf '%s\n' 'preserve symlink directory target' > "$sandbox/directory-target/marker"
ln -s "$sandbox/directory-target" "$sandbox/storage-directory-symlink/start_script.sh"
if run_generator; then
	fail "directory-symlink start_script.sh target unexpectedly succeeded"
fi
[ -L "$sandbox/storage-directory-symlink/start_script.sh" ] ||
	fail "directory-symlink target was replaced"
[ ! -e "$sandbox/directory-target/.start_script.sh."* ] ||
	fail "generated start script was moved inside symlink target"
[ "$(cat "$sandbox/directory-target/marker")" = "preserve symlink directory target" ] ||
	fail "symlink directory target contents were modified"

echo "reset_ss deferred expansion and atomic publication regression: PASS"
