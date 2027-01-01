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
# The daemon image must be checked before storage creation, legacy cleanup,
# key migration/generation, config publication, or utmp creation.
for unavailable_mode in missing nonexec; do
	unavailable_storage="$test_root/$unavailable_mode-storage"
	unavailable_legacy="$test_root/$unavailable_mode-legacy"
	unavailable_utmp="$test_root/$unavailable_mode-utmp"
	unavailable_keygen_log="$test_root/$unavailable_mode-keygen.log"
	unavailable_sshd_log="$test_root/$unavailable_mode-sshd.log"
	mkdir -p "$unavailable_legacy"
	printf '%s\n' 'legacy sshd config must survive' > "$unavailable_legacy/sshd_config"
	printf '%s\n' 'legacy private key must survive' > "$unavailable_legacy/ssh_host_rsa_key"
	chmod 600 "$unavailable_legacy/ssh_host_rsa_key"
	: > "$unavailable_keygen_log"
	: > "$unavailable_sshd_log"
	case "$unavailable_mode" in
		missing) unavailable_bin="$bin_dir/missing-sshd" ;;
		nonexec)
			unavailable_bin="$bin_dir/sshd-not-executable"
			printf '#!/bin/sh\nexit 0\n' > "$unavailable_bin"
			chmod 644 "$unavailable_bin"
			;;
	esac
	if env \
		SSHD_STORAGE_DIR="$unavailable_storage" \
		SSHD_CONFIG_FILE="$unavailable_storage/sshd_config" \
		SSHD_OLD_PATH="$unavailable_legacy" \
		SSHD_BIN="$unavailable_bin" \
		SSHD_KEYGEN_BIN="$bin_dir/ssh-keygen" \
		SSHD_UTMP_FILE="$unavailable_utmp" \
		SSHD_TEST_DEFAULT_KEYGEN_PREFIX="$test_root/default/ssh_host" \
		SSHD_TEST_KEYGEN_LOG="$unavailable_keygen_log" \
		SSHD_TEST_SSHD_LOG="$unavailable_sshd_log" \
		sh "$sshd_script" start; then
		echo "OpenSSH accepted unavailable daemon executable ($unavailable_mode)" >&2
		exit 1
	else
		preflight_status=$?
	fi
	[ "$preflight_status" -eq 127 ] || {
		echo "OpenSSH $unavailable_mode executable preflight returned $preflight_status instead of 127" >&2
		exit 1
	}
	[ ! -e "$unavailable_storage" ] || {
		echo "OpenSSH $unavailable_mode preflight created persistent key storage" >&2
		exit 1
	}
	[ "$(cat "$unavailable_legacy/sshd_config")" = "legacy sshd config must survive" ] || {
		echo "OpenSSH $unavailable_mode preflight removed or changed the legacy config" >&2
		exit 1
	}
	[ "$(cat "$unavailable_legacy/ssh_host_rsa_key")" = "legacy private key must survive" ] || {
		echo "OpenSSH $unavailable_mode preflight migrated or changed the legacy host key" >&2
		exit 1
	}
	[ ! -e "$unavailable_utmp" ] && [ ! -s "$unavailable_keygen_log" ] &&
		[ ! -s "$unavailable_sshd_log" ] || {
		echo "OpenSSH $unavailable_mode preflight performed keygen, launch, or utmp work" >&2
		exit 1
	}
done
echo "OpenSSH missing/non-executable daemon preflight preserves legacy config, keys and storage: PASS"

