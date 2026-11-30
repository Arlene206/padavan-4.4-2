#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
tmp_dir=$(mktemp -d "${TMPDIR:-/tmp}/p910nd-sigpipe.XXXXXX")
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

"${CC:-cc}" -std=gnu89 -Wall -Wextra -Werror \
	-fsanitize=address,undefined -fno-omit-frame-pointer \
	-o "$tmp_dir/p910nd-sigpipe-test" \
	"$repo_root/scripts/test_p910nd_sigpipe.c"
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 \
UBSAN_OPTIONS=halt_on_error=1 \
	"$tmp_dir/p910nd-sigpipe-test"

# The version-only option must not fall through into inetd job handling or
# standalone listener startup. TESTING disables daemonization so a regression
# would remain in accept() until the bounded timeout below expires.
"${CC:-cc}" -std=gnu89 -DTESTING \
	-o "$tmp_dir/p910nd" \
	"$repo_root/trunk/user/p910nd/p910nd.c"
if ! timeout 5 "$tmp_dir/p910nd" -v >"$tmp_dir/version.out" 2>&1; then
	cat "$tmp_dir/version.out" >&2
	echo "p910nd -v did not exit successfully" >&2
	exit 1
fi
grep -Fx "p910nd Version 0.97" "$tmp_dir/version.out" >/dev/null

for invalid_port in 3 9 10 1x -1 printer; do
	if "$tmp_dir/p910nd" -d "$invalid_port" >"$tmp_dir/invalid-port.out" 2>&1; then
		echo "p910nd unexpectedly accepted port selector '$invalid_port'" >&2
		exit 1
	fi
	grep -q "Usage:" "$tmp_dir/invalid-port.out"
done
if "$tmp_dir/p910nd" -d 0 1 >"$tmp_dir/extra-port.out" 2>&1; then
	echo "p910nd unexpectedly accepted multiple port selectors" >&2
	exit 1
fi
grep -q "Usage:" "$tmp_dir/extra-port.out"


python3 "$repo_root/scripts/check_p910nd_sigpipe.py"
