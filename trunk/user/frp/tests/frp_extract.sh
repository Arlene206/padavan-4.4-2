#!/bin/sh
# Host regression for atomic FRP release archive extraction.
set -eu

script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
test_root=$(mktemp -d /tmp/frp-extract-test.XXXXXX)
real_tar=$(command -v tar)
real_mv=$(command -v mv)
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

# A second, structurally valid archive with different bytes lets the race
# regression distinguish which inode/content the extractor actually used.
alternate_fixture="$test_root/alternate-fixture"
alternate_archive="$test_root/frp-alternate.tar.gz"
mkdir -p "$alternate_fixture/$name"
printf 'alternate frpc binary\\n' > "$alternate_fixture/$name/frpc"
printf 'alternate frps binary\\n' > "$alternate_fixture/$name/frps"
chmod 0700 "$alternate_fixture/$name/frpc" "$alternate_fixture/$name/frps"
"$real_tar" -czf "$alternate_archive" -C "$alternate_fixture" "$name"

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

# Reject a different but structurally valid archive even when it is already in
# the cache path. The pinned SHA is checked again at the extraction boundary.
tamper_work="$test_root/tamper-work"
mkdir -p "$tamper_work"
copy_helpers "$tamper_work"
cp "$alternate_archive" "$tamper_work/$name.tar.gz"
if (
	cd "$tamper_work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" FRP_SHA256="$archive_sha256" /bin/sh ./frp_extract.sh
) >/dev/null 2>&1; then
	fail "valid tar archive with a mismatched pinned digest was extracted"
fi
[ ! -e "$tamper_work/$name" ] || fail "digest-mismatched archive was published"
for stage in "$tamper_work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "digest-mismatch rejection leaked a staging directory"
done
echo "FRP extraction rechecks the pinned archive digest: PASS"

# Replace the original archive pathname after the private snapshot was made,
# but while the listing pass is running. Both tar passes must still consume
# the same verified snapshot and publish the original payload.
race_work="$test_root/race-work"
race_bin="$test_root/race-bin"
mkdir -p "$race_work" "$race_bin"
copy_helpers "$race_work"
cp "$archive" "$race_work/$name.tar.gz"
cat > "$race_bin/tar" <<'MOCK_ARCHIVE_SWAP'
#!/bin/sh
set -eu
case "$1" in
	-tzf)
		if [ ! -e "$FRP_RACE_MARKER" ]; then
			cp "$FRP_RACE_REPLACEMENT" "$FRP_RACE_ARCHIVE.swap"
			mv -f "$FRP_RACE_ARCHIVE.swap" "$FRP_RACE_ARCHIVE"
			: > "$FRP_RACE_MARKER"
		fi
		;;
esac
exec "$FRP_REAL_TAR" "$@"
MOCK_ARCHIVE_SWAP
chmod 0700 "$race_bin/tar"
(
	cd "$race_work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" FRP_SHA256="$archive_sha256" \
	FRP_REAL_TAR="$real_tar" FRP_RACE_ARCHIVE="$race_work/$name.tar.gz" \
	FRP_RACE_REPLACEMENT="$alternate_archive" FRP_RACE_MARKER="$test_root/archive-swapped" \
	PATH="$race_bin:$PATH" /bin/sh ./frp_extract.sh
) || fail "extractor failed while the cache pathname was replaced after snapshot"
[ -e "$test_root/archive-swapped" ] || fail "archive-swap race was not injected"
[ "$(cat "$race_work/$name/frpc")" = "frpc fixture binary" ] ||
	fail "archive replacement changed the payload after the verified snapshot"
[ -s "$race_work/$name/frps" ] || fail "verified snapshot omitted the second FRP binary"
for stage in "$race_work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "archive-swap extraction leaked a staging directory"
done
echo "FRP extraction uses one verified archive snapshot across both tar passes: PASS"

# An adversarial writer can create a symlinked directory at the final package
# name after the preflight check. Publication must not follow it or overwrite
# its referent; the no-clobber move must leave the stage for trap cleanup.
publish_work="$test_root/publish-work"
publish_bin="$test_root/publish-bin"
publish_referent="$test_root/publish-referent"
mkdir -p "$publish_work" "$publish_bin" "$publish_referent"
copy_helpers "$publish_work"
cp "$archive" "$publish_work/$name.tar.gz"
cat > "$publish_bin/mv" <<'MOCK_RACED_PUBLISH'
#!/bin/sh
set -eu
if [ "$1" = "-nT" ] && [ "$3" = "$FRP_PUBLISH_TARGET" ] &&
   [ ! -e "$FRP_PUBLISH_MARKER" ]; then
	ln -s "$FRP_PUBLISH_REFERENT" "$FRP_PUBLISH_TARGET"
	: > "$FRP_PUBLISH_MARKER"
fi
exec "$FRP_REAL_MV" "$@"
MOCK_RACED_PUBLISH
chmod 0700 "$publish_bin/mv"
if (
	cd "$publish_work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" FRP_SHA256="$archive_sha256" \
	FRP_REAL_MV="$real_mv" FRP_PUBLISH_TARGET="./$name" \
	FRP_PUBLISH_REFERENT="$publish_referent" FRP_PUBLISH_MARKER="$test_root/publish-raced" \
	PATH="$publish_bin:$PATH" /bin/sh ./frp_extract.sh
) >/dev/null 2>&1; then
	fail "package publish followed a symlink created after the destination check"
fi
[ -e "$test_root/publish-raced" ] || fail "final destination race was not injected"
[ -L "$publish_work/$name" ] || fail "raced final symlink was overwritten"
[ ! -e "$publish_referent/$name" ] || fail "extracted package escaped through the raced symlink"
for stage in "$publish_work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "raced publish failure leaked a staging directory"
done
echo "FRP final publish refuses a raced symlink directory: PASS"

# Reuse a previously published directory only after checking it against
# the freshly extracted bytes from the pinned archive.
cat > "$mockbin/tar" <<'MOCK_COUNT_TAR'
#!/bin/sh
set -eu
printf '%s\n' "$1" >> "$FRP_TAR_LOG"
exec "$FRP_REAL_TAR" "$@"
MOCK_COUNT_TAR
chmod 0700 "$mockbin/tar"
tar_log="$test_root/reuse-tar.log"
(
	cd "$work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" FRP_SHA256="$archive_sha256" \
	FRP_REAL_TAR="$real_tar" FRP_TAR_LOG="$tar_log" PATH="$mockbin:$PATH" /bin/sh ./frp_extract.sh
) || fail "verified complete package was not safely reused"
[ "$(wc -l < "$tar_log")" -eq 2 ] ||
	fail "existing package reuse skipped archive listing or extraction"
[ "$(cat "$work/$name/frpc")" = "frpc fixture binary" ] ||
	fail "verified package reuse changed the existing FRPC binary"
echo "FRP existing package reuse verifies pinned binary content: PASS"

# A complete-looking but substituted package must not bypass the pinned
# archive digest merely because both expected filenames are nonempty.
forged_work="$test_root/forged-work"
mkdir -p "$forged_work/$name"
copy_helpers "$forged_work"
cp "$archive" "$forged_work/$name.tar.gz"
printf 'forged frpc\n' > "$forged_work/$name/frpc"
printf 'forged frps\n' > "$forged_work/$name/frps"
if (
	cd "$forged_work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" FRP_SHA256="$archive_sha256" /bin/sh ./frp_extract.sh
) >/dev/null 2>&1; then
	fail "complete-looking substituted package bypassed release integrity checks"
fi
[ "$(cat "$forged_work/$name/frpc")" = "forged frpc" ] ||
	fail "rejected existing FRPC package was overwritten"
[ "$(cat "$forged_work/$name/frps")" = "forged frps" ] ||
	fail "rejected existing FRPS package was overwritten"
for stage in "$forged_work"/."$name".extract.*; do
	[ ! -e "$stage" ] || fail "substituted-package rejection leaked a staging directory"
done
echo "FRP existing package substitution is rejected: PASS"

# Existing packages cannot skip the mandatory pinned release digest.
if (
	cd "$work"
	FRP_NAME="$name" FRP_ARCHIVE="$name.tar.gz" /bin/sh ./frp_extract.sh
) >/dev/null 2>&1; then
	fail "existing package reuse accepted a missing release digest"
fi
echo "FRP existing package reuse requires the pinned digest: PASS"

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
