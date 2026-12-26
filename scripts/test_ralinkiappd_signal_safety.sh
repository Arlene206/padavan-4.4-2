#!/bin/sh
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
tmp_dir=$(mktemp -d "${TMPDIR:-/tmp}/ralinkiappd-signal.XXXXXX")
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
"${CC:-cc}" -std=gnu89 -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer \
	-I"$repo_root/trunk/user/ralinkiappd/src" \
	-o "$tmp_dir/iapp-signal-policy-test" \
	"$repo_root/trunk/user/ralinkiappd/tests/iapp_signal_policy_test.c"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1 \
	"$tmp_dir/iapp-signal-policy-test"
python3 "$repo_root/scripts/check_ralinkiappd_signal_safety.py"
