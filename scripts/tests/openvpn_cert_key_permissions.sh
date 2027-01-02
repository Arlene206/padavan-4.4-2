#!/bin/sh
# Exercise OpenVPN certificate generation with fake crypto tools, without
# creating or touching live router certificate/key paths.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname "$0")/../.." && pwd)
SOURCE="$ROOT/trunk/user/openvpn/openvpn-cert.sh"
OPENVPN_MAKEFILE="$ROOT/trunk/user/openvpn/Makefile"
[ -f "$OPENVPN_MAKEFILE" ] || {
	echo "OpenVPN package Makefile is missing" >&2
	exit 1
}
if grep -Fq -- '--no-check-certificate' "$OPENVPN_MAKEFILE"; then
	echo "OpenVPN source download disables TLS certificate verification" >&2
	exit 1
fi
grep -Fq 'SRC_URL = https://github.com/OpenVPN/openvpn/archive/refs/tags/v2.5.10.tar.gz' "$OPENVPN_MAKEFILE" || {
	echo "OpenVPN source URL must remain the HTTPS upstream release archive" >&2
	exit 1
}
grep -Fq 'wget -t5 --timeout=20 -O $(SRC_NAME).tar.gz $(SRC_URL);' "$OPENVPN_MAKEFILE" || {
	echo "OpenVPN source downloader must use the verified HTTPS source URL" >&2
	exit 1
}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/openvpn-cert-key-test.XXXXXX")
STICKY_CSR="/tmp/openvpn-cert-sticky-$.csr"
STICKY_CRT="/tmp/openvpn-cert-sticky-$.crt"
trap 'rm -f "$STICKY_CSR" "$STICKY_CRT"; rm -rf "$TMP"' EXIT HUP INT TERM
mkdir -p "$TMP/bin" "$TMP/storage"

cat > "$TMP/bin/openssl" <<'MOCK_OPENSSL'
#!/bin/sh
command_name=$1
shift
case "$command_name" in
  genrsa|ecparam|genpkey|req|x509|dhparam)
    if [ -n "${MOCK_OPENSSL_GUARD_DIR:-}" ] &&
       [ -n "${MOCK_OPENSSL_GUARD_TOKEN:-}" ] &&
       [ ! -e "${MOCK_OPENSSL_GUARD_DIR}.${MOCK_OPENSSL_GUARD_TOKEN}.entered" ]; then
      : > "${MOCK_OPENSSL_GUARD_DIR}.${MOCK_OPENSSL_GUARD_TOKEN}.entered"
      if ! mkdir "$MOCK_OPENSSL_GUARD_DIR" 2>/dev/null; then
        printf '%s\n' "$MOCK_OPENSSL_GUARD_TOKEN" >> "${MOCK_OPENSSL_OVERLAP_LOG:?}"
        exit 77
      fi
      sleep 2
      rmdir "$MOCK_OPENSSL_GUARD_DIR"
    fi
    ;;
esac
if [ -n "${OPENSSL_ARGS_LOG:-}" ]; then
	printf '%s %s\n' "$command_name" "$*" >> "$OPENSSL_ARGS_LOG"
fi

if [ "$command_name" = "x509" ]; then
	case " $* " in
		*" -noout "*)
			input=
			while [ "$#" -gt 0 ]; do
				if [ "$1" = "-in" ]; then shift; input=$1; fi
				shift
			done
			[ -n "$input" ] && [ -s "$input" ] &&
				grep -qx 'mock-x509' "$input" || exit 65
			exit 0
			;;
	esac
	case " $* " in
		*" -CAcreateserial "*) serial_signing=1 ;;
	esac
fi
serial_signing=${serial_signing:-0}
case "$command_name" in
list)
	if [ "${MOCK_OPENSSL_NO_SHA256:-}" = "1" ]; then
		printf '%s\n' 'sha1'
	else
		printf '%s\n' 'sha256'
	fi
	exit 0
	;;
rsa)
	if [ "${MOCK_OPENSSL_KEY_INFO_FAIL:-}" = "1" ]; then exit 66; fi
	printf 'Private-Key: (%s bit, 2 primes)\n' "${MOCK_OPENSSL_KEY_BITS:-2048}"
	exit 0
	;;
dhparam)
	if [ "${1:-}" = "-in" ]; then
		input=$2
		if [ "${MOCK_OPENSSL_DH_INFO_FAIL:-}" = "1" ]; then exit 67; fi
		bits=$(sed -n 's/^mock-dhparam //p' "$input" | sed -n '1p')
		[ -n "$bits" ] || exit 68
		printf 'DH Parameters: (%s bit)\n' "$bits"
		exit 0
	fi
	if [ "${MOCK_OPENSSL_FAIL_COMMAND:-}" = "dhparam" ]; then exit 74; fi
	if [ "${MOCK_OPENSSL_EMPTY_COMMAND:-}" = "dhparam" ]; then exit 0; fi
	output=
	while [ "$#" -gt 0 ]; do
		if [ "$1" = "-out" ]; then shift; output=$1; fi
		shift
	done
	[ -n "$output" ] || exit 64
	printf 'mock-dhparam %s\n' "${MOCK_OPENSSL_DH_GENERATED_BITS:-2048}" > "$output"
	mode=$(stat -c '%a' "$output")
	printf '%s %s %s\n' "$command_name" "$output" "$mode" >> "$OPENSSL_MODE_LOG"
	;;
genrsa|ecparam|genpkey|req|x509)
	if [ "$command_name" = "x509" ]; then
		case " $* " in *" -sha1 "*) exit 65 ;; esac
		[ "$(stat -c '%a' ca.key 2>/dev/null)" = "600" ] || {
			echo "OpenSSL signer received a CA key that is not mode 0600" >&2
			exit 76
		}
	fi
	if [ "${MOCK_OPENSSL_FAIL_COMMAND:-}" = "$command_name" ]; then
		output=
		while [ "$#" -gt 0 ]; do
			if [ "$1" = "-out" ]; then shift; output=$1; fi
			shift
		done
		[ -n "$output" ] && printf 'partial\n' > "$output"
		exit 74
	fi
	if [ "${MOCK_OPENSSL_EMPTY_COMMAND:-}" = "$command_name" ]; then exit 0; fi
	output=
	while [ "$#" -gt 0 ]; do
		if [ "$1" = "-out" ]; then shift; output=$1; fi
		shift
	done
	[ -n "$output" ] || exit 64
	if [ "$command_name" = "x509" ] && [ "${output##*/}" = "certificate.pem" ]; then
		[ "$(stat -c '%a' "${output%/*}")" = "700" ] || exit 67
	fi
	if [ "$command_name" = "x509" ] && [ -n "${MOCK_OPENSSL_REPLACE_TARGET:-}" ]; then
		printf 'concurrent replacement\n' > "${MOCK_OPENSSL_REPLACE_TARGET}.replacement"
		mv -f "${MOCK_OPENSSL_REPLACE_TARGET}.replacement" "$MOCK_OPENSSL_REPLACE_TARGET"
	fi
	if [ "$command_name" = "x509" ] && [ "$serial_signing" = "1" ]; then
		serial_value=1
		if [ -s ca.srl ]; then
			serial_previous=$(sed -n '1p' ca.srl)
			case "$serial_previous" in ''|*[!0-9A-Fa-f]*) exit 68 ;; esac
			serial_value=$((0x$serial_previous + 1))
		fi
		printf '%02X\n' "$serial_value" > ca.srl
	fi
	if [ "$command_name" = "x509" ] && [ "${MOCK_OPENSSL_INVALID_CERT:-}" = "1" ]; then
		printf 'not-a-certificate\n' > "$output"
	else
		printf 'mock-%s\n' "$command_name" > "$output"
	fi
	mode=$(stat -c '%a' "$output")
	printf '%s %s %s\n' "$command_name" "$output" "$mode" >> "$OPENSSL_MODE_LOG"
	;;
*) exit 64 ;;
esac
MOCK_OPENSSL
chmod 755 "$TMP/bin/openssl"

cat > "$TMP/bin/openvpn" <<'MOCK_OPENVPN'
#!/bin/sh
[ "$1" = "--genkey" ] || exit 64
key_type=$2
output=$3
if [ -n "${MOCK_OPENVPN_REPLACE_TARGET:-}" ] &&
   [ ! -e "${MOCK_OPENVPN_REPLACE_TARGET}.injected" ]; then
	: > "${MOCK_OPENVPN_REPLACE_TARGET}.injected"
	printf '%s\n' 'concurrent replacement' > "${MOCK_OPENVPN_REPLACE_TARGET}.replacement"
	/bin/mv -f "${MOCK_OPENVPN_REPLACE_TARGET}.replacement" "$MOCK_OPENVPN_REPLACE_TARGET"
fi
if [ "${MOCK_OPENVPN_FAIL_TYPE:-}" = "$key_type" ]; then
	printf '%s\n' 'partial-secret' > "$output"
	exit 73
fi

printf 'mock-secret-%s\n' "$key_type" > "$output"
mode=$(stat -c '%a' "$output")
printf '%s %s %s\n' "$key_type" "$output" "$mode" >> "$OPENSSL_MODE_LOG"
MOCK_OPENVPN
chmod 755 "$TMP/bin/openvpn"

cat > "$TMP/bin/chmod" <<'MOCK_CHMOD'
#!/bin/sh
case "${MOCK_CHMOD_FAIL_FILE:-}:$2" in
	ca.key:*/.ca.key.cert.*/private-key|server.key:*/.server.key.cert.*/private-key|ta.key:*/.ta.key.cert.*/secret|stc2.key:*/.stc2.key.cert.*/secret)
		exit 75
		;;
esac
if [ "${MOCK_CHMOD_FAIL_FILE:-}" = "${2##*/}" ]; then exit 75; fi
exec /bin/chmod "$@"
MOCK_CHMOD
chmod 755 "$TMP/bin/chmod"

# BusyBox on this target has no mktemp applet; fail any attempt to use it.
cat > "$TMP/bin/mktemp" <<'MOCK_MKTEMP'
#!/bin/sh
printf '%s\n' "$*" >> "${OPENVPN_MKTEMP_LOG:?}"
exit 127
MOCK_MKTEMP
chmod 755 "$TMP/bin/mktemp"

# Make extension-file writes fault-injectable: the failure mode emits a
# partial file before returning an error, reproducing truncation failures.
cat > "$TMP/bin/cat" <<'MOCK_CAT'
#!/bin/sh
if [ "${MOCK_CAT_FAIL:-}" = "1" ]; then
  printf 'partial extension data\n'
  exit 74
fi
exec /bin/cat "$@"
MOCK_CAT
chmod 755 "$TMP/bin/cat"

# Inject a destination-directory race immediately before the real rename.
cat > "$TMP/bin/mv" <<'MOCK_MV'
#!/bin/sh
destination=
for argument do destination=$argument; done
if [ -n "${MOCK_MV_RACE_TARGET:-}" ]; then
	case "$destination" in
		/*) destination_path=$destination ;;
		*) destination_path="$PWD/$destination" ;;
	esac
	if [ "$destination_path" = "$MOCK_MV_RACE_TARGET" ]; then
		mkdir "$destination_path" || exit $?
		unset MOCK_MV_RACE_TARGET
	fi
fi
if [ -n "${MOCK_MV_RACE_FILE_TARGET:-}" ]; then
	case "$destination" in
		/*) destination_path=$destination ;;
		*) destination_path="$PWD/$destination" ;;
	esac
	if [ "$destination_path" = "$MOCK_MV_RACE_FILE_TARGET" ]; then
		printf "%s\\n" "preserve raced DH target" > "$destination_path"
		unset MOCK_MV_RACE_FILE_TARGET
	fi
fi
exec /bin/mv "$@"
MOCK_MV
chmod 755 "$TMP/bin/mv"

export OPENVPN_MKTEMP_LOG="$TMP/mktemp.log"
: > "$OPENVPN_MKTEMP_LOG"

# Relocate trusted crypto/binary paths and fixed storage paths in the
# disposable copy; production retains its firmware/Entware executable paths.
sed \
	-e "s|^OPENVPN=/usr/sbin/openvpn$|OPENVPN=$TMP/bin/openvpn|" \
	-e "s|^  OPENSSL=/usr/bin/openssl$|  OPENSSL=$TMP/bin/openssl|" \
	-e "s|^  OPENSSL=/opt/bin/openssl$|  OPENSSL=$TMP/bin/openssl|" \
	-e "s|^CRT_PATH=/etc/storage/openvpn$|CRT_PATH=$TMP/storage|" \
	-e "s|^SSL_EXT_FILE=/etc/ssl/openssl_ext1.cnf$|SSL_EXT_FILE=$TMP/openssl-ext.cnf|" \
	"$SOURCE" > "$TMP/openvpn-cert-test.sh"
chmod 755 "$TMP/openvpn-cert-test.sh"
grep -Fq "  OPENSSL=$TMP/bin/openssl" "$TMP/openvpn-cert-test.sh" || {
	echo "OpenVPN test fixture did not replace the trusted OpenSSL path" >&2
	exit 1
}

run_server()
{
	OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
		bash "$TMP/openvpn-cert-test.sh" server "$@" >/dev/null
}

run_server_without_command_builtin()
{
	OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
		bash -c 'script=$1; shift; command() { return 127; }; . "$script" "$@"' \
		openvpn-cert-test "$TMP/openvpn-cert-test.sh" server "$@" >/dev/null
}

# A privileged generator must ignore a malicious openssl earlier in PATH.
mkdir -p "$TMP/attacker-bin"
cat > "$TMP/attacker-bin/openssl" <<'MOCK_UNTRUSTED_OPENSSL'
#!/bin/sh
: > "${OPENSSL_PATH_MARKER:?}"
exit 99
MOCK_UNTRUSTED_OPENSSL
chmod 755 "$TMP/attacker-bin/openssl"
: > "$TMP/args.log"
if OPENSSL_PATH_MARKER="$TMP/untrusted-openssl-executed" \
   OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
   PATH="$TMP/attacker-bin:$TMP/bin:$PATH" \
   bash "$TMP/openvpn-cert-test.sh" invalid >/dev/null 2>&1; then
	echo "OpenVPN accepted an invalid test action" >&2
	exit 1
fi
[ ! -e "$TMP/untrusted-openssl-executed" ] || {
	echo "OpenVPN certificate generator executed OpenSSL from caller-controlled PATH" >&2
	exit 1
}
grep -q '^list ' "$TMP/args.log" || {
	echo "OpenVPN did not invoke the configured trusted OpenSSL executable" >&2
	exit 1
}

# Exercise exclusive staging directory allocation directly. A planted symlink
# collision must be skipped without touching its victim, and exhausting every
# candidate must fail without changing the caller's umask.
sed -n '/^func_create_dh_stage_dir() {$/,/^}/p' "$SOURCE" > "$TMP/dh-stage-helpers.sh"
sed -n '/^func_cleanup_dh_stage() {$/,/^}/p' "$SOURCE" >> "$TMP/dh-stage-helpers.sh"
(
	. "$TMP/dh-stage-helpers.sh"
	cd "$TMP" || exit 1
	mkdir staging
	cd staging || exit 1
	IFS=' ' read -r test_pid _ < /proc/self/stat || exit $?
	printf 'sentinel\n' > "$TMP/dh-stage-victim"
	ln -s "$TMP/dh-stage-victim" "./.dh1024.pem.${test_pid}.0"
	umask 0022
	func_create_dh_stage_dir || exit $?
	dh_tmp_dir=$dh_stage_dir
	[ "$dh_tmp_dir" = "./.dh1024.pem.${test_pid}.1" ] || {
		echo "DH stage allocator did not skip a symlink collision" >&2
		exit 1
	}
	[ "$(stat -c '%a' "$dh_tmp_dir")" = "700" ] || {
		echo "DH staging directory is not private" >&2
		exit 1
	}
	dh_tmp="$dh_tmp_dir/dh1024.pem"
	(umask 077; : > "$dh_tmp")
	[ "$(stat -c '%a' "$dh_tmp")" = "600" ] || {
		echo "DH staging file is not private" >&2
		exit 1
	}
	func_cleanup_dh_stage || exit $?
	[ ! -e "./.dh1024.pem.${test_pid}.1" ] || {
		echo "DH staging directory was not removed" >&2
		exit 1
	}
	[ -L "./.dh1024.pem.${test_pid}.0" ] || {
		echo "DH stage allocator changed the planted symlink" >&2
		exit 1
	}
	[ "$(cat "$TMP/dh-stage-victim")" = "sentinel" ] || {
		echo "DH stage allocator modified the symlink victim" >&2
		exit 1
	}
	[ "$(umask)" = "0022" ] || {
		echo "DH stage allocator failed to restore umask" >&2
		exit 1
	}
	attempt=0
	while [ "$attempt" -lt 32 ]; do
		candidate="./.dh1024.pem.${test_pid}.${attempt}"
		if [ ! -e "$candidate" ] && [ ! -L "$candidate" ]; then
			ln -s "$TMP/dh-stage-victim" "$candidate"
		fi
		attempt=$((attempt + 1))
	done
	if func_create_dh_stage_dir; then
		echo "DH stage allocator succeeded after all candidate names collided" >&2
		exit 1
	fi
	[ "$(umask)" = "0022" ] || {
		echo "DH stage allocator failed to restore umask after collisions" >&2
		exit 1
	}
	[ "$(cat "$TMP/dh-stage-victim")" = "sentinel" ] || {
		echo "DH stage collision handling modified its victim" >&2
		exit 1
	}
)

if sed '/^[[:space:]]*#/d' "$SOURCE" | grep -Eq '(^|[[:space:]])command[[:space:]]+-v([[:space:]]|$)'; then
	echo "OpenVPN certificate generator still depends on the optional ash command builtin" >&2
	exit 1
fi
if sed '/^[[:space:]]*#/d' "$SOURCE" | grep -Eq '(^|[[:space:]])mktemp([[:space:]]|$)'; then
	echo "OpenVPN certificate generator still depends on unavailable mktemp" >&2
	exit 1
fi

if sed '/^[[:space:]]*#/d' "$SOURCE" |
   grep -Eq '(^|[[:space:];|&()])openssl[[:space:]]+(list|ecparam|genpkey|genrsa|rsa|req|x509|dhparam)([[:space:]]|$)'; then
	echo "OpenVPN certificate generator still resolves crypto commands through PATH" >&2
	exit 1
fi

assert_private()
{
	actual=$(stat -c '%a' "$1")
	if [ "$actual" != "600" ]; then
		echo "Expected mode 600 for $1; found $actual" >&2
		exit 1
	fi
}
assert_no_static_key_stage_leak()
{
	if find "$SERVER_DIR" -maxdepth 1 -type d \
	   \( -name '.ta.key.cert.*' -o -name '.stc2.key.cert.*' \) -print | grep -q .; then
		echo "OpenVPN static-key staging directory leaked" >&2
		exit 1
	fi
}
assert_no_private_key_stage_leak()
{
	if find "$SERVER_DIR" -maxdepth 1 -type d -name '.*.key.cert.*' -print | grep -q .; then
		echo "OpenVPN private-key staging directory leaked" >&2
		exit 1
	fi
}

: > "$TMP/args.log"
printf 'outside lock sentinel\n' > "$TMP/lock-sentinel"
ln -s "$TMP/lock-sentinel" "$TMP/storage/.cert-generation.lock"
if run_server; then
  echo "OpenVPN accepted a symlinked certificate lock" >&2
  exit 1
fi
[ -L "$TMP/storage/.cert-generation.lock" ]
[ "$(cat "$TMP/lock-sentinel")" = "outside lock sentinel" ]
rm -f "$TMP/storage/.cert-generation.lock"
printf 'outside hard-link lock sentinel\n' > "$TMP/lock-hardlink-sentinel"
chmod 600 "$TMP/lock-hardlink-sentinel"
ln "$TMP/lock-hardlink-sentinel" "$TMP/storage/.cert-generation.lock"
if run_server; then
  echo "OpenVPN accepted a hard-linked certificate lock" >&2
  exit 1
fi
[ "$(stat -c '%h' "$TMP/lock-hardlink-sentinel")" = 2 ]
[ "$(cat "$TMP/lock-hardlink-sentinel")" = "outside hard-link lock sentinel" ]
rm -f "$TMP/storage/.cert-generation.lock"
: > "$TMP/args.log"
run_server_without_command_builtin
[ "$(stat -c '%a' "$TMP/storage/.cert-generation.lock")" = 600 ]
[ "$(stat -c '%h' "$TMP/storage/.cert-generation.lock")" = 1 ]
SERVER_DIR="$TMP/storage/server"
awk '$1 == "genrsa" && $NF == "2048" { rsa++ } END { exit rsa == 2 ? 0 : 1 }' "$TMP/args.log"
grep -q '^dhparam -out .* 2048$' "$TMP/args.log"
grep -q '^x509 .* -sha256 ' "$TMP/args.log"
if grep -q -- '-sha1' "$TMP/args.log"; then
	echo "Unexpected SHA-1 certificate operation" >&2
	exit 1
fi
[ "$(sed -n '1p' "$SERVER_DIR/dh1024.pem")" = "mock-dhparam 2048" ]
for key in ca.key server.key ta.key stc2.key; do
	assert_private "$SERVER_DIR/$key"
done
! grep -Fq "genrsa -out $SERVER_DIR/ca.key " "$TMP/args.log"
! grep -Fq "genrsa -out $SERVER_DIR/server.key " "$TMP/args.log"
grep -Fq "genrsa -out ./.ca.key.cert." "$TMP/args.log"
grep -Fq "genrsa -out ./.server.key.cert." "$TMP/args.log"
assert_no_private_key_stage_leak
# Legacy weak DH parameters are atomically upgraded. A failed replacement
# leaves the previous file intact and removes the staging file.
printf 'mock-dhparam 1024\n' > "$SERVER_DIR/dh1024.pem"
run_server
[ "$(sed -n '1p' "$SERVER_DIR/dh1024.pem")" = "mock-dhparam 2048" ]
printf 'mock-dhparam 1024\n' > "$SERVER_DIR/dh1024.pem"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	MOCK_OPENSSL_FAIL_COMMAND=dhparam PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected weak DH parameter replacement failure to propagate" >&2
	exit 1
fi
[ "$(sed -n '1p' "$SERVER_DIR/dh1024.pem")" = "mock-dhparam 1024" ]
if find "$SERVER_DIR" \( -type d -name '.dh1024.pem.*' -o -type f -name 'dh1024.pem.*' \) -print | grep -q .; then
	echo "Temporary DH parameter file leaked after failed replacement" >&2
	exit 1
fi

# A directory appearing after DH preflight must make the direct publication fail.
rm -f "$SERVER_DIR/dh1024.pem"
if MOCK_MV_RACE_TARGET="$SERVER_DIR/dh1024.pem" \
	OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "OpenVPN published DH parameters inside a directory raced into dh1024.pem" >&2
	exit 1
fi
[ -d "$SERVER_DIR/dh1024.pem" ]
[ ! -e "$SERVER_DIR/dh1024.pem/dh1024.pem" ]
if find "$SERVER_DIR" -maxdepth 1 -type d -name '.dh1024.pem.*' -print | grep -q .; then
	echo "DH stage leaked after destination-directory race" >&2
	exit 1
fi
rmdir "$SERVER_DIR/dh1024.pem"

# A regular file that appears during DH generation must not be overwritten.
if MOCK_MV_RACE_FILE_TARGET="$SERVER_DIR/dh1024.pem" \
	OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "OpenVPN overwrote a regular DH target raced into dh1024.pem" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/dh1024.pem")" = "preserve raced DH target" ]
if find "$SERVER_DIR" -maxdepth 1 -type d -name ".dh1024.pem.*" -print | grep -q .; then
	echo "DH stage leaked after regular-file destination race" >&2
	exit 1
fi
rm -f "$SERVER_DIR/dh1024.pem"

# New CA keys are staged and target-only renamed. A directory or file racing
# into the final name must win, and the private staging directory is removed.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
if MOCK_MV_RACE_TARGET="$SERVER_DIR/ca.key" run_server >/dev/null 2>&1; then
	echo "OpenVPN published a CA key inside a directory raced into its destination" >&2
	exit 1
fi
[ -d "$SERVER_DIR/ca.key" ]
[ ! -e "$SERVER_DIR/ca.key/private-key" ]
assert_no_private_key_stage_leak
rmdir "$SERVER_DIR/ca.key"

if MOCK_MV_RACE_FILE_TARGET="$SERVER_DIR/ca.key" run_server >/dev/null 2>&1; then
	echo "OpenVPN overwrote a CA key destination raced into publication" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ca.key")" = "preserve raced DH target" ]
assert_no_private_key_stage_leak
rm -f "$SERVER_DIR/ca.key"

run_server

# Verify TLS keys are repaired when they already exist with the old
# world-readable mode.
chmod 644 "$SERVER_DIR/ta.key" "$SERVER_DIR/stc2.key"
run_server
assert_private "$SERVER_DIR/ta.key"
assert_private "$SERVER_DIR/stc2.key"

# Private keys must already be mode 0600 when created, not just after chmod.
awk '$2 ~ /\.key$/ && $3 != "600" { failed = 1 } END { exit failed }' "$TMP/modes.log"

# A failed TLS-crypt-v2 server-key generator must fail the whole action.
rm -f "$SERVER_DIR/stc2.key"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_OPENVPN_FAIL_TYPE=tls-crypt-v2-server \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected TLS-crypt-v2 server-key generation failure to propagate" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/stc2.key" ]
# Static TLS secrets must be staged: a failed generator may emit partial
# bytes, but must not leave a truncated live key or leak its private stage.
rm -f "$SERVER_DIR/ta.key"
if MOCK_OPENVPN_FAIL_TYPE=secret run_server; then
  echo "Expected partial TLS Auth key generation to fail" >&2
  exit 1
fi
[ ! -e "$SERVER_DIR/ta.key" ]
assert_no_static_key_stage_leak

# A destination created while a staged secret is generated must win; do not
# overwrite it with the generated key and remove every staging artifact.
: > "$SERVER_DIR/ta.key"
if MOCK_OPENVPN_REPLACE_TARGET="$SERVER_DIR/ta.key" run_server; then
  echo "OpenVPN overwrote a TLS Auth key destination replaced during generation" >&2
  exit 1
fi
[ "$(cat "$SERVER_DIR/ta.key")" = "concurrent replacement" ]
assert_no_static_key_stage_leak
rm -f "$SERVER_DIR/ta.key.injected"

# Reject weak, malformed and out-of-range RSA sizes before creating storage.
# Named EC/Ed algorithms remain accepted through the same -b option.
for invalid_bits in 1024 1024junk 9999999999 02048; do
	rm -rf "$SERVER_DIR"
	if run_server -b "$invalid_bits"; then
		echo "Expected invalid RSA size to be rejected: $invalid_bits" >&2
		exit 1
	fi
	[ ! -e "$SERVER_DIR" ]
done

# The standalone shell entry point must enforce the same client lifetime
# policy as the C profile exporter before allocating its lock or store.
for invalid_days in 0 -1 36501 30junk 999999999999999999999999 00030 ""; do
  rm -rf "$SERVER_DIR"
  if run_server -d "$invalid_days"; then
    echo "Expected invalid certificate lifetime to be rejected: [$invalid_days]" >&2
    exit 1
  fi
  [ ! -e "$SERVER_DIR" ]
done

# Both ends of the accepted lifetime range must reach OpenSSL unchanged.
rm -rf "$SERVER_DIR"
: > "$TMP/args.log"
run_server -d 1
grep -E '^req ' "$TMP/args.log" | grep -Fq -- '-days 1'
grep -E '^x509 ' "$TMP/args.log" | grep -Fq -- '-days 1'
: > "$TMP/args.log"
run_server -d 36500
grep -E '^req ' "$TMP/args.log" | grep -Fq -- '-days 36500'
grep -E '^x509 ' "$TMP/args.log" | grep -Fq -- '-days 36500'

# SHA-1-only OpenSSL must fail before creating certificate files.
rm -rf "$SERVER_DIR"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	MOCK_OPENSSL_NO_SHA256=1 PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected SHA-256 capability check to reject SHA-1-only OpenSSL" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR" ]

# A failed CA request must not truncate or remove an existing CA certificate.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'legacy-rsa-key\n' > "$SERVER_DIR/ca.key"
chmod 600 "$SERVER_DIR/ca.key"
printf 'last-good-ca-certificate\n' > "$SERVER_DIR/ca.crt"
chmod 644 "$SERVER_DIR/ca.crt"
if MOCK_OPENSSL_FAIL_COMMAND=req run_server; then
	echo "Expected failed CA certificate renewal to abort" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ca.crt")" = "last-good-ca-certificate" ]
[ "$(stat -c %a "$SERVER_DIR/ca.crt")" = "644" ]
if find "$SERVER_DIR" -maxdepth 1 -type d -name ".ca.crt.cert.*" -print | grep -q .; then
	echo "Certificate request stage leaked after OpenSSL failure" >&2
	exit 1
fi

# A successful-but-empty OpenSSL response must preserve the same last-good file.
if MOCK_OPENSSL_EMPTY_COMMAND=req run_server; then
	echo "Expected empty CA certificate output to abort" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ca.crt")" = "last-good-ca-certificate" ]
[ "$(stat -c %a "$SERVER_DIR/ca.crt")" = "644" ]
if find "$SERVER_DIR" -maxdepth 1 -type d -name ".ca.crt.cert.*" -print | grep -q .; then
	echo "Certificate request stage leaked after empty OpenSSL output" >&2
	exit 1
fi

# A newly generated key whose strength cannot be verified is discarded.
rm -rf "$SERVER_DIR"
if MOCK_OPENSSL_KEY_INFO_FAIL=1 run_server; then
	echo "Expected unparseable generated RSA key to fail closed" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/ca.key" ]
[ ! -e "$SERVER_DIR/ca.crt" ]
assert_no_private_key_stage_leak

# A newly generated key below the RSA strength floor is also discarded.
rm -rf "$SERVER_DIR"
if MOCK_OPENSSL_KEY_BITS=1024 run_server; then
	echo "Expected weak generated RSA key to be rejected" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/ca.key" ]
[ ! -e "$SERVER_DIR/ca.crt" ]
assert_no_private_key_stage_leak

# Weak or unparseable existing RSA keys are preserved and block reuse.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'legacy-rsa-key\n' > "$SERVER_DIR/ca.key"
chmod 600 "$SERVER_DIR/ca.key"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	MOCK_OPENSSL_KEY_BITS=1024 PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected weak existing RSA key to be rejected" >&2
	exit 1
fi
[ -s "$SERVER_DIR/ca.key" ]
[ ! -e "$SERVER_DIR/ca.crt" ]
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
	MOCK_OPENSSL_KEY_INFO_FAIL=1 PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected unparseable existing RSA key to fail closed" >&2
	exit 1
fi
[ -s "$SERVER_DIR/ca.key" ]
[ ! -e "$SERVER_DIR/ca.crt" ]

# OpenSSL errors must stop the compound server workflow immediately.
assert_server_openssl_failure()
{
	failure_command=$1
	shift
	rm -rf "$SERVER_DIR"
	if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_OPENSSL_FAIL_COMMAND="$failure_command" PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server "$@" >/dev/null 2>&1; then
		echo "Expected OpenSSL $failure_command failure to abort server generation" >&2
		exit 1
	fi
}
assert_server_openssl_empty_output()
{
	empty_command=$1
	shift
	rm -rf "$SERVER_DIR"
	if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_OPENSSL_EMPTY_COMMAND="$empty_command" PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server "$@" >/dev/null 2>&1; then
		echo "Expected empty OpenSSL $empty_command output to abort server generation" >&2
		exit 1
	fi
}
assert_server_openssl_failure genrsa
[ ! -e "$SERVER_DIR/ca.key" ]
assert_no_private_key_stage_leak
assert_server_openssl_failure ecparam -b secp256r1
[ ! -e "$SERVER_DIR/ca.key" ]
assert_server_openssl_failure genpkey -b ed25519
[ ! -e "$SERVER_DIR/ca.key" ]
assert_server_openssl_failure req
[ ! -e "$SERVER_DIR/ca.crt" ]
assert_server_openssl_empty_output genrsa
[ ! -e "$SERVER_DIR/ca.key" ]
assert_server_openssl_empty_output req
[ ! -s "$SERVER_DIR/ca.crt" ]
# A failed signer must leave its CSR available for retry and must not proceed.
assert_server_openssl_failure x509
[ -s "$SERVER_DIR/server.csr" ]
[ ! -e "$SERVER_DIR/server.crt" ]
[ ! -e "$SERVER_DIR/stc2.key" ]
assert_server_openssl_failure dhparam
[ ! -e "$SERVER_DIR/dh1024.pem" ]
[ ! -e "$SERVER_DIR/ta.key" ]
assert_server_openssl_empty_output dhparam
[ ! -s "$SERVER_DIR/dh1024.pem" ]
[ ! -e "$SERVER_DIR/ta.key" ]
# A key-protection failure aborts before a CSR can be generated.
rm -rf "$SERVER_DIR"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_CHMOD_FAIL_FILE=ca.key PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected failed private-key chmod to abort certificate generation" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/ca.crt" ]
[ ! -e "$SERVER_DIR/ca.key" ]
assert_no_private_key_stage_leak

# If an existing private key cannot be repaired to mode 0600, preserve the
# user key rather than deleting it as though this run had generated it.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'reused-ca-key\n' > "$SERVER_DIR/ca.key"
chmod 644 "$SERVER_DIR/ca.key"
if MOCK_CHMOD_FAIL_FILE=ca.key run_server; then
	echo "Expected reused CA-key permission repair to fail" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ca.key")" = "reused-ca-key" ]
[ "$(stat -c %a "$SERVER_DIR/ca.key")" = "644" ]
[ ! -e "$SERVER_DIR/ca.crt" ]

# A server-key mode failure must also stop before CSR publication.
rm -rf "$SERVER_DIR"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_CHMOD_FAIL_FILE=server.key PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected server-key chmod failure to abort certificate generation" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/server.key" ]
[ ! -e "$SERVER_DIR/server.csr" ]
assert_no_private_key_stage_leak

# A failed permission repair must preserve a reused TLS Auth key.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'reused-ta-key\n' > "$SERVER_DIR/ta.key"
chmod 644 "$SERVER_DIR/ta.key"
if MOCK_CHMOD_FAIL_FILE=ta.key run_server; then
	echo "Expected reused TLS Auth key permission repair to fail" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ta.key")" = "reused-ta-key" ]
[ "$(stat -c %a "$SERVER_DIR/ta.key")" = "644" ]

# The same preservation rule applies to an existing TLS Crypt v2 key.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'reused-ta-key\n' > "$SERVER_DIR/ta.key"
printf 'reused-tc2-key\n' > "$SERVER_DIR/stc2.key"
chmod 600 "$SERVER_DIR/ta.key"
chmod 644 "$SERVER_DIR/stc2.key"
if MOCK_CHMOD_FAIL_FILE=stc2.key run_server; then
	echo "Expected reused TLS Crypt v2 key permission repair to fail" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/ta.key")" = "reused-ta-key" ]
[ "$(stat -c %a "$SERVER_DIR/ta.key")" = "600" ]
[ "$(cat "$SERVER_DIR/stc2.key")" = "reused-tc2-key" ]
[ "$(stat -c %a "$SERVER_DIR/stc2.key")" = "644" ]

# TLS key protection failures remove newly generated exposed keys and abort.
rm -rf "$SERVER_DIR"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_CHMOD_FAIL_FILE=ta.key PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected TLS Auth key chmod failure to abort certificate generation" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/ta.key" ]

rm -rf "$SERVER_DIR"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_CHMOD_FAIL_FILE=stc2.key PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null 2>&1; then
	echo "Expected TLS Crypt v2 key chmod failure to abort certificate generation" >&2
	exit 1
fi
[ ! -e "$SERVER_DIR/stc2.key" ]

# Existing certificate/key outputs must not follow symlinks or hard links.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'outside key sentinel\n' > "$TMP/key-sentinel"
ln -s "$TMP/key-sentinel" "$SERVER_DIR/ca.key"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a symlinked CA private-key output" >&2
  exit 1
fi
[ -L "$SERVER_DIR/ca.key" ]
[ "$(cat "$TMP/key-sentinel")" = "outside key sentinel" ]
! grep -q '^genrsa ' "$TMP/args.log"

rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'outside hard-link key sentinel\n' > "$TMP/key-hardlink-victim"
chmod 644 "$TMP/key-hardlink-victim"
ln "$TMP/key-hardlink-victim" "$SERVER_DIR/ca.key"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a hard-linked CA private-key output" >&2
  exit 1
fi
[ "$(cat "$TMP/key-hardlink-victim")" = "outside hard-link key sentinel" ]
[ "$(stat -c '%a' "$TMP/key-hardlink-victim")" = "644" ]
[ "$(stat -c '%h' "$TMP/key-hardlink-victim")" = "2" ]
! grep -q '^genrsa ' "$TMP/args.log"

# A symlink in an ancestor directory must be rejected before entering the
# certificate store or writing any key below it.
rm -rf "$SERVER_DIR"
mkdir -p "$TMP/external-certificate-store"
printf 'outside directory sentinel\n' > "$TMP/external-certificate-store/sentinel"
ln -s "$TMP/external-certificate-store" "$SERVER_DIR"
if run_server; then
  echo "OpenVPN accepted a symlinked certificate-store directory" >&2
  exit 1
fi
[ "$(cat "$TMP/external-certificate-store/sentinel")" = "outside directory sentinel" ]
[ ! -e "$TMP/external-certificate-store/ca.key" ]

# A request output symlink is rejected before either key or CSR is generated.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
printf 'mock-rsa-key\n' > "$SERVER_DIR/ca.key"
printf 'mock-certificate\n' > "$SERVER_DIR/ca.crt"
chmod 600 "$SERVER_DIR/ca.key" "$SERVER_DIR/ca.crt"
printf 'outside CSR sentinel\n' > "$TMP/csr-sentinel"
ln -s "$TMP/csr-sentinel" "$SERVER_DIR/server.csr"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a symlinked server CSR output" >&2
  exit 1
fi
[ "$(cat "$TMP/csr-sentinel")" = "outside CSR sentinel" ]
[ ! -e "$SERVER_DIR/server.key" ]
! grep -q '^genrsa ' "$TMP/args.log"

# A certificate output symlink must be rejected before openssl x509 is called.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
for file in ca.key ca.crt server.key server.csr; do
  printf 'mock-input\n' > "$SERVER_DIR/$file"
done
chmod 600 "$SERVER_DIR/ca.key" "$SERVER_DIR/server.key"
printf 'outside certificate sentinel\n' > "$TMP/cert-sentinel"
ln -s "$TMP/cert-sentinel" "$SERVER_DIR/server.crt"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a symlinked server certificate output" >&2
  exit 1
fi
[ "$(cat "$TMP/cert-sentinel")" = "outside certificate sentinel" ]
! grep -q '^x509 ' "$TMP/args.log"

# TLS Auth/TLS-Crypt secret outputs use the same no-follow rule.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
for file in ca.key ca.crt server.key server.csr; do
  printf 'mock-input\n' > "$SERVER_DIR/$file"
done
chmod 600 "$SERVER_DIR/ca.key" "$SERVER_DIR/server.key"
printf 'mock-dhparam 2048\n' > "$SERVER_DIR/dh1024.pem"
printf 'outside TLS key sentinel\n' > "$TMP/tls-sentinel"
ln -s "$TMP/tls-sentinel" "$SERVER_DIR/ta.key"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a symlinked TLS Auth key output" >&2
  exit 1
fi
[ "$(cat "$TMP/tls-sentinel")" = "outside TLS key sentinel" ]
! grep -q '^secret ' "$TMP/args.log"

# A failed extension-file destination check must stop signing before openssl.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
for file in ca.key ca.crt server.key server.csr; do
  printf 'mock-input\n' > "$SERVER_DIR/$file"
done
chmod 600 "$SERVER_DIR/ca.key" "$SERVER_DIR/server.key"
printf 'outside extension sentinel\n' > "$TMP/ext-sentinel"
rm -f "$TMP/openssl-ext.cnf"
ln -s "$TMP/ext-sentinel" "$TMP/openssl-ext.cnf"
: > "$TMP/args.log"
if run_server; then
  echo "OpenVPN accepted a symlinked extension-file output" >&2
  exit 1
fi
[ "$(cat "$TMP/ext-sentinel")" = "outside extension sentinel" ]
! grep -q '^x509 ' "$TMP/args.log"
echo "OpenVPN certificate store and generated-file no-follow regression: PASS"

# The client CSR path uses the same trusted-directory and leaf checks.
rm -rf "$TMP/storage/client"
mkdir -p "$TMP/external-client-store"
printf 'outside client store sentinel\n' > "$TMP/external-client-store/sentinel"
ln -s "$TMP/external-client-store" "$TMP/storage/client"
: > "$TMP/args.log"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_csr -n client-test >/dev/null 2>&1; then
  echo "OpenVPN accepted a symlinked client certificate directory" >&2
  exit 1
fi
[ "$(cat "$TMP/external-client-store/sentinel")" = "outside client store sentinel" ]
[ ! -e "$TMP/external-client-store/client.key" ]

rm -f "$TMP/storage/client"
mkdir -p "$TMP/storage/client"
printf 'outside client key sentinel\n' > "$TMP/client-key-sentinel"
ln -s "$TMP/client-key-sentinel" "$TMP/storage/client/client.key"
: > "$TMP/args.log"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_csr -n client-test >/dev/null 2>&1; then
  echo "OpenVPN accepted a symlinked client private-key output" >&2
  exit 1
fi
[ "$(cat "$TMP/client-key-sentinel")" = "outside client key sentinel" ]
! grep -q '^genrsa ' "$TMP/args.log"

# client_sign must reject a symlinked input CSR and output certificate.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
for file in ca.key ca.crt; do
  printf 'mock-input\n' > "$SERVER_DIR/$file"
done
chmod 600 "$SERVER_DIR/ca.key"
printf 'outside CSR input sentinel\n' > "$TMP/external-csr"
ln -s "$TMP/external-csr" "$TMP/unsafe-client.csr"
if PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign -f "$TMP/unsafe-client.csr" >/dev/null 2>&1; then
  echo "OpenVPN accepted a symlinked client-sign CSR input" >&2
  exit 1
fi
[ "$(cat "$TMP/external-csr")" = "outside CSR input sentinel" ]

printf 'safe client signing request\n' > "$TMP/safe-client.csr"
printf 'outside client certificate sentinel\n' > "$TMP/external-client-crt"
ln -s "$TMP/external-client-crt" "$TMP/safe-client.crt"
: > "$TMP/args.log"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_sign -f "$TMP/safe-client.csr" >/dev/null 2>&1; then
  echo "OpenVPN accepted a symlinked client-sign certificate output" >&2
  exit 1
fi
[ "$(cat "$TMP/external-client-crt")" = "outside client certificate sentinel" ]
! grep -q '^x509 ' "$TMP/args.log"

# Standalone client_sign can reuse a legacy readable CA key. Repair it before
# OpenSSL consumes it; a successful signature must leave the key private.
rm -f "$TMP/openssl-ext.cnf" "$TMP/safe-client.crt"
chmod 644 "$SERVER_DIR/ca.key"
[ "$(stat -c '%a' "$SERVER_DIR/ca.key")" = "644" ]
: > "$TMP/args.log"
OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_sign -f "$TMP/safe-client.csr" >/dev/null 2>&1
[ "$(stat -c '%a' "$SERVER_DIR/ca.key")" = "600" ]
[ -s "$TMP/safe-client.crt" ]
grep -q '^x509 ' "$TMP/args.log"

# Failure to restrict a legacy CA key must stop before OpenSSL signing.
printf 'second safe client signing request\n' > "$TMP/fail-client.csr"
chmod 644 "$SERVER_DIR/ca.key"
: > "$TMP/args.log"
if MOCK_CHMOD_FAIL_FILE=ca.key OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_sign -f "$TMP/fail-client.csr" >/dev/null 2>&1; then
  echo "OpenVPN signed a client request after CA-key chmod failed" >&2
  exit 1
fi
[ "$(stat -c '%a' "$SERVER_DIR/ca.key")" = "644" ]
[ ! -e "$TMP/fail-client.crt" ]
! grep -q '^x509 ' "$TMP/args.log"

# A public CSR may be read from shared sticky /tmp, but its adjacent
# certificate output must never be written there by a privileged signer.
rm -f "$STICKY_CSR" "$STICKY_CRT"
printf 'uploaded CSR in shared tmp\n' > "$STICKY_CSR"
: > "$TMP/args.log"
if OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" PATH="$TMP/bin:$PATH" \
  bash "$TMP/openvpn-cert-test.sh" client_sign -f "$STICKY_CSR" >/dev/null 2>&1; then
  echo "OpenVPN accepted a certificate output in shared sticky /tmp" >&2
  exit 1
fi
[ -s "$STICKY_CSR" ]
[ ! -e "$STICKY_CRT" ]
! grep -q '^x509 ' "$TMP/args.log"
echo "OpenVPN shared-sticky output directory rejection: PASS"
echo "OpenVPN client path and client-sign no-follow regression: PASS"
echo "OpenVPN standalone CA-key permission repair and failure regression: PASS"

# Certificate signing must never stream partial output into the live file or
# delete the last-good certificate when OpenSSL fails or emits invalid data.
reset_client_sign_fixture()
{
	rm -rf "$SERVER_DIR"
	mkdir -p "$SERVER_DIR"
	printf 'mock-ca-key\n' > "$SERVER_DIR/ca.key"
	printf 'mock-ca-certificate\n' > "$SERVER_DIR/ca.crt"
	chmod 600 "$SERVER_DIR/ca.key"
	printf 'safe signing request\n' > "$SERVER_DIR/preserve-client.csr"
	printf 'last-good certificate\n' > "$SERVER_DIR/preserve-client.crt"
	chmod 640 "$SERVER_DIR/preserve-client.crt"
}

assert_no_certificate_stage_leak()
{
	if find "$SERVER_DIR" -maxdepth 1 -type d -name '.*.cert.*' -print | grep -q .; then
		echo "OpenVPN certificate staging directory leaked" >&2
		exit 1
	fi
}

assert_no_extension_stage_leak()
{
	if find "$TMP" -maxdepth 1 -type d -name '.openssl-ext.cnf.cert.*' -print | grep -q .; then
		echo "OpenVPN extension-file staging directory leaked" >&2
		exit 1
	fi
}

# CA serial state is durable across separate client-sign operations. Resetting
# the serial file after each successful signature would reuse serial numbers.
reset_client_sign_fixture
OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null
[ "$(cat "$SERVER_DIR/ca.srl")" = "01" ]
printf 'second signing request\n' > "$SERVER_DIR/second-client.csr"
OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/second-client.csr" >/dev/null
[ "$(cat "$SERVER_DIR/ca.srl")" = "02" ]
[ -s "$SERVER_DIR/preserve-client.crt" ]
[ -s "$SERVER_DIR/second-client.crt" ]

# The signer must reject an unsafe CA serial leaf before OpenSSL follows it.
reset_client_sign_fixture
printf 'serial-victim\n' > "$TMP/serial-victim"
ln -s "$TMP/serial-victim" "$SERVER_DIR/ca.srl"
: > "$TMP/args.log"
if OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected symlinked CA serial file to be rejected" >&2
	exit 1
fi
[ "$(cat "$TMP/serial-victim")" = "serial-victim" ]
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
! grep -q '^x509 .* -CAcreateserial' "$TMP/args.log"

# Certificate signing must never stream partial output into the live file or
# delete the last-good certificate when OpenSSL fails or emits invalid data.
reset_client_sign_fixture
if MOCK_OPENSSL_FAIL_COMMAND=x509 OPENSSL_ARGS_LOG="$TMP/args.log" \
	OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected signing failure to propagate while preserving the existing certificate" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ "$(stat -c '%a' "$SERVER_DIR/preserve-client.crt")" = "640" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
assert_no_certificate_stage_leak

reset_client_sign_fixture
if MOCK_OPENSSL_EMPTY_COMMAND=x509 OPENSSL_ARGS_LOG="$TMP/args.log" \
	OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected empty signer output to be rejected" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ "$(stat -c '%a' "$SERVER_DIR/preserve-client.crt")" = "640" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
assert_no_certificate_stage_leak

reset_client_sign_fixture
if MOCK_OPENSSL_INVALID_CERT=1 OPENSSL_ARGS_LOG="$TMP/args.log" \
	OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected malformed signer output to be rejected" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ "$(stat -c '%a' "$SERVER_DIR/preserve-client.crt")" = "640" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
assert_no_certificate_stage_leak

reset_client_sign_fixture
if MOCK_CHMOD_FAIL_FILE=certificate.pem OPENSSL_ARGS_LOG="$TMP/args.log" \
	OPENSSL_MODE_LOG="$TMP/modes.log" PATH="$TMP/bin:$PATH" \
	bash "$TMP/openvpn-cert-test.sh" client_sign -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected staging certificate chmod failure to abort publication" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
assert_no_certificate_stage_leak

# A destination that changes while the signer runs is not overwritten by a
# candidate generated against the earlier identity snapshot.
reset_client_sign_fixture
if MOCK_OPENSSL_REPLACE_TARGET="$SERVER_DIR/preserve-client.crt" \
	OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "OpenVPN overwrote a concurrently replaced certificate destination" >&2
	exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "concurrent replacement" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
assert_no_certificate_stage_leak

# A CSR replaced while OpenSSL is running must not be signed/published over
# the last-good certificate and, critically, the replacement must not be
# unlinked by the privileged post-sign cleanup.
reset_client_sign_fixture
if MOCK_OPENSSL_REPLACE_TARGET="$SERVER_DIR/preserve-client.csr" \
   OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
   PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
   -f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
  echo "OpenVPN accepted a signing-request replacement during certificate signing" >&2
  exit 1
fi
[ "$(cat "$SERVER_DIR/preserve-client.csr")" = "concurrent replacement" ]
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
assert_no_certificate_stage_leak
echo "OpenVPN preserves replaced signing requests and last-good certificates: PASS"

# Successful replacement is a sibling-file rename, preserves the old mode,
# and does not pass the live destination directly to OpenSSL.
reset_client_sign_fixture
: > "$TMP/args.log"
OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/preserve-client.csr" >/dev/null
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "mock-x509" ]
[ "$(stat -c '%a' "$SERVER_DIR/preserve-client.crt")" = "640" ]
[ ! -e "$SERVER_DIR/preserve-client.csr" ]
! grep -F -- "-out $SERVER_DIR/preserve-client.crt " "$TMP/args.log"
assert_no_certificate_stage_leak


# A destination directory created after the final identity check must not
# receive a certificate as an unintended child file.
reset_client_sign_fixture
raced_csr="$SERVER_DIR/raced-client.csr"
raced_certificate="$SERVER_DIR/raced-client.crt"
printf 'race signing request\n' > "$raced_csr"
if MOCK_MV_RACE_TARGET="$raced_certificate" \
	OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$raced_csr" >/dev/null 2>&1; then
	echo "OpenVPN published a certificate inside a directory raced into its destination" >&2
	exit 1
fi
[ -d "$raced_certificate" ]
[ ! -e "$raced_certificate/certificate.pem" ]
[ -s "$raced_csr" ]
assert_no_certificate_stage_leak
rmdir "$raced_certificate"

# A previously absent certificate is published with the default private mode.
rm -f "$SERVER_DIR/new-client.crt"
printf 'new signing request\n' > "$SERVER_DIR/new-client.csr"
OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/new-client.csr" >/dev/null
[ "$(cat "$SERVER_DIR/new-client.crt")" = "mock-x509" ]
[ "$(stat -c '%a' "$SERVER_DIR/new-client.crt")" = "600" ]
assert_no_certificate_stage_leak

# Extension configuration must keep its last-good contents when a writer
# emits partial data and then fails. The old rm-then-cat writer lost this file.
reset_client_sign_fixture
printf 'last-good extension configuration\n' > "$TMP/openssl-ext.cnf"
: > "$TMP/args.log"
if MOCK_CAT_FAIL=1 OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "Expected partial extension-file write to abort signing" >&2
	exit 1
fi
[ "$(cat "$TMP/openssl-ext.cnf")" = "last-good extension configuration" ]
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
! grep -q '^x509 ' "$TMP/args.log"
assert_no_certificate_stage_leak
assert_no_extension_stage_leak

# Successful extension replacement publishes complete private contents via
# a sibling rename and leaves no temporary directory behind.
reset_client_sign_fixture
printf 'old extension configuration\n' > "$TMP/openssl-ext.cnf"
OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/preserve-client.csr" >/dev/null
[ "$(stat -c '%a' "$TMP/openssl-ext.cnf")" = "600" ]
grep -Fxq '[ server ]' "$TMP/openssl-ext.cnf"
grep -Fxq 'extendedKeyUsage=serverAuth' "$TMP/openssl-ext.cnf"
grep -Fxq '[ client ]' "$TMP/openssl-ext.cnf"
grep -Fxq 'extendedKeyUsage=clientAuth' "$TMP/openssl-ext.cnf"
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "mock-x509" ]
assert_no_certificate_stage_leak
assert_no_extension_stage_leak


# The extension configuration destination is also revalidated before rename;
# a directory created at dispatch must not turn mv into a successful container move.
reset_client_sign_fixture
rm -f "$TMP/openssl-ext.cnf"
: > "$TMP/args.log"
if MOCK_MV_RACE_TARGET="$TMP/openssl-ext.cnf" \
	OPENSSL_ARGS_LOG="$TMP/args.log" OPENSSL_MODE_LOG="$TMP/modes.log" \
	PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client_sign \
	-f "$SERVER_DIR/preserve-client.csr" >/dev/null 2>&1; then
	echo "OpenVPN accepted an extension-file destination directory race" >&2
	exit 1
fi
[ -d "$TMP/openssl-ext.cnf" ]
[ ! -e "$TMP/openssl-ext.cnf/openssl_ext.cnf" ]
[ -s "$SERVER_DIR/preserve-client.csr" ]
[ "$(cat "$SERVER_DIR/preserve-client.crt")" = "last-good certificate" ]
! grep -q '^x509 ' "$TMP/args.log"
assert_no_extension_stage_leak
rmdir "$TMP/openssl-ext.cnf"

echo "OpenVPN certificate signing rollback, identity fence and atomic publication regression: PASS"

# Client orchestration must not continue after CSR generation fails.
rm -rf "$TMP/storage/client"
rm -f "$TMP/openssl-ext.cnf"
if OPENSSL_MODE_LOG="$TMP/modes.log" MOCK_OPENSSL_FAIL_COMMAND=req PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" client -n client-test >/dev/null 2>&1; then
	echo "Expected failed client CSR generation to abort client signing" >&2
	exit 1
fi
[ ! -e "$TMP/storage/client/client.csr" ]
[ ! -e "$TMP/storage/client/client.crt" ]
[ ! -s "$OPENVPN_MKTEMP_LOG" ] || {
	echo "OpenVPN certificate generator invoked the unavailable mktemp applet" >&2
	exit 1
}
# Concurrent server certificate requests share the same CA and serial
# number files. The fake crypto tool holds a short critical section so this
# fixture detects any overlap if the script fails to hold its lock throughout.
rm -rf "$SERVER_DIR"
mkdir -p "$SERVER_DIR"
rm -f "$TMP/openssl-active" "$TMP/openssl-active.alpha.entered" \
  "$TMP/openssl-active.beta.entered" "$TMP/openssl-overlap.log"
run_server_guard()
{
  guard_token=$1
  MOCK_OPENSSL_GUARD_DIR="$TMP/openssl-active" \
  MOCK_OPENSSL_GUARD_TOKEN="$guard_token" \
  MOCK_OPENSSL_OVERLAP_LOG="$TMP/openssl-overlap.log" \
  OPENSSL_MODE_LOG="$TMP/modes.log" OPENSSL_ARGS_LOG="$TMP/args.log" \
  PATH="$TMP/bin:$PATH" bash "$TMP/openvpn-cert-test.sh" server >/dev/null
}
run_server_guard alpha &
server_a=$!
run_server_guard beta &
server_b=$!
if wait "$server_a"; then :; else
  echo "First concurrent OpenVPN certificate generation failed" >&2
  exit 1
fi
if wait "$server_b"; then :; else
  echo "Second concurrent OpenVPN certificate generation failed" >&2
  exit 1
fi
[ ! -s "$TMP/openssl-overlap.log" ] || {
  echo "OpenVPN certificate generators overlapped against shared CA state" >&2
  exit 1
}
[ ! -d "$TMP/openssl-active" ]
echo "OpenVPN certificate generation lock and concurrency regression: PASS"
echo "OpenVPN TLS-verified source download, private-key permissions and certificate failure propagation regression: PASS"
