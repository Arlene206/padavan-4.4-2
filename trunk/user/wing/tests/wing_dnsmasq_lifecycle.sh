#!/bin/bash
set -eu
SCRIPT_DIR=$(CDPATH= cd "$(dirname "$0")" && pwd)
ROOT=$(CDPATH= cd "$SCRIPT_DIR/../../../../" && pwd)
SOURCE="$ROOT/trunk/user/wing/wing"
TEST_DIR=$(mktemp -d "${TMPDIR:-/tmp}/wing-dnsmasq-lifecycle.XXXXXX")
trap 'rm -rf "$TEST_DIR"' 0 1 2 15

fail()
{
	echo "$*" >&2
	exit 1
}
sed -n -e '/^wing_restart_dnsmasq_config()$/,/^}/p' \
	-e '/^wing_remove_dnsmasq_gfwlist_line()$/,/^}/p' \
	-e '/^start()$/,/^}/p' \
	-e '/^wing_iptables_delete_all()$/,/^}/p' \
	-e '/^wing_remove_nat_redirects()$/,/^}/p' \
	-e '/^wing_add_nat_redirects()$/,/^}/p' \
	-e '/^wing_ipt2socks_read_stat()$/,/^}/p' \
	-e '/^wing_ipt2socks_read_identity()$/,/^}/p' \
	-e '/^wing_capture_ipt2socks_identity()$/,/^}/p' \
	-e '/^wing_ipt2socks_identity_matches()$/,/^}/p' \
	-e '/^wing_terminate_ipt2socks()$/,/^}/p' \
	-e '/^proxy()$/,/^}/p' \
	-e '/^stop()$/,/^}/p' "$SOURCE" > "$TEST_DIR/restart-function.sh"
[ -s "$TEST_DIR/restart-function.sh" ] || {
	echo "could not extract Wing DNSMasq restart wrapper" >&2
	exit 1
}
cat > "$TEST_DIR/restart_dhcpd" <<'EOF'
#!/bin/sh
printf '%s\n' called >> "$WING_TEST_LOG"
exit "${WING_TEST_STATUS:-0}"
EOF
chmod 700 "$TEST_DIR/restart_dhcpd"
WING_TEST_LOG="$TEST_DIR/calls.log"
_WING_RESTART_DHCPD="$TEST_DIR/restart_dhcpd"
WING_TEST_STATUS=0
export WING_TEST_LOG WING_TEST_STATUS
. "$TEST_DIR/restart-function.sh"
READLINK_CALLS=0
readlink()
{
	READLINK_CALLS=$((READLINK_CALLS + 1))
	return 127
}
wing_restart_dnsmasq_config
[ "$(wc -l < "$WING_TEST_LOG")" -eq 1 ] || {
	echo "successful DNSMasq restart request was not delivered exactly once" >&2
	exit 1
}
WING_TEST_STATUS=37
export WING_TEST_STATUS
if wing_restart_dnsmasq_config; then status=0; else status=$?; fi
[ "$status" -eq 37 ] || {
	echo "DNSMasq restart failure status was not propagated (got $status)" >&2
	exit 1
}
[ "$(wc -l < "$WING_TEST_LOG")" -eq 2 ] || {
	echo "failed DNSMasq restart request was not delivered exactly once" >&2
	exit 1
}
printf '%s\n' "Wing managed DNSMasq restart status propagation: PASS"

# Exact-path escaping must not remove a similar but distinct DNSMasq option.
_DNSMASQ_CONF="$TEST_DIR/dnsmasq.conf"
_GFWLIST_CONF="/etc/storage/dnsmasq/gfwlist.txt"
export _DNSMASQ_CONF _GFWLIST_CONF
printf '%s\n' \
	'server=1.1.1.1' \
	'gfwlist=/etc/storage/dnsmasq/gfwlist.txt' \
	'gfwlist=/etc/storage/dnsmasq/gfwlistXtxt' > "$_DNSMASQ_CONF"
wing_remove_dnsmasq_gfwlist_line
if grep -Fqx 'gfwlist=/etc/storage/dnsmasq/gfwlist.txt' "$_DNSMASQ_CONF"; then
	echo "Wing exact-line cleanup left the GFW list setting behind" >&2
	exit 1
fi
if ! grep -Fqx 'gfwlist=/etc/storage/dnsmasq/gfwlistXtxt' "$_DNSMASQ_CONF"; then
	echo "Wing GFW list cleanup removed a similar but distinct setting" >&2
	exit 1
fi

# NAT redirect cleanup is idempotent, drains duplicates, and distinguishes
# the normal iptables -C "not found" result from backend errors.
declare -a WING_TEST_RULES=()
WING_IPTABLES_LOG="$TEST_DIR/iptables.log"
: > "$WING_IPTABLES_LOG"
WING_OUTPUT_RULE='nat|OUTPUT|-p tcp -m set --match-set gfwlist dst -j REDIRECT --to-port 1088'
WING_PREROUTING_RULE='nat|PREROUTING|-p tcp -m set --match-set gfwlist dst -j REDIRECT --to-port 1088'
WING_OTHER_RULE='nat|OUTPUT|-p tcp -j ACCEPT'
iptables()
{
	[ "$1" = "-t" ] && [ "$2" = "nat" ] || return 90
	local operation="$3" chain="$4" rule index removed
	shift 4
	rule="nat|$chain|$*"
	printf '%s|%s\n' "$operation" "$rule" >> "$WING_IPTABLES_LOG"
	case "$operation" in
	-C)
		if [ "${WING_FAIL_CHECK_RULE:-}" = "$rule" ]; then
			return "${WING_FAIL_CHECK_STATUS:-19}"
		fi
		for index in "${!WING_TEST_RULES[@]}"; do
			[ "${WING_TEST_RULES[$index]}" = "$rule" ] && return 0
		done
		return 1
		;;
	-A)
		if [ "${WING_FAIL_ADD_RULE:-}" = "$rule" ]; then
			return "${WING_FAIL_ADD_STATUS:-31}"
		fi
		WING_TEST_RULES+=("$rule")
		return 0
		;;
	-D)
		if [ "${WING_FAIL_DELETE_RULE:-}" = "$rule" ]; then
			return "${WING_FAIL_DELETE_STATUS:-23}"
		fi
		removed=0
		local -a remaining=()
		for index in "${!WING_TEST_RULES[@]}"; do
			if [ "$removed" -eq 0 ] && [ "${WING_TEST_RULES[$index]}" = "$rule" ]; then
				removed=1
			else
				remaining+=("${WING_TEST_RULES[$index]}")
			fi
		done
		[ "$removed" -eq 1 ] || return 1
		WING_TEST_RULES=("${remaining[@]}")
		return 0
		;;
	*)
		return 91
		;;
	esac
}

WING_TEST_RULES=("$WING_OUTPUT_RULE" "$WING_OUTPUT_RULE" "$WING_PREROUTING_RULE" "$WING_PREROUTING_RULE" "$WING_OTHER_RULE")
wing_remove_nat_redirects || fail "Wing NAT redirect cleanup rejected valid duplicate rules"
[[ "${#WING_TEST_RULES[@]}" == 1 && "${WING_TEST_RULES[0]}" == "$WING_OTHER_RULE" ]] ||
	fail "Wing NAT cleanup did not drain duplicates or changed an unrelated rule"
wing_remove_nat_redirects || fail "Wing NAT redirect cleanup was not idempotent when rules were absent"
echo "Wing NAT redirect cleanup drains duplicates and treats absence as success: PASS"

# An unexpected -C error must be returned; the independent second rule is
# still cleaned, while daemon shutdown remains blocked by the aggregate error.
WING_TEST_RULES=("$WING_PREROUTING_RULE")
WING_FAIL_CHECK_RULE="$WING_OUTPUT_RULE"
WING_FAIL_CHECK_STATUS=19
export WING_FAIL_CHECK_RULE WING_FAIL_CHECK_STATUS
if wing_remove_nat_redirects; then fail "Wing NAT cleanup treated an iptables query error as absence"; else status=$?; fi
[[ "$status" == 19 ]] || fail "Wing NAT cleanup changed first query error status to $status"
[[ "${#WING_TEST_RULES[@]}" == 0 ]] || fail "Wing NAT cleanup skipped independent PREROUTING cleanup"
unset WING_FAIL_CHECK_RULE WING_FAIL_CHECK_STATUS

WING_TEST_RULES=("$WING_OUTPUT_RULE" "$WING_PREROUTING_RULE")
WING_FAIL_DELETE_RULE="$WING_OUTPUT_RULE"
WING_FAIL_DELETE_STATUS=23
export WING_FAIL_DELETE_RULE WING_FAIL_DELETE_STATUS
if wing_remove_nat_redirects; then fail "Wing NAT cleanup ignored an iptables delete failure"; else status=$?; fi
[[ "$status" == 23 ]] || fail "Wing NAT cleanup changed delete failure status to $status"
[[ "${#WING_TEST_RULES[@]}" == 1 && "${WING_TEST_RULES[0]}" == "$WING_OUTPUT_RULE" ]] ||
	fail "Wing NAT cleanup did not continue the independent PREROUTING removal after OUTPUT failed"
unset WING_FAIL_DELETE_RULE WING_FAIL_DELETE_STATUS
WING_TEST_RULES=()
echo "Wing NAT redirect cleanup preserves iptables backend failures: PASS"

# The bounded duplicate drain must not spin forever if the kernel keeps
# reporting a matching rule after every successful deletion.
for ((index=0; index<65; index++)); do WING_TEST_RULES+=("$WING_OUTPUT_RULE"); done
if wing_iptables_delete_all nat OUTPUT -p tcp -m set --match-set gfwlist dst -j REDIRECT --to-port 1088; then
	fail "Wing NAT cleanup accepted more than its bounded duplicate budget"
else
	status=$?
fi
[[ "$status" == 1 && "${#WING_TEST_RULES[@]}" == 1 ]] ||
	fail "Wing NAT duplicate drain did not stop at its 64-delete limit"
WING_TEST_RULES=()
echo "Wing NAT duplicate cleanup has a finite retry bound: PASS"

# A failed redirect cleanup must prevent stop() from killing proxy processes.
WING_STOP_LOG="$TEST_DIR/stop.log"
: > "$WING_STOP_LOG"
inject()
{
	printf 'inject %s\n' "$*" >> "$WING_STOP_LOG"
	return "${WING_STOP_INJECT_STATUS:-0}"
}
killall()
{
	printf 'killall\n' >> "$WING_STOP_LOG"
	return 0
}
rm()
{
	printf 'rm\n' >> "$WING_STOP_LOG"
	return 0
}
_OS=PADAVAN
WING_STOP_INJECT_STATUS=29
if stop -R; then fail "Wing stop ignored redirect cleanup failure"; else status=$?; fi
[[ "$status" == 29 ]] || fail "Wing stop changed redirect cleanup status to $status"
grep -Fqx 'inject -D' "$WING_STOP_LOG" || fail "Wing stop did not request redirect cleanup"
if grep -Fqx 'killall' "$WING_STOP_LOG"; then fail "Wing stop killed proxy processes after redirect cleanup failed"; fi
if grep -Fqx 'rm' "$WING_STOP_LOG"; then fail "Wing stop removed runtime state after redirect cleanup failed"; fi
unset -f rm
echo "Wing stop leaves proxy daemons alive when NAT redirect cleanup fails: PASS"

# Installing the two NAT hooks is an idempotent transaction. If the second
# hook cannot be added, roll back only rules created by this invocation.
WING_TEST_RULES=()
wing_add_nat_redirects || fail "Wing could not add both NAT redirect rules"
[[ "${#WING_TEST_RULES[@]}" == 2 ]] || fail "Wing NAT installer did not add exactly two hooks"
[[ "${WING_TEST_RULES[0]}" == "$WING_OUTPUT_RULE" && "${WING_TEST_RULES[1]}" == "$WING_PREROUTING_RULE" ]] ||
	fail "Wing NAT installer added unexpected hooks or wrong order"
wing_add_nat_redirects || fail "Wing NAT installer was not idempotent"
[[ "${#WING_TEST_RULES[@]}" == 2 ]] || fail "Wing NAT retry duplicated an existing hook"
echo "Wing NAT redirect installation is idempotent: PASS"

WING_TEST_RULES=()
WING_FAIL_ADD_RULE="$WING_OUTPUT_RULE"
WING_FAIL_ADD_STATUS=34
export WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
if wing_add_nat_redirects; then fail "Wing NAT installer ignored OUTPUT append failure"; else status=$?; fi
[[ "$status" == 34 && "${#WING_TEST_RULES[@]}" == 0 ]] ||
	fail "Wing NAT installer changed OUTPUT append status or left an unintended rule"
unset WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
echo "Wing NAT redirect installation preserves first append failure status: PASS"

WING_TEST_RULES=()
WING_FAIL_ADD_RULE="$WING_PREROUTING_RULE"
WING_FAIL_ADD_STATUS=31
export WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
if wing_add_nat_redirects; then fail "Wing NAT installer ignored PREROUTING append failure"; else status=$?; fi
[[ "$status" == 31 ]] || fail "Wing NAT installer changed PREROUTING append status to $status"
[[ "${#WING_TEST_RULES[@]}" == 0 ]] || fail "Wing NAT installer left a partial OUTPUT redirect after PREROUTING failure"
unset WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
echo "Wing NAT redirect installation rolls back partial append: PASS"

# If OUTPUT was present before this transaction, a failed PREROUTING append
# must not remove that pre-existing rule during rollback.
WING_TEST_RULES=("$WING_OUTPUT_RULE")
WING_FAIL_ADD_RULE="$WING_PREROUTING_RULE"
WING_FAIL_ADD_STATUS=32
export WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
if wing_add_nat_redirects; then fail "Wing NAT installer ignored second append failure with existing OUTPUT hook"; else status=$?; fi
[[ "$status" == 32 ]] || fail "Wing NAT installer changed second append failure status to $status"
[[ "${#WING_TEST_RULES[@]}" == 1 && "${WING_TEST_RULES[0]}" == "$WING_OUTPUT_RULE" ]] ||
	fail "Wing NAT rollback deleted an OUTPUT hook that predated the transaction"
unset WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS
echo "Wing NAT rollback preserves pre-existing redirect state: PASS"

# Cleanup errors must not replace the primary append failure; report both.
WING_TEST_RULES=()
WING_FAIL_ADD_RULE="$WING_PREROUTING_RULE"
WING_FAIL_ADD_STATUS=35
WING_FAIL_DELETE_RULE="$WING_OUTPUT_RULE"
WING_FAIL_DELETE_STATUS=23
export WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS WING_FAIL_DELETE_RULE WING_FAIL_DELETE_STATUS
if wing_add_nat_redirects 2> "$TEST_DIR/rollback.err"; then fail "Wing NAT installer accepted a failed append with failed rollback"; else status=$?; fi
[[ "$status" == 35 ]] || fail "Wing NAT rollback failure masked primary append status (got $status)"
grep -Fq 'status=23' "$TEST_DIR/rollback.err" || fail "Wing NAT rollback failure was not logged"
[[ "${#WING_TEST_RULES[@]}" == 1 && "${WING_TEST_RULES[0]}" == "$WING_OUTPUT_RULE" ]] ||
	fail "Wing NAT rollback failure fixture did not preserve the surviving OUTPUT rule"
unset WING_FAIL_ADD_RULE WING_FAIL_ADD_STATUS WING_FAIL_DELETE_RULE WING_FAIL_DELETE_STATUS
WING_TEST_RULES=()
echo "Wing NAT rollback errors are reported without masking the primary failure: PASS"

WING_TEST_RULES=()
WING_FAIL_CHECK_RULE="$WING_PREROUTING_RULE"
WING_FAIL_CHECK_STATUS=33
export WING_FAIL_CHECK_RULE WING_FAIL_CHECK_STATUS
if wing_add_nat_redirects; then fail "Wing NAT installer ignored PREROUTING query failure"; else status=$?; fi
[[ "$status" == 33 && "${#WING_TEST_RULES[@]}" == 0 ]] ||
	fail "Wing NAT installer failed to roll back after PREROUTING query error"
unset WING_FAIL_CHECK_RULE WING_FAIL_CHECK_STATUS
echo "Wing NAT redirect installation rolls back after state-query errors: PASS"

# Proxy startup now launches ipt2socks only after DNSMasq reload succeeds,
# and rolls back the child plus the config line if firewall policy setup fails.
prepare() { :; }
ipset() { return 0; }
WING_IPT2SOCKS_PID_FILE="$TEST_DIR/ipt2socks.pid"
export WING_IPT2SOCKS_PID_FILE
mkdir -p "$TEST_DIR/proxy-bin"
cat > "$TEST_DIR/proxy-bin/ipt2socks" <<'EOF'
#!/bin/sh
printf '%s\n' "$$" > "$WING_IPT2SOCKS_PID_FILE"
exec sleep 30
EOF
chmod 700 "$TEST_DIR/proxy-bin/ipt2socks"
PATH="$TEST_DIR/proxy-bin:$PATH"
export PATH
inject()
{
	printf 'inject %s\n' "$*" >> "$TEST_DIR/proxy-inject.log"
	local attempt=0
	while [ ! -s "$WING_IPT2SOCKS_PID_FILE" ] && [ "$attempt" -lt 30 ]; do
		sleep 0.1
		attempt=$((attempt + 1))
	done
	return "${WING_PROXY_INJECT_STATUS:-0}"
}
_OS=PADAVAN
_DNSMASQ_CONF="$TEST_DIR/proxy-dnsmasq.conf"
_GFWLIST_CONF="$TEST_DIR/gfwlist.txt"
_WING_RESTART_DHCPD="$TEST_DIR/restart_dhcpd"
: > "$_DNSMASQ_CONF"
: > "$TEST_DIR/proxy-inject.log"
: > "$WING_TEST_LOG"
WING_TEST_STATUS=41
export WING_TEST_STATUS
WING_PROXY_INJECT_STATUS=0
export WING_PROXY_INJECT_STATUS
rm -f "$WING_IPT2SOCKS_PID_FILE"
if proxy 1 socks5 192.0.2.10 1080; then fail "Wing launched proxy despite DNSMasq reload failure"; else status=$?; fi
[[ "$status" == 41 ]] || fail "Wing changed DNSMasq restart failure status to $status"
[[ ! -s "$WING_IPT2SOCKS_PID_FILE" ]] || fail "Wing launched ipt2socks before DNSMasq was ready"
if grep -Fqx "gfwlist=$_GFWLIST_CONF" "$_DNSMASQ_CONF"; then fail "Wing left GFW list config after DNSMasq start failure"; fi
[[ "$(wc -l < "$WING_TEST_LOG" | tr -d ' ')" == 2 ]] || fail "Wing did not reload DNSMasq after removing the failed GFW list config"
echo "Wing DNSMasq startup failure prevents ipt2socks launch and reloads rollback: PASS"

: > "$_DNSMASQ_CONF"
: > "$WING_TEST_LOG"
: > "$TEST_DIR/proxy-inject.log"
rm -f "$WING_IPT2SOCKS_PID_FILE"
WING_TEST_STATUS=0
WING_PROXY_INJECT_STATUS=37
export WING_TEST_STATUS WING_PROXY_INJECT_STATUS
if proxy 1 socks5 192.0.2.10 1080; then fail "Wing ignored proxy NAT injection failure"; else status=$?; fi
[[ "$status" == 37 ]] || fail "Wing changed proxy NAT injection failure status to $status"
[[ -s "$WING_IPT2SOCKS_PID_FILE" ]] || fail "Wing did not start the SOCKS listener before NAT injection"
proxy_pid=$(cat "$WING_IPT2SOCKS_PID_FILE")
if kill -0 "$proxy_pid" 2>/dev/null; then fail "Wing left ipt2socks running after NAT injection failure"; fi
if grep -Fqx "gfwlist=$_GFWLIST_CONF" "$_DNSMASQ_CONF"; then fail "Wing left its newly-added DNSMasq GFW list setting after NAT failure"; fi
[[ "$(wc -l < "$WING_TEST_LOG" | tr -d ' ')" == 2 ]] || fail "Wing did not reload DNSMasq after NAT failure rollback"
echo "Wing NAT startup failure reaps its owned listener and rolls back DNSMasq: PASS"


# A pre-existing DNSMasq line belongs to prior service state and must not be
# removed when a later Wing firewall setup attempt fails.
: > "$_DNSMASQ_CONF"
printf '%s\n' "gfwlist=$_GFWLIST_CONF" >> "$_DNSMASQ_CONF"
: > "$WING_TEST_LOG"
rm -f "$WING_IPT2SOCKS_PID_FILE"
WING_PROXY_INJECT_STATUS=36
export WING_PROXY_INJECT_STATUS
if proxy 1 socks5 192.0.2.10 1080; then fail "Wing ignored NAT failure with pre-existing DNSMasq config"; else status=$?; fi
[[ "$status" == 36 ]] || fail "Wing changed proxy failure with pre-existing DNS config to $status"
grep -Fqx "gfwlist=$_GFWLIST_CONF" "$_DNSMASQ_CONF" || fail "Wing removed a DNSMasq line not created by this start"
[[ ! -s "$WING_TEST_LOG" ]] || fail "Wing restarted DNSMasq while preserving pre-existing config"
proxy_pid=$(cat "$WING_IPT2SOCKS_PID_FILE")
if kill -0 "$proxy_pid" 2>/dev/null; then fail "Wing left its listener alive after failure with pre-existing config"; fi
echo "Wing rollback preserves pre-existing DNSMasq state: PASS"

: > "$_DNSMASQ_CONF"
: > "$WING_TEST_LOG"
rm -f "$WING_IPT2SOCKS_PID_FILE"
WING_PROXY_INJECT_STATUS=0
export WING_PROXY_INJECT_STATUS
proxy 1 socks5 192.0.2.10 1080 || fail "Wing successful SOCKS proxy setup failed"
[[ -s "$WING_IPT2SOCKS_PID_FILE" ]] || fail "Wing successful setup did not launch ipt2socks"
proxy_pid=$(cat "$WING_IPT2SOCKS_PID_FILE")
kill -0 "$proxy_pid" 2>/dev/null || fail "Wing successful setup did not retain its listener"
wing_capture_ipt2socks_identity "$proxy_pid" || fail "Wing could not capture its test listener identity"
[[ "$READLINK_CALLS" == 0 ]] || fail "Wing process identity invoked unavailable readlink"
[[ "$WING_IPT2SOCKS_IDENTITY_EXE" =~ ^[0-9]+:[0-9]+$ ]] || fail "Wing did not retain a device:inode executable identity"
wing_terminate_ipt2socks "$proxy_pid" "$WING_IPT2SOCKS_IDENTITY_START_TIME" "$WING_IPT2SOCKS_IDENTITY_COMM" "$WING_IPT2SOCKS_IDENTITY_EXE" ||
	fail "Wing failed to reap its own ipt2socks child"
if kill -0 "$proxy_pid" 2>/dev/null; then fail "Wing listener cleanup left the child alive"; fi
echo "Wing successful SOCKS setup retains listener and owner cleanup is bounded: PASS"

# The CLI start() wrapper must not erase proxy error statuses, and the direct
# SOCKS5 listener mode is a successful terminal path rather than status 1.
WING_START_CALL_LOG="$TEST_DIR/start-call.log"
: > "$WING_START_CALL_LOG"
WING_TEST_PROTO=socks5
WING_TEST_PROXY_STATUS=37
parse_url()
{
	_PROTO="$WING_TEST_PROTO"
	_HOST=192.0.2.10
	_PORT=1080
	_USER=method
	_PASS=secret
}
proxy()
{
	printf '%s\n' "$*" >> "$WING_START_CALL_LOG"
	return "$WING_TEST_PROXY_STATUS"
}
usage()
{
	printf 'usage\n' >> "$WING_START_CALL_LOG"
	return 99
}
if start 5 socks5://example.invalid; then status=0; else status=$?; fi
[[ "$status" == 37 ]] || fail "Wing start() masked proxy startup status (got $status)"
grep -Fqx '5 socks5 192.0.2.10 1080' "$WING_START_CALL_LOG" || fail "Wing start() passed incorrect SOCKS5 listener arguments"
if grep -Fqx usage "$WING_START_CALL_LOG"; then fail "Wing valid SOCKS5 start was routed to usage"; fi

: > "$WING_START_CALL_LOG"
WING_TEST_PROTO=ss
WING_TEST_PROXY_STATUS=43
if start 5 ss://example.invalid; then status=0; else status=$?; fi
[[ "$status" == 43 ]] || fail "Wing non-SOCKS start() masked proxy startup status (got $status)"
grep -Fqx '5 ss 127.0.0.1 1080' "$WING_START_CALL_LOG" || fail "Wing non-SOCKS start() changed local proxy listener arguments"

: > "$WING_START_CALL_LOG"
WING_TEST_PROTO=socks5
WING_TEST_PROXY_STATUS=0
start 5 socks5://example.invalid || fail "Wing successful SOCKS5 start() returned failure"
grep -Fqx '5 socks5 192.0.2.10 1080' "$WING_START_CALL_LOG" || fail "Wing successful SOCKS5 start() skipped proxy setup"
if grep -Fqx usage "$WING_START_CALL_LOG"; then fail "Wing successful SOCKS5 start() called usage"; fi
echo "Wing start() preserves proxy errors and returns success for SOCKS5 mode: PASS"

# A stale owner snapshot must never signal a process after its PID identity
# has changed. The real child is then terminated using its verified snapshot.
sleep 30 &
foreign_pid=$!
wing_capture_ipt2socks_identity "$foreign_pid" || fail "could not capture control process identity"
foreign_start_time=$((WING_IPT2SOCKS_IDENTITY_START_TIME + 1))
if wing_terminate_ipt2socks "$foreign_pid" "$foreign_start_time" "$WING_IPT2SOCKS_IDENTITY_COMM" "$WING_IPT2SOCKS_IDENTITY_EXE"; then
	fail "Wing terminated a process whose start time did not match the owner snapshot"
else
	identity_status=$?
fi
[[ "$identity_status" == 2 ]] || fail "Wing changed stale-identity rejection status to $identity_status"
kill -0 "$foreign_pid" 2>/dev/null || fail "Wing signalled a foreign process after PID identity mismatch"
wing_terminate_ipt2socks "$foreign_pid" "$WING_IPT2SOCKS_IDENTITY_START_TIME" "$WING_IPT2SOCKS_IDENTITY_COMM" "$WING_IPT2SOCKS_IDENTITY_EXE" ||
	fail "Wing could not clean up the control process with a matching identity"
if kill -0 "$foreign_pid" 2>/dev/null; then fail "Wing identity-matched cleanup left the control process alive"; fi
echo "Wing ipt2socks cleanup refuses stale PID identities: PASS"
