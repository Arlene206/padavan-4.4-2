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
	-o "$tmp_dir/p910nd-version" \
	"$repo_root/trunk/user/p910nd/p910nd.c"
if ! timeout 5 "$tmp_dir/p910nd-version" -v >"$tmp_dir/version.out" 2>&1; then
	cat "$tmp_dir/version.out" >&2
	echo "p910nd -v did not exit successfully" >&2
	exit 1
fi
grep -Fx "p910nd Version 0.97" "$tmp_dir/version.out" >/dev/null

python3 "$repo_root/scripts/check_p910nd_sigpipe.py"
