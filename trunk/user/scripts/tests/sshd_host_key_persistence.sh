#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
sshd_script="$repo_root/trunk/user/openssh/sshd.sh"
test_root=$(mktemp -d "${TMPDIR:-/tmp}/sshd-host-key-persistence.XXXXXX")
trap 'rm -rf "$test_root"' EXIT HUP INT TERM

storage="$test_root/storage"
legacy="$test_root/legacy"
run_dir="$test_root/run"
bin_dir="$test_root/bin"
mkdir -p "$storage" "$legacy" "$run_dir" "$bin_dir" "$test_root/default"

cat > "$bin_dir/ssh-keygen" <<'EOF'
#!/bin/sh
set -eu
case "${1:-}" in
-A)
	: "${SSHD_TEST_DEFAULT_KEYGEN_PREFIX:?}"
	: "${SSHD_TEST_KEYGEN_LOG:?}"
	prefix=$SSHD_TEST_DEFAULT_KEYGEN_PREFIX
	if [ "$#" -eq 3 ]; then
		[ "$2" = "-f" ] || exit 2
		prefix=$3
	elif [ "$#" -ne 1 ]; then
		exit 2
	fi
	printf '%s\n' "$*" >> "$SSHD_TEST_KEYGEN_LOG"
	umask 077
	printf '%s\n' 'fixture-rsa-private-key' > "${prefix}_rsa_key"
	printf '%s\n' 'fixture-ecdsa-private-key' > "${prefix}_ecdsa_key"
	printf '%s\n' 'fixture-ed25519-private-key' > "${prefix}_ed25519_key"
	exit 0
	;;
-y)
	key_path=
	while [ "$#" -gt 0 ]; do
		case "$1" in
		-f)
			shift
			[ "$#" -gt 0 ] || exit 2
			key_path=$1
			;;
		esac
		shift
	done
	[ -n "$key_path" ] && [ -s "$key_path" ]
	exit $?
	;;
*)
	exit 2
	;;
esac
EOF
cat > "$bin_dir/sshd" <<'EOF'
#!/bin/sh
set -eu
printf '%s\n' "$*" >> "$SSHD_TEST_SSHD_LOG"
exit 0
EOF
chmod 755 "$bin_dir/ssh-keygen" "$bin_dir/sshd"

: > "$test_root/keygen.log"
: > "$test_root/sshd.log"
SSHD_STORAGE_DIR="$storage" \
SSHD_CONFIG_FILE="$storage/sshd_config" \
SSHD_OLD_PATH="$legacy" \
SSHD_BIN="$bin_dir/sshd" \
SSHD_KEYGEN_BIN="$bin_dir/ssh-keygen" \
SSHD_UTMP_FILE="$run_dir/utmp" \
SSHD_TEST_DEFAULT_KEYGEN_PREFIX="$test_root/default/ssh_host" \
SSHD_TEST_KEYGEN_LOG="$test_root/keygen.log" \
SSHD_TEST_SSHD_LOG="$test_root/sshd.log" \
	sh "$sshd_script" start

[ -s "$storage/ssh_host_rsa_key" ] || {
	echo "OpenSSH startup did not create the RSA host key" >&2
	exit 1
}
[ -s "$storage/ssh_host_ed25519_key" ] || {
	echo "OpenSSH startup did not create the ED25519 host key" >&2
	exit 1
}
[ ! -e "$storage/ssh_host_dsa_key" ] || {
	echo "OpenSSH 9.7 startup unexpectedly created a DSA host key" >&2
	exit 1
}
grep -F -- "-A -f $storage/ssh_host" "$test_root/keygen.log" >/dev/null
[ ! -e "$test_root/default/ssh_host_rsa_key" ] || {
	echo "OpenSSH host-key generation ignored the persistent storage prefix" >&2
	exit 1
}
grep -F "HostKey $storage/ssh_host_rsa_key" "$storage/sshd_config" >/dev/null
grep -F "HostKey $storage/ssh_host_ed25519_key" "$storage/sshd_config" >/dev/null
if grep -E '^[[:space:]]*HostKey[[:space:]].*ssh_host_dsa_key' "$storage/sshd_config" >/dev/null; then
	echo "generated sshd_config still advertises a DSA host key" >&2
	exit 1
fi
[ -s "$test_root/sshd.log" ] || {
	echo "sshd was not launched after modern host-key generation" >&2
	exit 1
}

echo "OpenSSH 9.7 host-key generation without DSA requirement: PASS"
