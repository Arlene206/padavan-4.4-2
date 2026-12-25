#!/bin/bash
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$HERE/../detect.sh"
T=$(mktemp -d /tmp/mwan-test.XXXXXX)
BIN="$T/bin" LOG="$T/log" LOCK="$T/lock" PWNED="$T/pwned" SLEEP_LOG="$T/sleep.log" SYS_NET="$T/sys/class/net" RULES="$T/rules" ROUTES="$T/routes" PPP0_CALLS="$T/ppp0-calls"
mkdir -p "$BIN" "$SYS_NET/ppp0" "$SYS_NET/ppp1"
trap 'rm -rf "$T"' EXIT HUP INT TERM
fail() { echo "PPPoE-MWAN regression: FAIL: $*" >&2; exit 1; }
cat > "$BIN/nvram" <<'MOCK'
#!/bin/sh
[ "$1" = get_checked ] || exit 90
[ "${FAIL_NVRAM:-}" != "$2" ] || exit 53
case "$2" in
 pppoe_num) echo "${PPP_NUM:-2}";;
 pppoemwan_443) echo 1;;
 pppoemwan_rules_x) echo 1;;
 pppoemwan_staticnum_x) echo 1;;
 pppoemwan_ip_x0) echo "${STATIC_IP:-203.0.113.7}";;
 pppoemwan_interface_x0) echo "${STATIC_INTERFACE:-2}";;
 *) exit 91;;
esac
MOCK
cat > "$BIN/ifconfig" <<'MOCK'
#!/bin/sh
case "$1" in
 br0) [ "${FAIL_BR0:-0}" != 1 ] || exit 32; echo 'br0 Link encap:Ethernet'; echo " inet addr:${LAN_IP:-192.168.50.1} Bcast:192.168.50.255 Mask:${LAN_MASK:-255.255.255.0}";;
 ppp0)
	echo "ifconfig ppp0" >> "$LOG"
	[ "${FAIL_PPP0:-0}" != 1 ] || exit 44
	ppp0_ip="${PPP0_IP:-198.51.100.2}"
	if [ "${CHANGING_PPP0:-0}" = 1 ]; then
		calls=0
		[ ! -f "$PPP0_CALLS" ] || calls="$(cat "$PPP0_CALLS")"
		calls=$((calls + 1))
		printf '%s\n' "$calls" > "$PPP0_CALLS"
		if [ "$calls" -eq 1 ]; then ppp0_ip=198.51.100.2; else ppp0_ip=198.51.100.99; fi
	fi
	echo " inet addr:$ppp0_ip P-t-P:198.51.100.1 Mask:255.255.255.255"
	;;
 ppp1) echo "ifconfig ppp1" >> "$LOG"; [ "${PPP1_UP:-1}" = 1 ] || exit 1; echo ' inet addr:203.0.113.2 P-t-P:203.0.113.1 Mask:255.255.255.255';;
 *) exit 1;;
esac
MOCK
cat > "$BIN/iptables-save" <<'MOCK'
#!/bin/sh
[ "${FAIL_SAVE:-}" != "${2:-}" ] || exit 33
if [ "${MALFORMED:-0}" = 1 ] && [ "${2:-}" = mangle ]; then
	printf '%s\n' '-A PREROUTING -i br0 -m comment --comment "unterminated br0'
	exit 0
fi
if [ "${2:-}" = mangle ]; then
	echo '-A PREROUTING -i br0 -m comment --comment "Padavan-PPPoE-MWAN" -j ACCEPT'
	echo '-A PREROUTING -m conntrack --ctstate NEW -j ACCEPT'
	echo '-A FORWARD -i br0 -j ACCEPT'
	echo '-A INPUT -m comment --comment "unrelated br0 rule" -j ACCEPT'
	if [ "${MALICIOUS:-0}" = 1 ]; then printf '%s\n' "-A FORWARD -m comment --comment '\$(touch $PWNED)' -j ACCEPT"; fi
fi
if [ "${2:-}" = nat ]; then
	echo '-A POSTROUTING -o ppp0 -j MASQUERADE'
	echo '-A PREROUTING -i ppp1 -j ACCEPT'
	echo '-A POSTROUTING -o ppp2 -m comment --comment "Padavan-PPPoE-MWAN" -j FULLCONENAT'
fi
MOCK
cat > "$BIN/iptables" <<'MOCK'
#!/bin/sh
printf 'iptables' >> "$LOG"; for x in "$@"; do printf '\t%s' "$x" >> "$LOG"; done; echo >> "$LOG"
case " $* " in *" ${FAIL_IPTABLES:-__never__} "*) exit 37;; esac
MOCK
cat > "$BIN/ip" <<'MOCK'
#!/bin/bash
printf 'ip' >> "$LOG"; for x in "$@"; do printf '\t%s' "$x" >> "$LOG"; done; echo >> "$LOG"
case " $* " in *" ${FAIL_IP:-__never__} "*) exit 39;; esac
case "$1 $2" in
 "rule show")
	while IFS=' ' read -r mark table protocol; do
		[ -n "$mark" ] || continue
		mark_number=$((10#$mark))
		if [ -n "$protocol" ]; then
			printf '32765: from all fwmark 0x%x lookup %s proto %s\n' "$mark_number" "$table" "$protocol"
		else
			printf '32765: from all fwmark 0x%x lookup %s\n' "$mark_number" "$table"
		fi
	done < "$RULES"
	;;
 "rule add")
	mark="$4"; table="$6"
	if awk -v mark="$mark" -v table="$table" '$1 == mark && $2 == table { found=1 } END { exit !found }' "$RULES"; then
		exit 17
	fi
	printf '%s %s\n' "$mark" "$table" >> "$RULES"
	;;
 "rule del")
	mark="$4"; table="$6"; tmp="$RULES.tmp"
	awk -v mark="$mark" -v table="$table" '
		$1 == mark && $2 == table && !deleted { deleted=1; next }
		{ print }
		END { if (!deleted) exit 2 }
	' "$RULES" > "$tmp" || { /bin/rm -f "$tmp"; exit 2; }
	mv "$tmp" "$RULES"
	;;
 "route flush")
	if [ "${3:-}" = table ]; then
		table="$4"; tmp="$ROUTES.tmp"
		awk -v table="$table" '$1 != table' "$ROUTES" > "$tmp"
		mv "$tmp" "$ROUTES"
	fi
	;;
 "route replace")
	if [ "${3:-}" = default ] && [ "${4:-}" = via ] && [ "${6:-}" = dev ] && [ "${8:-}" = table ]; then
		table="$9"; gateway="$5"; iface="$7"; tmp="$ROUTES.tmp"
		awk -v table="$table" '$1 != table' "$ROUTES" > "$tmp"
		printf '%s %s %s\n' "$table" "$gateway" "$iface" >> "$tmp"
		mv "$tmp" "$ROUTES"
	fi
	;;
esac
MOCK
cat > "$BIN/logger" <<'MOCK'
#!/bin/sh
exit 0
MOCK
cat > "$BIN/sleep" <<'MOCK'
#!/bin/sh
[ "$#" -eq 1 ] && [ "$1" = 1 ] || exit 92
printf '%s\n' "$1" >> "$SLEEP_LOG"
MOCK
cat > "$BIN/rm" <<'MOCK'
#!/bin/sh
case " $* " in *" $LOCK "*) [ "${FAIL_CLEANUP:-0}" != 1 ] || exit 41;; esac
exec /bin/rm "$@"
MOCK
chmod +x "$BIN"/*
export PATH="$BIN:$PATH" LOG LOCK PWNED SLEEP_LOG RULES ROUTES PPP0_CALLS MWAN_LOCKFILE="$LOCK" MWAN_SYS_CLASS_NET="$SYS_NET"
reset() { /bin/rm -f "$LOCK" "$LOG" "$PWNED" "$SLEEP_LOG" "$PPP0_CALLS"; : > "$LOG"; : > "$SLEEP_LOG"; : > "$RULES"; : > "$ROUTES"; mkdir -p "$SYS_NET/ppp0" "$SYS_NET/ppp1"; unset FAIL_BR0 FAIL_SAVE FAIL_IPTABLES FAIL_IP FAIL_CLEANUP FAIL_PPP0 FAIL_NVRAM MALFORMED MALICIOUS PPP_NUM PPP1_UP PPP0_IP STATIC_IP STATIC_INTERFACE LAN_IP LAN_MASK CHANGING_PPP0; }
run() { set +e; bash "$SCRIPT"; RC=$?; set -e; }

assert_config_read_failure_preserves_policy() {
	if grep -Eq '^iptables[[:space:]]+-t[[:space:]]+(mangle|nat)[[:space:]]+(-D|-A)([[:space:]]|$)' "$LOG"; then
		fail 'firewall policy changed after an NVRAM preflight failure'
	fi
	if grep -Eq '^ip[[:space:]]+(rule[[:space:]]+(add|del)|route[[:space:]]+(flush|add|replace))([[:space:]]|$)' "$LOG"; then
		fail 'policy/default routes changed after an NVRAM preflight failure'
	fi
	[ ! -e "$LOCK" ] || fail 'NVRAM preflight failure leaked the lock'
}

assert_cleanup_failure_stops_policy() {
	if grep -Eq '^iptables[[:space:]]+-t[[:space:]]+(mangle|nat)[[:space:]]+-A([[:space:]]|$)' "$LOG"; then
		fail 'new firewall rules were added after old-policy cleanup failed'
	fi
	if grep -Eq '^ip[[:space:]]+(rule[[:space:]]+add|route[[:space:]]+(add|replace))([[:space:]]|$)' "$LOG"; then
		fail 'policy/default routes were changed after old-policy cleanup failed'
	fi
	grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'route-cache cleanup was skipped'
}

reset; export FAIL_NVRAM=pppoe_num; run; [ "$RC" = 53 ] || fail "PPP count read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN PPP count read failure preserves the old policy: PASS'
reset; export FAIL_NVRAM=pppoemwan_443; run; [ "$RC" = 53 ] || fail "443 selector read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN 443 selector read failure preserves the old policy: PASS'
reset; export FAIL_NVRAM=pppoemwan_rules_x; run; [ "$RC" = 53 ] || fail "static-rule enable read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN static-rule enable read failure preserves the old policy: PASS'
reset; export FAIL_NVRAM=pppoemwan_staticnum_x; run; [ "$RC" = 53 ] || fail "static-rule count read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN static-rule count read failure preserves the old policy: PASS'
reset; export FAIL_NVRAM=pppoemwan_ip_x0; run; [ "$RC" = 53 ] || fail "static IP read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN static-IP read failure preserves the old policy: PASS'

reset; export STATIC_IP=010.0.0.7; run
[ "$RC" = 2 ] || fail "octal-ambiguous static IPv4 status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects octal-ambiguous static IPv4 before policy cleanup: PASS'
reset; export FAIL_NVRAM=pppoemwan_interface_x0; run; [ "$RC" = 53 ] || fail "static interface read status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN static-interface read failure preserves the old policy: PASS'

reset; export LAN_MASK=255.255.0.0; run
[ "$RC" = 0 ] || fail "configured /16 LAN netmask status $RC"
grep -Fq $'iptables\t-t\tmangle\t-A\tPREROUTING\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-s\t192.168.50.1/16' "$LOG" || fail "mangle rule did not use the configured /16 LAN prefix"
grep -Fq $'iptables\t-t\tnat\t-A\tPOSTROUTING\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-o\tppp0\t-s\t192.168.50.1/16' "$LOG" || fail "NAT rule did not use the configured /16 LAN prefix"
echo 'PPPoE-MWAN uses the configured /16 LAN subnet for mangle and NAT rules: PASS'

reset; export LAN_MASK=255.0.255.0; run
[ "$RC" = 2 ] || fail "non-contiguous LAN netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects non-contiguous bridge netmasks before policy cleanup: PASS'

reset; run; [ "$RC" = 0 ] || fail "normal run status $RC"; [ ! -e "$LOCK" ] || fail 'normal run leaked lock'
grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tACCEPT' "$LOG" || fail 'exact owned mangle rule was not removed'
grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp2\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tFULLCONENAT' "$LOG" || fail 'exact owned NAT rule was not removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-m\tconntrack\t--ctstate\tNEW' "$LOG" || fail 'unrelated conntrack rule was removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tFORWARD\t-i\tbr0\t-j\tACCEPT' "$LOG" || fail 'unrelated bridge rule was removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tINPUT\t-m\tcomment\t--comment\tunrelated br0 rule\t-j\tACCEPT' "$LOG" || fail 'unrelated comment rule was removed'
! grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp0\t-j\tMASQUERADE' "$LOG" || fail 'primary PPP masquerade rule was removed'
! grep -Fq $'iptables\t-t\tnat\t-D\tPREROUTING\t-i\tppp1\t-j\tACCEPT' "$LOG" || fail 'unrelated PPP NAT rule was removed'
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1\tnexthop\tvia\t203.0.113.2\tdev\tppp1\tweight\t1' "$LOG" || fail 'multipath default route'
echo 'PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS'

[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'first run did not install exactly two policy rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'first run did not install exactly two peer routes'
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "repeated WAN reconciliation status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'repeated run accumulated duplicate policy rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'repeated run accumulated duplicate peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'repeated run retained a stale PPP0 gateway'
echo 'PPPoE-MWAN repeated WAN events replace rules and gateways idempotently: PASS'

/bin/rm -rf "$SYS_NET/ppp1"
run
[ "$RC" = 0 ] || fail "peer-down reconciliation status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 1 ] || fail 'peer-down left a stale policy rule'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 1 ] || fail 'peer-down left a stale policy route'
! grep -q '^22 ' "$RULES" || fail 'peer-down retained PPP1 fwmark rule'
! grep -q '^220 ' "$ROUTES" || fail 'peer-down retained PPP1 route table'
echo 'PPPoE-MWAN peer-down removes the disconnected peer policy route: PASS'
reset; export FAIL_SAVE=mangle; run; [ "$RC" = 33 ] || fail "iptables-save status $RC"; [ ! -e "$LOCK" ] || fail 'save failure leaked lock'; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN mangle snapshot failure blocks new policy: PASS'
reset; export FAIL_SAVE=nat; run; [ "$RC" = 33 ] || fail "NAT snapshot status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN NAT snapshot failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='-D'; run; [ "$RC" = 37 ] || fail "old-rule deletion status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN old-rule deletion failure blocks new policy: PASS'
reset; export MALFORMED=1; run; [ "$RC" = 2 ] || fail "malformed saved rule status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN malformed saved rule blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule show'; run; [ "$RC" = 39 ] || fail "policy rule snapshot status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule snapshot failure blocks new policy: PASS'
reset; printf '21 210 static\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "proto-tagged policy-rule cleanup status $RC"
grep -Fq 
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed rule deletion discarded its ownership rule'
[ ! -s "$ROUTES" ] || fail 'successful table flush did not remove the stale route'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy rule cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'rule-delete retry did not use the current PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rule-delete retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed rule deletion retains ownership for a successful retry: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='route flush table'; run; [ "$RC" = 39 ] || fail "policy table cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed table flush discarded its ownership rule'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy table cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'retry did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS'
echo 'PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"; grep -Fq '203.0.113.2' "$LOG" || fail 'ppp1 reconciliation stopped after ppp0 probe failure'; ! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'; echo 'PPPoE-MWAN reports ifconfig errors on existing PPP interfaces and continues independent peers: PASS'
reset; /bin/rm -rf "$SYS_NET/ppp1"; run; [ "$RC" = 0 ] || fail "missing ppp1 status $RC"; ! grep -Fq '203.0.113.2' "$LOG" || fail 'absent ppp1 appeared in route'; ! grep -Fq 'ifconfig ppp1' "$LOG" || fail 'ifconfig ran for an interface absent from sysfs'
reset; export PPP_NUM=08; run; [ "$RC" = 0 ] || fail "decimal 08 status $RC"
# A leading-zero peer index is never generated; preserve unrelated policy tables.
reset; printf '201 2010\n' > "$RULES"; printf '2010 192.0.2.10 ppp9\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "foreign leading-zero table status $RC"
grep -Fxq '201 2010' "$RULES" || fail 'foreign leading-zero policy rule was removed'
grep -Fxq '2010 192.0.2.10 ppp9' "$ROUTES" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+flush[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+del[[:space:]]+fwmark[[:space:]]+201[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero policy rule was deleted'
echo 'PPPoE-MWAN preserves foreign leading-zero policy tables: PASS'

reset; export PPP_NUM=0; run; [ "$RC" = 2 ] || fail "zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=000; run; [ "$RC" = 2 ] || fail "zero-padded zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero-padded PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=999999999999999999999; run; [ "$RC" = 2 ] || fail "oversized PPP count status $RC"
reset
printf 'foreign lock owner\n' > "$LOCK"
run
[ "$RC" = 1 ] || fail "contended lock timeout status $RC"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] || fail "lock wait was not bounded to 30 seconds"
[ "$(cat "$LOCK")" = 'foreign lock owner' ] || fail 'timed-out waiter removed or modified a foreign lock'
[ ! -s "$LOG" ] || fail 'commands ran without acquiring the shared lock'
echo 'PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS'
reset; ! grep -Eq '(^|[[:space:]])eval[[:space:]]' "$SCRIPT" || fail 'unsafe eval remains'
! grep -Eq '^[[:space:]]*set[[:space:]]+-e' "$SCRIPT" || fail 'unexpected errexit mode'
echo 'PPPoE detect status and command-safety regression: PASS'

# Static-client indexes map to the 1-based peer mark/table generated below.
reset; export STATIC_INTERFACE=02; run
[ "$RC" = 0 ] || fail "zero-padded static interface status $RC"
grep -Eq 'iptables[[:space:]]+-t[[:space:]]+mangle.*--set-mark[[:space:]]+22$' "$LOG" || fail 'zero-padded static interface did not normalize to fwmark 22'
grep -Eq 'ip[[:space:]]+rule[[:space:]]+add[[:space:]]+fwmark[[:space:]]+22[[:space:]]+table[[:space:]]+220$' "$LOG" || fail 'static interface did not map to configured PPP peer route table'
echo 'PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS'

reset; export STATIC_INTERFACE=0; run
[ "$RC" = 2 ] || fail "zero static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS'

reset; export STATIC_INTERFACE=3; run
[ "$RC" = 2 ] || fail "out-of-range static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS'

reset; export LAN_MASK=0.0.0.0; run
[ "$RC" = 2 ] || fail "zero bridge netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS'

reset; export LAN_IP=0.0.0.0; run
[ "$RC" = 2 ] || fail "unspecified bridge IPv4 address status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS'

reset; export STATIC_IP=224.0.0.1; run
[ "$RC" = 2 ] || fail "multicast static-client IP status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS'

reset; export PPP0_IP=0.0.0.0; run
[ "$RC" = 0 ] || fail "unusable PPP local address status $RC"
! grep -Fxq '21 210' "$RULES" || fail 'unspecified PPP local address received a policy route'
grep -Fxq '22 220' "$RULES" || fail 'usable PPP1 route disappeared with unusable PPP0 address'
echo 'PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS'

# Both route planes must consume the same per-peer address snapshot.
reset; export CHANGING_PPP0=1; run
[ "$RC" = 0 ] || fail "changing PPP address snapshot status $RC"
[ "$(cat "$PPP0_CALLS")" = 1 ] || fail "ppp0 address was fetched more than once"
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'
ip\troute\tflush\ttable\t210' "$LOG" || fail 'proto-tagged policy table was not flushed'
grep -Fq 
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed rule deletion discarded its ownership rule'
[ ! -s "$ROUTES" ] || fail 'successful table flush did not remove the stale route'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy rule cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'rule-delete retry did not use the current PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rule-delete retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed rule deletion retains ownership for a successful retry: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='route flush table'; run; [ "$RC" = 39 ] || fail "policy table cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed table flush discarded its ownership rule'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy table cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'retry did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS'
echo 'PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"; grep -Fq '203.0.113.2' "$LOG" || fail 'ppp1 reconciliation stopped after ppp0 probe failure'; ! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'; echo 'PPPoE-MWAN reports ifconfig errors on existing PPP interfaces and continues independent peers: PASS'
reset; /bin/rm -rf "$SYS_NET/ppp1"; run; [ "$RC" = 0 ] || fail "missing ppp1 status $RC"; ! grep -Fq '203.0.113.2' "$LOG" || fail 'absent ppp1 appeared in route'; ! grep -Fq 'ifconfig ppp1' "$LOG" || fail 'ifconfig ran for an interface absent from sysfs'
reset; export PPP_NUM=08; run; [ "$RC" = 0 ] || fail "decimal 08 status $RC"
# A leading-zero peer index is never generated; preserve unrelated policy tables.
reset; printf '201 2010\n' > "$RULES"; printf '2010 192.0.2.10 ppp9\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "foreign leading-zero table status $RC"
grep -Fxq '201 2010' "$RULES" || fail 'foreign leading-zero policy rule was removed'
grep -Fxq '2010 192.0.2.10 ppp9' "$ROUTES" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+flush[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+del[[:space:]]+fwmark[[:space:]]+201[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero policy rule was deleted'
echo 'PPPoE-MWAN preserves foreign leading-zero policy tables: PASS'

reset; export PPP_NUM=0; run; [ "$RC" = 2 ] || fail "zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=000; run; [ "$RC" = 2 ] || fail "zero-padded zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero-padded PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=999999999999999999999; run; [ "$RC" = 2 ] || fail "oversized PPP count status $RC"
reset
printf 'foreign lock owner\n' > "$LOCK"
run
[ "$RC" = 1 ] || fail "contended lock timeout status $RC"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] || fail "lock wait was not bounded to 30 seconds"
[ "$(cat "$LOCK")" = 'foreign lock owner' ] || fail 'timed-out waiter removed or modified a foreign lock'
[ ! -s "$LOG" ] || fail 'commands ran without acquiring the shared lock'
echo 'PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS'
reset; ! grep -Eq '(^|[[:space:]])eval[[:space:]]' "$SCRIPT" || fail 'unsafe eval remains'
! grep -Eq '^[[:space:]]*set[[:space:]]+-e' "$SCRIPT" || fail 'unexpected errexit mode'
echo 'PPPoE detect status and command-safety regression: PASS'

# Static-client indexes map to the 1-based peer mark/table generated below.
reset; export STATIC_INTERFACE=02; run
[ "$RC" = 0 ] || fail "zero-padded static interface status $RC"
grep -Eq 'iptables[[:space:]]+-t[[:space:]]+mangle.*--set-mark[[:space:]]+22$' "$LOG" || fail 'zero-padded static interface did not normalize to fwmark 22'
grep -Eq 'ip[[:space:]]+rule[[:space:]]+add[[:space:]]+fwmark[[:space:]]+22[[:space:]]+table[[:space:]]+220$' "$LOG" || fail 'static interface did not map to configured PPP peer route table'
echo 'PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS'

reset; export STATIC_INTERFACE=0; run
[ "$RC" = 2 ] || fail "zero static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS'

reset; export STATIC_INTERFACE=3; run
[ "$RC" = 2 ] || fail "out-of-range static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS'

reset; export LAN_MASK=0.0.0.0; run
[ "$RC" = 2 ] || fail "zero bridge netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS'

reset; export LAN_IP=0.0.0.0; run
[ "$RC" = 2 ] || fail "unspecified bridge IPv4 address status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS'

reset; export STATIC_IP=224.0.0.1; run
[ "$RC" = 2 ] || fail "multicast static-client IP status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS'

reset; export PPP0_IP=0.0.0.0; run
[ "$RC" = 0 ] || fail "unusable PPP local address status $RC"
! grep -Fxq '21 210' "$RULES" || fail 'unspecified PPP local address received a policy route'
grep -Fxq '22 220' "$RULES" || fail 'usable PPP1 route disappeared with unusable PPP0 address'
echo 'PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS'

# Both route planes must consume the same per-peer address snapshot.
reset; export CHANGING_PPP0=1; run
[ "$RC" = 0 ] || fail "changing PPP address snapshot status $RC"
[ "$(cat "$PPP0_CALLS")" = 1 ] || fail "ppp0 address was fetched more than once"
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'
ip\trule\tdel\tfwmark\t21\ttable\t210' "$LOG" || fail 'proto-tagged policy rule was not deleted'
flush_line=$(grep -nF 
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed rule deletion discarded its ownership rule'
[ ! -s "$ROUTES" ] || fail 'successful table flush did not remove the stale route'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy rule cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'rule-delete retry did not use the current PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rule-delete retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed rule deletion retains ownership for a successful retry: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='route flush table'; run; [ "$RC" = 39 ] || fail "policy table cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed table flush discarded its ownership rule'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy table cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'retry did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS'
echo 'PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"; grep -Fq '203.0.113.2' "$LOG" || fail 'ppp1 reconciliation stopped after ppp0 probe failure'; ! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'; echo 'PPPoE-MWAN reports ifconfig errors on existing PPP interfaces and continues independent peers: PASS'
reset; /bin/rm -rf "$SYS_NET/ppp1"; run; [ "$RC" = 0 ] || fail "missing ppp1 status $RC"; ! grep -Fq '203.0.113.2' "$LOG" || fail 'absent ppp1 appeared in route'; ! grep -Fq 'ifconfig ppp1' "$LOG" || fail 'ifconfig ran for an interface absent from sysfs'
reset; export PPP_NUM=08; run; [ "$RC" = 0 ] || fail "decimal 08 status $RC"
# A leading-zero peer index is never generated; preserve unrelated policy tables.
reset; printf '201 2010\n' > "$RULES"; printf '2010 192.0.2.10 ppp9\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "foreign leading-zero table status $RC"
grep -Fxq '201 2010' "$RULES" || fail 'foreign leading-zero policy rule was removed'
grep -Fxq '2010 192.0.2.10 ppp9' "$ROUTES" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+flush[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+del[[:space:]]+fwmark[[:space:]]+201[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero policy rule was deleted'
echo 'PPPoE-MWAN preserves foreign leading-zero policy tables: PASS'

reset; export PPP_NUM=0; run; [ "$RC" = 2 ] || fail "zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=000; run; [ "$RC" = 2 ] || fail "zero-padded zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero-padded PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=999999999999999999999; run; [ "$RC" = 2 ] || fail "oversized PPP count status $RC"
reset
printf 'foreign lock owner\n' > "$LOCK"
run
[ "$RC" = 1 ] || fail "contended lock timeout status $RC"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] || fail "lock wait was not bounded to 30 seconds"
[ "$(cat "$LOCK")" = 'foreign lock owner' ] || fail 'timed-out waiter removed or modified a foreign lock'
[ ! -s "$LOG" ] || fail 'commands ran without acquiring the shared lock'
echo 'PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS'
reset; ! grep -Eq '(^|[[:space:]])eval[[:space:]]' "$SCRIPT" || fail 'unsafe eval remains'
! grep -Eq '^[[:space:]]*set[[:space:]]+-e' "$SCRIPT" || fail 'unexpected errexit mode'
echo 'PPPoE detect status and command-safety regression: PASS'

# Static-client indexes map to the 1-based peer mark/table generated below.
reset; export STATIC_INTERFACE=02; run
[ "$RC" = 0 ] || fail "zero-padded static interface status $RC"
grep -Eq 'iptables[[:space:]]+-t[[:space:]]+mangle.*--set-mark[[:space:]]+22$' "$LOG" || fail 'zero-padded static interface did not normalize to fwmark 22'
grep -Eq 'ip[[:space:]]+rule[[:space:]]+add[[:space:]]+fwmark[[:space:]]+22[[:space:]]+table[[:space:]]+220$' "$LOG" || fail 'static interface did not map to configured PPP peer route table'
echo 'PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS'

reset; export STATIC_INTERFACE=0; run
[ "$RC" = 2 ] || fail "zero static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS'

reset; export STATIC_INTERFACE=3; run
[ "$RC" = 2 ] || fail "out-of-range static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS'

reset; export LAN_MASK=0.0.0.0; run
[ "$RC" = 2 ] || fail "zero bridge netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS'

reset; export LAN_IP=0.0.0.0; run
[ "$RC" = 2 ] || fail "unspecified bridge IPv4 address status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS'

reset; export STATIC_IP=224.0.0.1; run
[ "$RC" = 2 ] || fail "multicast static-client IP status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS'

reset; export PPP0_IP=0.0.0.0; run
[ "$RC" = 0 ] || fail "unusable PPP local address status $RC"
! grep -Fxq '21 210' "$RULES" || fail 'unspecified PPP local address received a policy route'
grep -Fxq '22 220' "$RULES" || fail 'usable PPP1 route disappeared with unusable PPP0 address'
echo 'PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS'

# Both route planes must consume the same per-peer address snapshot.
reset; export CHANGING_PPP0=1; run
[ "$RC" = 0 ] || fail "changing PPP address snapshot status $RC"
[ "$(cat "$PPP0_CALLS")" = 1 ] || fail "ppp0 address was fetched more than once"
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'
ip\troute\tflush\ttable\t210' "$LOG" | head -n 1 | cut -d: -f1)
delete_line=$(grep -nF 
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed rule deletion discarded its ownership rule'
[ ! -s "$ROUTES" ] || fail 'successful table flush did not remove the stale route'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy rule cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'rule-delete retry did not use the current PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rule-delete retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed rule deletion retains ownership for a successful retry: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='route flush table'; run; [ "$RC" = 39 ] || fail "policy table cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed table flush discarded its ownership rule'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy table cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'retry did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS'
echo 'PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"; grep -Fq '203.0.113.2' "$LOG" || fail 'ppp1 reconciliation stopped after ppp0 probe failure'; ! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'; echo 'PPPoE-MWAN reports ifconfig errors on existing PPP interfaces and continues independent peers: PASS'
reset; /bin/rm -rf "$SYS_NET/ppp1"; run; [ "$RC" = 0 ] || fail "missing ppp1 status $RC"; ! grep -Fq '203.0.113.2' "$LOG" || fail 'absent ppp1 appeared in route'; ! grep -Fq 'ifconfig ppp1' "$LOG" || fail 'ifconfig ran for an interface absent from sysfs'
reset; export PPP_NUM=08; run; [ "$RC" = 0 ] || fail "decimal 08 status $RC"
# A leading-zero peer index is never generated; preserve unrelated policy tables.
reset; printf '201 2010\n' > "$RULES"; printf '2010 192.0.2.10 ppp9\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "foreign leading-zero table status $RC"
grep -Fxq '201 2010' "$RULES" || fail 'foreign leading-zero policy rule was removed'
grep -Fxq '2010 192.0.2.10 ppp9' "$ROUTES" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+flush[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+del[[:space:]]+fwmark[[:space:]]+201[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero policy rule was deleted'
echo 'PPPoE-MWAN preserves foreign leading-zero policy tables: PASS'

reset; export PPP_NUM=0; run; [ "$RC" = 2 ] || fail "zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=000; run; [ "$RC" = 2 ] || fail "zero-padded zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero-padded PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=999999999999999999999; run; [ "$RC" = 2 ] || fail "oversized PPP count status $RC"
reset
printf 'foreign lock owner\n' > "$LOCK"
run
[ "$RC" = 1 ] || fail "contended lock timeout status $RC"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] || fail "lock wait was not bounded to 30 seconds"
[ "$(cat "$LOCK")" = 'foreign lock owner' ] || fail 'timed-out waiter removed or modified a foreign lock'
[ ! -s "$LOG" ] || fail 'commands ran without acquiring the shared lock'
echo 'PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS'
reset; ! grep -Eq '(^|[[:space:]])eval[[:space:]]' "$SCRIPT" || fail 'unsafe eval remains'
! grep -Eq '^[[:space:]]*set[[:space:]]+-e' "$SCRIPT" || fail 'unexpected errexit mode'
echo 'PPPoE detect status and command-safety regression: PASS'

# Static-client indexes map to the 1-based peer mark/table generated below.
reset; export STATIC_INTERFACE=02; run
[ "$RC" = 0 ] || fail "zero-padded static interface status $RC"
grep -Eq 'iptables[[:space:]]+-t[[:space:]]+mangle.*--set-mark[[:space:]]+22$' "$LOG" || fail 'zero-padded static interface did not normalize to fwmark 22'
grep -Eq 'ip[[:space:]]+rule[[:space:]]+add[[:space:]]+fwmark[[:space:]]+22[[:space:]]+table[[:space:]]+220$' "$LOG" || fail 'static interface did not map to configured PPP peer route table'
echo 'PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS'

reset; export STATIC_INTERFACE=0; run
[ "$RC" = 2 ] || fail "zero static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS'

reset; export STATIC_INTERFACE=3; run
[ "$RC" = 2 ] || fail "out-of-range static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS'

reset; export LAN_MASK=0.0.0.0; run
[ "$RC" = 2 ] || fail "zero bridge netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS'

reset; export LAN_IP=0.0.0.0; run
[ "$RC" = 2 ] || fail "unspecified bridge IPv4 address status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS'

reset; export STATIC_IP=224.0.0.1; run
[ "$RC" = 2 ] || fail "multicast static-client IP status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS'

reset; export PPP0_IP=0.0.0.0; run
[ "$RC" = 0 ] || fail "unusable PPP local address status $RC"
! grep -Fxq '21 210' "$RULES" || fail 'unspecified PPP local address received a policy route'
grep -Fxq '22 220' "$RULES" || fail 'usable PPP1 route disappeared with unusable PPP0 address'
echo 'PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS'

# Both route planes must consume the same per-peer address snapshot.
reset; export CHANGING_PPP0=1; run
[ "$RC" = 0 ] || fail "changing PPP address snapshot status $RC"
[ "$(cat "$PPP0_CALLS")" = 1 ] || fail "ppp0 address was fetched more than once"
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'
ip\trule\tdel\tfwmark\t21\ttable\t210' "$LOG" | head -n 1 | cut -d: -f1)
[ "$flush_line" -lt "$delete_line" ] || fail 'proto-tagged rule was deleted before its route table was flushed'
echo 'PPPoE-MWAN recognizes iproute2 proto-tagged policy rules: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN policy-rule cleanup failure blocks new policy: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='rule del'; run; [ "$RC" = 39 ] || fail "policy rule cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed rule deletion discarded its ownership rule'
[ ! -s "$ROUTES" ] || fail 'successful table flush did not remove the stale route'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy rule cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'rule-delete retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'rule-delete retry did not use the current PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rule-delete retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed rule deletion retains ownership for a successful retry: PASS'
reset; printf '21 210\n' > "$RULES"; printf '210 198.51.100.2 ppp0\n' > "$ROUTES"; export FAIL_IP='route flush table'; run; [ "$RC" = 39 ] || fail "policy table cleanup status $RC"; assert_cleanup_failure_stops_policy
grep -Fxq '21 210' "$RULES" || fail 'failed table flush discarded its ownership rule'
unset FAIL_IP
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "policy table cleanup retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer rules'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'retry did not recreate exactly two peer routes'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'retry did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'retry retained the stale PPP0 gateway'
echo 'PPPoE-MWAN failed table flush retains ownership for a successful retry: PASS'
echo 'PPPoE-MWAN policy-table cleanup failure blocks new policy: PASS'
reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"; grep -Fq '203.0.113.2' "$LOG" || fail 'ppp1 reconciliation stopped after ppp0 probe failure'; ! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'; echo 'PPPoE-MWAN reports ifconfig errors on existing PPP interfaces and continues independent peers: PASS'
reset; /bin/rm -rf "$SYS_NET/ppp1"; run; [ "$RC" = 0 ] || fail "missing ppp1 status $RC"; ! grep -Fq '203.0.113.2' "$LOG" || fail 'absent ppp1 appeared in route'; ! grep -Fq 'ifconfig ppp1' "$LOG" || fail 'ifconfig ran for an interface absent from sysfs'
reset; export PPP_NUM=08; run; [ "$RC" = 0 ] || fail "decimal 08 status $RC"
# A leading-zero peer index is never generated; preserve unrelated policy tables.
reset; printf '201 2010\n' > "$RULES"; printf '2010 192.0.2.10 ppp9\n' > "$ROUTES"; run
[ "$RC" = 0 ] || fail "foreign leading-zero table status $RC"
grep -Fxq '201 2010' "$RULES" || fail 'foreign leading-zero policy rule was removed'
grep -Fxq '2010 192.0.2.10 ppp9' "$ROUTES" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+flush[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero route table was flushed'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+del[[:space:]]+fwmark[[:space:]]+201[[:space:]]+table[[:space:]]+2010$' "$LOG" || fail 'foreign leading-zero policy rule was deleted'
echo 'PPPoE-MWAN preserves foreign leading-zero policy tables: PASS'

reset; export PPP_NUM=0; run; [ "$RC" = 2 ] || fail "zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=000; run; [ "$RC" = 2 ] || fail "zero-padded zero PPP count status $RC"; assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN zero-padded PPP count is rejected before old policy cleanup: PASS'
reset; export PPP_NUM=999999999999999999999; run; [ "$RC" = 2 ] || fail "oversized PPP count status $RC"
reset
printf 'foreign lock owner\n' > "$LOCK"
run
[ "$RC" = 1 ] || fail "contended lock timeout status $RC"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] || fail "lock wait was not bounded to 30 seconds"
[ "$(cat "$LOCK")" = 'foreign lock owner' ] || fail 'timed-out waiter removed or modified a foreign lock'
[ ! -s "$LOG" ] || fail 'commands ran without acquiring the shared lock'
echo 'PPPoE-MWAN lock contention is bounded and foreign lock preserved: PASS'
reset; ! grep -Eq '(^|[[:space:]])eval[[:space:]]' "$SCRIPT" || fail 'unsafe eval remains'
! grep -Eq '^[[:space:]]*set[[:space:]]+-e' "$SCRIPT" || fail 'unexpected errexit mode'
echo 'PPPoE detect status and command-safety regression: PASS'

# Static-client indexes map to the 1-based peer mark/table generated below.
reset; export STATIC_INTERFACE=02; run
[ "$RC" = 0 ] || fail "zero-padded static interface status $RC"
grep -Eq 'iptables[[:space:]]+-t[[:space:]]+mangle.*--set-mark[[:space:]]+22$' "$LOG" || fail 'zero-padded static interface did not normalize to fwmark 22'
grep -Eq 'ip[[:space:]]+rule[[:space:]]+add[[:space:]]+fwmark[[:space:]]+22[[:space:]]+table[[:space:]]+220$' "$LOG" || fail 'static interface did not map to configured PPP peer route table'
echo 'PPPoE-MWAN normalizes zero-padded static peer indexes to the generated fwmark: PASS'

reset; export STATIC_INTERFACE=0; run
[ "$RC" = 2 ] || fail "zero static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects zero-based static peer indexes before policy cleanup: PASS'

reset; export STATIC_INTERFACE=3; run
[ "$RC" = 2 ] || fail "out-of-range static interface index status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects unconfigured static peer indexes before policy cleanup: PASS'

reset; export LAN_MASK=0.0.0.0; run
[ "$RC" = 2 ] || fail "zero bridge netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge netmask before old policy cleanup: PASS'

reset; export LAN_IP=0.0.0.0; run
[ "$RC" = 2 ] || fail "unspecified bridge IPv4 address status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects an unspecified bridge address before old policy cleanup: PASS'

reset; export STATIC_IP=224.0.0.1; run
[ "$RC" = 2 ] || fail "multicast static-client IP status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects multicast static-client addresses before old policy cleanup: PASS'

reset; export PPP0_IP=0.0.0.0; run
[ "$RC" = 0 ] || fail "unusable PPP local address status $RC"
! grep -Fxq '21 210' "$RULES" || fail 'unspecified PPP local address received a policy route'
grep -Fxq '22 220' "$RULES" || fail 'usable PPP1 route disappeared with unusable PPP0 address'
echo 'PPPoE-MWAN ignores unusable PPP local addresses when building policy routes: PASS'

# Both route planes must consume the same per-peer address snapshot.
reset; export CHANGING_PPP0=1; run
[ "$RC" = 0 ] || fail "changing PPP address snapshot status $RC"
[ "$(cat "$PPP0_CALLS")" = 1 ] || fail "ppp0 address was fetched more than once"
grep -Fq $'ip\troute\treplace\tdefault\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'
