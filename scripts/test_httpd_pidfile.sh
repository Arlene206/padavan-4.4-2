#!/bin/sh
set -eu
repo_root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
tmp_dir=$(mktemp -d /tmp/httpd-pidfile.XXXXXX)
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM
cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined \
	-fno-omit-frame-pointer \
	-o "$tmp_dir/httpd-pidfile-test" \
	"$repo_root/trunk/user/httpd/src/tests/httpd_pidfile_policy.c"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1 "$tmp_dir/httpd-pidfile-test"
python3 "$repo_root/scripts/check_httpd_pidfile.py"
