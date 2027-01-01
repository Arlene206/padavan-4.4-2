#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
script="$repo_root/trunk/user/wireguard/wireguard.sh"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/wireguard-lifecycle.XXXXXX")
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
bin="$tmp/bin"
mkdir -p "$bin"

# Execute the complete production entrypoint with the optional ash command
# builtin shadowed to simulate firmware built without CONFIG_ASH_CMDCMD.
tested_script="$tmp/wireguard.no-command-builtin.sh"
{
	IFS= read -r wireguard_shebang
	printf '%s\n' "$wireguard_shebang" 'command() { return 127; }'
	sed '1d' "$script"
} < "$script" > "$tested_script"
# Model PID1's sticky shared lock parent and root-private WireGuard child.
# Use zero wait so lock-contention assertions complete deterministically.
WG_TEST_LOCK_PARENT="$tmp/shared-lock-parent"
WG_TEST_LOCK_DIR="$WG_TEST_LOCK_PARENT/wireguard"
mkdir "$WG_TEST_LOCK_PARENT"
chmod 1777 "$WG_TEST_LOCK_PARENT"
mkdir "$WG_TEST_LOCK_DIR"
chmod 700 "$WG_TEST_LOCK_DIR"
WG_TEST_LOCK_FILE="$WG_TEST_LOCK_DIR/lifecycle.lock"
WG_TEST_RUNTIME_AUTH_FILE="$tmp/wireguard.runtime-authorized"
WG_TEST_RUNTIME_AUTH_UID=$(id -u)
WG_TEST_SRC_VALID_MARK_FILE="$tmp/src-valid-mark"
sed -i "s|/var/lock/wireguard/lifecycle.lock|$WG_TEST_LOCK_FILE|; s|^WG_RUNTIME_AUTH_FILE=.*$|WG_RUNTIME_AUTH_FILE=$WG_TEST_RUNTIME_AUTH_FILE|; s|^WG_RUNTIME_AUTH_UID=0$|WG_RUNTIME_AUTH_UID=$WG_TEST_RUNTIME_AUTH_UID|; s|WG_LIFECYCLE_LOCK_WAIT_SECONDS=10|WG_LIFECYCLE_LOCK_WAIT_SECONDS=0|; s|^WG_SRC_VALID_MARK_PATH=.*$|WG_SRC_VALID_MARK_PATH=$WG_TEST_SRC_VALID_MARK_FILE|" "$tested_script"
printf '1\n' > "$WG_TEST_RUNTIME_AUTH_FILE"
chmod 600 "$WG_TEST_RUNTIME_AUTH_FILE"
grep -Fqx "WG_SRC_VALID_MARK_PATH=$WG_TEST_SRC_VALID_MARK_FILE" "$tested_script" || fail "test fixture did not redirect src_valid_mark to its temporary file"
chmod 755 "$tested_script"
script="$tested_script"

fail()
{
	echo "WireGuard lifecycle regression: FAIL: $*" >&2
	exit 1
}

# The runtime authorization fixture must be a two-byte newline-terminated value.
[ "$(stat -c %s "$WG_TEST_RUNTIME_AUTH_FILE")" = 2 ] || fail "runtime authorization fixture has an invalid payload size"
[ "$(sed -n '2p' "$tested_script")" = 'command() { return 127; }' ] || fail "command builtin override was not installed on its own line"

assert_status()
{
	expected=$1
	actual=$2
	if [ "$actual" -ne "$expected" ]; then
		echo "WireGuard lifecycle status context: expected=$expected actual=$actual" >&2
		if [ -f "$WG_TEST_EVENTS" ]; then
			echo "WireGuard lifecycle command events:" >&2
			cat "$WG_TEST_EVENTS" >&2
			grep -n "^WG_SRC_VALID_MARK_PATH=" "$script" >&2 || :
		fi
		for state_file in "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE" "$WG_TEST_CONNMARK_RESTORE_GENERIC" "$WG_TEST_SRC_VALID_MARK_FILE"; do
			if [ -f "$state_file" ]; then
				printf 'state %s: ' "$state_file" >&2
				cat "$state_file" >&2
			else
				printf 'state %s: absent\n' "$state_file" >&2
			fi
		done
		fail "expected status $expected, got $actual"
	fi
}

assert_packet_mark_rules()
{
	for packet_rule_file in "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"; do
		[ -f "$packet_rule_file" ] || fail "WireGuard packet-mark rule is missing: $packet_rule_file"
		[ "$(cat "$packet_rule_file")" -eq 1 ] || fail "WireGuard packet-mark rule is duplicated: $packet_rule_file"
	done
}

assert_key_removed()
{
	[ -f "$WG_TEST_KEY_PATH" ] || fail "private-key staging path was not recorded"
	key_file=$(cat "$WG_TEST_KEY_PATH")
	[ -n "$key_file" ] || fail "private-key staging path is empty"
	[ ! -e "$key_file" ] || fail "private-key staging file was not removed: $key_file"
}

cat > "$bin/nvram" <<'STUB'
#!/bin/sh
[ "$1" = get_checked ] || exit 2
printf '%s\n' "$2" >> "$WG_TEST_NVRAM_LOG"
if [ "$2" = "${WG_TEST_NVRAM_FAIL_KEY-}" ]; then
	exit "${WG_TEST_NVRAM_FAIL_STATUS:-1}"
fi
case "$2" in
	wireguard_localip) printf '%s\n' "${WG_TEST_LOCALIP-10.7.0.2/24}" ;;
	wireguard_localkey) printf '%s\n' "${WG_TEST_LOCALKEY-test-private-key}" ;;
	wireguard_peerkey) printf '%s\n' "${WG_TEST_PEERKEY-test-peer-key}" ;;
	wireguard_peerip) printf '%s\n' "${WG_TEST_PEERIP-203.0.113.10:51820}" ;;
	*) exit 1 ;;
esac
STUB

cat > "$bin/ip" <<'STUB'
#!/bin/sh
printf 'ip %s\n' "$*" >> "$WG_TEST_EVENTS"
# Match this probe by argv elements, not the IFS-joined $* used below.
if [ "$1" = link ] && [ "$2" = show ] && [ "$3" = dev ] && [ "$4" = wg0 ]; then
	if [ -f "$WG_TEST_IP_SHOW_STATUS_FILE" ]; then
		exit "$(cat "$WG_TEST_IP_SHOW_STATUS_FILE")"
	fi
	[ -f "$WG_TEST_INTERFACE" ] && exit 0
	exit 1
fi
case "$*" in
	-o\ -4\ address\ show\ dev\ wg0)
		printf '8: wg0 inet %s scope global wg0\n' "${WG_TEST_LOCALIP-10.7.0.2/24}"
		exit 0
		;;
	-4\ route\ show\ table\ *)
		status=${WG_TEST_IP_ROUTE_SHOW_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		table=$5
		if [ "${WG_TEST_OCCUPIED_TABLE-}" = "$table" ] && [ -n "${WG_TEST_OCCUPIED_TABLE-}" ]; then
			echo "198.51.100.0/24 dev eth0"
		fi
		if [ -f "$WG_TEST_ROUTE_TABLE" ] && [ "$(cat "$WG_TEST_ROUTE_TABLE")" = "$table" ]; then
			echo "default dev wg0 scope link"
		fi
		exit 0
		;;
	-4\ route\ add\ default\ dev\ wg0\ table\ *)
		status=${WG_TEST_IP_ROUTE_ADD_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		printf '%s\n' "$8" > "$WG_TEST_ROUTE_TABLE"
		exit 0
		;;
	-4\ route\ del\ default\ dev\ wg0\ table\ *)
		status=${WG_TEST_IP_ROUTE_DEL_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		[ -f "$WG_TEST_ROUTE_TABLE" ] && [ "$(cat "$WG_TEST_ROUTE_TABLE")" = "$8" ] || exit 1
		rm -f "$WG_TEST_ROUTE_TABLE"
		exit 0
		;;
	-4\ rule\ show)
		if [ -f "$WG_TEST_ROUTE_RULE" ]; then
			mark=$(cat "$WG_TEST_ROUTE_RULE")
			pref=$((10000 + mark - 51820))
			mark_hex=$(printf '0x%x' "$mark")
			printf '%s: not from all fwmark %s lookup %s\n' "$pref" "$mark_hex" "$mark"
		fi
		if [ -f "$WG_TEST_SUPPRESS_RULE" ]; then
			mark=$(cat "$WG_TEST_SUPPRESS_RULE")
			pref=$((10000 + mark - 51820 + 1))
			printf '%s: from all lookup main suppress_prefixlength 0\n' "$pref"
		fi
		if [ -f "$WG_TEST_FOREIGN_RULE" ]; then
			cat "$WG_TEST_FOREIGN_RULE" >> "$WG_TEST_EVENTS"
			cat "$WG_TEST_FOREIGN_RULE"
		fi
		exit 0
		;;
	-4\ rule\ add\ pref\ *\ not\ fwmark\ *\ table\ *)
		status=${WG_TEST_IP_RULE_ADD_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		printf '%s\n' "$8" > "$WG_TEST_ROUTE_RULE"
		exit 0
		;;
	-4\ rule\ add\ pref\ *\ table\ main\ suppress_prefixlength\ 0)
		status=${WG_TEST_IP_SUPPRESS_ADD_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		printf '%s\n' "$(cat "$WG_TEST_ROUTE_MARK")" > "$WG_TEST_SUPPRESS_RULE"
		exit 0
		;;
	-4\ rule\ del\ pref\ *)
		status=${WG_TEST_IP_RULE_DEL_STATUS:-0}
		pref=$5
		if [ -f "$WG_TEST_SUPPRESS_RULE" ]; then
			mark=$(cat "$WG_TEST_SUPPRESS_RULE")
			suppress_pref=$((10000 + mark - 51820 + 1))
			if [ "$pref" -eq "$suppress_pref" ]; then
				status=${WG_TEST_IP_SUPPRESS_DEL_STATUS:-$status}
			fi
		fi
		[ "$status" -eq 0 ] || exit "$status"
		if [ -f "$WG_TEST_ROUTE_RULE" ]; then
			mark=$(cat "$WG_TEST_ROUTE_RULE")
			[ "$pref" -ne $((10000 + mark - 51820)) ] || rm -f "$WG_TEST_ROUTE_RULE"
		fi
		if [ -f "$WG_TEST_SUPPRESS_RULE" ]; then
			mark=$(cat "$WG_TEST_SUPPRESS_RULE")
			[ "$pref" -ne $((10000 + mark - 51820 + 1)) ] || rm -f "$WG_TEST_SUPPRESS_RULE"
		fi
		exit 0
		;;
	"link add dev wg0 type wireguard")
		status=${WG_TEST_IP_ADD_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		: > "$WG_TEST_INTERFACE"
		exit 0
		;;
	"link set dev wg0 mtu 1420")
		exit "${WG_TEST_IP_MTU_STATUS:-0}"
		;;
	address\ replace\ *\ dev\ wg0)
		exit "${WG_TEST_IP_ADDRESS_STATUS:-0}"
		;;
	"link set dev wg0 up")
		exit "${WG_TEST_IP_UP_STATUS:-0}"
		;;
	"link del dev wg0")
		status=${WG_TEST_IP_DEL_STATUS:-0}
		[ "$status" -eq 0 ] || exit "$status"
		rm -f "$WG_TEST_INTERFACE"
		exit 0
		;;
	*)
		echo "unexpected ip invocation: $*" >&2
		exit 90
		;;
esac
STUB

cat > "$bin/wg" <<'STUB'
#!/bin/sh
printf 'wg %s\n' "$*" >> "$WG_TEST_EVENTS"
[ "$2" = wg0 ] || exit 2
if [ "$1" = show ]; then
	case "$3" in
		fwmark)
			if [ -f "$WG_TEST_ROUTE_MARK" ]; then cat "$WG_TEST_ROUTE_MARK"; else echo off; fi
			exit 0
			;;
		allowed-ips)
			echo "test-peer 0.0.0.0/0"
			exit 0
			;;
	 esac
	exit 2
fi
[ "$1" = set ] || exit 2
if [ "$3" = fwmark ]; then
	status=${WG_TEST_WG_FWMARK_STATUS:-0}
	[ "$status" -eq 0 ] || exit "$status"
	printf '%s\n' "$4" > "$WG_TEST_ROUTE_MARK"
	exit 0
fi
if [ "$3" = private-key ]; then
	key_file=$4
	[ -f "$key_file" ] || exit 91
	[ "$(stat -c %a "$key_file")" = 600 ] || exit 92
	[ "$(cat "$key_file")" = "$WG_TEST_LOCALKEY" ] || exit 93
	printf '%s\n' "$key_file" > "$WG_TEST_KEY_PATH"
	exit "${WG_TEST_WG_KEY_STATUS:-0}"
fi
[ "$3" = peer ] || exit 2
exit "${WG_TEST_WG_PEER_STATUS:-0}"
STUB

cat > "$bin/iptables" <<'STUB'
#!/bin/sh
printf 'iptables %s\n' "$*" >> "$WG_TEST_EVENTS"
case "$*" in
	-t\ nat\ *) rule_file=$WG_TEST_FIREWALL; rule_kind=NAT ;;
	-t\ raw\ *) rule_file=$WG_TEST_RAW_FILTER; rule_kind=RAW ;;
	-t\ mangle\ *POSTROUTING*--save-mark*) rule_file=$WG_TEST_CONNMARK_SAVE; rule_kind=SAVE ;;
	-t\ mangle\ *PREROUTING*--restore-mark*)
		case " $* " in
			*" -m connmark --mark "*) rule_file=$WG_TEST_CONNMARK_RESTORE; rule_kind=RESTORE ;;
			*) rule_file=$WG_TEST_CONNMARK_RESTORE_GENERIC; rule_kind=RESTORE_GENERIC ;;
		esac
		;;
	*) echo "unexpected iptables invocation: $*" >&2; exit 90 ;;
esac
if [ -f "$rule_file" ]; then
	count=$(cat "$rule_file")
else
	count=0
fi
case " $* " in
	*" -C "*)
		[ "$count" -gt 0 ] && exit 0
		exit 1
		;;
	*" -A "*)
		case "$rule_kind" in
			NAT) status=${WG_TEST_IPTABLES_NAT_ADD_STATUS:-${WG_TEST_IPTABLES_ADD_STATUS:-0}} ;;
			RAW) status=${WG_TEST_IPTABLES_RAW_ADD_STATUS:-${WG_TEST_IPTABLES_ADD_STATUS:-0}} ;;
			SAVE) status=${WG_TEST_IPTABLES_SAVE_ADD_STATUS:-${WG_TEST_IPTABLES_ADD_STATUS:-0}} ;;
			RESTORE|RESTORE_GENERIC) status=${WG_TEST_IPTABLES_RESTORE_ADD_STATUS:-${WG_TEST_IPTABLES_ADD_STATUS:-0}} ;;
		esac
		[ "$status" -eq 0 ] || exit "$status"
		count=$((count + 1))
		printf '%s\n' "$count" > "$rule_file"
		exit 0
		;;
	*" -D "*)
		case "$rule_kind" in
			NAT) status=${WG_TEST_IPTABLES_NAT_DEL_STATUS:-${WG_TEST_IPTABLES_DEL_STATUS:-0}} ;;
			RAW) status=${WG_TEST_IPTABLES_RAW_DEL_STATUS:-${WG_TEST_IPTABLES_DEL_STATUS:-0}} ;;
			SAVE) status=${WG_TEST_IPTABLES_SAVE_DEL_STATUS:-${WG_TEST_IPTABLES_DEL_STATUS:-0}} ;;
			RESTORE|RESTORE_GENERIC) status=${WG_TEST_IPTABLES_RESTORE_DEL_STATUS:-${WG_TEST_IPTABLES_DEL_STATUS:-0}} ;;
		esac
		[ "$status" -eq 0 ] || exit "$status"
		[ "$count" -gt 0 ] || exit 1
		count=$((count - 1))
		if [ "$count" -eq 0 ]; then
			rm -f "$rule_file"
		else
			printf '%s\n' "$count" > "$rule_file"
		fi
		exit 0
		;;
esac
exit 2
STUB

cat > "$bin/iptables-save" <<'STUB'
#!/bin/sh
printf 'iptables-save %s\n' "$*" >> "$WG_TEST_EVENTS"
if [ "${WG_TEST_IPTABLES_SAVE_STATUS:-0}" -ne 0 ]; then
	exit "$WG_TEST_IPTABLES_SAVE_STATUS"
fi
case "$*" in
	-t\ mangle)
		if [ -f "$WG_TEST_CONNMARK_SAVE" ] && [ "$(cat "$WG_TEST_CONNMARK_SAVE")" -gt 0 ]; then
			printf '%s\n' "-A POSTROUTING -m mark --mark ${WG_TEST_PACKET_MARK:-51820} -p udp -j CONNMARK --save-mark"
		fi
		if [ -f "$WG_TEST_CONNMARK_RESTORE" ] && [ "$(cat "$WG_TEST_CONNMARK_RESTORE")" -gt 0 ]; then
			printf '%s\n' "-A PREROUTING -p udp -m connmark --mark ${WG_TEST_PACKET_MARK:-51820} -j CONNMARK --restore-mark"
		fi
		if [ -f "$WG_TEST_CONNMARK_RESTORE_GENERIC" ] && [ "$(cat "$WG_TEST_CONNMARK_RESTORE_GENERIC")" -gt 0 ]; then
			printf '%s\n' '-A PREROUTING -p udp -j CONNMARK --restore-mark'
		fi
		;;
	-t\ raw)
		if [ -f "$WG_TEST_RAW_FILTER" ] && [ "$(cat "$WG_TEST_RAW_FILTER")" -gt 0 ]; then
			printf '%s\n' "-A PREROUTING ! -i wg0 -d ${WG_TEST_LOCALIP:-10.7.0.2/24} -m addrtype ! --src-type LOCAL -j DROP"
		fi
		;;
	*) echo "unexpected iptables-save invocation: $*" >&2; exit 90 ;;
esac
exit 0
STUB

cat > "$bin/grep" <<'STUB'
#!/bin/sh
# Do not append an audit command to the very event log it is inspecting.
# Otherwise fixed-string negative assertions match their own grep arguments.
wg_grep_log_event=1
for wg_grep_arg do
	if [ "$wg_grep_arg" = "$WG_TEST_EVENTS" ]; then
		wg_grep_log_event=0
		break
	fi
done
if [ "$wg_grep_log_event" -eq 1 ]; then
	printf 'grep %s\n' "$*" >> "$WG_TEST_EVENTS"
fi
status=0
case "$*" in
	*"-E ^10000:"*) status=${WG_TEST_GREP_PRIMARY_CAPTURE_STATUS:-0} ;;
	*"-E ^10001:"*) status=${WG_TEST_GREP_SUPPRESS_CAPTURE_STATUS:-0} ;;
	*"-Ev ^10000:"*) status=${WG_TEST_GREP_PRIMARY_OWNER_STATUS:-0} ;;
	*"-Ev ^10001:"*) status=${WG_TEST_GREP_SUPPRESS_OWNER_STATUS:-0} ;;
	*"^default .*dev wg0"*) status=${WG_TEST_GREP_ROUTE_CLEANUP_STATUS:-0} ;;
	*"lookup 51820"*) status=${WG_TEST_GREP_ROUTE_STATUS:-0} ;;
esac
[ "$status" -eq 0 ] || exit "$status"
exec /bin/grep "$@"
STUB

cat > "$bin/logger" <<'STUB'
#!/bin/sh
printf 'logger %s\n' "$*" >> "$WG_TEST_EVENTS"
exit 0
STUB

cat > "$bin/mkdir" <<'STUB'
#!/bin/sh
case "$1" in
	/tmp/wireguard-privatekey.*)
		/bin/mkdir "$@" || exit $?
		printf '%s/privatekey\n' "$1" > "$WG_TEST_KEY_PATH"
		;;
	*)
		exec /bin/mkdir "$@"
		;;
esac
STUB

chmod 755 "$bin/"*
# Exercise a multi-entry PATH with a trailing empty component (POSIX means ".").
export PATH="$bin:$PATH:"
export WG_TEST_INTERFACE="$tmp/interface"
export WG_TEST_FIREWALL="$tmp/firewall"
export WG_TEST_RAW_FILTER="$tmp/raw-filter"
export WG_TEST_CONNMARK_SAVE="$tmp/connmark-save"
export WG_TEST_CONNMARK_RESTORE="$tmp/connmark-restore"
export WG_TEST_CONNMARK_RESTORE_GENERIC="$tmp/connmark-restore-generic"
export WG_TEST_PACKET_MARK=51820
export WG_TEST_SRC_VALID_MARK_FILE
export WG_TEST_ROUTE_TABLE="$tmp/route-table"
export WG_TEST_ROUTE_MARK="$tmp/route-mark"
export WG_TEST_ROUTE_RULE="$tmp/route-rule"
export WG_TEST_SUPPRESS_RULE="$tmp/suppress-rule"
export WG_TEST_FOREIGN_RULE="$tmp/foreign-rule"
export WG_TEST_EVENTS="$tmp/events"
export WG_TEST_IP_SHOW_STATUS_FILE="$tmp/ip-show-status"
export WG_TEST_KEY_PATH="$tmp/key-path"
export WG_TEST_NVRAM_LOG="$tmp/nvram.log"
export WG_TEST_LOCK_FILE
export WG_TEST_NVRAM_FAIL_KEY= WG_TEST_NVRAM_FAIL_STATUS=0
export WG_TEST_LOCALKEY="test-private-key"
export WG_TEST_IP_ADD_STATUS=0 WG_TEST_IP_MTU_STATUS=0
export WG_TEST_IP_ADDRESS_STATUS=0 WG_TEST_IP_UP_STATUS=0 WG_TEST_IP_DEL_STATUS=0
export WG_TEST_IPTABLES_ADD_STATUS=0 WG_TEST_IPTABLES_DEL_STATUS=0
export WG_TEST_WG_KEY_STATUS=0 WG_TEST_WG_PEER_STATUS=0
printf '0\n' > "$WG_TEST_SRC_VALID_MARK_FILE"

set_firewall_count()
{
	printf '%s\n' "$1" > "$WG_TEST_FIREWALL"
}

check_nvram_read_failure()
{
	failed_key=$1
	expected_status=$2
	expected_reads=$3
	: > "$WG_TEST_EVENTS"
	: > "$WG_TEST_NVRAM_LOG"
	rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
	if WG_TEST_NVRAM_FAIL_KEY="$failed_key" WG_TEST_NVRAM_FAIL_STATUS="$expected_status" /bin/sh "$script" start; then
		status=0
	else
		status=$?
	fi
	assert_status "$expected_status" "$status"
	[ "$(cat "$WG_TEST_NVRAM_LOG")" = "$expected_reads" ] || fail "unexpected NVRAM read sequence for $failed_key: $(cat "$WG_TEST_NVRAM_LOG")"
	[ ! -e "$WG_TEST_INTERFACE" ] || fail "$failed_key read failure created wg0"
	[ ! -e "$WG_TEST_FIREWALL" ] || fail "$failed_key read failure changed NAT rules"
	[ ! -e "$WG_TEST_KEY_PATH" ] || fail "$failed_key read failure staged a private key"
}

# Every required setting read is status-bearing and must abort before setup.
check_nvram_read_failure wireguard_localip 41 "wireguard_localip"
check_nvram_read_failure wireguard_localkey 42 "$(printf 'wireguard_localip\nwireguard_localkey')"
check_nvram_read_failure wireguard_peerkey 43 "$(printf 'wireguard_localip\nwireguard_localkey\nwireguard_peerkey')"
check_nvram_read_failure wireguard_peerip 44 "$(printf 'wireguard_localip\nwireguard_localkey\nwireguard_peerkey\nwireguard_peerip')"
: > "$WG_TEST_NVRAM_LOG"


sh -n "$script"
# The read-only status command distinguishes present, absent and
# uninspectable interface state without changing firewall, NVRAM or key files.
: > "$WG_TEST_EVENTS"
: > "$WG_TEST_NVRAM_LOG"
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH" "$WG_TEST_IP_SHOW_STATUS_FILE"
if /bin/sh "$script" status; then status=0; else status=$?; fi
if [ "$status" -ne 3 ]; then
	echo "status probe events: $(cat "$WG_TEST_EVENTS")" >&2
fi
assert_status 3 "$status"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "status changed firewall state while absent"
[ ! -e "$WG_TEST_KEY_PATH" ] || fail "status staged a private key while absent"
[ ! -s "$WG_TEST_NVRAM_LOG" ] || fail "status read NVRAM instead of checking the managed interface"

: > "$WG_TEST_INTERFACE"
if /bin/sh "$script" status; then status=0; else status=$?; fi
assert_status 0 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "status changed the present WireGuard interface"

printf '2\n' > "$WG_TEST_IP_SHOW_STATUS_FILE"
if /bin/sh "$script" status; then status=0; else status=$?; fi
rm -f "$WG_TEST_IP_SHOW_STATUS_FILE"
assert_status 4 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "unknown status changed the WireGuard interface"

: > "$WG_TEST_EVENTS"
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"

# Earlier failing-start fixtures have already created the persistent lock inode.
# Remove it here so the next action specifically exercises symlink rejection.
rm -f "$WG_TEST_LOCK_FILE"

# A non-sticky shared parent must not be accepted.
chmod 755 "$WG_TEST_LOCK_PARENT"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "non-sticky lock parent allowed interface creation"
chmod 1777 "$WG_TEST_LOCK_PARENT"

# The private child must be exactly 0700.
chmod 755 "$WG_TEST_LOCK_DIR"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "permissive private lock directory allowed interface creation"
chmod 700 "$WG_TEST_LOCK_DIR"

# A pre-created file squatting on the private child name must fail closed.
mv "$WG_TEST_LOCK_DIR" "$tmp/wireguard-lock-dir-real"
printf 'squat\n' > "$WG_TEST_LOCK_DIR"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "pre-created lock directory file allowed interface creation"
rm -f "$WG_TEST_LOCK_DIR"
mv "$tmp/wireguard-lock-dir-real" "$WG_TEST_LOCK_DIR"

# A symlinked private child must fail closed.
mv "$WG_TEST_LOCK_DIR" "$tmp/wireguard-lock-dir-real"
ln -s "$tmp/wireguard-lock-dir-real" "$WG_TEST_LOCK_DIR"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "symlinked private lock directory allowed interface creation"
rm -f "$WG_TEST_LOCK_DIR"
mv "$tmp/wireguard-lock-dir-real" "$WG_TEST_LOCK_DIR"

# A symlink lock must be rejected without touching its target or the tunnel.
WG_TEST_LOCK_VICTIM="$tmp/lock-victim"
echo sentinel > "$WG_TEST_LOCK_VICTIM"
ln -s "$WG_TEST_LOCK_VICTIM" "$WG_TEST_LOCK_FILE"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ "$(cat "$WG_TEST_LOCK_VICTIM")" = "sentinel" ] || fail "symlinked lock target was modified"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "unsafe lock path allowed interface creation"
rm -f "$WG_TEST_LOCK_FILE" "$WG_TEST_LOCK_VICTIM"
echo "WireGuard lifecycle lock rejects shared-dir squatting and unsafe parents: PASS"

# A generic UDP connmark-restore rule may belong to another routing consumer.
# Keep it present while WireGuard installs and removes its mark-scoped rule.
printf '1\n' > "$WG_TEST_CONNMARK_RESTORE_GENERIC"

# Startup proves the daemon commands succeeded, writes a 0600 private key,
# creates one NAT rule, and deletes the staged key immediately afterwards.
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "successful start did not create wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "successful start did not add NAT rule"
assert_packet_mark_rules
[ "$(cat "$WG_TEST_SRC_VALID_MARK_FILE")" = 1 ] || fail "src_valid_mark was not enabled"
[ -f "$WG_TEST_LOCK_FILE" ] || fail "lifecycle lock file was not created"
[ "$(stat -c %a "$WG_TEST_LOCK_FILE")" = 600 ] || fail "lifecycle lock file mode is not 0600"
[ "$(stat -c %h "$WG_TEST_LOCK_FILE")" = 1 ] || fail "lifecycle lock file has unexpected hard links"
[ -f "$WG_TEST_KEY_PATH" ] || fail "private-key consumer was never called"
key_file=$(cat "$WG_TEST_KEY_PATH")
[ ! -e "$key_file" ] || fail "private-key staging file was not removed"
[ "$(grep -c '^ip link add dev wg0 type wireguard$' "$WG_TEST_EVENTS")" -eq 1 ] || fail "interface creation count mismatch"
[ "$(grep -c '^iptables -t nat -A POSTROUTING -o wg0 -j MASQUERADE$' "$WG_TEST_EVENTS")" -eq 1 ] || fail "NAT rule append count mismatch"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "full-tunnel fwmark was not assigned"
[ "$(cat "$WG_TEST_ROUTE_TABLE")" = 51820 ] || fail "default route was not installed in the fwmark table"
[ "$(cat "$WG_TEST_ROUTE_RULE")" = 51820 ] || fail "not-fwmark policy rule was not installed"
[ "$(cat "$WG_TEST_SUPPRESS_RULE")" = 51820 ] || fail "main-table default suppression rule was not installed"
grep -F 'ip -4 route add default dev wg0 table 51820' "$WG_TEST_EVENTS" >/dev/null || fail "full-tunnel default route command missing"
grep -F 'ip -4 rule add pref 10000 not fwmark 51820 table 51820' "$WG_TEST_EVENTS" >/dev/null || fail "endpoint-bypass policy rule command missing"
grep -F 'ip -4 rule add pref 10001 table main suppress_prefixlength 0' "$WG_TEST_EVENTS" >/dev/null || fail "main default suppression rule command missing"

# Repeated start updates the existing device without duplicating resources.
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(grep -c '^ip link add dev wg0 type wireguard$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "duplicate interface creation"
[ "$(grep -c '^iptables -t nat -A POSTROUTING -o wg0 -j MASQUERADE$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "duplicate NAT rule"

[ "$(grep -c '^ip -4 route add default dev wg0 table 51820$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "repeated start duplicated default route"
[ "$(grep -c '^ip -4 rule add pref ' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "repeated start duplicated policy rules"
assert_packet_mark_rules

# A concurrent start cannot inspect configuration or mutate resources until
# the existing lifecycle lock is available.
exec 8>>"$WG_TEST_LOCK_FILE"
flock -n 8 || fail "could not reserve lifecycle lock for start contention test"
: > "$WG_TEST_EVENTS"
: > "$WG_TEST_NVRAM_LOG"
rm -f "$WG_TEST_KEY_PATH"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -s "$WG_TEST_NVRAM_LOG" ] || fail "contending start read configuration before obtaining the lock"
[ -f "$WG_TEST_INTERFACE" ] || fail "contending start changed the existing interface"
[ ! -e "$WG_TEST_KEY_PATH" ] || fail "contending start staged a private key"
if grep -Eq '^(ip|wg|iptables) ' "$WG_TEST_EVENTS"; then fail "contending start performed a lifecycle side effect"; fi
flock -u 8
exec 8>&-

# Restart holds the same lock across teardown and startup.
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 0 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "restart did not recreate wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "restart did not restore the NAT rule"
[ "$(grep -c '^ip link del dev wg0$' "$WG_TEST_EVENTS")" -eq 1 ] || fail "restart did not remove the old interface exactly once"
[ "$(grep -c '^ip link add dev wg0 type wireguard$' "$WG_TEST_EVENTS")" -eq 1 ] || fail "restart did not recreate the interface exactly once"
[ "$(cat "$WG_TEST_FIREWALL")" -eq 1 ] || fail "restart left duplicate NAT rules"
assert_packet_mark_rules

# Restart preflights the complete replacement config before touching the
# currently working tunnel, and reuses the captured values after teardown.
: > "$WG_TEST_EVENTS"
: > "$WG_TEST_NVRAM_LOG"
if WG_TEST_NVRAM_FAIL_KEY=wireguard_peerip WG_TEST_NVRAM_FAIL_STATUS=1 /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 1 "$status"
grep -Fqx 'wireguard_peerip' "$WG_TEST_NVRAM_LOG" || fail "restart did not reach the final required setting preflight"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed replacement-config preflight removed the working interface"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed replacement-config preflight removed the working NAT rule"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "failed replacement-config preflight changed the fwmark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "failed replacement-config preflight removed the route"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "failed replacement-config preflight removed the fwmark rule"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "failed replacement-config preflight removed the suppress rule"
assert_packet_mark_rules
if grep -Eq '^(ip|wg|iptables) ' "$WG_TEST_EVENTS"; then
	fail "failed replacement-config preflight performed a tunnel teardown or configuration side effect"
fi

# A different rule reusing our preference must not be deleted by
# priority-only cleanup; preserve the interface and retry after the conflict is gone.
printf '10000: from all lookup 1234\n' > "$WG_TEST_FOREIGN_RULE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "foreign rule conflict removed wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "foreign rule conflict removed NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "foreign rule conflict cleared fwmark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "foreign rule conflict removed managed route"
assert_packet_mark_rules
grep -F '10000: from all lookup 1234' "$WG_TEST_EVENTS" >/dev/null || fail "foreign rule was not observed"
[ "$(grep -c '^ip -4 rule del pref 10000$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "cleanup deleted an unrelated rule sharing our priority"
rm -f "$WG_TEST_FOREIGN_RULE"

# Packet-mark rule deletion is transactional: if a later rule cannot be
# removed, earlier rules are restored and the active tunnel remains intact.
[ ! -e "$WG_TEST_FOREIGN_RULE" ] || fail "foreign-rule fixture survived its dedicated conflict test"
: > "$WG_TEST_EVENTS"
if WG_TEST_IPTABLES_SAVE_DEL_STATUS=61 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 61 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "packet-mark cleanup failure removed wg0"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "packet-mark cleanup failure cleared fwmark"
assert_packet_mark_rules

: > "$WG_TEST_EVENTS"
if WG_TEST_IPTABLES_RAW_DEL_STATUS=62 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 62 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "source-guard cleanup failure removed wg0"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "source-guard cleanup failure cleared fwmark"
assert_packet_mark_rules

# A failed default-route deletion must preserve both policy rules and all
# dependent resources, rather than dismantling the policy before reporting it.
if WG_TEST_IP_ROUTE_DEL_STATUS=45 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 45 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed route deletion removed wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed route deletion removed NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "failed route deletion cleared fwmark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "failed route deletion removed the managed route"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "failed route deletion removed the fwmark rule"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "failed route deletion removed the suppress rule"
assert_packet_mark_rules

# A failed primary-rule deletion must restore the route deleted earlier.
if WG_TEST_IP_RULE_DEL_STATUS=46 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 46 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed fwmark-rule deletion removed wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed fwmark-rule deletion removed NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "failed fwmark-rule deletion cleared fwmark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "failed fwmark-rule deletion did not restore the route"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "failed fwmark-rule deletion lost its rule"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "failed fwmark-rule deletion lost the suppress rule"
assert_packet_mark_rules

# A failed suppress-rule deletion must restore the route and primary rule.
if WG_TEST_IP_SUPPRESS_DEL_STATUS=47 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 47 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed suppress-rule deletion removed wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed suppress-rule deletion removed NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "failed suppress-rule deletion cleared fwmark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "failed suppress-rule deletion did not restore the route"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "failed suppress-rule deletion did not restore the primary rule"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "failed suppress-rule deletion lost its rule"
assert_packet_mark_rules

# A failed fwmark reset must restore the route and both policy rules.
if WG_TEST_WG_FWMARK_STATUS=48 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 48 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed fwmark reset removed wg0"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed fwmark reset removed NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "failed fwmark reset changed the mark"
[ -f "$WG_TEST_ROUTE_TABLE" ] || fail "failed fwmark reset did not restore the route"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "failed fwmark reset did not restore the primary rule"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "failed fwmark reset did not restore the suppress rule"
assert_packet_mark_rules

# Retry after transient errors must remove every managed routing resource.
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "successful teardown retry left wg0"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "successful teardown retry left NAT state"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "successful teardown retry did not clear fwmark"
[ ! -e "$WG_TEST_ROUTE_TABLE" ] || fail "successful teardown retry left its route"
[ ! -e "$WG_TEST_ROUTE_RULE" ] || fail "successful teardown retry left its primary rule"
[ ! -e "$WG_TEST_SUPPRESS_RULE" ] || fail "successful teardown retry left its suppress rule"
[ ! -e "$WG_TEST_RAW_FILTER" ] || fail "successful teardown retry left raw source guard"
[ ! -e "$WG_TEST_CONNMARK_SAVE" ] || fail "successful teardown retry left connmark save rule"
[ ! -e "$WG_TEST_CONNMARK_RESTORE" ] || fail "successful teardown retry left WireGuard-scoped connmark restore rule"
[ "$(cat "$WG_TEST_CONNMARK_RESTORE_GENERIC")" -eq 1 ] || fail "WireGuard teardown removed a pre-existing generic connmark restore rule"
[ "$(cat "$WG_TEST_SRC_VALID_MARK_FILE")" = 1 ] || fail "successful teardown reset the shared src_valid_mark sysctl"

# Missing configuration fails before interface or private-key side effects.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_PEERIP= /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 2 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "missing endpoint created wg0"
[ ! -e "$WG_TEST_KEY_PATH" ] || fail "missing endpoint staged private key"

# Peer setup failure preserves its exact status and rolls back only this
# invocation's newly-created interface.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_WG_PEER_STATUS=23 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 23 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "peer failure left newly-created interface behind"
assert_key_removed

# Link activation failure cleans both resources created during this startup.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_UP_STATUS=29 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 29 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "link-up failure left interface behind"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "link-up failure left added NAT rule behind"
assert_key_removed

# A failure installing the second policy rule rolls back the default route,
# both policy rules and fwmark before deleting this attempt's new interface.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE"
if WG_TEST_IP_SUPPRESS_ADD_STATUS=53 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 53 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "failed policy-route setup left a new interface"
[ ! -e "$WG_TEST_ROUTE_TABLE" ] || fail "failed policy-route setup left a default route"
[ ! -e "$WG_TEST_ROUTE_RULE" ] || fail "failed policy-route setup left its fwmark rule"
[ ! -e "$WG_TEST_SUPPRESS_RULE" ] || fail "failed policy-route setup left its suppress rule"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "failed policy-route setup left a non-off fwmark"

# Packet-mark setup failures must roll back rules already installed and then
# let the normal startup rollback remove this invocation's route and interface.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
if WG_TEST_IPTABLES_SAVE_ADD_STATUS=54 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 54 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "connmark-save setup failure left a new interface"
[ ! -e "$WG_TEST_RAW_FILTER" ] || fail "connmark-save setup failure left raw source guard"
[ ! -e "$WG_TEST_CONNMARK_SAVE" ] || fail "connmark-save setup failure left partial save rule"
[ ! -e "$WG_TEST_CONNMARK_RESTORE" ] || fail "connmark-save setup failure left restore rule"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "connmark-save setup failure left fwmark active"
[ ! -e "$WG_TEST_ROUTE_TABLE" ] || fail "connmark-save setup failure left route table"

rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
if WG_TEST_IPTABLES_RESTORE_ADD_STATUS=55 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 55 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "connmark-restore setup failure left a new interface"
[ ! -e "$WG_TEST_RAW_FILTER" ] || fail "connmark-restore setup failure left raw source guard"
[ ! -e "$WG_TEST_CONNMARK_SAVE" ] || fail "connmark-restore setup failure left save rule"
[ ! -e "$WG_TEST_CONNMARK_RESTORE" ] || fail "connmark-restore setup failure left partial restore rule"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "connmark-restore setup failure left fwmark active"
[ ! -e "$WG_TEST_ROUTE_TABLE" ] || fail "connmark-restore setup failure left route table"


# Failed in-place updates must not delete a pre-existing interface.
: > "$WG_TEST_INTERFACE"
rm -f "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_MTU_STATUS=31 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 31 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed update deleted a pre-existing interface"
assert_key_removed

# Stop removes every exact rule left by legacy starts, not just the first.
# The old startup command appended the same MASQUERADE rule on each restart.
set_firewall_count 4
: > "$WG_TEST_INTERFACE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "stop left wg0 behind"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "stop left duplicate masquerade rules behind"
[ "$(grep -c '^iptables -t nat -D POSTROUTING -o wg0 -j MASQUERADE$' "$WG_TEST_EVENTS")" -eq 4 ] || fail "stop did not remove every duplicate NAT rule"

# Repeated stop is safe when both resources are already absent.
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"

# Restart must not start again if firewall teardown failed.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
: > "$WG_TEST_EVENTS"
if WG_TEST_IPTABLES_NAT_DEL_STATUS=43 /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 43 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart did not attempt the expected interface teardown"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed restart unexpectedly removed the firewall rule"
[ "$(grep -c '^ip link add dev wg0 type wireguard$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "restart created a new interface after teardown failed"

# Interface deletion failure remains visible even after all firewall rules are removed.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
if WG_TEST_IP_DEL_STATUS=41 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 41 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed delete unexpectedly removed interface"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "stop skipped firewall cleanup after interface failure"

# Stop is serialized by the same lock as start and restart.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
exec 8>>"$WG_TEST_LOCK_FILE"
flock -n 8 || fail "could not reserve lifecycle lock for stop contention test"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "contending stop changed the interface"
[ -f "$WG_TEST_FIREWALL" ] || fail "contending stop changed firewall state"
if grep -Eq '^(ip|wg|iptables) ' "$WG_TEST_EVENTS"; then fail "contending stop performed a lifecycle side effect"; fi
flock -u 8
exec 8>&-

# Firewall deletion failure is returned while interface teardown still runs.
set_firewall_count 1
: > "$WG_TEST_INTERFACE"
if WG_TEST_IPTABLES_NAT_DEL_STATUS=43 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 43 "$status"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed firewall deletion unexpectedly removed rule"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "stop skipped interface deletion after firewall failure"

# Interface creation failure must not continue with key or firewall setup.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_ADD_STATUS=47 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 47 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "failed interface creation changed interface state"
assert_key_removed

# When the default route table is occupied, use the next table and derived
# policy-rule priorities rather than replacing existing network state.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE"
if WG_TEST_OCCUPIED_TABLE=51820 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51821 ] || fail "route-table collision did not select next fwmark"
[ "$(cat "$WG_TEST_ROUTE_TABLE")" = 51821 ] || fail "default route did not use replacement table"
[ "$(cat "$WG_TEST_ROUTE_RULE")" = 51821 ] || fail "fwmark rule did not use replacement table"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "collision-case teardown did not clear fwmark"

# Missing configuration fails before interface or private-key side effects.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_PEERIP= /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 2 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "missing endpoint created wg0"
[ ! -e "$WG_TEST_KEY_PATH" ] || fail "missing endpoint staged private key"

# Peer setup failure preserves its exact status and rolls back only this
# invocation's newly-created interface.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_WG_PEER_STATUS=23 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 23 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "peer failure left newly-created interface behind"
assert_key_removed

# Link activation failure cleans both resources created during this startup.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_UP_STATUS=29 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 29 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "link-up failure left interface behind"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "link-up failure left added NAT rule behind"
assert_key_removed

# A failure installing the second policy rule rolls back the default route,
# both policy rules and fwmark before deleting this attempt's new interface.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE"
if WG_TEST_IP_SUPPRESS_ADD_STATUS=53 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 53 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "failed policy-route setup left a new interface"
[ ! -e "$WG_TEST_ROUTE_TABLE" ] || fail "failed policy-route setup left a default route"
[ ! -e "$WG_TEST_ROUTE_RULE" ] || fail "failed policy-route setup left its fwmark rule"
[ ! -e "$WG_TEST_SUPPRESS_RULE" ] || fail "failed policy-route setup left its suppress rule"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "failed policy-route setup left a non-off fwmark"

# Failed in-place updates must not delete a pre-existing interface.
: > "$WG_TEST_INTERFACE"
rm -f "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_MTU_STATUS=31 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 31 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed update deleted a pre-existing interface"
assert_key_removed

# Stop removes every exact rule left by legacy starts, not just the first.
# The old startup command appended the same MASQUERADE rule on each restart.
set_firewall_count 4
: > "$WG_TEST_INTERFACE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "stop left wg0 behind"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "stop left duplicate masquerade rules behind"
[ "$(grep -c '^iptables -t nat -D POSTROUTING -o wg0 -j MASQUERADE$' "$WG_TEST_EVENTS")" -eq 4 ] || fail "stop did not remove every duplicate NAT rule"

# Repeated stop is safe when both resources are already absent.
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"

# Restart must not start again if firewall teardown failed.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
: > "$WG_TEST_EVENTS"
if WG_TEST_IPTABLES_DEL_STATUS=43 /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 43 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart did not attempt the expected interface teardown"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed restart unexpectedly removed the firewall rule"
[ "$(grep -c '^ip link add dev wg0 type wireguard$' "$WG_TEST_EVENTS" || true)" -eq 0 ] || fail "restart created a new interface after teardown failed"

# Interface deletion failure remains visible even after all firewall rules are removed.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
if WG_TEST_IP_DEL_STATUS=41 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 41 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "failed delete unexpectedly removed interface"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "stop skipped firewall cleanup after interface failure"

# Stop is serialized by the same lock as start and restart.
: > "$WG_TEST_INTERFACE"
set_firewall_count 1
exec 8>>"$WG_TEST_LOCK_FILE"
flock -n 8 || fail "could not reserve lifecycle lock for stop contention test"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "contending stop changed the interface"
[ -f "$WG_TEST_FIREWALL" ] || fail "contending stop changed firewall state"
if grep -Eq '^(ip|wg|iptables) ' "$WG_TEST_EVENTS"; then fail "contending stop performed a lifecycle side effect"; fi
flock -u 8
exec 8>&-

# Firewall deletion failure is returned while interface teardown still runs.
set_firewall_count 1
: > "$WG_TEST_INTERFACE"
if WG_TEST_IPTABLES_DEL_STATUS=43 /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 43 "$status"
[ -f "$WG_TEST_FIREWALL" ] || fail "failed firewall deletion unexpectedly removed rule"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "stop skipped interface deletion after firewall failure"

# Interface creation failure must not continue with key or firewall setup.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_KEY_PATH"
if WG_TEST_IP_ADD_STATUS=47 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 47 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "failed interface creation changed interface state"
assert_key_removed

# When the default route table is occupied, use the next table and derived
# policy-rule priorities rather than replacing existing network state.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE"
if WG_TEST_OCCUPIED_TABLE=51820 /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51821 ] || fail "route-table collision did not select next fwmark"
[ "$(cat "$WG_TEST_ROUTE_TABLE")" = 51821 ] || fail "default route did not use replacement table"
[ "$(cat "$WG_TEST_ROUTE_RULE")" = 51821 ] || fail "fwmark rule did not use replacement table"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = off ] || fail "collision-case teardown did not clear fwmark"

# An existing wg0 with fwmark=off is not proof that its former policy
# rules disappeared. Start must reject the orphan before changing the live
# interface; stop must preserve it rather than deleting the only recovery handle.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
: > "$WG_TEST_INTERFACE"
printf '51820\n' > "$WG_TEST_ROUTE_RULE"
printf '51820\n' > "$WG_TEST_SUPPRESS_RULE"
set_firewall_count 1
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "start removed an existing interface after detecting unmarked orphan policy rules"
[ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "start modified unmarked orphan policy rules"
[ -f "$WG_TEST_FIREWALL" ] || fail "start changed firewall state after detecting unmarked orphan policy rules"
if grep -F -e 'ip link set dev wg0' -e 'wg set wg0 private-key' -e 'ip link add dev wg0 type wireguard' -e 'iptables -t nat -A POSTROUTING' "$WG_TEST_EVENTS" >/dev/null; then
	fail "start mutated an existing unmarked interface before rejecting orphan policy rules"
fi
assert_key_removed
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "stop deleted an existing interface while unmarked orphan policy rules remained"
[ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop removed unmarked orphan policy rules"
[ -f "$WG_TEST_FIREWALL" ] || fail "stop removed firewall state while unmarked orphan policy rules remained"
if grep -F -e 'ip link del dev wg0' -e 'iptables -t nat -D POSTROUTING' -e 'wg set wg0 fwmark off' "$WG_TEST_EVENTS" >/dev/null; then
	fail "stop removed WireGuard recovery state after detecting unmarked orphan policy rules"
fi
echo "WireGuard stop preserves interface and firewall when unmarked orphan policy rules remain: PASS"
echo "WireGuard start rejects orphan policy rules when an existing interface has fwmark off: PASS"

# With policy routing absent, stale packet-mark rules are still enough to
# block an in-place start and stop while fwmark reports off.
rm -f "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
: > "$WG_TEST_INTERFACE"
printf '1\n' > "$WG_TEST_CONNMARK_SAVE"
set_firewall_count 1
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "start removed wg0 after detecting an unmarked packet-mark orphan"
[ "$(cat "$WG_TEST_CONNMARK_SAVE")" -eq 1 ] || fail "start changed an unmarked connmark rule"
[ -f "$WG_TEST_FIREWALL" ] || fail "start changed firewall state after detecting an unmarked packet-mark orphan"
if grep -F -e 'ip link set dev wg0' -e 'wg set wg0 private-key' -e 'iptables -t nat -A POSTROUTING' "$WG_TEST_EVENTS" >/dev/null; then
	fail "start mutated an existing unmarked interface before rejecting packet-mark rules"
fi
assert_key_removed
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 1 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "stop deleted wg0 while unmarked packet-mark rules remained"
[ "$(cat "$WG_TEST_CONNMARK_SAVE")" -eq 1 ] || fail "stop changed an unmarked connmark rule"
[ -f "$WG_TEST_FIREWALL" ] || fail "stop removed firewall state while unmarked packet-mark rules remained"
if grep -F -e 'ip link del dev wg0' -e 'iptables -t nat -D POSTROUTING' -e 'wg set wg0 fwmark off' "$WG_TEST_EVENTS" >/dev/null; then
	fail "stop removed WireGuard recovery state after detecting unmarked packet-mark rules"
fi
echo "WireGuard start and stop reject orphan packet-mark rules when fwmark is off: PASS"

# If wg0 disappears outside this lifecycle helper, the kernel may remove
# its device route while the reserved policy rules and packet-mark rules stay.
# Stop/restart must not mistake that orphaned routing state for a clean stop.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
rm -f "$WG_TEST_INTERFACE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart recreated wg0 over orphaned policy rules"
[ -f "$WG_TEST_ROUTE_RULE" ] || fail "orphaned WireGuard fwmark rule was not detected"
[ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "orphaned WireGuard suppress rule was not detected"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "restart skipped independent NAT cleanup after detecting orphaned policy"
if grep -F -e 'ip -4 rule del pref' -e 'wg set wg0 fwmark off' -e 'ip link add dev wg0 type wireguard' "$WG_TEST_EVENTS" >/dev/null; then
	fail "restart modified or stacked orphaned policy state after losing wg0"
fi
echo "WireGuard stop rejects orphaned policy rules after external interface removal: PASS"

# Policy routes may already be gone while an externally deleted wg0 still
# leaves its UDP connmark or raw source-address guard installed.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
printf '1\n' > "$WG_TEST_CONNMARK_SAVE"
printf '1\n' > "$WG_TEST_FIREWALL"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart recreated wg0 over an orphaned connmark-save rule"
[ "$(cat "$WG_TEST_CONNMARK_SAVE")" -eq 1 ] || fail "orphaned connmark-save rule was modified"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "restart skipped independent NAT cleanup for connmark-save orphan"
if grep -F 'ip link add dev wg0 type wireguard' "$WG_TEST_EVENTS" >/dev/null; then
	fail "restart created wg0 after detecting an orphaned connmark-save rule"
fi
echo "WireGuard stop rejects orphaned connmark-save rule without policy routes: PASS"

# A direct start must not bypass the orphan check that protects restart.
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "direct start recreated wg0 over an orphaned connmark-save rule"
[ "$(cat "$WG_TEST_CONNMARK_SAVE")" -eq 1 ] || fail "direct start modified the orphaned connmark-save rule"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "direct start installed NAT before rejecting orphaned packet marks"
assert_key_removed
if grep -F 'ip link add dev wg0 type wireguard' "$WG_TEST_EVENTS" >/dev/null; then
	fail "direct start created wg0 after detecting an orphaned connmark-save rule"
fi
echo "WireGuard direct start rejects orphaned packet-mark rules: PASS"

rm -f "$WG_TEST_FIREWALL" "$WG_TEST_CONNMARK_SAVE"
printf '1\n' > "$WG_TEST_CONNMARK_RESTORE"
printf '1\n' > "$WG_TEST_FIREWALL"
WG_TEST_PACKET_MARK=0xcaca
export WG_TEST_PACKET_MARK
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart recreated wg0 over an orphaned connmark-restore rule"
[ "$(cat "$WG_TEST_CONNMARK_RESTORE")" -eq 1 ] || fail "orphaned connmark-restore rule was modified"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "restart skipped independent NAT cleanup for connmark-restore orphan"
echo "WireGuard stop rejects orphaned hex connmark-restore rule without policy routes: PASS"

rm -f "$WG_TEST_FIREWALL" "$WG_TEST_CONNMARK_RESTORE"
printf '1\n' > "$WG_TEST_RAW_FILTER"
printf '1\n' > "$WG_TEST_FIREWALL"
WG_TEST_PACKET_MARK=51820
export WG_TEST_PACKET_MARK
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 1 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart recreated wg0 over an orphaned raw source-address guard"
[ "$(cat "$WG_TEST_RAW_FILTER")" -eq 1 ] || fail "orphaned raw source-address guard was modified"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "restart skipped independent NAT cleanup for raw source-address orphan"
echo "WireGuard stop rejects orphaned raw source-address guard without policy routes: PASS"

# Unknown firewall state is not a clean stop: fail closed but still remove
# the independent NAT rule before returning the introspection error.
rm -f "$WG_TEST_FIREWALL" "$WG_TEST_RAW_FILTER"
WG_TEST_IPTABLES_SAVE_STATUS=74
export WG_TEST_IPTABLES_SAVE_STATUS
printf '1\n' > "$WG_TEST_FIREWALL"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" restart; then status=0; else status=$?; fi
assert_status 74 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "restart recreated wg0 after packet-mark inspection failed"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "restart skipped independent NAT cleanup after packet-mark inspection failed"
unset WG_TEST_IPTABLES_SAVE_STATUS
echo "WireGuard stop fails closed when packet-mark inspection is unavailable: PASS"

# Marks outside WireGuard's reserved range remain independent firewall state.
rm -f "$WG_TEST_FIREWALL" "$WG_TEST_RAW_FILTER"
printf '1\n' > "$WG_TEST_CONNMARK_SAVE"
WG_TEST_PACKET_MARK=60000
export WG_TEST_PACKET_MARK
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ "$(cat "$WG_TEST_CONNMARK_SAVE")" -eq 1 ] || fail "stop changed an unrelated connmark-save rule"
WG_TEST_PACKET_MARK=51820
export WG_TEST_PACKET_MARK
rm -f "$WG_TEST_CONNMARK_SAVE"
echo "WireGuard stop ignores connmark rules outside the reserved mark range: PASS"

# Unrelated policy rules inside the candidate-priority range do not belong to
# WireGuard unless they match its exact fwmark or suppress-rule contract.
rm -f "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_FIREWALL"
printf '12000: from all lookup 1234\n' > "$WG_TEST_FOREIGN_RULE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
[ -f "$WG_TEST_FOREIGN_RULE" ] || fail "stop removed an unrelated policy-rule fixture"
if grep -F 'ip -4 rule del pref' "$WG_TEST_EVENTS" >/dev/null; then
	fail "stop tried to delete unrelated policy rules"
fi
rm -f "$WG_TEST_FOREIGN_RULE"
echo "WireGuard stop preserves unrelated rules in reserved priority range: PASS"

# A route-table probe failure is UNKNOWN, not an unused candidate.
rm -f "$WG_TEST_INTERFACE" "$WG_TEST_FIREWALL" "$WG_TEST_ROUTE_TABLE" "$WG_TEST_ROUTE_MARK" "$WG_TEST_ROUTE_RULE" "$WG_TEST_SUPPRESS_RULE" "$WG_TEST_RAW_FILTER" "$WG_TEST_CONNMARK_SAVE" "$WG_TEST_CONNMARK_RESTORE"
WG_TEST_IP_ROUTE_SHOW_STATUS=43
export WG_TEST_IP_ROUTE_SHOW_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 43 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "start left wg0 active after route-table inspection failed"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "start left NAT installed after route-table inspection failed"
[ ! -e "$WG_TEST_ROUTE_MARK" ] || fail "start selected a fwmark after route-table inspection failed"
unset WG_TEST_IP_ROUTE_SHOW_STATUS
echo "WireGuard route candidate selection fails closed on route-table inspection errors: PASS"

# grep exit 1 means no match; any other status means rule inspection failed.
WG_TEST_GREP_ROUTE_STATUS=42
export WG_TEST_GREP_ROUTE_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 42 "$status"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "start left wg0 active after policy-rule inspection failed"
[ ! -e "$WG_TEST_FIREWALL" ] || fail "start left NAT installed after policy-rule inspection failed"
[ ! -e "$WG_TEST_ROUTE_MARK" ] || fail "start selected a fwmark after policy-rule inspection failed"
unset WG_TEST_GREP_ROUTE_STATUS
echo "WireGuard route candidate selection fails closed on policy-rule inspection errors: PASS"

# A teardown query error must preserve the entire active route transaction.
# Re-run stop after each injected error to prove the same state remains retryable.
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
WG_TEST_GREP_PRIMARY_CAPTURE_STATUS=44
export WG_TEST_GREP_PRIMARY_CAPTURE_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 44 "$status"
[ -f "$WG_TEST_INTERFACE" ] || fail "stop removed wg0 after primary-rule enumeration failed"
[ "$(cat "$WG_TEST_ROUTE_MARK")" = 51820 ] || fail "stop reset fwmark after primary-rule enumeration failed"
[ -f "$WG_TEST_ROUTE_TABLE" ] && [ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop partially removed routing state after primary-rule enumeration failed"
assert_packet_mark_rules
unset WG_TEST_GREP_PRIMARY_CAPTURE_STATUS
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
echo "WireGuard teardown fails closed on primary-rule enumeration errors: PASS"

if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
WG_TEST_GREP_SUPPRESS_CAPTURE_STATUS=47
export WG_TEST_GREP_SUPPRESS_CAPTURE_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 47 "$status"
[ -f "$WG_TEST_INTERFACE" ] && [ -f "$WG_TEST_ROUTE_TABLE" ] && [ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop changed routing state after suppress-rule enumeration failed"
unset WG_TEST_GREP_SUPPRESS_CAPTURE_STATUS
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
echo "WireGuard teardown fails closed on suppress-rule enumeration errors: PASS"

if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
WG_TEST_GREP_PRIMARY_OWNER_STATUS=45
export WG_TEST_GREP_PRIMARY_OWNER_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 45 "$status"
[ -f "$WG_TEST_INTERFACE" ] && [ -f "$WG_TEST_ROUTE_TABLE" ] && [ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop changed routing state after primary-rule ownership inspection failed"
assert_packet_mark_rules
unset WG_TEST_GREP_PRIMARY_OWNER_STATUS
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
echo "WireGuard teardown fails closed on primary-rule ownership probe errors: PASS"

if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
WG_TEST_GREP_SUPPRESS_OWNER_STATUS=48
export WG_TEST_GREP_SUPPRESS_OWNER_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 48 "$status"
[ -f "$WG_TEST_INTERFACE" ] && [ -f "$WG_TEST_ROUTE_TABLE" ] && [ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop changed routing state after suppress-rule ownership inspection failed"
unset WG_TEST_GREP_SUPPRESS_OWNER_STATUS
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
echo "WireGuard teardown fails closed on suppress-rule ownership probe errors: PASS"

if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 0 "$status"
WG_TEST_GREP_ROUTE_CLEANUP_STATUS=46
export WG_TEST_GREP_ROUTE_CLEANUP_STATUS
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 46 "$status"
[ -f "$WG_TEST_INTERFACE" ] && [ -f "$WG_TEST_ROUTE_TABLE" ] && [ -f "$WG_TEST_ROUTE_RULE" ] && [ -f "$WG_TEST_SUPPRESS_RULE" ] || fail "stop changed routing state after route-presence inspection failed"
assert_packet_mark_rules
unset WG_TEST_GREP_ROUTE_CLEANUP_STATUS
if /bin/sh "$script" stop; then status=0; else status=$?; fi
assert_status 0 "$status"
echo "WireGuard teardown fails closed on default-route inspection errors: PASS"

# The shell must revalidate authorization after obtaining the lifecycle lock.
# Rejected starts must not run any network, WireGuard or firewall mutation.
printf '0\n' > "$WG_TEST_RUNTIME_AUTH_FILE"
chmod 600 "$WG_TEST_RUNTIME_AUTH_FILE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 77 "$status"
[ ! -s "$WG_TEST_EVENTS" ] || fail "revoked runtime authorization still ran mutating commands"
[ ! -e "$WG_TEST_INTERFACE" ] || fail "revoked runtime authorization created wg0"
echo "WireGuard revoked runtime authorization blocks locked startup: PASS"

# Missing, symlinked and group/world-readable markers are all fail-closed.
rm -f "$WG_TEST_RUNTIME_AUTH_FILE"
: > "$WG_TEST_EVENTS"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 77 "$status"
[ ! -s "$WG_TEST_EVENTS" ] || fail "missing runtime authorization marker ran mutating commands"

WG_TEST_AUTH_VICTIM="$tmp/runtime-authorization-victim"
printf '1\n' > "$WG_TEST_AUTH_VICTIM"
chmod 600 "$WG_TEST_AUTH_VICTIM"
ln -s "$WG_TEST_AUTH_VICTIM" "$WG_TEST_RUNTIME_AUTH_FILE"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 77 "$status"
[ "$(cat "$WG_TEST_AUTH_VICTIM")" = "1" ] || fail "symlinked runtime authorization target was modified"
rm -f "$WG_TEST_RUNTIME_AUTH_FILE"

printf '1\n' > "$WG_TEST_RUNTIME_AUTH_FILE"
chmod 644 "$WG_TEST_RUNTIME_AUTH_FILE"
if /bin/sh "$script" start; then status=0; else status=$?; fi
assert_status 77 "$status"
[ ! -s "$WG_TEST_EVENTS" ] || fail "unsafe runtime authorization permissions ran mutating commands"
echo "WireGuard runtime authorization marker integrity: PASS"

echo "WireGuard checked NVRAM, full-tunnel routing, key confinement, rollback and stop regressions: PASS"
