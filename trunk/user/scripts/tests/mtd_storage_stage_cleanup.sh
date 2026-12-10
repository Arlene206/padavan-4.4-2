#!/bin/sh
set -eu
test_dir=$(CDPATH= cd "$(dirname "$0")" && pwd)
mtd_storage="$test_dir/../files/sbin/mtd_storage.sh"
tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/mtd-stage-cleanup.XXXXXX")
trap 'rm -rf "$tmpdir"' 0 HUP INT TERM

# The extracted production helpers must not depend on firmware-disabled mktemp.
mktemp()
{
	echo "unexpected mktemp use in MTD stage-cleanup regression" >&2
	return 127
}

sed -n -e '/^func_mk_private_stage_dir()$/,/^}/p' \
    -e '/^func_remove_private_stage_file()$/,/^}/p' \
    "$mtd_storage" > "$tmpdir/cleanup.sh"
[ -s "$tmpdir/cleanup.sh" ]
. "$tmpdir/cleanup.sh"

foreign_dir="$tmpdir/example.stage.2147483647.0"
command mkdir -m 700 "$foreign_dir"
printf '%s\n' "keep foreign stage" > "$foreign_dir/file"
if func_remove_private_stage_file "$foreign_dir/file"; then
	echo "MTD cleanup accepted a foreign-process stage directory" >&2
	exit 1
fi
[ "$(cat "$foreign_dir/file")" = "keep foreign stage" ]

out_of_range_dir="$tmpdir/example.stage.$$.16"
command mkdir -m 700 "$out_of_range_dir"
printf '%s\n' "keep invalid stage" > "$out_of_range_dir/file"
if func_remove_private_stage_file "$out_of_range_dir/file"; then
	echo "MTD cleanup accepted an out-of-range stage attempt" >&2
	exit 1
fi
[ "$(cat "$out_of_range_dir/file")" = "keep invalid stage" ]

# Allocate using the production function and verify PID-bound naming.
allocated_dir=$(func_mk_private_stage_dir "$tmpdir/allocated")
case "$allocated_dir" in
    "$tmpdir/allocated.stage.$$.0" | "$tmpdir/allocated.stage.$$.1" | \
    "$tmpdir/allocated.stage.$$.2" | "$tmpdir/allocated.stage.$$.3" | \
    "$tmpdir/allocated.stage.$$.4" | "$tmpdir/allocated.stage.$$.5" | \
    "$tmpdir/allocated.stage.$$.6" | "$tmpdir/allocated.stage.$$.7" | \
    "$tmpdir/allocated.stage.$$.8" | "$tmpdir/allocated.stage.$$.9" | \
    "$tmpdir/allocated.stage.$$.10" | "$tmpdir/allocated.stage.$$.11" | \
    "$tmpdir/allocated.stage.$$.12" | "$tmpdir/allocated.stage.$$.13" | \
    "$tmpdir/allocated.stage.$$.14" | "$tmpdir/allocated.stage.$$.15") ;;
    *) echo "allocator returned a stage not bound to this PID: $allocated_dir" >&2; exit 1 ;;
esac
printf '%s\n' "owned stage" > "$allocated_dir/file"
func_remove_private_stage_file "$allocated_dir/file"
[ ! -e "$allocated_dir" ]

echo "MTD private-stage cleanup is process-bound and bounded: PASS"
