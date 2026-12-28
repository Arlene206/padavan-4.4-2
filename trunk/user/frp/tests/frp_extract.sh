#!/bin/sh
# Host regression for atomic FRP release archive extraction.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-extract-test.XXXXXX)
real_tar=$(command -v tar)
trap 'rm -rf "$test_root"' 0 HUP INT TERM

fail()
{
	echo "FRP atomic extraction regression: FAIL: $1" >&2
	exit 1
}

name=frp-fixture
work="$test_root/work"
mockbin="$test_root/mockbin"
mkdir -p "$work" "$mockbin"

copy_helpers()
{
	fixture_dir=$1
	cp "$repo_root/trunk/user/frp/Makefile" "$fixture_dir/Makefile"
	cp "$repo_root/trunk/user/frp/frp_download.sh" "$fixture_dir/frp_download.sh"
	cp "$repo_root/trunk/user/frp/frp_extract.sh" "$fixture_dir/frp_extract.sh"
}
copy_helpers "$work"

make_fixture()
{
	fixture_root=$1
	mkdir -p "$fixture_root/$name"
	printf 'frpc fixture binary\n' > "$fixture_root/$name/frpc"
	printf 'frps fixture binary\n' > "$fixture_root/$name/frps"
	chmod 0700 "$fixture_root/$name/frpc" "$fixture_root/$name/frps"
	"$real_tar" -czf "$2" -C "$fixture_root" "$name"
}

fixture="$test_root/fixture"
archive="$work/$name.tar.gz"
make_fixture "$fixture" "$archive"
archive_sha256=$(sha256sum "$archive" | awk '{print $1}')

run_extract()
(
	cd "$work"
	make --no-print-directory FRP_NAME="$name" FRP_SHA256="$archive_sha256" extra_test
)

run_extract
[ -s "$work/$name/frpc" ] && [ -s "$work/$name/frps" ] ||
	fail "complete package was not published"
[ ! -L "$work/$name" ] || fail "published package is a symlink"
for stage in "$work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "successful extraction leaked a staging directory"
done
echo "FRP extraction publishes a complete package: PASS"

# A complete package is reused; no second tar operation is necessary.
cat > "$mockbin/tar" <<'MOCK_NO_TAR'
#!/bin/sh
exit 90
MOCK_NO_TAR
chmod 0700 "$mockbin/tar"
(
	cd "$work"
	PATH="$mockbin:$PATH" make --no-print-directory FRP_NAME="$name" FRP_SHA256="$archive_sha256" extra_test
) || fail "complete package was not safely reused"
echo "FRP complete extraction is idempotent: PASS"

# A failed extraction may write into the private stage, but never the final
# package path; the trap must remove every partial file before returning.
failed_work="$test_root/failed-work"
failed_bin="$test_root/failed-bin"
mkdir -p "$failed_work" "$failed_bin"
copy_helpers "$failed_work"
cp "$archive" "$failed_work/$name.tar.gz"
cat > "$failed_bin/tar" <<'MOCK_PARTIAL_TAR'
#!/bin/sh
set -eu
case "$1" in
	-tzf)
		exec "$FRP_REAL_TAR" "$@"
		;;
	-xzf)
		stage=
		while [ "$#" -gt 0 ]; do
			if [ "$1" = "-C" ]; then shift; stage=$1; fi
			shift
		done
		[ -n "$stage" ] || exit 92
		mkdir -p "$stage/$FRP_NAME"
		printf 'partial' > "$stage/$FRP_NAME/frpc"
		exit 1
		;;
esac
exit 93
MOCK_PARTIAL_TAR
chmod 0700 "$failed_bin/tar"
if (
	cd "$failed_work"
	FRP_REAL_TAR="$real_tar" FRP_NAME="$name" PATH="$failed_bin:$PATH" make --no-print-directory FRP_NAME="$name" FRP_SHA256="$archive_sha256" extra_test
) >/dev/null 2>&1; then
	fail "injected partial extraction was accepted"
fi
[ ! -e "$failed_work/$name" ] || fail "partial extraction became visible at the final path"
for stage in "$failed_work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "failed extraction leaked a staging directory"
done
echo "FRP failed extraction leaves no partial package: PASS"

# Retry after a failed extraction must be able to publish a complete package.
(
	cd "$failed_work"
	make --no-print-directory FRP_NAME="$name" FRP_SHA256="$archive_sha256" extra_test
) || fail "retry after failed extraction did not succeed"
[ -s "$failed_work/$name/frpc" ] && [ -s "$failed_work/$name/frps" ] ||
	fail "retry published an incomplete package"
echo "FRP extraction retry after failure: PASS"

# A path traversal entry is rejected from the listing before extraction.
unsafe_work="$test_root/unsafe-work"
unsafe_bin="$test_root/unsafe-bin"
mkdir -p "$unsafe_work" "$unsafe_bin"
copy_helpers "$unsafe_work"
cp "$archive" "$unsafe_work/$name.tar.gz"
cat > "$unsafe_bin/tar" <<'MOCK_UNSAFE_TAR'
#!/bin/sh
case "$1" in
	-tzf) printf '%s\n' "$FRP_NAME/../../outside"; exit 0 ;;
	-xzf) : > "$FRP_EXTRACT_WAS_RUN"; exit 94 ;;
esac
exit 95
MOCK_UNSAFE_TAR
chmod 0700 "$unsafe_bin/tar"
if (
	cd "$unsafe_work"
	FRP_NAME="$name" FRP_EXTRACT_WAS_RUN="$test_root/extract-ran" PATH="$unsafe_bin:$PATH" make --no-print-directory FRP_NAME="$name" FRP_SHA256="$archive_sha256" extra_test
) >/dev/null 2>&1; then
	fail "path-traversing archive member was accepted"
fi
[ ! -e "$test_root/extract-ran" ] || fail "unsafe archive reached extraction"
[ ! -e "$unsafe_work/$name" ] || fail "unsafe archive published a package"
echo "FRP archive traversal is rejected before extraction: PASS"

# Do not replace or follow an existing incomplete/symlinked package path.
bad_work="$test_root/bad-work"
mkdir -p "$bad_work/$name"
printf 'incomplete marker\n' > "$bad_work/$name/README"
cp "$repo_root/trunk/user/frp/frp_extract.sh" "$bad_work/frp_extract.sh"
cp "$archive" "$bad_work/$name.tar.gz"
if (cd "$bad_work" && FRP_NAME="$name" /bin/sh ./frp_extract.sh) >/dev/null 2>&1; then
	fail "incomplete existing package directory was accepted"
fi
[ -f "$bad_work/$name/README" ] || fail "incomplete existing directory was modified"
echo "FRP incomplete existing package is preserved and rejected: PASS"

link_work="$test_root/link-work"
referent="$test_root/referent"
mkdir -p "$link_work" "$referent"
printf 'protected\n' > "$referent/marker"
ln -s "$referent" "$link_work/$name"
cp "$repo_root/trunk/user/frp/frp_extract.sh" "$link_work/frp_extract.sh"
cp "$archive" "$link_work/$name.tar.gz"
if (cd "$link_work" && FRP_NAME="$name" /bin/sh ./frp_extract.sh) >/dev/null 2>&1; then
	fail "symlinked existing package directory was accepted"
fi
[ "$(cat "$referent/marker")" = "protected" ] || fail "symlink referent was modified"
echo "FRP symlinked package path is rejected: PASS"
