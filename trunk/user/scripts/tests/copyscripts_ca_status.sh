#!/bin/sh
set -eu

copyscripts=${1:-trunk/user/scripts/files/usr/bin/copyscripts.sh}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' 0 HUP INT TERM

sed -n -e '/^ensure_trusted_child_directory() {$/,/^}$/p' \
	-e '/^cleanup_ca_trust_stage() {$/,/^}$/p' \
	-e '/^install_ca_trust_store() {$/,/^}$/p' "$copyscripts" > "$tmp/ca-function.sh"
[ -s "$tmp/ca-function.sh" ] || {
	echo "could not extract install_ca_trust_store" >&2
	exit 1
}
logger()
{
	:
}
COPYSCRIPTS_TEST_READLINK_CALLS=0
readlink()
{
	COPYSCRIPTS_TEST_READLINK_CALLS=$((COPYSCRIPTS_TEST_READLINK_CALLS + 1))
	return 127
}
. "$tmp/ca-function.sh"

mkdir -p "$tmp/valid-root/certs"
printf 'test CA bundle\n' > "$tmp/valid-root/certs/ca-certificates.crt"
tar -czf "$tmp/valid.tgz" -C "$tmp/valid-root" certs
COPYSCRIPTS_CERT_ARCHIVE="$tmp/valid.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/valid-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
install_ca_trust_store
[ -f "$tmp/valid-dest/certs/ca-certificates.crt" ]
[ -s "$tmp/valid-dest/certs/ca-certificates.crt" ]
[ -r "$tmp/valid-dest/certs/ca-certificates.crt" ]
valid_certs_mode=$(stat -c %a "$tmp/valid-dest/certs")

# PID 1 runs with umask 0000; newly-created trust-store directories must
# retain owner-only write access and remain non-writable by group/others.
COPYSCRIPTS_CERT_DIR="$tmp/zero-umask-dest"
export COPYSCRIPTS_CERT_DIR
( umask 0000; install_ca_trust_store )
[ "$(stat -c %a "$tmp/zero-umask-dest")" = "755" ]
[ "$(stat -c %a "$tmp/zero-umask-dest/certs")" = "755" ]
COPYSCRIPTS_CERT_DIR="$tmp/valid-dest"
export COPYSCRIPTS_CERT_DIR

# Permissive archive directory metadata stays private; only the validated
# bundle leaf is published, leaving the live trust-store directory unchanged.
mkdir -p "$tmp/permissive-root/certs"
chmod 777 "$tmp/permissive-root/certs"
printf '%s' 'replacement CA bundle' > "$tmp/permissive-root/certs/ca-certificates.crt"
printf '%s' 'hashed CA certificate' > "$tmp/permissive-root/certs/hash-target.pem"
ln -s hash-target.pem "$tmp/permissive-root/certs/12345678.0"
tar -czf "$tmp/permissive.tgz" -C "$tmp/permissive-root" certs
COPYSCRIPTS_CERT_ARCHIVE="$tmp/permissive.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/valid-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
install_ca_trust_store
[ "$(cat "$tmp/valid-dest/certs/ca-certificates.crt")" = "replacement CA bundle" ]
[ -f "$tmp/valid-dest/certs/hash-target.pem" ]
[ -L "$tmp/valid-dest/certs/12345678.0" ]
[ "$tmp/valid-dest/certs/12345678.0" -ef "$tmp/valid-dest/certs/hash-target.pem" ]
[ "$(stat -c %a "$tmp/valid-dest/certs")" = "$valid_certs_mode" ]
[ "$(find "$tmp/valid-dest" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ]

# A symlinked CA root or certs parent must be rejected before tar extracts.
mkdir -p "$tmp/external-ca-root" "$tmp/external-certs"
ln -s "$tmp/external-ca-root" "$tmp/ssl-root-link"
COPYSCRIPTS_CERT_DIR="$tmp/ssl-root-link"
export COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "symlinked CA root directory was accepted" >&2
	exit 1
fi
[ ! -e "$tmp/external-ca-root/certs/ca-certificates.crt" ]
COPYSCRIPTS_CERT_DIR="$tmp/ssl-certs-link"
export COPYSCRIPTS_CERT_DIR
mkdir -p "$COPYSCRIPTS_CERT_DIR"
ln -s "$tmp/external-certs" "$COPYSCRIPTS_CERT_DIR/certs"
if install_ca_trust_store; then
	echo "symlinked CA certs directory was accepted" >&2
	exit 1
fi
[ ! -e "$tmp/external-certs/ca-certificates.crt" ]

printf 'not a gzip archive\n' > "$tmp/invalid.tgz"
COPYSCRIPTS_CERT_ARCHIVE="$tmp/invalid.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/invalid-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "invalid CA archive was accepted" >&2
	exit 1
fi

mkdir -p "$tmp/missing-root"
printf 'unrelated file\n' > "$tmp/missing-root/not-a-ca-bundle"
tar -czf "$tmp/missing.tgz" -C "$tmp/missing-root" not-a-ca-bundle
COPYSCRIPTS_CERT_ARCHIVE="$tmp/missing.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/missing-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "archive without the CA bundle was accepted" >&2
	exit 1
fi

# An archive may exit successfully while containing an empty CA bundle.
mkdir -p "$tmp/empty-root/certs"
: > "$tmp/empty-root/certs/ca-certificates.crt"
tar -czf "$tmp/empty.tgz" -C "$tmp/empty-root" certs
COPYSCRIPTS_CERT_ARCHIVE="$tmp/empty.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/empty-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "empty CA bundle was accepted" >&2
	exit 1
fi

# A directory can be readable too, but it is not a certificate bundle.
mkdir -p "$tmp/directory-root/certs/ca-certificates.crt"
tar -czf "$tmp/directory.tgz" -C "$tmp/directory-root" certs
COPYSCRIPTS_CERT_ARCHIVE="$tmp/directory.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/directory-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "directory at CA bundle path was accepted" >&2
	exit 1
fi

mkdir -p "$tmp/symlink-root/certs"
printf 'symlink target CA bundle\n' > "$tmp/symlink-root/certs/target.crt"
ln -s target.crt "$tmp/symlink-root/certs/ca-certificates.crt"
tar -czf "$tmp/symlink.tgz" -C "$tmp/symlink-root" certs
COPYSCRIPTS_CERT_ARCHIVE="$tmp/symlink.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/symlink-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "symlink at CA bundle path was accepted" >&2
	exit 1
fi
[ ! -e "$tmp/symlink-dest/certs/ca-certificates.crt" ] &&
[ ! -L "$tmp/symlink-dest/certs/ca-certificates.crt" ] || {
	echo "rejected symlink archive changed the live CA destination" >&2
	exit 1
}
[ "$(find "$tmp/symlink-dest" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ] || {
	echo "rejected symlink archive left a private stage directory" >&2
	exit 1
}

# Reject hash links that could escape the staged certs directory.
mkdir -p "$tmp/unsafe-link-root/certs"
printf '%s' 'unsafe target' > "$tmp/unsafe-link-root/certs/target.pem"
ln -s ../../outside.pem "$tmp/unsafe-link-root/certs/abcdef.0"
tar -czf "$tmp/unsafe-link.tgz" -C "$tmp/unsafe-link-root" certs
known_good_bundle=$(cat "$tmp/valid-dest/certs/ca-certificates.crt")
COPYSCRIPTS_CERT_ARCHIVE="$tmp/unsafe-link.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/valid-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "CA hash link escaping the staged directory was accepted" >&2
	exit 1
fi
[ "$(cat "$tmp/valid-dest/certs/ca-certificates.crt")" = "$known_good_bundle" ]
[ ! -e "$tmp/valid-dest/certs/abcdef.0" ] && [ ! -L "$tmp/valid-dest/certs/abcdef.0" ]
[ "$(find "$tmp/valid-dest" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ]

# Reject writable content before replacing a known-good live bundle.
mkdir -p "$tmp/writable-root/certs"
printf '%s' 'unsafe writable bundle' > "$tmp/writable-root/certs/ca-certificates.crt"
chmod 666 "$tmp/writable-root/certs/ca-certificates.crt"
tar -czf "$tmp/writable.tgz" -C "$tmp/writable-root" certs
known_good_bundle=$(cat "$tmp/valid-dest/certs/ca-certificates.crt")
COPYSCRIPTS_CERT_ARCHIVE="$tmp/writable.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/valid-dest"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "group/world-writable CA bundle was accepted" >&2
	exit 1
fi
[ "$(cat "$tmp/valid-dest/certs/ca-certificates.crt")" = "$known_good_bundle" ]
[ "$(find "$tmp/valid-dest" -maxdepth 1 -type d -name '.ca-trust-stage.*' | wc -l)" -eq 0 ]

mkdir -p "$tmp/not-a-directory"
: > "$tmp/not-a-directory/file"
COPYSCRIPTS_CERT_ARCHIVE="$tmp/valid.tgz"
COPYSCRIPTS_CERT_DIR="$tmp/not-a-directory/file/subdir"
export COPYSCRIPTS_CERT_ARCHIVE COPYSCRIPTS_CERT_DIR
if install_ca_trust_store; then
	echo "uncreatable CA directory was accepted" >&2
	exit 1
fi

grep -Fq 'copyscripts_ca_status=0' "$copyscripts"
grep -Fq 'if ! install_ca_trust_store; then' "$copyscripts"
grep -Fq 'cleanup_ca_trust_stage "$copyscripts_ca_stage_dir"' "$copyscripts"
grep -Fq 'tar -xzpf "$copyscripts_cert_archive" -C "$copyscripts_ca_stage_contents"' "$copyscripts"
grep -Fq 'mv -fT "$copyscripts_ca_entry" "$copyscripts_ca_destination"' "$copyscripts"
grep -Fq 'copyscripts_ca_link_target_found=0' "$copyscripts"
grep -Fq '"$copyscripts_ca_entry" -ef "$copyscripts_ca_candidate"' "$copyscripts"
[ "$COPYSCRIPTS_TEST_READLINK_CALLS" -eq 0 ] || {
	echo "CA trust-store installer invoked unavailable BusyBox readlink" >&2
	exit 1
}
grep -Fq 'mv -fT "$copyscripts_ca_entry" "$copyscripts_ca_destination"' "$copyscripts"
grep -Fq 'copyscripts_ca_status=1' "$copyscripts"
grep -Fq 'copyscripts_seed_status=0' "$copyscripts"
grep -Fq 'if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then' "$copyscripts"
echo "copyscripts CA trust-store result propagation: PASS"

# Exercise the production default-file helper against ordinary files and
# hostile leaf/parent symlinks without touching /etc/storage.
sed -e "s|/etc/storage|$tmp/storage|g" -n \
	-e '/^ensure_trusted_child_directory() {$/,/^}$/p' \
	-e '/^ensure_storage_subdir() {$/,/^}$/p' \
	-e '/^cleanup_seed_storage_stage() {$/,/^}$/p' \
	-e '/^seed_storage_file() {$/,/^}$/p' "$copyscripts" > "$tmp/seed-function.sh"
[ -s "$tmp/seed-function.sh" ] || {
	echo "could not extract seed_storage_file" >&2
	exit 1
}
mkdir -p "$tmp/storage/nested" "$tmp/external"
printf 'factory default\n' > "$tmp/source.sh"
copyscripts_seed_status=0
logger() { :; }
. "$tmp/seed-function.sh"

# Match the firmware image: mktemp is not configured in BusyBox.
mktemp() {
	echo "unexpected mktemp use in copyscripts test" >&2
	return 127
}
COPYSCRIPTS_TEST_STAGE_ATTEMPTS="$tmp/stage-attempts"
COPYSCRIPTS_TEST_STAGE_MODES="$tmp/stage-modes"
COPYSCRIPTS_TEST_FAIL_STAGE=0
: > "$COPYSCRIPTS_TEST_STAGE_ATTEMPTS"
: > "$COPYSCRIPTS_TEST_STAGE_MODES"
mkdir() {
	for copyscripts_test_arg do
		case "$copyscripts_test_arg" in
			*.stage.*)
				printf '%s\n' "$copyscripts_test_arg" >> "$COPYSCRIPTS_TEST_STAGE_ATTEMPTS" || return 1
				if [ "$COPYSCRIPTS_TEST_FAIL_STAGE" -ne 0 ]; then
					return 1
				fi
				;;
		esac
	done
	command mkdir "$@" || return $?
	for copyscripts_test_arg do
		case "$copyscripts_test_arg" in
			*.stage.*)
				stat -c %a "$copyscripts_test_arg" >> "$COPYSCRIPTS_TEST_STAGE_MODES" || return 1
				;;
		esac
	done
	return 0
}

# Direct-child creation succeeds; symlinked roots, children and nested paths fail closed.
copyscripts_seed_status=0
ensure_storage_subdir "$tmp/storage/dnsmasq.oversea"
[ "$copyscripts_seed_status" -eq 0 ]
[ -d "$tmp/storage/dnsmasq.oversea" ]

# The apparent parent /etc/storage is not enough: the direct child name
# must not normalize to the storage root or its parent.
copyscripts_seed_status=0
if ensure_storage_subdir "$tmp/storage/.."; then
	echo "parent traversal was accepted as a storage child" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ -d "$tmp" ]

copyscripts_seed_status=0
if ensure_storage_subdir "$tmp/storage/."; then
	echo "the storage root itself was accepted as a child" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ -d "$tmp/storage" ]

mv "$tmp/storage" "$tmp/storage-real"
ln -s "$tmp/external" "$tmp/storage"
copyscripts_seed_status=0
if ensure_storage_subdir "$tmp/storage/gfwlist"; then
	echo "symlinked storage root was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/external/gfwlist" ]
rm "$tmp/storage"
mv "$tmp/storage-real" "$tmp/storage"

ln -s "$tmp/external" "$tmp/storage/dnsmasq-linked"
copyscripts_seed_status=0
if ensure_storage_subdir "$tmp/storage/dnsmasq-linked"; then
	echo "symlinked storage child was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/external/oversea_list.conf" ]
rm "$tmp/storage/dnsmasq-linked"

copyscripts_seed_status=0
if ensure_storage_subdir "$tmp/storage/nested/child"; then
	echo "nested storage path was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]

copyscripts_seed_status=0
ensure_storage_subdir "$tmp/storage/gfwlist"
[ "$copyscripts_seed_status" -eq 0 ]
[ -d "$tmp/storage/gfwlist" ]

seed_storage_file "$tmp/source.sh" "$tmp/storage/default.sh" 755
[ "$copyscripts_seed_status" -eq 0 ]
[ "$(cat "$tmp/storage/default.sh")" = "factory default" ]
[ "$(stat -c %a "$tmp/storage/default.sh")" = 755 ]
[ "$(find "$tmp/storage" -type d -name 'default.sh.stage.*' | wc -l)" -eq 0 ]
grep -Fqx 700 "$COPYSCRIPTS_TEST_STAGE_MODES" || {
	echo "default-file staging directories are not mode 0700" >&2
	exit 1
}

# Exhausting the private-directory allocator must fail closed after 16 tries.
: > "$COPYSCRIPTS_TEST_STAGE_ATTEMPTS"
COPYSCRIPTS_TEST_FAIL_STAGE=1
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/exhausted.sh" 755; then
	echo "stage-directory allocation exhaustion was accepted" >&2
	exit 1
fi
COPYSCRIPTS_TEST_FAIL_STAGE=0
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(wc -l < "$COPYSCRIPTS_TEST_STAGE_ATTEMPTS")" -eq 16 ]
[ ! -e "$tmp/storage/exhausted.sh" ]

# A copy failure after staging must remove both the private file and directory.
copyscripts_seed_status=0
if seed_storage_file "$tmp/missing-source.sh" "$tmp/storage/missing-source.sh" 755; then
	echo "missing factory source was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(find "$tmp/storage" -type d -name 'missing-source.sh.stage.*' | wc -l)" -eq 0 ]

# Existing operator-managed regular files are preserved.
printf 'operator config\n' > "$tmp/storage/existing.sh"
chmod 600 "$tmp/storage/existing.sh"
seed_storage_file "$tmp/source.sh" "$tmp/storage/existing.sh" 755
[ "$(cat "$tmp/storage/existing.sh")" = "operator config" ]
[ "$(stat -c %a "$tmp/storage/existing.sh")" = 600 ]

# A 0700 leaf is not private if either directory component can be renamed
# by another user. Reject writable /etc or /etc/storage equivalents first.
chmod 0777 "$tmp/storage"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-writable-root.sh" 700 1; then
	echo "group/world-writable FRP storage root was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/storage/frp-writable-root.sh" ]
chmod 0755 "$tmp/storage"

chmod 0777 "$tmp"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-writable-parent.sh" 700 1; then
	echo "group/world-writable FRP storage parent was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/storage/frp-writable-parent.sh" ]
chmod 0700 "$tmp"
echo "copyscripts sensitive storage parent and root trust enforcement: PASS"

# FRP credentials must use exclusive publication and stay private even when
# an operator-managed regular file already exists.
copyscripts_seed_status=0
seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-new.sh" 700 1
[ "$copyscripts_seed_status" -eq 0 ]
[ "$(cat "$tmp/storage/frp-new.sh")" = "factory default" ]
[ "$(stat -c %a "$tmp/storage/frp-new.sh")" = 700 ]
[ "$(find "$tmp/storage" -type d -name 'frp-new.sh.stage.*' | wc -l)" -eq 0 ]

printf 'operator FRP credentials\n' > "$tmp/storage/frp-existing.sh"
chmod 644 "$tmp/storage/frp-existing.sh"
seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-existing.sh" 700 1
[ "$(cat "$tmp/storage/frp-existing.sh")" = "operator FRP credentials" ]
[ "$(stat -c %a "$tmp/storage/frp-existing.sh")" = 700 ]

# A hard-linked operator credential path must not chmod its outside inode.
printf 'outside FRP sentinel\n' > "$tmp/external/frp-hardlink-target"
chmod 644 "$tmp/external/frp-hardlink-target"
ln "$tmp/external/frp-hardlink-target" "$tmp/storage/frp-hardlink.sh"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-hardlink.sh" 700 1; then
	echo "hard-linked FRP credentials were accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(cat "$tmp/external/frp-hardlink-target")" = "outside FRP sentinel" ]
[ "$(stat -c %a "$tmp/external/frp-hardlink-target")" = 644 ]
[ "$(stat -c %h "$tmp/external/frp-hardlink-target")" = 2 ]
echo "copyscripts sensitive existing-file hard-link rejection: PASS"

# Simulate a concurrent publisher winning after our initial ENOENT check but
# before ln(2). A safe standalone regular file may win; a hard link may not.
COPYSCRIPTS_TEST_RACE_TARGET=
COPYSCRIPTS_TEST_RACE_KIND=
COPYSCRIPTS_TEST_RACE_SOURCE=
ln() {
	if [ "$#" -eq 2 ] && [ "$2" = "$COPYSCRIPTS_TEST_RACE_TARGET" ]; then
		case "$COPYSCRIPTS_TEST_RACE_KIND" in
			regular)
				printf 'concurrent FRP credentials\n' > "$2" || return 1
				chmod 644 "$2" || return 1
				;;
			hardlink)
				command ln "$COPYSCRIPTS_TEST_RACE_SOURCE" "$2" || return 1
				;;
			*)
				return 1
				;;
		esac
		return 1
	fi
	command ln "$@"
}

COPYSCRIPTS_TEST_RACE_TARGET="$tmp/storage/frp-race-regular.sh"
COPYSCRIPTS_TEST_RACE_KIND=regular
copyscripts_seed_status=0
seed_storage_file "$tmp/source.sh" "$COPYSCRIPTS_TEST_RACE_TARGET" 700 1
[ "$copyscripts_seed_status" -eq 0 ]
[ "$(cat "$COPYSCRIPTS_TEST_RACE_TARGET")" = "concurrent FRP credentials" ]
[ "$(stat -c %a "$COPYSCRIPTS_TEST_RACE_TARGET")" = 700 ]
[ "$(stat -c %h "$COPYSCRIPTS_TEST_RACE_TARGET")" = 1 ]
[ "$(find "$tmp/storage" -type d -name 'frp-race-regular.sh.stage.*' | wc -l)" -eq 0 ]

printf 'outside FRP race sentinel\n' > "$tmp/external/frp-race-hardlink-target"
chmod 644 "$tmp/external/frp-race-hardlink-target"
COPYSCRIPTS_TEST_RACE_TARGET="$tmp/storage/frp-race-hardlink.sh"
COPYSCRIPTS_TEST_RACE_KIND=hardlink
COPYSCRIPTS_TEST_RACE_SOURCE="$tmp/external/frp-race-hardlink-target"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$COPYSCRIPTS_TEST_RACE_TARGET" 700 1; then
	echo "concurrently published hard-linked FRP credentials were accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(cat "$tmp/external/frp-race-hardlink-target")" = "outside FRP race sentinel" ]
[ "$(stat -c %a "$tmp/external/frp-race-hardlink-target")" = 644 ]
[ "$(stat -c %h "$tmp/external/frp-race-hardlink-target")" = 2 ]
[ "$(find "$tmp/storage" -type d -name 'frp-race-hardlink.sh.stage.*' | wc -l)" -eq 0 ]
echo "copyscripts concurrent sensitive publication hard-link rejection: PASS"
unset -f ln

# A failed private-mode repair must block boot preparation.
printf 'operator FRP credentials\n' > "$tmp/storage/frp-mode-failure.sh"
chmod 644 "$tmp/storage/frp-mode-failure.sh"
copyscripts_seed_status=0
chmod() { return 1; }
if seed_storage_file "$tmp/source.sh" "$tmp/storage/frp-mode-failure.sh" 700 1; then
	echo "FRP mode-repair failure was accepted" >&2
	exit 1
fi
unset -f chmod
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(stat -c %a "$tmp/storage/frp-mode-failure.sh")" = 644 ]

# The packaged DDNS default uses the same atomic, no-follow publisher.
# An operator-managed regular file remains untouched; a symlink is refused.
copyscripts_seed_status=0
seed_storage_file "$tmp/source.sh" "$tmp/storage/ddns_script.sh" 755
[ "$copyscripts_seed_status" -eq 0 ]
[ "$(cat "$tmp/storage/ddns_script.sh")" = "factory default" ]
printf '%s\n' 'operator DDNS script' > "$tmp/storage/ddns-existing.sh"
chmod 600 "$tmp/storage/ddns-existing.sh"
seed_storage_file "$tmp/source.sh" "$tmp/storage/ddns-existing.sh" 755
[ "$(cat "$tmp/storage/ddns-existing.sh")" = "operator DDNS script" ]
[ "$(stat -c %a "$tmp/storage/ddns-existing.sh")" = 600 ]
printf 'outside sentinel\n' > "$tmp/external/sentinel"
ln -s "$tmp/external/sentinel" "$tmp/storage/ddns-linked.sh"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/ddns-linked.sh" 755; then
	echo "DDNS symlink destination was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(cat "$tmp/external/sentinel")" = "outside sentinel" ]
[ -L "$tmp/storage/ddns-linked.sh" ]

# A symlink to an existing sensitive file and a dangling symlink are both
# refused without following either destination.
printf 'outside sentinel\n' > "$tmp/external/sentinel"
ln -s "$tmp/external/sentinel" "$tmp/storage/linked.sh"
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/linked.sh" 755; then
	echo "symlink destination was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ "$(cat "$tmp/external/sentinel")" = "outside sentinel" ]
[ -L "$tmp/storage/linked.sh" ]
ln -s "$tmp/external/absent" "$tmp/storage/dangling.sh"
if seed_storage_file "$tmp/source.sh" "$tmp/storage/dangling.sh" 755; then
	echo "dangling symlink destination was accepted" >&2
	exit 1
fi
[ ! -e "$tmp/external/absent" ]
[ -L "$tmp/storage/dangling.sh" ]

# A symlinked parent must not redirect a nested default-file write.
ln -s "$tmp/external" "$tmp/storage/parent-link"
if seed_storage_file "$tmp/source.sh" "$tmp/storage/parent-link/escaped.sh" 755; then
	echo "symlink parent directory was accepted" >&2
	exit 1
fi
[ ! -e "$tmp/external/escaped.sh" ]

# Non-regular destinations and paths outside the storage root fail closed.
mkdir "$tmp/storage/not-a-file"
if seed_storage_file "$tmp/source.sh" "$tmp/storage/not-a-file" 755; then
	echo "directory destination was accepted" >&2
	exit 1
fi
if seed_storage_file "$tmp/source.sh" "$tmp/outside.sh" 755; then
	echo "destination outside storage root was accepted" >&2
	exit 1
fi

# Reject traversal even when the textual path begins with the storage root.
# The first path resolves into a sibling directory; the second normalizes
# back to the storage root but still uses an ambiguous parent path.
copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/../external/escaped.sh" 755; then
	echo "parent traversal escaped the storage root" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/external/escaped.sh" ]

copyscripts_seed_status=0
if seed_storage_file "$tmp/source.sh" "$tmp/storage/gfwlist/../escaped-in-root.sh" 755; then
	echo "dot-segment parent path was accepted" >&2
	exit 1
fi
[ "$copyscripts_seed_status" -eq 1 ]
[ ! -e "$tmp/storage/escaped-in-root.sh" ]

grep -Fq 'seed_storage_file "/etc_ro/koolproxy_rules_script.sh" "/etc/storage/koolproxy_rules_script.sh" 755' "$copyscripts"
grep -Fq 'ensure_storage_subdir "/etc/storage/dnsmasq.oversea"' "$copyscripts"
grep -Fq 'ensure_storage_subdir "/etc/storage/gfwlist"' "$copyscripts"
if grep -Fq 'mkdir -p /etc/storage/dnsmasq.oversea' "$copyscripts" ||
   grep -Fq 'mkdir -p /etc/storage/gfwlist' "$copyscripts"; then
	echo "storage subdirectories bypass the trusted directory helper" >&2
	exit 1
fi
grep -Fq 'seed_storage_file "/etc_ro/oversea_list.conf" "/etc/storage/dnsmasq.oversea/oversea_list.conf" 755' "$copyscripts"
grep -Fq 'seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1' "$copyscripts"
grep -Fq 'seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755' "$copyscripts"
if grep -Fq 'cp -f /etc_ro/ddns_script.sh "$ddns_script_path"' "$copyscripts"; then
	echo "DDNS default bypasses the exclusive storage publication helper" >&2
	exit 1
fi
if grep -Fq 'cp -f /etc_ro/frp_script.sh "$frp_script_path"' "$copyscripts"; then
	echo "FRP defaults bypass the exclusive storage publication helper" >&2
	exit 1
fi
echo "copyscripts default-file and private FRP publication: PASS"
if grep -Fq 'mktemp' "$copyscripts"; then
	echo "copyscripts still depends on disabled BusyBox mktemp" >&2
	exit 1
fi
echo "copyscripts default-file staging with BusyBox mkdir (mktemp disabled): PASS"

# Exercise the exact final status gate. A failed CA extraction or a failed
# default-file publication must both be visible to PID 1; clean setup succeeds.
sed -n '/copyscripts_ca_status.*copyscripts_seed_status/,/^exit 0$/p' \
	"$copyscripts" > "$tmp/status-gate.sh"
[ -s "$tmp/status-gate.sh" ] || {
	echo "could not extract copyscripts result gate" >&2
	exit 1
}
expect_status_gate()
{
	expected=$1
	ca_status=$2
	seed_status=$3
	if ( copyscripts_ca_status=$ca_status; copyscripts_seed_status=$seed_status; . "$tmp/status-gate.sh" ); then
		actual=0
	else
		actual=$?
	fi
	[ "$actual" -eq "$expected" ] || {
		echo "copyscripts result gate returned $actual, expected $expected (CA=$ca_status seed=$seed_status)" >&2
		exit 1
	}
}
expect_status_gate 0 0 0
expect_status_gate 1 1 0
expect_status_gate 1 0 1
echo "copyscripts CA and default-seed status aggregation: PASS"
