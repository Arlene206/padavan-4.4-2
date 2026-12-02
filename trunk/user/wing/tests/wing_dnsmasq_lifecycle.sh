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
	-e '/^wing_iptables_delete_all()$/,/^}/p' \
	-e '/^wing_remove_nat_redirects()$/,/^}/p' \
	-e '/^wing_add_nat_redirects()$/,/^}/p' \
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
