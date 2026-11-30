#!/bin/sh
set -eu

test_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
mtd_storage="$test_dir/../files/sbin/mtd_storage.sh"
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mtd-stage-cleanup.XXXXXX")
trap 'rm -rf "$tmpdir"' 0 HUP INT TERM

# Host workspace setup is complete. The extracted production cleanup helper
# must not attempt to call the firmware-disabled applet.
mktemp()
{
	echo "unexpected mktemp use in MTD stage-cleanup regression" >&2
	return 127
}

sed -n '/^func_remove_private_stage_file()$/,/^}/p' "$mtd_storage" > "$tmpdir/cleanup.sh"
[ -s "$tmpdir/cleanup.sh" ]
. "$tmpdir/cleanup.sh"

# A foreign process must not be able to nominate a similarly named directory
# for privileged recursive cleanup.
foreign_dir="$tmpdir/example.stage.2147483647.0"
command mkdir -m 700 "$foreign_dir"
printf '%s\n' "keep foreign stage" > "$foreign_dir/file"
if func_remove_private_stage_file "$foreign_dir/file"; then
	echo "MTD cleanup accepted a foreign-process stage directory" >&2
	exit 1
fi
[ "$(cat "$foreign_dir/file")" = "keep foreign stage" ]

# A suffix outside the allocator's 0..15 range is not a valid cleanup target.
out_of_range_dir="$tmpdir/example.stage.$$.16"
command mkdir -m 700 "$out_of_range_dir"
printf '%s\n' "keep invalid stage" > "$out_of_range_dir/file"
if func_remove_private_stage_file "$out_of_range_dir/file"; then
	echo "MTD cleanup accepted an out-of-range stage attempt" >&2
	exit 1
fi
[ "$(cat "$out_of_range_dir/file")" = "keep invalid stage" ]

# The current process may remove its own valid stage and its private payload.
valid_dir="$tmpdir/example.stage.$$.0"
command mkdir -m 700 "$valid_dir"
printf '%s\n' "owned stage" > "$valid_dir/file"
func_remove_private_stage_file "$valid_dir/file"
[ ! -e "$valid_dir" ]

echo "MTD private-stage cleanup is process-bound and bounded: PASS"
