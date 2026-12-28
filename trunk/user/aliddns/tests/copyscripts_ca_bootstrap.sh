#!/bin/sh
set -eu

TEST_DIR="$(mktemp -d)"
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
SOURCE="$SCRIPT_DIR/../../scripts/files/usr/bin/copyscripts.sh"
FUNCTIONS="$TEST_DIR/functions.sh"
: > "$FUNCTIONS"
sed -n -e '/^ensure_trusted_child_directory() {/,/^}/p' \
	-e '/^cleanup_ca_trust_stage() {/,/^}/p' \
	-e '/^rollback_ca_trust_stage() {/,/^}/p' \
	-e '/^install_ca_trust_store() {/,/^}/p' "$SOURCE" > "$FUNCTIONS"
. "$FUNCTIONS"

COPYSCRIPTS_CERT_ARCHIVE="$TEST_DIR/certs.tgz"
COPYSCRIPTS_CERT_DIR="$TEST_DIR/ssl"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
MOCK_MKDIR_FAIL=0
MOCK_TAR_MODE=success
TAR_CALLS=0
MV_FAIL_DESTINATION=
MV_FAIL_ONCE=0
MV_FAIL_RESTORE_DESTINATION=
MV_FAIL_RESTORE_MATCH=0
MV_RESTORE_MATCH_COUNT=0
LOG="$TEST_DIR/log"

logger() {
	printf '%s\n' "$*" >> "$LOG"
}

mkdir() {
	if [ "$MOCK_MKDIR_FAIL" -ne 0 ]; then
		return 1
	fi
	command mkdir "$@"
}

mv() {
	if [ "$MV_FAIL_ONCE" -eq 1 ] && [ "$#" -eq 3 ] &&
	   [ "$3" = "$MV_FAIL_DESTINATION" ]; then
		MV_FAIL_ONCE=0
		return 1
	fi
	if [ "$#" -eq 3 ] &&
	   [ "$3" = "$MV_FAIL_RESTORE_DESTINATION" ]; then
		MV_RESTORE_MATCH_COUNT=$((MV_RESTORE_MATCH_COUNT + 1))
		if [ "$MV_FAIL_RESTORE_MATCH" -gt 0 ] &&
		   [ "$MV_RESTORE_MATCH_COUNT" -eq "$MV_FAIL_RESTORE_MATCH" ]; then
			MV_FAIL_RESTORE_MATCH=0
			return 1
		fi
	fi
	command mv "$@"
}

tar() {
	TAR_CALLS=$((TAR_CALLS + 1))
	copyscripts_tar_extract_dir=
	copyscripts_tar_previous_arg=
	for copyscripts_tar_arg do
		if [ "$copyscripts_tar_previous_arg" = "-C" ]; then
			copyscripts_tar_extract_dir=$copyscripts_tar_arg
		fi
		copyscripts_tar_previous_arg=$copyscripts_tar_arg
	done
	[ -n "$copyscripts_tar_extract_dir" ] || return 1
	case "$MOCK_TAR_MODE" in
		success)
			command mkdir -p "$copyscripts_tar_extract_dir/certs"
			printf '%s\n' "test CA bundle" > "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			return 0
			;;
		fail-after-extract)
			command mkdir -p "$copyscripts_tar_extract_dir/certs"
			printf '%s\n' "partial CA bundle" > "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			return 2
			;;
		transaction-output)
			command mkdir -p "$copyscripts_tar_extract_dir/certs"
			printf '%s' "new CA bundle" > "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			printf '%s' "new trust anchor" > "$copyscripts_tar_extract_dir/certs/new-anchor.pem"
			command ln -s new-anchor.pem "$copyscripts_tar_extract_dir/certs/00-new-hash"
			command ln -s new-anchor.pem "$copyscripts_tar_extract_dir/certs/a-old-hash"
			command ln -s new-anchor.pem "$copyscripts_tar_extract_dir/certs/zz-fail-hash"
			return 0
			;;
		missing-output)
			return 0
			;;
		empty-output)
			command mkdir -p "$copyscripts_tar_extract_dir/certs"
			: > "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			return 0
			;;
		directory-output)
			command mkdir -p "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			return 0
			;;
		symlink-output)
			command mkdir -p "$copyscripts_tar_extract_dir/certs"
			printf '%s\n' "test CA bundle" > "$copyscripts_tar_extract_dir/certs/target.crt"
			command ln -s target.crt "$copyscripts_tar_extract_dir/certs/ca-certificates.crt"
			return 0
			;;
		fail)
			return 2
			;;
		*)
			return 2
			;;
	esac
}

fail() {
	echo "CA trust-store bootstrap regression: FAIL: $1" >&2
	exit 1
}

reset_case() {
	rm -rf "$COPYSCRIPTS_CERT_DIR"
	: > "$LOG"
	TAR_CALLS=0
	MOCK_MKDIR_FAIL=0
	MOCK_TAR_MODE=success
	MV_FAIL_DESTINATION=
	MV_FAIL_ONCE=0
	MV_FAIL_RESTORE_DESTINATION=
	MV_FAIL_RESTORE_MATCH=0
	MV_RESTORE_MATCH_COUNT=0
}

# A successful extraction is accepted only after the expected bundle is readable.
reset_case
install_ca_trust_store || fail "valid CA extraction was rejected"
[ -f "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] &&
	[ -s "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] &&
	[ -r "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "successful extraction did not leave a readable, non-empty regular bundle"

# A pre-existing safe regular bundle is replaceable on a later boot.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf 'old CA bundle\n' > "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
install_ca_trust_store || fail "existing safe CA bundle was rejected"
[ "$(cat "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt")" = "test CA bundle" ] ||
	fail "existing safe CA bundle was not refreshed"

# A pre-existing symlink at the CA leaf must be rejected before tar can write.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf 'outside sentinel\n' > "$TEST_DIR/external-ca-leaf"
command ln -s "$TEST_DIR/external-ca-leaf" "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
if install_ca_trust_store; then fail "pre-existing symlink CA bundle was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran with a pre-existing symlink CA bundle"
[ "$(cat "$TEST_DIR/external-ca-leaf")" = "outside sentinel" ] ||
	fail "pre-existing CA symlink changed its outside target"

# A hard-linked CA leaf must be rejected before archive extraction can
# truncate another name for the same inode.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf 'outside hard-link sentinel\n' > "$TEST_DIR/external-ca-hardlink"
command ln "$TEST_DIR/external-ca-hardlink" "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
if install_ca_trust_store; then fail "hard-linked CA bundle was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran with a hard-linked CA bundle"
[ "$(cat "$TEST_DIR/external-ca-hardlink")" = "outside hard-link sentinel" ] ||
	fail "pre-existing CA hard link changed its outside target"

# An existing bundle that can be modified by another account is not trusted.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf 'writable CA bundle\n' > "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
chmod 666 "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
if install_ca_trust_store; then fail "group/world-writable CA bundle was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran with a writable CA bundle"

# A pre-existing symlink at the CA root must not redirect privileged extraction.
reset_case
command mkdir -p "$TEST_DIR/external-ca-root"
command ln -s "$TEST_DIR/external-ca-root" "$COPYSCRIPTS_CERT_DIR"
if install_ca_trust_store; then fail "symlinked CA root was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran through a symlinked CA root"
[ ! -e "$TEST_DIR/external-ca-root/certs/ca-certificates.crt" ] ||
	fail "CA extraction wrote through a symlinked root"
rm -f "$COPYSCRIPTS_CERT_DIR"

# A symlinked certs child must also be rejected before the archive is unpacked.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR" "$TEST_DIR/external-certs"
command ln -s "$TEST_DIR/external-certs" "$COPYSCRIPTS_CERT_DIR/certs"
if install_ca_trust_store; then fail "symlinked CA certs directory was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran through a symlinked certs directory"
[ ! -e "$TEST_DIR/external-certs/ca-certificates.crt" ] ||
	fail "CA extraction wrote through a symlinked certs directory"

# A directory-creation failure must stop before invoking tar.
reset_case
MOCK_MKDIR_FAIL=1
if install_ca_trust_store; then fail "directory-creation failure was accepted"; fi
[ "$TAR_CALLS" -eq 0 ] || fail "tar ran after CA directory creation failed"

# A failed tar must remain a failure even when it left a partial readable file.
reset_case
MOCK_TAR_MODE=fail-after-extract
if install_ca_trust_store; then fail "failed tar with partial output was accepted"; fi
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "failed tar published a partial bundle into the live trust store"
[ "$(find "$COPYSCRIPTS_CERT_DIR" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ] ||
	fail "failed tar left its private stage directory behind"

# A zero tar status without the expected bundle must not be treated as success.
reset_case
MOCK_TAR_MODE=missing-output
if install_ca_trust_store; then fail "missing postcondition was accepted"; fi
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "missing-output fixture published a live bundle"
[ "$(find "$COPYSCRIPTS_CERT_DIR" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ] ||
	fail "missing-output fixture left its private stage directory behind"

# A readable empty file is not a usable trust store.
reset_case
MOCK_TAR_MODE=empty-output
if install_ca_trust_store; then fail "empty CA bundle was accepted"; fi
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "empty staged bundle was published to the live trust store"
[ "$(find "$COPYSCRIPTS_CERT_DIR" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ] ||
	fail "empty-output fixture left its private stage directory behind"

# A readable directory at the bundle path is not a CA bundle.
reset_case
MOCK_TAR_MODE=directory-output
if install_ca_trust_store; then fail "directory CA bundle was accepted"; fi
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "directory at staged bundle path was published into the live trust store"

# -f and -r follow symlinks, so a non-empty target must not make a link valid.
reset_case
MOCK_TAR_MODE=symlink-output
if install_ca_trust_store; then fail "symlink CA bundle was accepted"; fi
[ ! -L "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] &&
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "symlink at staged bundle path was published into the live trust store"

# A late hash-link rename failure must roll back every earlier file and link.
# Existing CA leaves are restored; new files and links from the rejected archive
# are removed, so the live CApath cannot be left as a mixed partial generation.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf '%s' "old CA bundle" > "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
printf '%s' "old trust anchor" > "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem"
command ln -s old-anchor.pem "$COPYSCRIPTS_CERT_DIR/certs/a-old-hash"
command ln -s old-anchor.pem "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash"
MOCK_TAR_MODE=transaction-output
MV_FAIL_DESTINATION="$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash"
MV_FAIL_ONCE=1
if install_ca_trust_store; then fail "partial CA publication failure was accepted"; fi
[ "$MV_FAIL_ONCE" -eq 0 ] || fail "failure injection did not reach late hash-link publication"
[ "$(cat "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt")" = "old CA bundle" ] ||
	fail "failed CA publication did not restore the previous CA bundle"
[ "$(cat "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem")" = "old trust anchor" ] ||
	fail "failed CA publication changed an unrelated existing trust anchor"
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/new-anchor.pem" ] ||
	fail "failed CA publication left a newly-added certificate file"
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/00-new-hash" ] &&
[ ! -L "$COPYSCRIPTS_CERT_DIR/certs/00-new-hash" ] ||
	fail "failed CA publication left an earlier newly-added hash link"
[ -L "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" ] &&
[ "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" -ef "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem" ] ||
	fail "failed CA publication did not restore the replaced hash link"
[ "$(find "$COPYSCRIPTS_CERT_DIR" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ] ||
	fail "successful CA publication rollback left its private stage directory behind"

# If rollback itself cannot restore an original leaf, preserve the private
# backup instead of deleting the only recoverable copy during stage cleanup.
reset_case
command mkdir -p "$COPYSCRIPTS_CERT_DIR/certs"
printf '%s' "old CA bundle" > "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
printf '%s' "old trust anchor" > "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem"
command ln -s old-anchor.pem "$COPYSCRIPTS_CERT_DIR/certs/a-old-hash"
command ln -s old-anchor.pem "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash"
MOCK_TAR_MODE=transaction-output
MV_FAIL_DESTINATION="$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash"
MV_FAIL_ONCE=1
MV_FAIL_RESTORE_DESTINATION="$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt"
MV_FAIL_RESTORE_MATCH=2
if install_ca_trust_store; then fail "incomplete CA rollback was reported as success"; fi
[ "$MV_FAIL_ONCE" -eq 0 ] || fail "publication failure injection did not reach the late hash-link"
[ "$MV_FAIL_RESTORE_MATCH" -eq 0 ] || fail "rollback restore failure injection was not exercised"
[ -d "$copyscripts_ca_stage_dir" ] ||
	fail "incomplete rollback deleted the recovery stage directory"
[ -f "$copyscripts_ca_stage_dir/backup/ca-certificates.crt" ] &&
[ "$(cat "$copyscripts_ca_stage_dir/backup/ca-certificates.crt")" = "old CA bundle" ] ||
	fail "incomplete rollback deleted the only recoverable copy of the old CA bundle"
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt" ] ||
	fail "failed restore left an unverified replacement bundle live"
[ -L "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" ] &&
[ "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" -ef "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem" ] ||
	fail "rollback did not continue restoring independent old CA links"
grep -q "CA 发布回滚不完整" "$LOG" ||
	fail "incomplete rollback did not emit a recovery warning"

# Retrying the same rollback after its transient restore error must be safe.
# In particular, a-old-hash was successfully restored on the first pass; its
# consumed staged replacement must not make the retry delete the old link.
MV_FAIL_RESTORE_MATCH=0
if ! rollback_ca_trust_stage "$copyscripts_ca_stage_certs" \
	"$COPYSCRIPTS_CERT_DIR/certs" "$copyscripts_ca_stage_dir/backup" \
	"$copyscripts_ca_stage_dir/journal" "$copyscripts_ca_stage_dir/restored"; then
	fail "retrying CA rollback after a transient restore failure did not recover"
fi
[ -L "$COPYSCRIPTS_CERT_DIR/certs/a-old-hash" ] &&
[ "$COPYSCRIPTS_CERT_DIR/certs/a-old-hash" -ef "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem" ] ||
	fail "retry rollback deleted an old hash link restored by the first pass"
[ "$(cat "$COPYSCRIPTS_CERT_DIR/certs/ca-certificates.crt")" = "old CA bundle" ] ||
	fail "retry rollback did not restore the original CA bundle"
[ -L "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" ] &&
[ "$COPYSCRIPTS_CERT_DIR/certs/zz-fail-hash" -ef "$COPYSCRIPTS_CERT_DIR/certs/old-anchor.pem" ] ||
	fail "retry rollback did not restore the late hash link"
[ ! -e "$COPYSCRIPTS_CERT_DIR/certs/new-anchor.pem" ] ||
	fail "retry rollback left a newly-added trust anchor"
if ! cleanup_ca_trust_stage "$copyscripts_ca_stage_dir"; then
	fail "completed retry rollback could not remove its private stage"
fi

echo "CA trust-store bootstrap success regression: PASS"
echo "CA trust-store bootstrap failure propagation regression: PASS"
