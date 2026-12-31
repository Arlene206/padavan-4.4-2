#!/bin/bash
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SCRIPT="$HERE/../detect.sh"
T=$(mktemp -d /tmp/mwan-test.XXXXXX)
BIN="$T/bin" LOG="$T/log" LOGGER_LOG="$T/logger.log" LOCK="$T/lock" PWNED="$T/pwned" SLEEP_LOG="$T/sleep.log" SYS_NET="$T/sys/class/net" RULES="$T/rules" ROUTES="$T/routes" MAIN_DEFAULTS="$T/main-defaults" PPP0_CALLS="$T/ppp0-calls"
mkdir -p "$BIN" "$SYS_NET/ppp0" "$SYS_NET/ppp1"
LIVE_OWNER_PID=
cleanup() {
	if [ -n "$LIVE_OWNER_PID" ]; then
		kill "$LIVE_OWNER_PID" 2>/dev/null || :
		wait "$LIVE_OWNER_PID" 2>/dev/null || :
	fi
	rm -rf "$T"
}
trap cleanup EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM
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
 ppp2) echo "ifconfig ppp2" >> "$LOG"; [ "${PPP2_UP:-1}" = 1 ] || exit 1; echo ' inet addr:203.0.113.3 P-t-P:203.0.113.1 Mask:255.255.255.255';;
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
case " $* " in *" ${FAIL_IP_EXTRA:-__never__} "*) exit 39;; esac
# Match the production IPv4/numeric route inventory command. The global flags
# are consumed before dispatching the mocked route subcommand.
numeric=0
while [ "${1:-}" = -4 ] || [ "${1:-}" = -N ] || [ "${1:-}" = -o ]; do
	[ "${1:-}" != -N ] || numeric=1
	shift
done
case "$1 $2" in
 "rule show")
	while IFS=' ' read -r mark table protocol; do
		[ -n "$mark" ] || continue
		mark_number=$((10#$mark))
		shown_table="$table"
		if [ "$numeric" -eq 0 ]; then
			case "$table" in
				210) shown_table=pppoe_wan_1;;
				220) shown_table=pppoe_wan_2;;
			esac
		fi
		if [ -n "$protocol" ]; then
			printf '32765: from all fwmark 0x%x lookup %s proto %s\n' "$mark_number" "$shown_table" "$protocol"
		else
			printf '32765: from all fwmark 0x%x lookup %s\n' "$mark_number" "$shown_table"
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
 "route show")
	if [ "${3:-}" = default ]; then
		cat "$MAIN_DEFAULTS"
	elif [ "${3:-}" = table ] && [ "${4:-}" = all ]; then
		while IFS=' ' read -r table gateway iface; do
			[ -n "$table" ] || continue
			printf 'default via %s dev %s table %s proto static\n' "$gateway" "$iface" "$table"
		done < "$ROUTES"
	fi
	;;
 "route del")
	if [ "${3:-}" = default ]; then
		target="default"
		shift 3
		for field in "$@"; do target="$target $field"; done
		tmp="$MAIN_DEFAULTS.tmp"
		: > "$tmp"
		deleted=0
		while IFS= read -r existing || [ -n "$existing" ]; do
			if [ "$deleted" -eq 0 ] && [ "$existing" = "$target" ]; then
				deleted=1
				continue
			fi
			printf '%s\n' "$existing" >> "$tmp"
		done < "$MAIN_DEFAULTS"
		[ "$deleted" -eq 1 ] || { /bin/rm -f "$tmp"; exit 2; }
		mv "$tmp" "$MAIN_DEFAULTS"
	fi
	;;
 "route flush")
	if [ "${3:-}" = table ]; then
		table="$4"; tmp="$ROUTES.tmp"
		awk -v table="$table" '$1 != table' "$ROUTES" > "$tmp"
		mv "$tmp" "$ROUTES"
	fi
	;;
 "route replace")
	if [ "${3:-}" = default ] && [ "${4:-}" = proto ] && [ "${5:-}" = 242 ]; then
		route_line="default"
		shift 3
		for field in "$@"; do route_line="$route_line $field"; done
		printf '%s\n' "$route_line" > "$MAIN_DEFAULTS"
	elif [ "${3:-}" = default ] && [ "${4:-}" = via ] && [ "${6:-}" = dev ] && [ "${8:-}" = table ]; then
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
printf '%s\n' "$*" >> "$LOGGER_LOG"
exit 0
MOCK
cat > "$BIN/sleep" <<'MOCK'
#!/bin/sh
[ "$#" -eq 1 ] && [ "$1" = 1 ] || exit 92
printf '%s\n' "$1" >> "$SLEEP_LOG"
MOCK
cat > "$BIN/rm" <<'MOCK'
#!/bin/sh
case " $* " in
 *" $LOCK "*)
  [ "${FAIL_CLEANUP:-0}" != 1 ] || exit 41
  if [ "${INTERRUPT_REAP:-0}" = 1 ]; then
   /bin/rm "$@" || exit $?
   kill -TERM "$PPID"
   exit 0
  fi
  ;;
esac
exec /bin/rm "$@"
MOCK
cat > "$BIN/rmdir" <<'MOCK'
#!/bin/sh
case " $* " in *" $LOCK.recovery "*) [ "${FAIL_RECOVERY_RMDIR:-0}" != 1 ] || exit 42;; esac
exec /bin/rmdir "$@"
MOCK
chmod +x "$BIN"/*
export PATH="$BIN:$PATH" LOG LOGGER_LOG LOCK PWNED SLEEP_LOG RULES ROUTES MAIN_DEFAULTS PPP0_CALLS MWAN_LOCKFILE="$LOCK" MWAN_SYS_CLASS_NET="$SYS_NET"
reset() { /bin/rm -f "$LOCK" "$LOG" "$LOGGER_LOG" "$PWNED" "$SLEEP_LOG" "$PPP0_CALLS"; /bin/rm -rf "$LOCK.recovery" "$SYS_NET"; : > "$LOG"; : > "$LOGGER_LOG"; : > "$SLEEP_LOG"; : > "$RULES"; : > "$ROUTES"; : > "$MAIN_DEFAULTS"; mkdir -p "$SYS_NET/ppp0" "$SYS_NET/ppp1"; unset FAIL_BR0 FAIL_SAVE FAIL_IPTABLES FAIL_IP FAIL_IP_EXTRA FAIL_CLEANUP FAIL_RECOVERY_RMDIR INTERRUPT_REAP FAIL_PPP0 FAIL_NVRAM MALFORMED MALICIOUS PPP_NUM PPP1_UP PPP2_UP PPP0_IP STATIC_IP STATIC_INTERFACE LAN_IP LAN_MASK CHANGING_PPP0; }
run() { set +e; bash "$SCRIPT"; RC=$?; set -e; }
run_cleanup_only() { set +e; bash "$SCRIPT" --cleanup-only; RC=$?; set -e; }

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
grep -Fq $'iptables\t-t\tmangle\t-A\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-s\t192.168.50.1/16' "$LOG" || fail "mangle rule did not use the configured /16 LAN prefix on br0"
grep -Fq $'iptables\t-t\tnat\t-A\tPOSTROUTING\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-o\tppp0\t-s\t192.168.50.1/16' "$LOG" || fail "NAT rule did not use the configured /16 LAN prefix"
echo 'PPPoE-MWAN uses the configured /16 LAN subnet for mangle and NAT rules: PASS'

reset; export LAN_MASK=255.0.255.0; run
[ "$RC" = 2 ] || fail "non-contiguous LAN netmask status $RC"
assert_config_read_failure_preserves_policy
echo 'PPPoE-MWAN rejects non-contiguous bridge netmasks before policy cleanup: PASS'

# Owner-tagged locks left by SIGKILL are reclaimable.
reset
printf 'padavan-pppoemwan-lock-v1 999999999 1\n' > "$LOCK"
run
[ "$RC" = 0 ] || fail "dead-owner lock was not reclaimed (status $RC)"
[ ! -e "$LOCK" ] || fail "lock remained after dead-owner recovery"
[ ! -e "$LOCK.recovery" ] || fail "stale-lock recovery guard leaked"
echo 'PPPoE-MWAN reclaims a lock whose owner process has exited: PASS'

# If a signal interrupts stale-owner reclamation after unlinking the owner
# record, the EXIT trap still owns the recovery guard. A failed rmdir must be
# diagnosed rather than silently leaving future recovery permanently blocked.
reset
printf 'padavan-pppoemwan-lock-v1 999999999 1\n' > "$LOCK"
export INTERRUPT_REAP=1 FAIL_RECOVERY_RMDIR=1
run
[ "$RC" -eq 143 ] || fail "interrupted lock recovery exit status $RC"
[ ! -e "$LOCK" ] || fail "interrupted reaper did not unlink stale owner record"
[ -d "$LOCK.recovery" ] || fail "failed recovery guard release was not preserved for diagnosis"
grep -Fq "failed to release lock-recovery guard $LOCK.recovery" "$LOGGER_LOG" || fail "EXIT trap hid lock-recovery guard release failure"
echo 'PPPoE-MWAN exit trap reports failed stale-lock recovery guard cleanup: PASS'
reset

REUSED_PID=$BASHPID
REUSED_START="$(awk '{ sub(/^.*\) /, ""); print $20 }' "/proc/$REUSED_PID/stat")"
[ -n "$REUSED_START" ] || fail "cannot read current process start time"
# A live PID with a different start time represents PID reuse.
reset
printf 'padavan-pppoemwan-lock-v1 %s %s\n' "$REUSED_PID" "$((REUSED_START + 1))" > "$LOCK"
run
[ "$RC" = 0 ] || fail "reused-PID lock was not reclaimed (status $RC)"
[ ! -e "$LOCK" ] || fail "reused-PID lock remained"
[ ! -e "$LOCK.recovery" ] || fail "PID-reuse recovery guard leaked"
echo 'PPPoE-MWAN detects PID reuse using /proc start time: PASS'

# Use an independent long-running process as the lock owner. The detector
# runs as a child of this test shell, so the owner remains independently live.
 /bin/sleep 60 &
LIVE_OWNER_PID=$!
LIVE_OWNER_START="$(awk '{ sub(/^.*\) /, ""); print $20 }' "/proc/$LIVE_OWNER_PID/stat")"
[ -n "$LIVE_OWNER_START" ] || fail "cannot read independent live-owner start time"
reset
printf 'padavan-pppoemwan-lock-v1 %s %s\n' "$LIVE_OWNER_PID" "$LIVE_OWNER_START" > "$LOCK"
run
[ "$RC" -ne 0 ] || fail "reconciler stole matching independent live-owner lock"
[ -f "$LOCK" ] || fail "matching independent live-owner lock was removed"
grep -Fqx "padavan-pppoemwan-lock-v1 $LIVE_OWNER_PID $LIVE_OWNER_START" "$LOCK" ||
	fail "live-owner lock identity changed"
[ ! -e "$LOCK.recovery" ] || fail "live-owner check leaked recovery guard"
[ "$(wc -l < "$SLEEP_LOG" | tr -d ' ')" -eq 30 ] ||
	fail "live-owner wait did not reach the bounded timeout"
kill "$LIVE_OWNER_PID" 2>/dev/null || :
wait "$LIVE_OWNER_PID" 2>/dev/null || :
LIVE_OWNER_PID=
echo 'PPPoE-MWAN preserves a matching independent live-owner lock: PASS'

reset
: > "$LOCK"
run
[ "$RC" -ne 0 ] || fail "reconciler stole an unverifiable legacy lock"
[ -f "$LOCK" ] || fail "legacy lock was removed"
echo 'PPPoE-MWAN preserves an unverifiable legacy lock: PASS'

reset; run; [ "$RC" = 0 ] || fail "normal run status $RC"; [ ! -e "$LOCK" ] || fail 'normal run leaked lock'
grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tACCEPT' "$LOG" || fail 'exact owned mangle rule was not removed'
grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp2\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tFULLCONENAT' "$LOG" || fail 'exact owned NAT rule was not removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-m\tconntrack\t--ctstate\tNEW' "$LOG" || fail 'unrelated conntrack rule was removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tFORWARD\t-i\tbr0\t-j\tACCEPT' "$LOG" || fail 'unrelated bridge rule was removed'
! grep -Fq $'iptables\t-t\tmangle\t-D\tINPUT\t-m\tcomment\t--comment\tunrelated br0 rule\t-j\tACCEPT' "$LOG" || fail 'unrelated comment rule was removed'
! grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp0\t-j\tMASQUERADE' "$LOG" || fail 'primary PPP masquerade rule was removed'
! grep -Fq $'iptables\t-t\tnat\t-D\tPREROUTING\t-i\tppp1\t-j\tACCEPT' "$LOG" || fail 'unrelated PPP NAT rule was removed'
grep -Fq $'ip\troute\treplace\tdefault\tproto\t242\tscope\tglobal\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1\tnexthop\tvia\t203.0.113.2\tdev\tppp1\tweight\t1' "$LOG" || fail 'multipath default route'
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
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail 'proto-tagged policy table was not flushed'
grep -Fq $'ip\trule\tdel\tfwmark\t21\ttable\t210' "$LOG" || fail 'proto-tagged policy rule was not deleted'
flush_line=$(grep -nF $'ip\troute\tflush\ttable\t210' "$LOG" | head -n 1 | cut -d: -f1)
delete_line=$(grep -nF $'ip\trule\tdel\tfwmark\t21\ttable\t210' "$LOG" | head -n 1 | cut -d: -f1)
[ "$flush_line" -lt "$delete_line" ] || fail 'proto-tagged rule was deleted before its route table was flushed'
echo 'PPPoE-MWAN recognizes iproute2 proto-tagged policy rules: PASS'
grep -Fq $'ip\t-4\t-N\trule\tshow' "$LOG" || fail 'policy-rule inventory did not request IPv4 numeric table names'
echo 'PPPoE-MWAN numeric rule inventory resolves configured table aliases: PASS'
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

reset; export FAIL_IP='-4 -N route show table all'; run
[ "$RC" = 39 ] || fail "route-table inventory failure status $RC"
assert_cleanup_failure_stops_policy
echo 'PPPoE-MWAN route-table inventory failure blocks new policy: PASS'

# A failed rule-add leaves a reserved table with no selector. Even when both
# rollback flush attempts fail, the next WAN event must discover it by route
# inventory and remove it before publishing the replacement gateway.
reset
export FAIL_IP='rule add' FAIL_IP_EXTRA='route flush table 210'
run
[ "$RC" = 39 ] || fail "orphan-table rollback failure status $RC"
[ ! -s "$RULES" ] || fail 'failed rule-add unexpectedly published a selector'
grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'rollback failure fixture did not retain the orphan table'
unset FAIL_IP FAIL_IP_EXTRA
export PPP0_IP=198.51.100.77
run
[ "$RC" = 0 ] || fail "orphan-table recovery retry status $RC"
[ "$(wc -l < "$RULES" | tr -d ' ')" -eq 2 ] || fail 'orphan recovery did not recreate exactly two selectors'
[ "$(wc -l < "$ROUTES" | tr -d ' ')" -eq 2 ] || fail 'orphan recovery did not recreate exactly two private tables'
grep -Fxq '210 198.51.100.77 ppp0' "$ROUTES" || fail 'orphan recovery did not replace the stale PPP0 gateway'
! grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'orphan recovery retained the stale PPP0 gateway'
recovery_scan_line=$(grep -nF $'ip\t-4\t-N\troute\tshow\ttable\tall' "$LOG" | tail -n 1 | cut -d: -f1)
recovery_flush_line=$(grep -nF $'ip\troute\tflush\ttable\t210' "$LOG" | tail -n 1 | cut -d: -f1)
replacement_line=$(grep -nF $'ip\troute\treplace\tdefault\tvia\t198.51.100.77\tdev\tppp0\ttable\t210' "$LOG" | tail -n 1 | cut -d: -f1)
[ -n "$recovery_scan_line" ] && [ -n "$recovery_flush_line" ] && [ -n "$replacement_line" ] || fail 'orphan recovery route inventory/flush/replacement trace is incomplete'
[ "$recovery_scan_line" -lt "$recovery_flush_line" ] && [ "$recovery_flush_line" -lt "$replacement_line" ] || fail 'orphan table was not retired before the new PPP route was installed'
echo 'PPPoE-MWAN orphan private-table recovery after rollback failure: PASS'

reset; export FAIL_IPTABLES='--dport 443'; run; [ "$RC" = 37 ] || fail "iptables failure status $RC"
reset; export FAIL_IP='route replace'; run; [ "$RC" = 39 ] || fail "route failure status $RC"; grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'cache flush skipped after route failure'
reset; export FAIL_BR0=1; run; [ "$RC" = 32 ] || fail "br0 failure status $RC"; [ ! -e "$LOCK" ] || fail 'br0 error leaked lock'
reset; export MALICIOUS=1; run; [ "$RC" = 0 ] || fail "quoted metacharacter status $RC"; [ ! -e "$PWNED" ] || fail 'iptables-save metacharacter executed'
reset; export FAIL_CLEANUP=1; run; [ "$RC" = 1 ] || fail "cleanup status $RC"; [ -e "$LOCK" ] || fail 'cleanup fixture removed lock'
reset; export FAIL_IPTABLES='--dport 443' FAIL_CLEANUP=1; run; [ "$RC" = 37 ] || fail "cleanup overwrote first error with $RC"
reset; export FAIL_PPP0=1; run; [ "$RC" = 44 ] || fail "existing ppp0 ifconfig failure status $RC"
grep -Fq 'ifconfig ppp1' "$LOG" || fail 'independent ppp1 probe was skipped after ppp0 failed'
! grep -Fq '198.51.100.2' "$LOG" || fail 'failed ppp0 probe was used in policy'
[ ! -s "$RULES" ] || fail 'incomplete peer inventory published a private fwmark selector'
[ ! -s "$ROUTES" ] || fail 'incomplete peer inventory published a private route table'
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+via[[:space:]]' "$LOG" || fail 'incomplete peer inventory published a private route'
! grep -Eq '^ip[[:space:]]+rule[[:space:]]+add([[:space:]]|$)' "$LOG" || fail 'incomplete peer inventory published a fwmark selector'
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail 'incomplete peer inventory published firewall rules'
echo 'PPPoE-MWAN probes independent peers but fails closed before publishing policy on an unreadable live peer: PASS'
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
if grep -Eq '^(iptables|ip|ifconfig)([[:space:]]|$)' "$LOG"; then
	fail 'network commands ran without acquiring the shared lock'
fi
grep -Fq 'timed out after 30s waiting for active or unverifiable lock' "$LOGGER_LOG" ||
	fail 'lock contention failure was not diagnosed'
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
grep -Fq $'ip\troute\treplace\tdefault\tproto\t242\tscope\tglobal\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1' "$LOG" || fail 'multipath default did not use the first ppp0 snapshot'
grep -Fq $'ip\troute\treplace\tdefault\tvia\t198.51.100.2\tdev\tppp0\ttable\t210' "$LOG" || fail 'peer policy table did not use the same ppp0 snapshot'
! grep -Fq '198.51.100.99' "$LOG" || fail 'a second PPP address read leaked into the route policy'
echo 'PPPoE-MWAN uses one PPP address snapshot for multipath and per-peer routes: PASS'

# Policy state is published transactionally: routes/rules first, marks last.
reset; export FAIL_IP='route replace default via'; run
[ "$RC" = 39 ] || fail "private route-table install failure status $RC"
[ ! -s "$RULES" ] || fail "failed private route install created an fwmark rule"
[ ! -s "$ROUTES" ] || fail "failed private route install retained a route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+proto[[:space:]]+242[[:space:]]+scope[[:space:]]+global[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a peer table failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before peer tables were ready"
echo 'PPPoE-MWAN private route-table failure rolls back before publishing marks or main default: PASS'

reset; export FAIL_IP='rule add'; run
[ "$RC" = 39 ] || fail "private fwmark-rule install failure status $RC"
[ ! -s "$RULES" ] || fail "failed fwmark-rule install retained a selector"
[ ! -s "$ROUTES" ] || fail "failed fwmark-rule install left an orphan private table"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "orphan table for failed fwmark selector was not flushed"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "other candidate peer table was not flushed on rollback"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+proto[[:space:]]+242[[:space:]]+scope[[:space:]]+global[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a fwmark-rule failure"
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail "firewall marks were installed before all fwmark rules were ready"
echo 'PPPoE-MWAN fwmark-rule failure removes orphan tables and blocks partial policy: PASS'

reset; export FAIL_IPTABLES='--set-mark'; run
[ "$RC" = 37 ] || fail "firewall mark installation failure status $RC"
[ ! -s "$RULES" ] || fail "firewall mark failure retained private selectors"
[ ! -s "$ROUTES" ] || fail "firewall mark failure retained private tables"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace[[:space:]]+default[[:space:]]+proto[[:space:]]+242[[:space:]]+scope[[:space:]]+global[[:space:]]+nexthop' "$LOG" || fail "main multipath route was published after a firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t210' "$LOG" || fail "private table 210 was not rolled back after firewall failure"
grep -Fq $'ip\troute\tflush\ttable\t220' "$LOG" || fail "private table 220 was not rolled back after firewall failure"
echo 'PPPoE-MWAN firewall failure rolls back peer tables before publishing main default: PASS'

# Retire the previous detector-owned main route after all PPP peers vanish,
# while retaining an unrelated main-table default.
reset
printf '%s\n' 'default proto 242 scope global nexthop via 198.51.100.2 dev ppp0 weight 1 nexthop via 203.0.113.2 dev ppp1 weight 1' > "$MAIN_DEFAULTS"
printf '%s\n' 'default proto dhcp via 192.0.2.1 dev eth0' >> "$MAIN_DEFAULTS"
/bin/rmdir "$SYS_NET/ppp0" "$SYS_NET/ppp1"
run
[ "$RC" = 0 ] || fail "all PPP peers unavailable status $RC"
[ ! -s "$RULES" ] || fail "all-down reconciliation retained a policy selector"
[ ! -s "$ROUTES" ] || fail "all-down reconciliation retained a private route table"
! grep -Eq '^ip[[:space:]]+route[[:space:]]+replace([[:space:]]|$)' "$LOG" || fail 'empty main default route replacement was attempted'
! grep -Eq '^iptables[[:space:]].*[[:space:]]-A([[:space:]]|$)' "$LOG" || fail 'firewall selectors were published without an active peer'
! grep -Fq 'default proto 242 scope global' "$MAIN_DEFAULTS" || fail 'owned main default route was not removed'
grep -Fxq 'default proto dhcp via 192.0.2.1 dev eth0' "$MAIN_DEFAULTS" || fail 'independent WAN default was removed'

# Static-client selections may only target a peer whose route and fwmark
# selector were installed in this invocation.
reset; /bin/rmdir "$SYS_NET/ppp1"; export STATIC_INTERFACE=2; run
[ "$RC" = 0 ] || fail "static mapping to unavailable PPP peer status $RC"
grep -Fxq '21 210' "$RULES" || fail 'active PPP0 selector was not installed'
! grep -Fxq '22 220' "$RULES" || fail 'unavailable PPP1 selector was installed'
grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'active PPP0 route table was not installed'
! grep -Eq '^220[[:space:]]' "$ROUTES" || fail 'unavailable PPP1 route table was installed'
! grep -Fq -- $'--set-mark\t22' "$LOG" || fail 'static client was marked for a peer without a route'
echo 'PPPoE-MWAN skips static-client marks for unavailable PPP peers: PASS'

# Sparse active peer indexes must still get dense firewall classifier buckets.
reset
export PPP_NUM=3
/bin/rmdir "$SYS_NET/ppp1"
/bin/mkdir "$SYS_NET/ppp2"
run
[ "$RC" = 0 ] || fail "sparse active-peer reconciliation status $RC"
grep -Fxq '21 210' "$RULES" || fail "first active sparse peer selector missing"
grep -Fxq '23 230' "$RULES" || fail "later active sparse peer selector missing"
! grep -Fxq '22 220' "$RULES" || fail "absent middle peer selector was installed"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+0[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+21$' "$LOG" || fail "first active peer did not receive classifier bucket 0/2"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+1[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+23$' "$LOG" || fail "later active peer did not receive classifier bucket 1/2"
! grep -Eq -- '--every[[:space:]]+3[[:space:]]+--packet' "$LOG" || fail "classifier still uses configured rather than active peer count"
echo 'PPPoE-MWAN compacts classifier buckets across sparse active PPP peer indexes: PASS'

grep -Fq $'ip\troute\treplace\tdefault\tproto\t242\tscope\tglobal\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1\tnexthop\tvia\t203.0.113.3\tdev\tppp2\tweight\t1' "$LOG" || fail 'sparse multipath default route'
awk -F '\t' '$1 == "iptables" && $2 == "-t" && $3 == "mangle" && $4 == "-A" && $5 == "PREROUTING" { found=1; for (i=6; i<NF; i++) if ($i == "-i" && $(i+1) == "br0") bridge=1; if (!bridge) failed=1 } END { if (!found || failed) exit 1 }' "$LOG" || fail 'managed mangle classifiers must only mark LAN bridge ingress'
echo 'PPPoE-MWAN limits every managed mangle PREROUTING classifier to br0 ingress: PASS'
echo 'PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS'


# Callback generation fencing makes late ip-down hooks stale. Failed-start
# rollback must still remove exact owned policy without current config reads.
reset
printf '21 210\n77 777\n' > "$RULES"
printf '210 198.51.100.2 ppp0\n777 203.0.113.1 ppp1\n' > "$ROUTES"
export FAIL_NVRAM=pppoe_num FAIL_BR0=1
run_cleanup_only
[ "$RC" = 0 ] || fail "cleanup-only mode depended on invalid PPP/NVRAM/bridge config (status $RC)"
! grep -Fxq '21 210' "$RULES" || fail "cleanup-only mode retained the owned PPPoE-MWAN fwmark rule"
grep -Fxq '77 777' "$RULES" || fail "cleanup-only mode removed an unrelated policy rule"
! grep -Eq '^210[[:space:]]' "$ROUTES" || fail "cleanup-only mode retained the owned PPPoE-MWAN route table"
grep -Eq '^777[[:space:]]' "$ROUTES" || fail "cleanup-only mode removed an unrelated route table"
grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tACCEPT' "$LOG" || fail "cleanup-only mode skipped owned mangle rule removal"
grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp2\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tFULLCONENAT' "$LOG" || fail "cleanup-only mode skipped owned NAT rule removal"
grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail "cleanup-only mode skipped route-cache refresh"
[ ! -e "$LOCK" ] || fail "cleanup-only mode leaked detector lock"
echo 'PPPoE-MWAN failed-start rollback cleans owned policy without NVRAM/bridge preflight: PASS'

# Static-client selections may only target a peer whose route and fwmark
# selector were installed in this invocation.
reset; /bin/rmdir "$SYS_NET/ppp1"; export STATIC_INTERFACE=2; run
[ "$RC" = 0 ] || fail "static mapping to unavailable PPP peer status $RC"
grep -Fxq '21 210' "$RULES" || fail 'active PPP0 selector was not installed'
! grep -Fxq '22 220' "$RULES" || fail 'unavailable PPP1 selector was installed'
grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'active PPP0 route table was not installed'
! grep -Eq '^220[[:space:]]' "$ROUTES" || fail 'unavailable PPP1 route table was installed'
! grep -Fq -- $'--set-mark\t22' "$LOG" || fail 'static client was marked for a peer without a route'
echo 'PPPoE-MWAN skips static-client marks for unavailable PPP peers: PASS'

# Sparse active peer indexes must still get dense firewall classifier buckets.
reset
export PPP_NUM=3
/bin/rmdir "$SYS_NET/ppp1"
/bin/mkdir "$SYS_NET/ppp2"
run
[ "$RC" = 0 ] || fail "sparse active-peer reconciliation status $RC"
grep -Fxq '21 210' "$RULES" || fail "first active sparse peer selector missing"
grep -Fxq '23 230' "$RULES" || fail "later active sparse peer selector missing"
! grep -Fxq '22 220' "$RULES" || fail "absent middle peer selector was installed"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+0[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+21$' "$LOG" || fail "first active peer did not receive classifier bucket 0/2"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+1[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+23$' "$LOG" || fail "later active peer did not receive classifier bucket 1/2"
! grep -Eq -- '--every[[:space:]]+3[[:space:]]+--packet' "$LOG" || fail "classifier still uses configured rather than active peer count"
echo 'PPPoE-MWAN compacts classifier buckets across sparse active PPP peer indexes: PASS'

grep -Fq $'ip\troute\treplace\tdefault\tproto\t242\tscope\tglobal\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1\tnexthop\tvia\t203.0.113.3\tdev\tppp2\tweight\t1' "$LOG" || fail 'sparse multipath default route'
awk -F '\t' '$1 == "iptables" && $2 == "-t" && $3 == "mangle" && $4 == "-A" && $5 == "PREROUTING" { found=1; for (i=6; i<NF; i++) if ($i == "-i" && $(i+1) == "br0") bridge=1; if (!bridge) failed=1 } END { if (!found || failed) exit 1 }' "$LOG" || fail 'managed mangle classifiers must only mark LAN bridge ingress'
echo 'PPPoE-MWAN limits every managed mangle PREROUTING classifier to br0 ingress: PASS'
echo 'PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS'


# Callback generation fencing makes late ip-down hooks stale. Failed-start
# rollback must still remove exact owned policy without current config reads.
reset
printf '21 210\n77 777\n' > "$RULES"
printf '210 198.51.100.2 ppp0\n777 203.0.113.1 ppp1\n' > "$ROUTES"
export FAIL_NVRAM=pppoe_num FAIL_BR0=1
run_cleanup_only
[ "$RC" = 0 ] || fail "cleanup-only mode depended on invalid PPP/NVRAM/bridge config (status $RC)"
! grep -Fxq '21 210' "$RULES" || fail "cleanup-only mode retained the owned PPPoE-MWAN fwmark rule"
grep -Fxq '77 777' "$RULES" || fail "cleanup-only mode removed an unrelated policy rule"
! grep -Eq '^210[[:space:]]' "$ROUTES" || fail "cleanup-only mode retained the owned PPPoE-MWAN route table"
grep -Eq '^777[[:space:]]' "$ROUTES" || fail "cleanup-only mode removed an unrelated route table"
grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tACCEPT' "$LOG" || fail "cleanup-only mode skipped owned mangle rule removal"
grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp2\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tFULLCONENAT' "$LOG" || fail "cleanup-only mode skipped owned NAT rule removal"
grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail "cleanup-only mode skipped route-cache refresh"
[ ! -e "$LOCK" ] || fail "cleanup-only mode leaked detector lock"
echo 'PPPoE-MWAN failed-start rollback cleans owned policy without NVRAM/bridge preflight: PASS'
# Once all PPP peers disappear, cleanup retires only the owned tagged main
# route and leaves independent routes untouched.
reset
printf '%s\n' 'default proto 242 scope global nexthop via 198.51.100.2 dev ppp0 weight 1 nexthop via 203.0.113.2 dev ppp1 weight 1' > "$MAIN_DEFAULTS"
printf '%s\n' 'default proto dhcp via 192.0.2.1 dev eth0' >> "$MAIN_DEFAULTS"
/bin/rmdir "$SYS_NET/ppp0" "$SYS_NET/ppp1"
run
[ "$RC" = 0 ] || fail "all PPP peers unavailable status $RC"
! grep -Fq 'proto 242' "$MAIN_DEFAULTS" || fail 'owned main default route was not removed'
grep -Fxq 'default proto dhcp via 192.0.2.1 dev eth0' "$MAIN_DEFAULTS" || fail 'independent WAN default was removed'
grep -Fq $'ip\t-4\troute\tdel\tdefault\tproto\t242\tscope\tglobal' "$LOG" || fail 'owned main route deletion was not issued'
grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail 'route cache was not refreshed after all-down cleanup'
echo 'PPPoE-MWAN removes only its tagged main default and preserves the independent WAN default when no PPP peers are active: PASS'

# Static-client selections may only target a peer whose route and fwmark
# selector were installed in this invocation.
reset; /bin/rmdir "$SYS_NET/ppp1"; export STATIC_INTERFACE=2; run
[ "$RC" = 0 ] || fail "static mapping to unavailable PPP peer status $RC"
grep -Fxq '21 210' "$RULES" || fail 'active PPP0 selector was not installed'
! grep -Fxq '22 220' "$RULES" || fail 'unavailable PPP1 selector was installed'
grep -Fxq '210 198.51.100.2 ppp0' "$ROUTES" || fail 'active PPP0 route table was not installed'
! grep -Eq '^220[[:space:]]' "$ROUTES" || fail 'unavailable PPP1 route table was installed'
! grep -Fq -- $'--set-mark\t22' "$LOG" || fail 'static client was marked for a peer without a route'
echo 'PPPoE-MWAN skips static-client marks for unavailable PPP peers: PASS'

# Sparse active peer indexes must still get dense firewall classifier buckets.
reset
export PPP_NUM=3
/bin/rmdir "$SYS_NET/ppp1"
/bin/mkdir "$SYS_NET/ppp2"
run
[ "$RC" = 0 ] || fail "sparse active-peer reconciliation status $RC"
grep -Fxq '21 210' "$RULES" || fail "first active sparse peer selector missing"
grep -Fxq '23 230' "$RULES" || fail "later active sparse peer selector missing"
! grep -Fxq '22 220' "$RULES" || fail "absent middle peer selector was installed"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+0[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+21$' "$LOG" || fail "first active peer did not receive classifier bucket 0/2"
grep -Eq '^iptables[[:space:]]+-t[[:space:]]+mangle.*--every[[:space:]]+2[[:space:]]+--packet[[:space:]]+1[[:space:]]+-j[[:space:]]+CONNMARK[[:space:]]+--set-mark[[:space:]]+23$' "$LOG" || fail "later active peer did not receive classifier bucket 1/2"
! grep -Eq -- '--every[[:space:]]+3[[:space:]]+--packet' "$LOG" || fail "classifier still uses configured rather than active peer count"
echo 'PPPoE-MWAN compacts classifier buckets across sparse active PPP peer indexes: PASS'

grep -Fq $'ip\troute\treplace\tdefault\tproto\t242\tscope\tglobal\tnexthop\tvia\t198.51.100.2\tdev\tppp0\tweight\t1\tnexthop\tvia\t203.0.113.3\tdev\tppp2\tweight\t1' "$LOG" || fail 'sparse multipath default route'
awk -F '\t' '$1 == "iptables" && $2 == "-t" && $3 == "mangle" && $4 == "-A" && $5 == "PREROUTING" { found=1; for (i=6; i<NF; i++) if ($i == "-i" && $(i+1) == "br0") bridge=1; if (!bridge) failed=1 } END { if (!found || failed) exit 1 }' "$LOG" || fail 'managed mangle classifiers must only mark LAN bridge ingress'
echo 'PPPoE-MWAN limits every managed mangle PREROUTING classifier to br0 ingress: PASS'
echo 'PPPoE-MWAN cleanup deletes only rules with the exact owner comment: PASS'


# Callback generation fencing makes late ip-down hooks stale. Failed-start
# rollback must still remove exact owned policy without current config reads.
reset
printf '21 210\n77 777\n' > "$RULES"
printf '210 198.51.100.2 ppp0\n777 203.0.113.1 ppp1\n' > "$ROUTES"
export FAIL_NVRAM=pppoe_num FAIL_BR0=1
run_cleanup_only
[ "$RC" = 0 ] || fail "cleanup-only mode depended on invalid PPP/NVRAM/bridge config (status $RC)"
! grep -Fxq '21 210' "$RULES" || fail "cleanup-only mode retained the owned PPPoE-MWAN fwmark rule"
grep -Fxq '77 777' "$RULES" || fail "cleanup-only mode removed an unrelated policy rule"
! grep -Eq '^210[[:space:]]' "$ROUTES" || fail "cleanup-only mode retained the owned PPPoE-MWAN route table"
grep -Eq '^777[[:space:]]' "$ROUTES" || fail "cleanup-only mode removed an unrelated route table"
grep -Fq $'iptables\t-t\tmangle\t-D\tPREROUTING\t-i\tbr0\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tACCEPT' "$LOG" || fail "cleanup-only mode skipped owned mangle rule removal"
grep -Fq $'iptables\t-t\tnat\t-D\tPOSTROUTING\t-o\tppp2\t-m\tcomment\t--comment\tPadavan-PPPoE-MWAN\t-j\tFULLCONENAT' "$LOG" || fail "cleanup-only mode skipped owned NAT rule removal"
grep -Fq $'ip\troute\tflush\tcache' "$LOG" || fail "cleanup-only mode skipped route-cache refresh"
[ ! -e "$LOCK" ] || fail "cleanup-only mode leaked detector lock"
echo 'PPPoE-MWAN failed-start rollback cleans owned policy without NVRAM/bridge preflight: PASS'

reset
printf '%s\n' 'default proto dhcp via 198.51.100.1 dev ppp9' > "$MAIN_DEFAULTS"
run_cleanup_only
[ "$RC" = 0 ] || fail "untagged PPP default cleanup status $RC"
grep -Fxq 'default proto dhcp via 198.51.100.1 dev ppp9' "$MAIN_DEFAULTS" || fail 'cleanup removed an untagged independent PPP default'
! grep -Fq 
reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp999' > "$MAIN_DEFAULTS"
run_cleanup_only
[ "$RC" = 2 ] || fail "malformed tagged main default status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp999' "$MAIN_DEFAULTS" || fail 'malformed owned route was deleted'
echo 'PPPoE-MWAN cleanup fails closed on malformed ownership-tagged defaults: PASS'

reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp0' > "$MAIN_DEFAULTS"
export FAIL_IP='route del default'
run_cleanup_only
[ "$RC" = 39 ] || fail "tagged main default deletion failure status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp0' "$MAIN_DEFAULTS" || fail 'failed main-default deletion lost the owned route'
echo 'PPPoE-MWAN cleanup propagates tagged main-default deletion failures: PASS'
ip\t-4\troute\tdel\tdefault' "$LOG" || fail 'cleanup attempted to delete an untagged PPP default'
echo 'PPPoE-MWAN cleanup preserves an untagged independent PPP default: PASS'

# Failed-start cleanup must retire an exact owner-tagged main route without
# disturbing other defaults, just like normal WAN reconciliation.
reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp0' > "$MAIN_DEFAULTS"
printf '%s\n' 'default proto dhcp via 192.0.2.1 dev eth0' >> "$MAIN_DEFAULTS"
run_cleanup_only
[ "$RC" = 0 ] || fail "cleanup-only tagged main default status $RC"
! grep -Fq 'proto 242' "$MAIN_DEFAULTS" || fail 'cleanup-only retained its tagged main default'
grep -Fxq 'default proto dhcp via 192.0.2.1 dev eth0' "$MAIN_DEFAULTS" || fail 'cleanup-only removed an independent WAN default'
grep -Fq 
reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp999' > "$MAIN_DEFAULTS"
run_cleanup_only
[ "$RC" = 2 ] || fail "malformed tagged main default status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp999' "$MAIN_DEFAULTS" || fail 'malformed owned route was deleted'
echo 'PPPoE-MWAN cleanup fails closed on malformed ownership-tagged defaults: PASS'

reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp0' > "$MAIN_DEFAULTS"
export FAIL_IP='route del default'
run_cleanup_only
[ "$RC" = 39 ] || fail "tagged main default deletion failure status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp0' "$MAIN_DEFAULTS" || fail 'failed main-default deletion lost the owned route'
echo 'PPPoE-MWAN cleanup propagates tagged main-default deletion failures: PASS'
ip\t-4\troute\tdel\tdefault\tproto\t242\tscope\tglobal\tvia\t198.51.100.2\tdev\tppp0' "$LOG" || fail 'cleanup-only did not delete its exact tagged main default'
echo 'PPPoE-MWAN cleanup-only removes only its tagged main default and preserves independent WAN defaults: PASS'


reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp999' > "$MAIN_DEFAULTS"
run_cleanup_only
[ "$RC" = 2 ] || fail "malformed tagged main default status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp999' "$MAIN_DEFAULTS" || fail 'malformed owned route was deleted'
echo 'PPPoE-MWAN cleanup fails closed on malformed ownership-tagged defaults: PASS'

reset
printf '%s\n' 'default proto 242 scope global via 198.51.100.2 dev ppp0' > "$MAIN_DEFAULTS"
export FAIL_IP='route del default'
run_cleanup_only
[ "$RC" = 39 ] || fail "tagged main default deletion failure status $RC"
grep -Fxq 'default proto 242 scope global via 198.51.100.2 dev ppp0' "$MAIN_DEFAULTS" || fail 'failed main-default deletion lost the owned route'
echo 'PPPoE-MWAN cleanup propagates tagged main-default deletion failures: PASS'
