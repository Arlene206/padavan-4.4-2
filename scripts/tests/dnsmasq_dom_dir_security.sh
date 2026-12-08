#!/bin/sh
set -eu

script_dir=$(CDPATH= cd -P "$(dirname "$0")" && pwd -P)
repo_root=$(CDPATH= cd -P "$script_dir/../../../.." && pwd -P)
helper="$repo_root/trunk/user/scripts/files/sbin/dnsmasq_dom_dir.sh"
[ -f "$helper" ] || { echo "missing helper: $helper" >&2; exit 1; }

tmp=$(mktemp -d "${TMPDIR:-/tmp}/dnsmasq-dom-dir-test.XXXXXX")
trap 'rm -rf "$tmp"' 0

fail()
{
	echo "dnsmasq domain directory security: $*" >&2
	exit 1
}

expect_success()
{
	if ! sh "$helper" "$1" >/dev/null 2>&1; then
		fail "expected trusted parent to succeed: $1"
	fi
}

expect_failure()
{
	if sh "$helper" "$1" >/dev/null 2>&1; then
		fail "unsafe parent/directory was accepted: $1"
	fi
}

assert_owner_and_mode()
{
	uid=$(id -u)
	owner=$(stat -c %u "$1")
	mode=$(stat -c %a "$1")
	[ "$owner" = "$uid" ] || fail "$1 owner=$owner expected=$uid"
	[ "$mode" = "$2" ] || fail "$1 mode=$mode expected=$2"
}

private_parent="$tmp/private"
mkdir "$private_parent"
chmod 700 "$private_parent"
expect_success "$private_parent"
assert_owner_and_mode "$private_parent/dnsmasq.dom" 755
expect_success "$private_parent"
echo "trusted parent creation and idempotence: PASS"

chmod 700 "$private_parent/dnsmasq.dom"
expect_success "$private_parent"
assert_owner_and_mode "$private_parent/dnsmasq.dom" 755
echo "safe existing directory mode normalization: PASS"

world_parent="$tmp/world-writable"
mkdir "$world_parent"
chmod 777 "$world_parent"
expect_failure "$world_parent"
[ ! -e "$world_parent/dnsmasq.dom" ] || fail "created child under non-sticky world-writable parent"
group_parent="$tmp/group-writable"
mkdir "$group_parent"
chmod 770 "$group_parent"
expect_failure "$group_parent"
[ ! -e "$group_parent/dnsmasq.dom" ] || fail "created child under non-sticky group-writable parent"
echo "non-sticky shared parent rejection: PASS"

sticky_parent="$tmp/sticky"
mkdir "$sticky_parent"
chmod 1777 "$sticky_parent"
expect_success "$sticky_parent"
assert_owner_and_mode "$sticky_parent/dnsmasq.dom" 755
echo "sticky shared parent acceptance: PASS"

parent_link="$tmp/parent-link"
ln -s "$private_parent" "$parent_link"
expect_failure "$parent_link"
parent_file="$tmp/parent-file"
: > "$parent_file"
expect_failure "$parent_file"
expect_failure "$tmp/does-not-exist"
echo "parent symlink and invalid parent rejection: PASS"

outside="$tmp/outside"
mkdir "$outside"
printf 'untouched\n' > "$outside/sentinel"
symlink_parent="$tmp/symlink-target"
mkdir "$symlink_parent"
ln -s "$outside" "$symlink_parent/dnsmasq.dom"
expect_failure "$symlink_parent"
[ "$(cat "$outside/sentinel")" = untouched ] || fail "modified content through target symlink"
[ ! -e "$outside/ss_dom.conf" ] || fail "wrote through target symlink"

dangling_parent="$tmp/dangling-target"
mkdir "$dangling_parent"
ln -s "$tmp/missing-target" "$dangling_parent/dnsmasq.dom"
expect_failure "$dangling_parent"
echo "target symlink and dangling symlink rejection: PASS"

file_parent="$tmp/file-target"
mkdir "$file_parent"
: > "$file_parent/dnsmasq.dom"
expect_failure "$file_parent"
writable_parent="$tmp/writable-target"
mkdir "$writable_parent"
mkdir "$writable_parent/dnsmasq.dom"
chmod 777 "$writable_parent/dnsmasq.dom"
expect_failure "$writable_parent"
[ "$(stat -c %a "$writable_parent/dnsmasq.dom")" = 777 ] || fail "modified unsafe target directory"
echo "non-directory and attacker-writable target rejection: PASS"

stage_file_one=$(sh "$helper" --stage "$private_parent")
stage_file_two=$(sh "$helper" --stage "$private_parent")
assert_stage_path()
{
	case "$1" in
		"$private_parent/dnsmasq.dom"/.gfwlist-stage.*/gfwlist_list.conf) ;;
		*) fail "stage allocator returned an unexpected path: $1" ;;
	esac
	stage_dir=${1%/*}
	stage_name=${stage_dir##*/}
	case "$stage_name" in .gfwlist-stage.*.*) ;; *) fail "stage directory name is malformed: $stage_name" ;; esac
	stage_suffix=${stage_name#.gfwlist-stage.}
	stage_pid=${stage_suffix%%.*}
	stage_attempt=${stage_suffix#*.}
	case "$stage_pid" in ''|*[!0-9]*) fail "stage path has no numeric helper PID: $stage_name" ;; esac
	case "$stage_attempt" in ''|*[!0-9]*) fail "stage path has no numeric allocation attempt: $stage_name" ;; esac
}
assert_stage_path "$stage_file_one"
assert_stage_path "$stage_file_two"
[ "$stage_file_one" != "$stage_file_two" ] || fail "stage allocator reused a live path"

# A failed stage-path publication must fail and remove the unusable stage.
count_stage_dirs()
{
	find "$private_parent/dnsmasq.dom" -mindepth 1 -maxdepth 1 -type d \
		-name '.gfwlist-stage.*' -print | wc -l
}
stage_count_before=$(count_stage_dirs)
if sh "$helper" --stage "$private_parent" 1>&- 2>/dev/null; then
	fail "stage allocator reported success with a closed stdout"
fi
stage_count_after=$(count_stage_dirs)
[ "$stage_count_after" -eq "$stage_count_before" ] || fail "failed stage-path publication leaked a private directory"
echo "stage-path publication failure cleanup: PASS"

# Concurrent helpers must not allocate the same live staging directory.
stage_output_one="$tmp/stage-output-one"
stage_output_two="$tmp/stage-output-two"
sh "$helper" --stage "$private_parent" > "$stage_output_one" &
stage_job_one=$!
sh "$helper" --stage "$private_parent" > "$stage_output_two" &
stage_job_two=$!
wait "$stage_job_one" || fail "first concurrent stage allocation failed"
wait "$stage_job_two" || fail "second concurrent stage allocation failed"
stage_concurrent_one=$(cat "$stage_output_one")
stage_concurrent_two=$(cat "$stage_output_two")
assert_stage_path "$stage_concurrent_one"
assert_stage_path "$stage_concurrent_two"
[ "$stage_concurrent_one" != "$stage_concurrent_two" ] || fail "concurrent stage allocators collided: $stage_concurrent_one / $stage_concurrent_two"
rm -f "$stage_concurrent_one" "$stage_concurrent_two"
rmdir "${stage_concurrent_one%/*}" "${stage_concurrent_two%/*}"
echo "concurrent private GFWList stage allocation: PASS"
stage_dir_one=${stage_file_one%/*}
stage_dir_two=${stage_file_two%/*}
assert_owner_and_mode "$stage_dir_one" 700
assert_owner_and_mode "$stage_dir_two" 700
printf 'stage-one\n' > "$stage_file_one"
printf 'stage-two\n' > "$stage_file_two"
rm -f "$stage_file_one" "$stage_file_two"
rmdir "$stage_dir_one" "$stage_dir_two"
echo "exclusive private GFWList stage allocation: PASS"

if sh "$helper" "$private_parent" "$private_parent" >/dev/null 2>&1; then
	fail "accepted multiple parent arguments"
fi
echo "argument validation: PASS"
