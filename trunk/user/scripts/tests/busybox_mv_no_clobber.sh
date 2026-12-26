#!/bin/sh
set -eu

: "${BUSYBOX_BIN:?BUSYBOX_BIN must name the BusyBox binary built by the workflow}"
: "${MV_NOCLOBBER_RACE_PRELOAD:?MV_NOCLOBBER_RACE_PRELOAD must name the lstat race injector}"
[ -x "$BUSYBOX_BIN" ]
[ -r "$MV_NOCLOBBER_RACE_PRELOAD" ]

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/busybox-mv-noclobber.XXXXXX")
cleanup()
{
	rm -rf "$tmpdir"
}
trap cleanup EXIT HUP INT TERM

# -n must treat a dangling symlink as an existing destination. stat(2) alone
# reports ENOENT for this path, so this catches an lstat/no-follow regression.
printf '%s\n' source-dangling > "$tmpdir/source-dangling"
ln -s missing-target "$tmpdir/dangling"
"$BUSYBOX_BIN" mv -nT "$tmpdir/source-dangling" "$tmpdir/dangling"
[ -f "$tmpdir/source-dangling" ]
[ "$(cat "$tmpdir/source-dangling")" = source-dangling ]
[ -L "$tmpdir/dangling" ]
[ "$(readlink "$tmpdir/dangling")" = missing-target ]

# The multi-source form must apply the same no-follow check to each leaf.
mkdir "$tmpdir/destination-directory"
printf '%s\n' source-multi > "$tmpdir/multi-source"
ln -s missing-target "$tmpdir/destination-directory/multi-source"
"$BUSYBOX_BIN" mv -n "$tmpdir/multi-source" "$tmpdir/destination-directory"
[ -f "$tmpdir/multi-source" ]
[ "$(cat "$tmpdir/multi-source")" = source-multi ]
[ -L "$tmpdir/destination-directory/multi-source" ]
[ "$(readlink "$tmpdir/destination-directory/multi-source")" = missing-target ]

# Interpose lstat so a regular destination is created after mv has observed
# ENOENT but immediately before it attempts publication. renameat2(RENAME_NOREPLACE)
# must preserve the racing writer's file and leave the source untouched.
printf '%s\n' source-race > "$tmpdir/race-source"
race_target="$tmpdir/race-destination"
MV_NOCLOBBER_RACE_TARGET="$race_target" \
LD_PRELOAD="$MV_NOCLOBBER_RACE_PRELOAD" \
	"$BUSYBOX_BIN" mv -nT "$tmpdir/race-source" "$race_target"
[ -f "$tmpdir/race-source" ]
[ "$(cat "$tmpdir/race-source")" = source-race ]
[ -f "$race_target" ]
[ ! -L "$race_target" ]
[ "$(cat "$race_target")" = "raced destination" ]

# A missing destination still receives the source normally.
printf '%s\n' source-normal > "$tmpdir/normal-source"
"$BUSYBOX_BIN" mv -nT "$tmpdir/normal-source" "$tmpdir/normal-destination"
[ ! -e "$tmpdir/normal-source" ]
[ "$(cat "$tmpdir/normal-destination")" = source-normal ]

echo "BusyBox mv -n dangling-symlink and atomic destination-race regression: PASS"
