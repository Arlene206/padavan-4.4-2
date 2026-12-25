#!/bin/bash

# Reconcile PPPoE multi-WAN firewall and policy routes. A missing pppN device
# is normal during WAN reconvergence, so command failures are tracked explicitly.
LOCKFILE="${MWAN_LOCKFILE:-/tmp/lock}"
MWAN_SYS_CLASS_NET="${MWAN_SYS_CLASS_NET:-/sys/class/net}"
MWAN_STATUS=0
MWAN_LOCK_OWNED=0
MWAN_FLUSH_FAILED=0
MWAN_RULE_TAG="Padavan-PPPoE-MWAN"

mwan_log() { logger -t MWAN "$*" >/dev/null 2>&1 || :; }
mwan_fail() {
	local rc="$1"; shift
	[ "$rc" -ne 0 ] || return 0
	[ "$MWAN_STATUS" -ne 0 ] || MWAN_STATUS="$rc"
	mwan_log "operation failed (status=$rc): $*"
	return 0
}
mwan_run() { "$@"; local rc=$?; mwan_fail "$rc" "$*"; return 0; }
mwan_run_checked() { "$@"; local rc=$?; mwan_fail "$rc" "$*"; return "$rc"; }
mwan_flush_fail() { local rc="$1"; [ "$rc" -ne 0 ] || return 0; MWAN_FLUSH_FAILED=1; mwan_fail "$@"; }
mwan_die() { local rc="$1"; shift; mwan_fail "$rc" "$*"; exit "$MWAN_STATUS"; }
mwan_exit() {
	local rc=$?
	trap - EXIT
	if [ "$MWAN_LOCK_OWNED" -eq 1 ] && ! rm -f "$LOCKFILE"; then
		mwan_log "failed to remove lock file: $LOCKFILE"
		[ "$rc" -ne 0 ] || rc=1
	fi
	exit "$rc"
}
trap 'mwan_exit' EXIT
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

mwan_uint_valid() { case "$1" in ''|*[!0-9]*) return 1;; *) return 0;; esac; }
mwan_uint_max_valid() {
	local value="$1" max="$2"
	mwan_uint_valid "$value" && [ "${#value}" -le 3 ] && [ "$((10#$value))" -le "$max" ]
}
mwan_uint_normalize() {
	local value="$1" maxlen="$2"
	mwan_uint_valid "$value" && [ "${#value}" -le "$maxlen" ] || return 1
	while [ "${value#0}" != "$value" ]; do
		value="${value#0}"
	done
	[ -n "$value" ] || value=0
	printf '%s\n' "$value"
}
mwan_ipv4_valid() {
	local address="$1" octet
	local -a octets
	[[ "$address" =~ ^[0-9]{1,3}(\.[0-9]{1,3}){3}$ ]] || return 1
	IFS=. read -r -a octets <<< "$address"
	[ "${#octets[@]}" -eq 4 ] || return 1
	for octet in "${octets[@]}"; do
		# xtables 1.8.7 parses IPv4 components with base 0; reject octal aliases.
		case "$octet" in 0) ;; 0*) return 1;; esac
		[ "$octet" -le 255 ] 2>/dev/null || return 1
	done
}
# Host/interface addresses must be usable unicast, not unspecified, loopback or multicast.
mwan_ipv4_unicast_valid() {
	local address="$1" first_octet
	mwan_ipv4_valid "$address" || return 1
	first_octet="${address%%.*}"
	[ "$first_octet" -gt 0 ] && [ "$first_octet" -ne 127 ] &&
		[ "$first_octet" -lt 224 ]
}
mwan_ipv4_mask_from_ifconfig() {
	printf '%s\n' "$1" | awk '
		{
			for (i = 1; i <= NF; ++i) {
				if ($i ~ /^Mask:[0-9.]+$/) {
					value = $i
					sub(/^Mask:/, "", value)
					print value
					exit
				}
				if ($i == "netmask" && i < NF) {
					print $(i + 1)
					exit
				}
			}
		}
	'
}

mwan_ipv4_prefix_from_netmask() {
	local netmask="$1" octet bit bit_value zero_seen=0 prefix=0
	local -a octets

	mwan_ipv4_valid "$netmask" || return 1
	IFS=. read -r -a octets <<< "$netmask"
	for octet in "${octets[@]}"; do
		for ((bit = 7; bit >= 0; bit--)); do
			bit_value=$(((octet >> bit) & 1))
			if [ "$bit_value" -eq 1 ]; then
				[ "$zero_seen" -eq 0 ] || return 1
				prefix=$((prefix + 1))
			else
				zero_seen=1
			fi
		done
	done
	# An all-zero mask is contiguous in bit order but is not a usable LAN mask.
	[ "$prefix" -gt 0 ] || return 1
	printf '%s\n' "$prefix"
}

mwan_ipv4_from_ifconfig() {
	printf '%s\n' "$1" | awk '
		/inet addr:/ { sub(/^.*inet addr:/, ""); sub(/[[:space:]].*/, ""); print; exit }
		$1 == "inet" && $2 ~ /^addr:/ { sub(/^addr:/, "", $2); print $2; exit }
	'
}

# Missing pppN devices are normal during WAN reconvergence. A failed
# ifconfig probe is an error only while sysfs still reports the interface.
MWAN_PPP_IPV4=
mwan_get_ppp_ipv4() {
	local iface="$1" output rc

	MWAN_PPP_IPV4=
	[ -d "$MWAN_SYS_CLASS_NET/$iface" ] || return 1
	if output="$(ifconfig "$iface")"; then
		MWAN_PPP_IPV4="$(mwan_ipv4_from_ifconfig "$output")"
		return 0
	else
		rc=$?
	fi

	# The interface may disappear between the sysfs check and ifconfig.
	if [ -d "$MWAN_SYS_CLASS_NET/$iface" ]; then
		mwan_fail "$rc" "ifconfig $iface"
	fi
	return 1
}

# Parse iptables-save output into argv; never evaluate its shell metacharacters.
mwan_parse_rule() {
	local line="$1" char quote="" token="" escaped=0 started=0 i
	MWAN_RULE_ARGS=()
	for ((i=0; i<${#line}; i++)); do
		char="${line:i:1}"
		if [ "$escaped" -eq 1 ]; then token+="$char"; escaped=0; started=1; continue; fi
		case "$quote" in
			"'") if [ "$char" = "'" ]; then quote=""; else token+="$char"; fi ;;
			'"') case "$char" in '"') quote="";; \\) escaped=1;; *) token+="$char";; esac ;;
			"") case "$char" in
				"'"|'"') quote="$char"; started=1;;
				\\) escaped=1; started=1;;
				' '|$'\t') if [ "$started" -eq 1 ]; then MWAN_RULE_ARGS+=("$token"); token=""; started=0; fi;;
				*) token+="$char"; started=1;;
			esac ;;
		esac
	done
	[ "$escaped" -eq 0 ] && [ -z "$quote" ] || return 2
	[ "$started" -eq 0 ] || MWAN_RULE_ARGS+=("$token")
	[ "${#MWAN_RULE_ARGS[@]}" -ge 2 ] && [ "${MWAN_RULE_ARGS[0]}" = -A ]
}
mwan_rule_is_owned() {
	local i
	for ((i=1; i+1<${#MWAN_RULE_ARGS[@]}; i++)); do
		if [ "${MWAN_RULE_ARGS[i]}" = "--comment" ] &&
		   [ "${MWAN_RULE_ARGS[i+1]}" = "$MWAN_RULE_TAG" ]; then
			return 0
		fi
	done
	return 1
}
mwan_flush_iptables() {
	local table="$1" saved rule rc
	if saved=$(iptables-save -t "$table"); then :; else rc=$?; mwan_flush_fail "$rc" "iptables-save -t $table"; return 0; fi
	while IFS= read -r rule || [ -n "$rule" ]; do
		case "$rule" in -A\ *) ;; *) continue;; esac
		if ! mwan_parse_rule "$rule"; then mwan_flush_fail 2 "cannot safely parse $table iptables-save rule"; continue; fi
		# Only a parsed exact owner-comment match belongs to this detector.
		mwan_rule_is_owned || continue
		iptables -t "$table" -D "${MWAN_RULE_ARGS[@]:1}"
		rc=$?; mwan_flush_fail "$rc" "iptables -t $table rule deletion"
	done <<< "$saved"
}

# A WAN-up/down transition invokes detect.sh repeatedly. Remove only the
# per-peer policy rules created below, and flush their dedicated tables before
# rebuilding them. Match the exact generated mark/table pair; never touch
# unrelated administrator-created policy rules.
mwan_policy_rule_index() {
	local line="$1" regex mark mask table suffix mark_value expected_mark_value
	# iproute2 renders FRA_PROTOCOL as "proto <name>" after the lookup table.
	regex='^[[:space:]]*[0-9]+:[[:space:]]+from[[:space:]]+all[[:space:]]+fwmark[[:space:]]+(0[xX][[:xdigit:]]+|[0-9]+)(/[^[:space:]]+)?[[:space:]]+lookup[[:space:]]+([0-9]+)([[:space:]]+proto[[:space:]]+[[:alnum:]_-]+)?[[:space:]]*
	[[ "$line" =~ $regex ]] || return 1
	mark="${BASH_REMATCH[1]}"
	mask="${BASH_REMATCH[2]}"
	table="${BASH_REMATCH[3]}"
	case "$mask" in
		""|/0xffffffff|/0XFFFFFFFF|/4294967295) ;;
		*) return 1 ;;
	esac

	suffix="${table#2}"
	[ "$suffix" != "$table" ] || return 1
	suffix="${suffix%0}"
	[ "$table" = "2${suffix}0" ] || return 1
	[[ "$suffix" =~ ^[1-9][0-9]{0,2}$ ]] || return 1
	[ "$((10#$suffix))" -ge 1 ] && [ "$((10#$suffix))" -le 255 ] || return 1

	case "$mark" in
		0x*) mark_value=$((16#${mark#0x})) ;;
		0X*) mark_value=$((16#${mark#0X})) ;;
		*) mark_value=$((10#$mark)) ;;
	esac
	expected_mark_value=$((10#2${suffix}))
	[ "$mark_value" -eq "$expected_mark_value" ] || return 1
	printf '%s\n' "$suffix"
}

mwan_cleanup_policy_routes() {
	local saved line index mark table rc
	if saved=$(ip rule show); then :; else
		rc=$?
		mwan_flush_fail "$rc" "ip rule show"
		return 0
	fi

	while IFS= read -r line || [ -n "$line" ]; do
		if index=$(mwan_policy_rule_index "$line"); then
			mark="2$index"
			table="2${index}0"
			# Flush the private table before deleting its ownership rule. If
			# flushing fails, the still-present rule makes the table discoverable
			# and retryable during the next WAN transition.
			ip route flush table "$table" >/dev/null 2>&1
			rc=$?
			if [ "$rc" -ne 0 ]; then
				mwan_flush_fail "$rc" "ip route flush table $table"
				continue
			fi
			ip rule del fwmark "$mark" table "$table" >/dev/null 2>&1
			rc=$?
			mwan_flush_fail "$rc" "ip rule del fwmark $mark table $table"
		fi
	done <<< "$saved"
}

mwan_rollback_new_policy() {
	local i table rc

	mwan_log "rolling back partially installed PPPoE-MWAN policy"
	mwan_flush_iptables mangle
	mwan_flush_iptables nat

	# Flush candidate tables even when their matching ip rule was never created.
	for ((i=1; i<=PPP_COUNT; i++)); do
		[ -n "${PPP_IPS[i]:-}" ] || continue
		table="2${i}0"
		ip route flush table "$table" >/dev/null 2>&1
		rc=$?
		mwan_flush_fail "$rc" "ip route flush table $table during rollback"
	done
	mwan_cleanup_policy_routes
	mwan_run ip route flush cache
}

# Preserve the shared /tmp/lock convention but create it atomically and only
# remove a lock owned by this invocation. Bound contention so a stale lock
# left by SIGKILL cannot wedge future WAN up/down transitions indefinitely.
MWAN_LOCK_WAIT_LIMIT=30
MWAN_LOCK_WAITED=0
while :; do
	if ( set -C; : > "$LOCKFILE" ) 2>/dev/null; then MWAN_LOCK_OWNED=1; break; fi
	if [ -f "$LOCKFILE" ] && [ ! -L "$LOCKFILE" ]; then
		if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then
			mwan_die 1 "timed out after ${MWAN_LOCK_WAIT_LIMIT}s waiting for $LOCKFILE"
		fi
		sleep 1 || mwan_die 1 "sleep failed waiting for $LOCKFILE"
		MWAN_LOCK_WAITED=$((MWAN_LOCK_WAITED + 1))
	else
		mwan_die 1 "cannot acquire lock file: $LOCKFILE"
	fi
done

for cmd in nvram ifconfig iptables iptables-save ip awk; do
	command -v "$cmd" >/dev/null 2>&1 || mwan_die 127 "required command not found: $cmd"
done

[ -d "$MWAN_SYS_CLASS_NET" ] || mwan_die 1 "cannot inspect network interface inventory: $MWAN_SYS_CLASS_NET"

mwan_log "flush the rules"
if PPP_NUM=$(nvram get_checked pppoe_num); then :; else mwan_die "$?" "cannot read pppoe_num"; fi
mwan_uint_max_valid "$PPP_NUM" 255 || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
PPP_COUNT=$((10#$PPP_NUM))
[ "$PPP_COUNT" -ge 1 ] || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
if bridge=$(ifconfig br0); then
	lanip=$(mwan_ipv4_from_ifconfig "$bridge")
	lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")
else
	mwan_die "$?" "cannot inspect br0"
fi
mwan_ipv4_unicast_valid "$lanip" || mwan_die 2 "invalid br0 IPv4 address: $lanip"
if lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask"); then :; else
	mwan_die 2 "invalid or non-contiguous br0 IPv4 netmask: $lanmask"
fi
lan_cidr="$lanip/$lanprefix"

# Snapshot and validate every optional selector before touching the current
# firewall policy. A failed NVRAM read must preserve the previous working rules.
if webrule=$(nvram get_checked pppoemwan_443); then :; else mwan_die "$?" "cannot read pppoemwan_443"; fi
mwan_uint_valid "$webrule" || mwan_die 2 "invalid pppoemwan_443 value: $webrule"
if rulesenable=$(nvram get_checked pppoemwan_rules_x); then :; else mwan_die "$?" "cannot read pppoemwan_rules_x"; fi
mwan_uint_valid "$rulesenable" || mwan_die 2 "invalid pppoemwan_rules_x value: $rulesenable"
static_count=0
STATIC_IPS=()
STATIC_INTERFACES=()
if [ "$rulesenable" -ne 0 ]; then
	if num=$(nvram get_checked pppoemwan_staticnum_x); then :; else mwan_die "$?" "cannot read pppoemwan_staticnum_x"; fi
	mwan_uint_max_valid "$num" 255 || mwan_die 2 "invalid pppoemwan_staticnum_x value: $num"
	static_count=$((10#$num))
	for ((i=0; i<static_count; i++)); do
		ipname="pppoemwan_ip_x$i"; ifname="pppoemwan_interface_x$i"
		if ip_value=$(nvram get_checked "$ipname"); then :; else mwan_die "$?" "cannot read $ipname"; fi
		if if_value=$(nvram get_checked "$ifname"); then :; else mwan_die "$?" "cannot read $ifname"; fi
		mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2 "invalid $ipname value: $ip_value"
		if if_value="$(mwan_uint_normalize "$if_value" 3)"; then :; else
			mwan_die 2 "invalid $ifname value"
		fi
		# Static-client indexes are 1-based and must map to a configured peer rule.
		if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then
			mwan_die 2 "$ifname value is outside 1..$PPP_COUNT: $if_value"
		fi
		STATIC_IPS[i]="$ip_value"
		STATIC_INTERFACES[i]="$if_value"
	done
fi

mwan_flush_iptables mangle
mwan_flush_iptables nat
mwan_cleanup_policy_routes

# Do not construct a new policy on top of stale or partially removed rules.
# All independent cleanup attempts have completed; refresh route cache and
# preserve the first error before returning to the WAN lifecycle caller.
if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then
	mwan_log "skipping PPPoE-MWAN rules and routes because previous policy cleanup failed"
	mwan_run ip route flush cache
	exit "$MWAN_STATUS"
fi

last=1
route_replace=(route replace default)
PPP_IPS=()
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	if mwan_get_ppp_ipv4 "ppp$count"; then ppp_ip="$MWAN_PPP_IPV4"; else continue; fi
	if mwan_ipv4_unicast_valid "$ppp_ip"; then
		PPP_IPS[i]="$ppp_ip"
		last=$i
		route_replace+=(nexthop via "$ppp_ip" dev "ppp$count" weight 1)
	fi
done

# Publish every peer's private route and selector before any rule can assign
# packets to that table. Failed installs roll back all candidate peer tables.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	table="2${i}0"
	if mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
	if mwan_run_checked ip rule add fwmark "2$i" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
done

# Only after every selector exists may new flows be assigned to a peer mark.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	[ -n "${PPP_IPS[i]:-}" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr" -m conntrack --ctstate NEW -m statistic --mode nth --every "$PPP_COUNT" --packet "$count" -j CONNMARK --set-mark "2$i"
done

if [ "$webrule" -ne 0 ]; then
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p tcp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p udp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
fi
if [ "$rulesenable" -ne 0 ]; then
	for ((i=0; i<static_count; i++)); do
		ip_value="${STATIC_IPS[i]}"
		if_value="${STATIC_INTERFACES[i]}"
		mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$ip_value/32" -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$if_value"
	done
fi

for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i br0 -m connmark --mark "2$i" -j MARK --set-mark "2$i"
	mwan_run iptables -t nat -A POSTROUTING -m comment --comment "$MWAN_RULE_TAG" -o "ppp$count" -s "$lan_cidr" -j FULLCONENAT
	mwan_run iptables -t nat -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i "ppp$count" -j FULLCONENAT
done

# Do not publish a main-table multipath default if any classifier/NAT command
# failed; remove all new firewall and peer-table state before returning.
if [ "$MWAN_STATUS" -ne 0 ]; then
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi

if mwan_run_checked ip route flush cache; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
if mwan_run_checked ip "${route_replace[@]}"; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
exit "$MWAN_STATUS"
	[[ "$line" =~ $regex ]] || return 1
	mark="${BASH_REMATCH[1]}"
	mask="${BASH_REMATCH[2]}"
	table="${BASH_REMATCH[3]}"
	case "$mask" in
		""|/0xffffffff|/0XFFFFFFFF|/4294967295) ;;
		*) return 1 ;;
	esac

	suffix="${table#2}"
	[ "$suffix" != "$table" ] || return 1
	suffix="${suffix%0}"
	[ "$table" = "2${suffix}0" ] || return 1
	[[ "$suffix" =~ ^[1-9][0-9]{0,2}$ ]] || return 1
	[ "$((10#$suffix))" -ge 1 ] && [ "$((10#$suffix))" -le 255 ] || return 1

	case "$mark" in
		0x*) mark_value=$((16#${mark#0x})) ;;
		0X*) mark_value=$((16#${mark#0X})) ;;
		*) mark_value=$((10#$mark)) ;;
	esac
	expected_mark_value=$((10#2${suffix}))
	[ "$mark_value" -eq "$expected_mark_value" ] || return 1
	printf '%s\n' "$suffix"
}

mwan_cleanup_policy_routes() {
	local saved line index mark table rc
	if saved=$(ip rule show); then :; else
		rc=$?
		mwan_flush_fail "$rc" "ip rule show"
		return 0
	fi

	while IFS= read -r line || [ -n "$line" ]; do
		if index=$(mwan_policy_rule_index "$line"); then
			mark="2$index"
			table="2${index}0"
			# Flush the private table before deleting its ownership rule. If
			# flushing fails, the still-present rule makes the table discoverable
			# and retryable during the next WAN transition.
			ip route flush table "$table" >/dev/null 2>&1
			rc=$?
			if [ "$rc" -ne 0 ]; then
				mwan_flush_fail "$rc" "ip route flush table $table"
				continue
			fi
			ip rule del fwmark "$mark" table "$table" >/dev/null 2>&1
			rc=$?
			mwan_flush_fail "$rc" "ip rule del fwmark $mark table $table"
		fi
	done <<< "$saved"
}

mwan_rollback_new_policy() {
	local i table rc

	mwan_log "rolling back partially installed PPPoE-MWAN policy"
	mwan_flush_iptables mangle
	mwan_flush_iptables nat

	# Flush candidate tables even when their matching ip rule was never created.
	for ((i=1; i<=PPP_COUNT; i++)); do
		[ -n "${PPP_IPS[i]:-}" ] || continue
		table="2${i}0"
		ip route flush table "$table" >/dev/null 2>&1
		rc=$?
		mwan_flush_fail "$rc" "ip route flush table $table during rollback"
	done
	mwan_cleanup_policy_routes
	mwan_run ip route flush cache
}

# Preserve the shared /tmp/lock convention but create it atomically and only
# remove a lock owned by this invocation. Bound contention so a stale lock
# left by SIGKILL cannot wedge future WAN up/down transitions indefinitely.
MWAN_LOCK_WAIT_LIMIT=30
MWAN_LOCK_WAITED=0
while :; do
	if ( set -C; : > "$LOCKFILE" ) 2>/dev/null; then MWAN_LOCK_OWNED=1; break; fi
	if [ -f "$LOCKFILE" ] && [ ! -L "$LOCKFILE" ]; then
		if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then
			mwan_die 1 "timed out after ${MWAN_LOCK_WAIT_LIMIT}s waiting for $LOCKFILE"
		fi
		sleep 1 || mwan_die 1 "sleep failed waiting for $LOCKFILE"
		MWAN_LOCK_WAITED=$((MWAN_LOCK_WAITED + 1))
	else
		mwan_die 1 "cannot acquire lock file: $LOCKFILE"
	fi
done

for cmd in nvram ifconfig iptables iptables-save ip awk; do
	command -v "$cmd" >/dev/null 2>&1 || mwan_die 127 "required command not found: $cmd"
done

[ -d "$MWAN_SYS_CLASS_NET" ] || mwan_die 1 "cannot inspect network interface inventory: $MWAN_SYS_CLASS_NET"

mwan_log "flush the rules"
if PPP_NUM=$(nvram get_checked pppoe_num); then :; else mwan_die "$?" "cannot read pppoe_num"; fi
mwan_uint_max_valid "$PPP_NUM" 255 || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
PPP_COUNT=$((10#$PPP_NUM))
[ "$PPP_COUNT" -ge 1 ] || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
if bridge=$(ifconfig br0); then
	lanip=$(mwan_ipv4_from_ifconfig "$bridge")
	lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")
else
	mwan_die "$?" "cannot inspect br0"
fi
mwan_ipv4_unicast_valid "$lanip" || mwan_die 2 "invalid br0 IPv4 address: $lanip"
if lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask"); then :; else
	mwan_die 2 "invalid or non-contiguous br0 IPv4 netmask: $lanmask"
fi
lan_cidr="$lanip/$lanprefix"

# Snapshot and validate every optional selector before touching the current
# firewall policy. A failed NVRAM read must preserve the previous working rules.
if webrule=$(nvram get_checked pppoemwan_443); then :; else mwan_die "$?" "cannot read pppoemwan_443"; fi
mwan_uint_valid "$webrule" || mwan_die 2 "invalid pppoemwan_443 value: $webrule"
if rulesenable=$(nvram get_checked pppoemwan_rules_x); then :; else mwan_die "$?" "cannot read pppoemwan_rules_x"; fi
mwan_uint_valid "$rulesenable" || mwan_die 2 "invalid pppoemwan_rules_x value: $rulesenable"
static_count=0
STATIC_IPS=()
STATIC_INTERFACES=()
if [ "$rulesenable" -ne 0 ]; then
	if num=$(nvram get_checked pppoemwan_staticnum_x); then :; else mwan_die "$?" "cannot read pppoemwan_staticnum_x"; fi
	mwan_uint_max_valid "$num" 255 || mwan_die 2 "invalid pppoemwan_staticnum_x value: $num"
	static_count=$((10#$num))
	for ((i=0; i<static_count; i++)); do
		ipname="pppoemwan_ip_x$i"; ifname="pppoemwan_interface_x$i"
		if ip_value=$(nvram get_checked "$ipname"); then :; else mwan_die "$?" "cannot read $ipname"; fi
		if if_value=$(nvram get_checked "$ifname"); then :; else mwan_die "$?" "cannot read $ifname"; fi
		mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2 "invalid $ipname value: $ip_value"
		if if_value="$(mwan_uint_normalize "$if_value" 3)"; then :; else
			mwan_die 2 "invalid $ifname value"
		fi
		# Static-client indexes are 1-based and must map to a configured peer rule.
		if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then
			mwan_die 2 "$ifname value is outside 1..$PPP_COUNT: $if_value"
		fi
		STATIC_IPS[i]="$ip_value"
		STATIC_INTERFACES[i]="$if_value"
	done
fi

mwan_flush_iptables mangle
mwan_flush_iptables nat
mwan_cleanup_policy_routes

# Do not construct a new policy on top of stale or partially removed rules.
# All independent cleanup attempts have completed; refresh route cache and
# preserve the first error before returning to the WAN lifecycle caller.
if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then
	mwan_log "skipping PPPoE-MWAN rules and routes because previous policy cleanup failed"
	mwan_run ip route flush cache
	exit "$MWAN_STATUS"
fi

last=1
route_replace=(route replace default)
PPP_IPS=()
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	if mwan_get_ppp_ipv4 "ppp$count"; then ppp_ip="$MWAN_PPP_IPV4"; else continue; fi
	if mwan_ipv4_unicast_valid "$ppp_ip"; then
		PPP_IPS[i]="$ppp_ip"
		last=$i
		route_replace+=(nexthop via "$ppp_ip" dev "ppp$count" weight 1)
	fi
done

# Publish every peer's private route and selector before any rule can assign
# packets to that table. Failed installs roll back all candidate peer tables.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	table="2${i}0"
	if mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
	if mwan_run_checked ip rule add fwmark "2$i" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
done

# Only after every selector exists may new flows be assigned to a peer mark.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	[ -n "${PPP_IPS[i]:-}" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr" -m conntrack --ctstate NEW -m statistic --mode nth --every "$PPP_COUNT" --packet "$count" -j CONNMARK --set-mark "2$i"
done

if [ "$webrule" -ne 0 ]; then
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p tcp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p udp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
fi
if [ "$rulesenable" -ne 0 ]; then
	for ((i=0; i<static_count; i++)); do
		ip_value="${STATIC_IPS[i]}"
		if_value="${STATIC_INTERFACES[i]}"
		mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$ip_value/32" -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$if_value"
	done
fi

for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i br0 -m connmark --mark "2$i" -j MARK --set-mark "2$i"
	mwan_run iptables -t nat -A POSTROUTING -m comment --comment "$MWAN_RULE_TAG" -o "ppp$count" -s "$lan_cidr" -j FULLCONENAT
	mwan_run iptables -t nat -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i "ppp$count" -j FULLCONENAT
done

# Do not publish a main-table multipath default if any classifier/NAT command
# failed; remove all new firewall and peer-table state before returning.
if [ "$MWAN_STATUS" -ne 0 ]; then
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi

if mwan_run_checked ip route flush cache; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
if mwan_run_checked ip "${route_replace[@]}"; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
exit "$MWAN_STATUS"
	[[ "$line" =~ $regex ]] || return 1
	mark="${BASH_REMATCH[1]}"
	mask="${BASH_REMATCH[2]}"
	table="${BASH_REMATCH[3]}"
	case "$mask" in
		""|/0xffffffff|/0XFFFFFFFF|/4294967295) ;;
		*) return 1 ;;
	esac

	suffix="${table#2}"
	[ "$suffix" != "$table" ] || return 1
	suffix="${suffix%0}"
	[ "$table" = "2${suffix}0" ] || return 1
	[[ "$suffix" =~ ^[1-9][0-9]{0,2}$ ]] || return 1
	[ "$((10#$suffix))" -ge 1 ] && [ "$((10#$suffix))" -le 255 ] || return 1

	case "$mark" in
		0x*) mark_value=$((16#${mark#0x})) ;;
		0X*) mark_value=$((16#${mark#0X})) ;;
		*) mark_value=$((10#$mark)) ;;
	esac
	expected_mark_value=$((10#2${suffix}))
	[ "$mark_value" -eq "$expected_mark_value" ] || return 1
	printf '%s\n' "$suffix"
}

mwan_cleanup_policy_routes() {
	local saved line index mark table rc
	if saved=$(ip rule show); then :; else
		rc=$?
		mwan_flush_fail "$rc" "ip rule show"
		return 0
	fi

	while IFS= read -r line || [ -n "$line" ]; do
		if index=$(mwan_policy_rule_index "$line"); then
			mark="2$index"
			table="2${index}0"
			# Flush the private table before deleting its ownership rule. If
			# flushing fails, the still-present rule makes the table discoverable
			# and retryable during the next WAN transition.
			ip route flush table "$table" >/dev/null 2>&1
			rc=$?
			if [ "$rc" -ne 0 ]; then
				mwan_flush_fail "$rc" "ip route flush table $table"
				continue
			fi
			ip rule del fwmark "$mark" table "$table" >/dev/null 2>&1
			rc=$?
			mwan_flush_fail "$rc" "ip rule del fwmark $mark table $table"
		fi
	done <<< "$saved"
}

mwan_rollback_new_policy() {
	local i table rc

	mwan_log "rolling back partially installed PPPoE-MWAN policy"
	mwan_flush_iptables mangle
	mwan_flush_iptables nat

	# Flush candidate tables even when their matching ip rule was never created.
	for ((i=1; i<=PPP_COUNT; i++)); do
		[ -n "${PPP_IPS[i]:-}" ] || continue
		table="2${i}0"
		ip route flush table "$table" >/dev/null 2>&1
		rc=$?
		mwan_flush_fail "$rc" "ip route flush table $table during rollback"
	done
	mwan_cleanup_policy_routes
	mwan_run ip route flush cache
}

# Preserve the shared /tmp/lock convention but create it atomically and only
# remove a lock owned by this invocation. Bound contention so a stale lock
# left by SIGKILL cannot wedge future WAN up/down transitions indefinitely.
MWAN_LOCK_WAIT_LIMIT=30
MWAN_LOCK_WAITED=0
while :; do
	if ( set -C; : > "$LOCKFILE" ) 2>/dev/null; then MWAN_LOCK_OWNED=1; break; fi
	if [ -f "$LOCKFILE" ] && [ ! -L "$LOCKFILE" ]; then
		if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then
			mwan_die 1 "timed out after ${MWAN_LOCK_WAIT_LIMIT}s waiting for $LOCKFILE"
		fi
		sleep 1 || mwan_die 1 "sleep failed waiting for $LOCKFILE"
		MWAN_LOCK_WAITED=$((MWAN_LOCK_WAITED + 1))
	else
		mwan_die 1 "cannot acquire lock file: $LOCKFILE"
	fi
done

for cmd in nvram ifconfig iptables iptables-save ip awk; do
	command -v "$cmd" >/dev/null 2>&1 || mwan_die 127 "required command not found: $cmd"
done

[ -d "$MWAN_SYS_CLASS_NET" ] || mwan_die 1 "cannot inspect network interface inventory: $MWAN_SYS_CLASS_NET"

mwan_log "flush the rules"
if PPP_NUM=$(nvram get_checked pppoe_num); then :; else mwan_die "$?" "cannot read pppoe_num"; fi
mwan_uint_max_valid "$PPP_NUM" 255 || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
PPP_COUNT=$((10#$PPP_NUM))
[ "$PPP_COUNT" -ge 1 ] || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
if bridge=$(ifconfig br0); then
	lanip=$(mwan_ipv4_from_ifconfig "$bridge")
	lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")
else
	mwan_die "$?" "cannot inspect br0"
fi
mwan_ipv4_unicast_valid "$lanip" || mwan_die 2 "invalid br0 IPv4 address: $lanip"
if lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask"); then :; else
	mwan_die 2 "invalid or non-contiguous br0 IPv4 netmask: $lanmask"
fi
lan_cidr="$lanip/$lanprefix"

# Snapshot and validate every optional selector before touching the current
# firewall policy. A failed NVRAM read must preserve the previous working rules.
if webrule=$(nvram get_checked pppoemwan_443); then :; else mwan_die "$?" "cannot read pppoemwan_443"; fi
mwan_uint_valid "$webrule" || mwan_die 2 "invalid pppoemwan_443 value: $webrule"
if rulesenable=$(nvram get_checked pppoemwan_rules_x); then :; else mwan_die "$?" "cannot read pppoemwan_rules_x"; fi
mwan_uint_valid "$rulesenable" || mwan_die 2 "invalid pppoemwan_rules_x value: $rulesenable"
static_count=0
STATIC_IPS=()
STATIC_INTERFACES=()
if [ "$rulesenable" -ne 0 ]; then
	if num=$(nvram get_checked pppoemwan_staticnum_x); then :; else mwan_die "$?" "cannot read pppoemwan_staticnum_x"; fi
	mwan_uint_max_valid "$num" 255 || mwan_die 2 "invalid pppoemwan_staticnum_x value: $num"
	static_count=$((10#$num))
	for ((i=0; i<static_count; i++)); do
		ipname="pppoemwan_ip_x$i"; ifname="pppoemwan_interface_x$i"
		if ip_value=$(nvram get_checked "$ipname"); then :; else mwan_die "$?" "cannot read $ipname"; fi
		if if_value=$(nvram get_checked "$ifname"); then :; else mwan_die "$?" "cannot read $ifname"; fi
		mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2 "invalid $ipname value: $ip_value"
		if if_value="$(mwan_uint_normalize "$if_value" 3)"; then :; else
			mwan_die 2 "invalid $ifname value"
		fi
		# Static-client indexes are 1-based and must map to a configured peer rule.
		if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then
			mwan_die 2 "$ifname value is outside 1..$PPP_COUNT: $if_value"
		fi
		STATIC_IPS[i]="$ip_value"
		STATIC_INTERFACES[i]="$if_value"
	done
fi

mwan_flush_iptables mangle
mwan_flush_iptables nat
mwan_cleanup_policy_routes

# Do not construct a new policy on top of stale or partially removed rules.
# All independent cleanup attempts have completed; refresh route cache and
# preserve the first error before returning to the WAN lifecycle caller.
if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then
	mwan_log "skipping PPPoE-MWAN rules and routes because previous policy cleanup failed"
	mwan_run ip route flush cache
	exit "$MWAN_STATUS"
fi

last=1
route_replace=(route replace default)
PPP_IPS=()
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	if mwan_get_ppp_ipv4 "ppp$count"; then ppp_ip="$MWAN_PPP_IPV4"; else continue; fi
	if mwan_ipv4_unicast_valid "$ppp_ip"; then
		PPP_IPS[i]="$ppp_ip"
		last=$i
		route_replace+=(nexthop via "$ppp_ip" dev "ppp$count" weight 1)
	fi
done

# Publish every peer's private route and selector before any rule can assign
# packets to that table. Failed installs roll back all candidate peer tables.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	table="2${i}0"
	if mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
	if mwan_run_checked ip rule add fwmark "2$i" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
done

# Only after every selector exists may new flows be assigned to a peer mark.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	[ -n "${PPP_IPS[i]:-}" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr" -m conntrack --ctstate NEW -m statistic --mode nth --every "$PPP_COUNT" --packet "$count" -j CONNMARK --set-mark "2$i"
done

if [ "$webrule" -ne 0 ]; then
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p tcp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p udp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
fi
if [ "$rulesenable" -ne 0 ]; then
	for ((i=0; i<static_count; i++)); do
		ip_value="${STATIC_IPS[i]}"
		if_value="${STATIC_INTERFACES[i]}"
		mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$ip_value/32" -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$if_value"
	done
fi

for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i br0 -m connmark --mark "2$i" -j MARK --set-mark "2$i"
	mwan_run iptables -t nat -A POSTROUTING -m comment --comment "$MWAN_RULE_TAG" -o "ppp$count" -s "$lan_cidr" -j FULLCONENAT
	mwan_run iptables -t nat -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i "ppp$count" -j FULLCONENAT
done

# Do not publish a main-table multipath default if any classifier/NAT command
# failed; remove all new firewall and peer-table state before returning.
if [ "$MWAN_STATUS" -ne 0 ]; then
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi

if mwan_run_checked ip route flush cache; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
if mwan_run_checked ip "${route_replace[@]}"; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
exit "$MWAN_STATUS"
	[[ "$line" =~ $regex ]] || return 1
	mark="${BASH_REMATCH[1]}"
	mask="${BASH_REMATCH[2]}"
	table="${BASH_REMATCH[3]}"
	case "$mask" in
		""|/0xffffffff|/0XFFFFFFFF|/4294967295) ;;
		*) return 1 ;;
	esac

	suffix="${table#2}"
	[ "$suffix" != "$table" ] || return 1
	suffix="${suffix%0}"
	[ "$table" = "2${suffix}0" ] || return 1
	[[ "$suffix" =~ ^[1-9][0-9]{0,2}$ ]] || return 1
	[ "$((10#$suffix))" -ge 1 ] && [ "$((10#$suffix))" -le 255 ] || return 1

	case "$mark" in
		0x*) mark_value=$((16#${mark#0x})) ;;
		0X*) mark_value=$((16#${mark#0X})) ;;
		*) mark_value=$((10#$mark)) ;;
	esac
	expected_mark_value=$((10#2${suffix}))
	[ "$mark_value" -eq "$expected_mark_value" ] || return 1
	printf '%s\n' "$suffix"
}

mwan_cleanup_policy_routes() {
	local saved line index mark table rc
	if saved=$(ip rule show); then :; else
		rc=$?
		mwan_flush_fail "$rc" "ip rule show"
		return 0
	fi

	while IFS= read -r line || [ -n "$line" ]; do
		if index=$(mwan_policy_rule_index "$line"); then
			mark="2$index"
			table="2${index}0"
			# Flush the private table before deleting its ownership rule. If
			# flushing fails, the still-present rule makes the table discoverable
			# and retryable during the next WAN transition.
			ip route flush table "$table" >/dev/null 2>&1
			rc=$?
			if [ "$rc" -ne 0 ]; then
				mwan_flush_fail "$rc" "ip route flush table $table"
				continue
			fi
			ip rule del fwmark "$mark" table "$table" >/dev/null 2>&1
			rc=$?
			mwan_flush_fail "$rc" "ip rule del fwmark $mark table $table"
		fi
	done <<< "$saved"
}

mwan_rollback_new_policy() {
	local i table rc

	mwan_log "rolling back partially installed PPPoE-MWAN policy"
	mwan_flush_iptables mangle
	mwan_flush_iptables nat

	# Flush candidate tables even when their matching ip rule was never created.
	for ((i=1; i<=PPP_COUNT; i++)); do
		[ -n "${PPP_IPS[i]:-}" ] || continue
		table="2${i}0"
		ip route flush table "$table" >/dev/null 2>&1
		rc=$?
		mwan_flush_fail "$rc" "ip route flush table $table during rollback"
	done
	mwan_cleanup_policy_routes
	mwan_run ip route flush cache
}

# Preserve the shared /tmp/lock convention but create it atomically and only
# remove a lock owned by this invocation. Bound contention so a stale lock
# left by SIGKILL cannot wedge future WAN up/down transitions indefinitely.
MWAN_LOCK_WAIT_LIMIT=30
MWAN_LOCK_WAITED=0
while :; do
	if ( set -C; : > "$LOCKFILE" ) 2>/dev/null; then MWAN_LOCK_OWNED=1; break; fi
	if [ -f "$LOCKFILE" ] && [ ! -L "$LOCKFILE" ]; then
		if [ "$MWAN_LOCK_WAITED" -ge "$MWAN_LOCK_WAIT_LIMIT" ]; then
			mwan_die 1 "timed out after ${MWAN_LOCK_WAIT_LIMIT}s waiting for $LOCKFILE"
		fi
		sleep 1 || mwan_die 1 "sleep failed waiting for $LOCKFILE"
		MWAN_LOCK_WAITED=$((MWAN_LOCK_WAITED + 1))
	else
		mwan_die 1 "cannot acquire lock file: $LOCKFILE"
	fi
done

for cmd in nvram ifconfig iptables iptables-save ip awk; do
	command -v "$cmd" >/dev/null 2>&1 || mwan_die 127 "required command not found: $cmd"
done

[ -d "$MWAN_SYS_CLASS_NET" ] || mwan_die 1 "cannot inspect network interface inventory: $MWAN_SYS_CLASS_NET"

mwan_log "flush the rules"
if PPP_NUM=$(nvram get_checked pppoe_num); then :; else mwan_die "$?" "cannot read pppoe_num"; fi
mwan_uint_max_valid "$PPP_NUM" 255 || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
PPP_COUNT=$((10#$PPP_NUM))
[ "$PPP_COUNT" -ge 1 ] || mwan_die 2 "invalid pppoe_num: $PPP_NUM"
if bridge=$(ifconfig br0); then
	lanip=$(mwan_ipv4_from_ifconfig "$bridge")
	lanmask=$(mwan_ipv4_mask_from_ifconfig "$bridge")
else
	mwan_die "$?" "cannot inspect br0"
fi
mwan_ipv4_unicast_valid "$lanip" || mwan_die 2 "invalid br0 IPv4 address: $lanip"
if lanprefix=$(mwan_ipv4_prefix_from_netmask "$lanmask"); then :; else
	mwan_die 2 "invalid or non-contiguous br0 IPv4 netmask: $lanmask"
fi
lan_cidr="$lanip/$lanprefix"

# Snapshot and validate every optional selector before touching the current
# firewall policy. A failed NVRAM read must preserve the previous working rules.
if webrule=$(nvram get_checked pppoemwan_443); then :; else mwan_die "$?" "cannot read pppoemwan_443"; fi
mwan_uint_valid "$webrule" || mwan_die 2 "invalid pppoemwan_443 value: $webrule"
if rulesenable=$(nvram get_checked pppoemwan_rules_x); then :; else mwan_die "$?" "cannot read pppoemwan_rules_x"; fi
mwan_uint_valid "$rulesenable" || mwan_die 2 "invalid pppoemwan_rules_x value: $rulesenable"
static_count=0
STATIC_IPS=()
STATIC_INTERFACES=()
if [ "$rulesenable" -ne 0 ]; then
	if num=$(nvram get_checked pppoemwan_staticnum_x); then :; else mwan_die "$?" "cannot read pppoemwan_staticnum_x"; fi
	mwan_uint_max_valid "$num" 255 || mwan_die 2 "invalid pppoemwan_staticnum_x value: $num"
	static_count=$((10#$num))
	for ((i=0; i<static_count; i++)); do
		ipname="pppoemwan_ip_x$i"; ifname="pppoemwan_interface_x$i"
		if ip_value=$(nvram get_checked "$ipname"); then :; else mwan_die "$?" "cannot read $ipname"; fi
		if if_value=$(nvram get_checked "$ifname"); then :; else mwan_die "$?" "cannot read $ifname"; fi
		mwan_ipv4_unicast_valid "$ip_value" || mwan_die 2 "invalid $ipname value: $ip_value"
		if if_value="$(mwan_uint_normalize "$if_value" 3)"; then :; else
			mwan_die 2 "invalid $ifname value"
		fi
		# Static-client indexes are 1-based and must map to a configured peer rule.
		if [ "$if_value" -lt 1 ] || [ "$if_value" -gt "$PPP_COUNT" ]; then
			mwan_die 2 "$ifname value is outside 1..$PPP_COUNT: $if_value"
		fi
		STATIC_IPS[i]="$ip_value"
		STATIC_INTERFACES[i]="$if_value"
	done
fi

mwan_flush_iptables mangle
mwan_flush_iptables nat
mwan_cleanup_policy_routes

# Do not construct a new policy on top of stale or partially removed rules.
# All independent cleanup attempts have completed; refresh route cache and
# preserve the first error before returning to the WAN lifecycle caller.
if [ "$MWAN_FLUSH_FAILED" -ne 0 ]; then
	mwan_log "skipping PPPoE-MWAN rules and routes because previous policy cleanup failed"
	mwan_run ip route flush cache
	exit "$MWAN_STATUS"
fi

last=1
route_replace=(route replace default)
PPP_IPS=()
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	if mwan_get_ppp_ipv4 "ppp$count"; then ppp_ip="$MWAN_PPP_IPV4"; else continue; fi
	if mwan_ipv4_unicast_valid "$ppp_ip"; then
		PPP_IPS[i]="$ppp_ip"
		last=$i
		route_replace+=(nexthop via "$ppp_ip" dev "ppp$count" weight 1)
	fi
done

# Publish every peer's private route and selector before any rule can assign
# packets to that table. Failed installs roll back all candidate peer tables.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	table="2${i}0"
	if mwan_run_checked ip route replace default via "$ppp_ip" dev "ppp$count" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
	if mwan_run_checked ip rule add fwmark "2$i" table "$table"; then :; else
		mwan_rollback_new_policy
		exit "$MWAN_STATUS"
	fi
done

# Only after every selector exists may new flows be assigned to a peer mark.
for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	[ -n "${PPP_IPS[i]:-}" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$lan_cidr" -m conntrack --ctstate NEW -m statistic --mode nth --every "$PPP_COUNT" --packet "$count" -j CONNMARK --set-mark "2$i"
done

if [ "$webrule" -ne 0 ]; then
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p tcp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -p udp --dport 443 -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$last"
fi
if [ "$rulesenable" -ne 0 ]; then
	for ((i=0; i<static_count; i++)); do
		ip_value="${STATIC_IPS[i]}"
		if_value="${STATIC_INTERFACES[i]}"
		mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -s "$ip_value/32" -m conntrack --ctstate NEW -j CONNMARK --set-mark "2$if_value"
	done
fi

for ((i=1; i<=PPP_COUNT; i++)); do
	count=$((i-1))
	ppp_ip="${PPP_IPS[i]:-}"
	[ -n "$ppp_ip" ] || continue
	mwan_run iptables -t mangle -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i br0 -m connmark --mark "2$i" -j MARK --set-mark "2$i"
	mwan_run iptables -t nat -A POSTROUTING -m comment --comment "$MWAN_RULE_TAG" -o "ppp$count" -s "$lan_cidr" -j FULLCONENAT
	mwan_run iptables -t nat -A PREROUTING -m comment --comment "$MWAN_RULE_TAG" -i "ppp$count" -j FULLCONENAT
done

# Do not publish a main-table multipath default if any classifier/NAT command
# failed; remove all new firewall and peer-table state before returning.
if [ "$MWAN_STATUS" -ne 0 ]; then
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi

if mwan_run_checked ip route flush cache; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
if mwan_run_checked ip "${route_replace[@]}"; then :; else
	mwan_rollback_new_policy
	exit "$MWAN_STATUS"
fi
exit "$MWAN_STATUS"