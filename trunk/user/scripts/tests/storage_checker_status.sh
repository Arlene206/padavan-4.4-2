#!/bin/sh
set -eu

test_dir=$(dirname "$0")
. "$test_dir/../files/sbin/storage_fsck_status.sh"

storage_fsck_fat_status_allows_mount 0
storage_fsck_fat_status_needs_verification 1
if storage_fsck_fat_status_allows_mount 1; then
	echo "fsck.fat status 1 must be verified again before mounting" >&2
	exit 1
fi

for status in 2 3 4 8 16 32 128 255 invalid ''; do
	if storage_fsck_fat_status_allows_mount "$status"; then
		echo "unexpectedly allowed fsck.fat status: $status" >&2
		exit 1
	fi
	if storage_fsck_fat_status_needs_verification "$status"; then
		echo "unexpectedly requested fsck.fat verification for status: $status" >&2
		exit 1
	fi
done

storage_chkntfs_status_allows_mount 0
for status in 1 2 3 4 8 16 32 128 255 invalid ''; do
	if storage_chkntfs_status_allows_mount "$status"; then
		echo "unexpectedly allowed chkntfs status: $status" >&2
		exit 1
	fi
done


# A missing key keeps the historical empty/default value; a backend failure
# must remain nonzero so automount cannot accidentally start a repair tool.
# Isolate each invocation in a private directory. Fixed /tmp names collide
# when CI jobs or local test runs execute concurrently.
umask 077
test_tmp=$(mktemp -d "${TMPDIR:-/tmp}/storage-fsck-nvram-test.XXXXXX") || {
	echo "failed to create isolated storage checker test directory" >&2
	exit 1
}
NVRAM_TEST_MODE_FILE="$test_tmp/mode"
mkdir -p "$test_tmp/bin"
trap 'rm -rf "$test_tmp"' EXIT HUP INT TERM
export NVRAM_TEST_MODE_FILE
cat > "$test_tmp/bin/nvram" <<'MOCK'
#!/bin/sh
[ "$1" = "get_checked" ] && [ "$2" = "achk_enable" ] || exit 64
case "$(cat "$NVRAM_TEST_MODE_FILE")" in
	disabled) printf '0\n' ;;
	enabled) printf '1\n' ;;
	missing) exit 0 ;;
	failure) exit 37 ;;
	invalid-two) printf '2\n' ;;
	invalid-negative) printf '%s\n' '-1' ;;
	invalid-text) printf 'yes\n' ;;
	invalid-leading-zero) printf '01\n' ;;
	*) exit 65 ;;
esac
MOCK
chmod 755 "$test_tmp/bin/nvram"
PATH="$test_tmp/bin:$PATH"
export PATH
printf '%s\n' disabled > "$NVRAM_TEST_MODE_FILE"
[ "$(storage_fsck_read_achk_enable)" = "0" ] || {
	echo "explicitly disabled filesystem checker setting was lost" >&2
	exit 1
}
printf '%s\n' enabled > "$NVRAM_TEST_MODE_FILE"
[ "$(storage_fsck_read_achk_enable)" = "1" ] || {
	echo "enabled filesystem checker setting was lost" >&2
	exit 1
}
printf '%s\n' missing > "$NVRAM_TEST_MODE_FILE"
[ -z "$(storage_fsck_read_achk_enable)" ] || {
	echo "missing filesystem checker setting did not preserve the empty default" >&2
	exit 1
}
printf '%s\n' failure > "$NVRAM_TEST_MODE_FILE"
if storage_fsck_read_achk_enable; then
	echo "NVRAM backend failure was treated as a successful filesystem checker read" >&2
	exit 1
else
	achk_read_status=$?
fi
[ "$achk_read_status" -eq 37 ] || {
	echo "filesystem checker NVRAM failure status was not preserved: $achk_read_status" >&2
	exit 1
}
if storage_fsck_read_achk_enable unexpected; then
	echo "filesystem checker NVRAM helper accepted unexpected arguments" >&2
	exit 1
else
	achk_read_status=$?
fi
[ "$achk_read_status" -eq 2 ] || {
	echo "filesystem checker NVRAM helper returned wrong argument status: $achk_read_status" >&2
	exit 1
}
for invalid_mode in invalid-two invalid-negative invalid-text invalid-leading-zero; do
	printf '%s\n' "$invalid_mode" > "$NVRAM_TEST_MODE_FILE"
	if storage_fsck_read_achk_enable >/dev/null; then
		echo "invalid filesystem checker selector was accepted: $invalid_mode" >&2
		exit 1
	else
		achk_read_status=$?
	fi
	[ "$achk_read_status" -eq 22 ] || {
		echo "invalid filesystem checker selector returned wrong status for $invalid_mode: $achk_read_status" >&2
		exit 1
	}
done
echo "Filesystem checker NVRAM read distinguishes missing, backend and invalid values: PASS"

echo "FAT verification and NTFS fail-closed checker status policy: PASS"
