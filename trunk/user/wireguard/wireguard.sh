#!/bin/sh

WG_IFACE=wg0
WG_KEY_FILE=
WG_KEY_DIR=
WG_INTERFACE_CREATED=0
WG_FIREWALL_ADDED=0
WG_FIREWALL_RULE="-t nat -A POSTROUTING -o wg0 -j MASQUERADE"
WG_FIREWALL_CHECK="-t nat -C POSTROUTING -o wg0 -j MASQUERADE"
WG_FIREWALL_DELETE="-t nat -D POSTROUTING -o wg0 -j MASQUERADE"
WG_LIFECYCLE_LOCK_WAIT_SECONDS=10
WG_LIFECYCLE_LOCK_FILE=/var/lock/wireguard/lifecycle.lock
WG_RUNTIME_AUTH_FILE=/tmp/.wireguard.runtime-authorized
WG_RUNTIME_AUTH_UID=0
WG_ROUTE_MARK_START=51820
WG_ROUTE_MARK_END=59999
WG_ROUTE_PREF_BASE=10000
WG_ROUTE_STATE_OWNED=0
WG_START_SETTINGS_READY=0
WG_SRC_VALID_MARK_PATH=/proc/sys/net/ipv4/conf/all/src_valid_mark

log()
{
	logger -t WIREGUARD "$*" 2>/dev/null || :
}

cleanup_private_key()
{
	if [ -n "$WG_KEY_FILE" ]; then
		if rm -f "$WG_KEY_FILE"; then
			WG_KEY_FILE=
		else
			log "failed to remove temporary private-key file"
			return 1
		fi
	fi
	if [ -n "$WG_KEY_DIR" ]; then
		if rmdir "$WG_KEY_DIR"; then
			WG_KEY_DIR=
		else
			log "failed to remove private-key staging directory"
			return 1
		fi
	fi
	return 0
}

trap 'cleanup_private_key' 0
trap 'exit 129' HUP
trap 'exit 130' INT
trap 'exit 143' TERM

# Look up external applets through PATH without the optional ash
# "command" builtin (CONFIG_ASH_CMDCMD is disabled on firmware builds).
wg_command_available()
{
	wg_candidate_name=$1
	case "$wg_candidate_name" in
		*/*)
			[ -f "$wg_candidate_name" ] && [ -x "$wg_candidate_name" ]
			return $?
			;;
	esac

	wg_search_path=${PATH-}
	while :; do
		# Split one component at a time. Empty components, including a
		# trailing colon, mean the current directory and must not hide
		# earlier executable directories.
		case "$wg_search_path" in
			*:*)
				wg_search_dir=${wg_search_path%%:*}
				wg_search_path=${wg_search_path#*:}
				wg_search_more=1
				;;
			*)
				wg_search_dir=$wg_search_path
				wg_search_more=0
				;;
		esac
		[ -n "$wg_search_dir" ] || wg_search_dir=.
		if [ -f "$wg_search_dir/$wg_candidate_name" ] &&
		   [ -x "$wg_search_dir/$wg_candidate_name" ]; then
			return 0
		fi
		[ "$wg_search_more" -eq 1 ] || break
	done
	return 1
}

require_commands()
{
	for command_name in "$@"; do
		if ! wg_command_available "$command_name"; then
			log "required command is unavailable: $command_name"
			return 127
		fi
	done
	return 0
}

wg_runtime_authorization_check()
{
	wg_runtime_uid=$(id -u 2>/dev/null) || return 77
	[ "$wg_runtime_uid" = "$WG_RUNTIME_AUTH_UID" ] || return 77
	[ -f "$WG_RUNTIME_AUTH_FILE" ] && [ ! -L "$WG_RUNTIME_AUTH_FILE" ] || return 77
	wg_runtime_metadata=$(stat -c '%u %a %h %s' "$WG_RUNTIME_AUTH_FILE" 2>/dev/null) || return 77
	[ "$wg_runtime_metadata" = "$WG_RUNTIME_AUTH_UID 600 1 2" ] || return 77
	IFS= read -r wg_runtime_authorized < "$WG_RUNTIME_AUTH_FILE" || return 77
	[ "$wg_runtime_authorized" = "1" ] || return 77
	return 0
}

wg_lifecycle_locked_action()
{
	case "$1" in
		start)
			wg_runtime_authorization_check || return $?
			wg_prepare_start_settings || return $?
			wg_start_prepared
			;;
		stop) stop_wg ;;
		restart)
			# Authorization and replacement configuration are prerequisites:
			# preserve the active tunnel if either cannot be verified.
			wg_runtime_authorization_check || return $?
			wg_prepare_start_settings || return $?
			if stop_wg; then
				:
			else
				wg_restart_stop_status=$?
				wg_clear_start_settings
				return "$wg_restart_stop_status"
			fi
			wg_start_prepared
			;;
		*) return 2 ;;
	esac
}

# RC boot and delayed autostart can both request WireGuard transitions.
# Keep every mutation under the PID1-provisioned private lock directory.
wg_lifecycle_lock_run()
{
	wg_action=$1
	case "$wg_action" in start|stop|restart) ;; *) return 2 ;; esac
	require_commands id stat flock sleep || return $?
	wg_lock_file=$WG_LIFECYCLE_LOCK_FILE
	case "$wg_lock_file" in
		/*/*) wg_lock_dir=${wg_lock_file%/*} ;;
		*) return 1 ;;
	esac
	[ -n "$wg_lock_dir" ] || wg_lock_dir=/
	case "$wg_lock_dir" in
		*/*) wg_lock_parent_dir=${wg_lock_dir%/*} ;;
		*) return 1 ;;
	esac
	[ -n "$wg_lock_parent_dir" ] || wg_lock_parent_dir=/
	wg_lock_uid=$(id -u 2>/dev/null) || return 1
	case "$wg_lock_uid" in ''|*[!0-9]*) return 1 ;; esac

	# /var/lock is shared and sticky; PID1 reserves the private child before
	# mdev coldplug so an unprivileged user cannot squat on its name.
	if [ -L "$wg_lock_parent_dir" ] || [ ! -d "$wg_lock_parent_dir" ]; then
		log "unsafe lifecycle lock parent directory"
		return 1
	fi
	wg_lock_parent_info=$(stat -c '%u %a' "$wg_lock_parent_dir" 2>/dev/null) || return 1
	set -- $wg_lock_parent_info
	if [ "$#" -ne 2 ] || [ "$1" != "$wg_lock_uid" ] || [ "$2" != 1777 ]; then
		log "lifecycle lock parent must be owned and sticky mode 1777"
		return 1
	fi
	if [ -L "$wg_lock_dir" ] || [ ! -d "$wg_lock_dir" ]; then
		log "unsafe private lifecycle lock directory"
		return 1
	fi
	wg_lock_dir_info=$(stat -c '%u %a' "$wg_lock_dir" 2>/dev/null) || return 1
	set -- $wg_lock_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$wg_lock_uid" ] || [ "$2" != 700 ]; then
		log "private lifecycle lock directory owner or mode is unsafe"
		return 1
	fi
	if [ -L "$wg_lock_file" ]; then
		log "lifecycle lock file must not be a symlink"
		return 1
	fi
	if [ ! -e "$wg_lock_file" ]; then
		(umask 077; set -C; : > "$wg_lock_file") 2>/dev/null || :
	fi
	if [ -L "$wg_lock_file" ] || [ ! -f "$wg_lock_file" ]; then
		log "lifecycle lock file is not regular"
		return 1
	fi
	wg_lock_file_info=$(stat -c '%u %a %h' "$wg_lock_file" 2>/dev/null) || return 1
	set -- $wg_lock_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$wg_lock_uid" ] || [ "$2" != 600 ] || [ "$3" != 1 ]; then
		log "lifecycle lock owner, mode or link count is unsafe"
		return 1
	fi
	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		log "lifecycle lock FD 9 is already occupied"
		return 1
	fi
	if ! exec 9>>"$wg_lock_file"; then
		log "cannot open lifecycle lock file"
		return 1
	fi
	wg_lock_attempt=0
	while :; do
		if flock -n 9; then break; else wg_flock_status=$?; fi
		case "$wg_flock_status" in
			1) ;;
			127) exec 9>&-; log "flock unavailable; refusing unlocked lifecycle action"; return 127 ;;
			*) exec 9>&-; log "flock failed (status=$wg_flock_status)"; return "$wg_flock_status" ;;
		esac
		if [ "$wg_lock_attempt" -ge "$WG_LIFECYCLE_LOCK_WAIT_SECONDS" ]; then
			exec 9>&-
			log "timed out waiting for lifecycle lock"
			return 1
		fi
		wg_lock_attempt=$((wg_lock_attempt + 1))
		if ! sleep 1; then exec 9>&-; return 1; fi
	done
	if wg_lifecycle_locked_action "$wg_action"; then wg_action_status=0; else wg_action_status=$?; fi
	exec 9>&-
	return "$wg_action_status"
}

required_setting()
{
	setting_value=$(nvram get_checked "$1") || return $?
	case "$setting_value" in
		''|*[[:space:]]*)
			return 2
			;;
	esac
	printf '%s\n' "$setting_value"
}

# Preflight every command and capture one complete replacement configuration
# while the lifecycle lock is held. Restart must not stop a working tunnel
# before discovering that NVRAM or a required utility is unavailable.
wg_prepare_start_settings()
{
	local prepared_localip prepared_privatekey prepared_peerkey prepared_peerip

	WG_START_SETTINGS_READY=0
	localip=
	privatekey=
	peerkey=
	peerip=
	require_commands nvram ip wg iptables chmod rm mkdir rmdir grep || return $?

	if prepared_localip=$(required_setting wireguard_localip); then :; else return $?; fi
	if prepared_privatekey=$(required_setting wireguard_localkey); then :; else return $?; fi
	if prepared_peerkey=$(required_setting wireguard_peerkey); then :; else return $?; fi
	if prepared_peerip=$(required_setting wireguard_peerip); then :; else return $?; fi

	localip=$prepared_localip
	privatekey=$prepared_privatekey
	peerkey=$prepared_peerkey
	peerip=$prepared_peerip
	WG_START_SETTINGS_READY=1
	return 0
}

wg_clear_start_settings()
{
	localip=
	privatekey=
	peerkey=
	peerip=
	WG_START_SETTINGS_READY=0
}

create_private_key_file()
{
	local old_umask attempts candidate create_status

	old_umask=$(umask) || return $?
	umask 077 || return $?
	WG_KEY_FILE=
	WG_KEY_DIR=
	attempts=0
	while [ "$attempts" -lt 32 ]; do
		candidate="/tmp/wireguard-privatekey.$$.$attempts"
		if mkdir "$candidate" 2>/dev/null; then
			WG_KEY_DIR="$candidate"
			break
		fi
		attempts=$((attempts + 1))
	done
	if [ -z "$WG_KEY_DIR" ]; then
		umask "$old_umask" || :
		return 1
	fi
	if chmod 700 "$WG_KEY_DIR"; then
		:
	else
		create_status=$?
		umask "$old_umask" || :
		return "$create_status"
	fi

	WG_KEY_FILE="$WG_KEY_DIR/privatekey"
	if (set -C; : > "$WG_KEY_FILE") 2>/dev/null; then
		:
	else
		create_status=$?
		umask "$old_umask" || :
		return "$create_status"
	fi
	if chmod 600 "$WG_KEY_FILE"; then
		:
	else
		create_status=$?
		umask "$old_umask" || :
		return "$create_status"
	fi
	umask "$old_umask" || return $?
	return 0
}

# The client advertises 0.0.0.0/0. Use a dedicated policy table so
# marked WireGuard UDP endpoint packets still follow the physical WAN route.
# Derive both rule preferences from the chosen fwmark for deterministic teardown.
wg_route_read_mark()
{
	wg_route_value=$(wg show "$WG_IFACE" fwmark 2>/dev/null) || return $?
	case "$wg_route_value" in
		off) WG_ROUTE_MARK=off; return 0 ;;
		0x[0-9a-fA-F]*) WG_ROUTE_MARK=$(printf '%d' "$wg_route_value") || return 1 ;;
		''|*[!0-9]*) return 1 ;;
		*) WG_ROUTE_MARK=$wg_route_value ;;
	esac
	case "$WG_ROUTE_MARK" in ''|*[!0-9]*) return 1 ;; esac
	[ "$WG_ROUTE_MARK" -ge "$WG_ROUTE_MARK_START" ] &&
		[ "$WG_ROUTE_MARK" -le "$WG_ROUTE_MARK_END" ]
}

wg_route_preferences()
{
	WG_ROUTE_PREF=$((WG_ROUTE_PREF_BASE + $1 - WG_ROUTE_MARK_START))
	WG_ROUTE_SUPPRESS_PREF=$((WG_ROUTE_PREF + 1))
}

# A missing interface is not proof that the full-tunnel policy was removed.
# Match only the exact fwmark/suppress rules this helper allocates; unrelated
# policy rules that happen to use the reserved priority range remain untouched.
wg_route_require_no_orphan_policy_rules()
{
	wg_route_rules=$(ip -4 rule show 2>/dev/null) || return $?
	wg_route_primary_max=$((WG_ROUTE_PREF_BASE + WG_ROUTE_MARK_END - WG_ROUTE_MARK_START))
	wg_route_suppress_min=$((WG_ROUTE_PREF_BASE + 1))
	wg_route_suppress_max=$((wg_route_primary_max + 1))
	while IFS= read -r wg_route_rule_line; do
		wg_route_rule_pref=${wg_route_rule_line%%:*}
		case "$wg_route_rule_pref" in
			''|*[!0-9]*) continue ;;
		esac
		if [ "$wg_route_rule_pref" -ge "$WG_ROUTE_PREF_BASE" ] &&
		   [ "$wg_route_rule_pref" -le "$wg_route_primary_max" ]; then
			wg_route_rule_mark=$((WG_ROUTE_MARK_START + wg_route_rule_pref - WG_ROUTE_PREF_BASE))
			wg_route_rule_hex=$(printf '0x%x' "$wg_route_rule_mark") || return 1
			wg_route_primary_pattern="^$wg_route_rule_pref:.*not .*fwmark $wg_route_rule_hex([[:space:]]|$)"
			if printf '%s\n' "$wg_route_rule_line" | grep -Eq "$wg_route_primary_pattern"; then
				log "WireGuard fwmark policy rule remains at priority $wg_route_rule_pref after wg0 disappeared"
				return 1
			else
				wg_route_match_status=$?
				[ "$wg_route_match_status" -eq 1 ] || return "$wg_route_match_status"
			fi
		fi
		if [ "$wg_route_rule_pref" -ge "$wg_route_suppress_min" ] &&
		   [ "$wg_route_rule_pref" -le "$wg_route_suppress_max" ]; then
			wg_route_suppress_pattern="^$wg_route_rule_pref:.*lookup main suppress_prefixlength 0([[:space:]]|$)"
			if printf '%s\n' "$wg_route_rule_line" | grep -Eq "$wg_route_suppress_pattern"; then
				log "WireGuard suppress policy rule remains at priority $wg_route_rule_pref after wg0 disappeared"
				return 1
			else
				wg_route_match_status=$?
				[ "$wg_route_match_status" -eq 1 ] || return "$wg_route_match_status"
			fi
		fi
	done <<EOF_WG_ROUTE_RULES
$wg_route_rules
EOF_WG_ROUTE_RULES
	return 0
}

# Detect WireGuard-owned packet-mark rules left behind after wg0 was deleted.
# iptables-save is shipped by this firmware's xtables-multi package.
wg_packet_mark_value_is_reserved()
{
	wg_packet_mark_rule_value=${1%%/*}
	case "$wg_packet_mark_rule_value" in
		0x*|0X*)
			wg_packet_mark_rule_value=$(printf '%d' "$wg_packet_mark_rule_value") || return 2
			;;
		''|*[!0-9]*) return 2 ;;
	esac
	[ "$wg_packet_mark_rule_value" -ge "$WG_ROUTE_MARK_START" ] &&
		[ "$wg_packet_mark_rule_value" -le "$WG_ROUTE_MARK_END" ]
}

wg_packet_mark_require_no_orphan_rules()
{
	wg_packet_mark_mangle_rules=$(iptables-save -t mangle 2>/dev/null) || return $?
	while IFS= read -r wg_packet_mark_rule_line; do
		case "$wg_packet_mark_rule_line" in
			"-A PREROUTING -p udp -m connmark --mark "*"-j CONNMARK --restore-mark"|\
			"-A POSTROUTING -m mark --mark "*"-p udp -j CONNMARK --save-mark")
				wg_packet_mark_value=${wg_packet_mark_rule_line#*--mark }
				wg_packet_mark_value=${wg_packet_mark_value%% *}
				if wg_packet_mark_value_is_reserved "$wg_packet_mark_value"; then
					log "WireGuard packet-mark rule remains after wg0 disappeared"
					return 1
				else
					wg_packet_mark_status=$?
					[ "$wg_packet_mark_status" -eq 1 ] || return 5
				fi
				;;
		esac
	done <<EOF_WG_MANGLE_RULES
$wg_packet_mark_mangle_rules
EOF_WG_MANGLE_RULES

	wg_packet_mark_raw_rules=$(iptables-save -t raw 2>/dev/null) || return $?
	while IFS= read -r wg_packet_mark_rule_line; do
		case "$wg_packet_mark_rule_line" in
			"-A PREROUTING ! -i $WG_IFACE -d "*"-m addrtype ! --src-type LOCAL -j DROP")
				log "WireGuard raw source-address guard remains after wg0 disappeared"
				return 1
				;;
		esac
	done <<EOF_WG_RAW_RULES
$wg_packet_mark_raw_rules
EOF_WG_RAW_RULES
	return 0
}

# When the interface reports fwmark=off, it is not safe to assume that
# previous policy or packet-mark state was removed. Refuse to layer a new
# configuration or delete the interface until both inventories are clean.
wg_route_require_no_orphan_state()
{
	if wg_route_require_no_orphan_policy_rules; then :; else
		return $?
	fi
	if wg_packet_mark_require_no_orphan_rules; then :; else
		return $?
	fi
	return 0
}

wg_route_table_available()
{
	wg_route_candidate=$1
	wg_route_preferences "$wg_route_candidate"
	wg_route_table=$(ip -4 route show table "$wg_route_candidate" 2>/dev/null) || return $?
	[ -z "$wg_route_table" ] || return 1
	wg_route_rules=$(ip -4 rule show 2>/dev/null) || return $?
	wg_route_pattern="(^$WG_ROUTE_PREF:|^$WG_ROUTE_SUPPRESS_PREF:|lookup $wg_route_candidate([[:space:]]|$))"
	if printf '%s\n' "$wg_route_rules" | grep -Eq "$wg_route_pattern"; then
		return 1
	else
		wg_route_match_status=$?
		[ "$wg_route_match_status" -eq 1 ] || return "$wg_route_match_status"
	fi
	return 0
}

wg_route_choose_mark()
{
	wg_route_candidate=$WG_ROUTE_MARK_START
	while [ "$wg_route_candidate" -le "$WG_ROUTE_MARK_END" ]; do
		if wg_route_table_available "$wg_route_candidate"; then
			WG_ROUTE_MARK=$wg_route_candidate
			return 0
		else
			wg_route_candidate_status=$?
			[ "$wg_route_candidate_status" -eq 1 ] ||
				return "$wg_route_candidate_status"
		fi
		wg_route_candidate=$((wg_route_candidate + 1))
	done
	log "no unused WireGuard route table and policy-rule pair is available"
	return 1
}

wg_route_is_installed()
{
	wg_route_preferences "$1"
	wg_route_hex=$(printf '0x%x' "$1") || return 1
	wg_route_table=$(ip -4 route show table "$1" 2>/dev/null) || return $?
	printf '%s\n' "$wg_route_table" | grep -Eq "^default .*dev $WG_IFACE([[:space:]]|$)" || return 1
	wg_route_rules=$(ip -4 rule show 2>/dev/null) || return $?
	wg_route_pattern="^$WG_ROUTE_PREF:.*not .*fwmark $wg_route_hex .*lookup $1([[:space:]]|$)"
	printf '%s\n' "$wg_route_rules" | grep -Eq "$wg_route_pattern" || return 1
	wg_route_pattern="^"$WG_ROUTE_SUPPRESS_PREF":.*lookup main suppress_prefixlength 0([[:space:]]|$)"
	printf '%s\n' "$wg_route_rules" | grep -Eq "$wg_route_pattern"
}

wg_route_restore_cleanup()
{
	wg_route_restore_mark_value=$1
	wg_route_restore_route=$2
	wg_route_restore_primary=$3
	wg_route_restore_suppress=$4
	wg_route_restore_status=0
	wg_route_preferences "$wg_route_restore_mark_value"

	# Recreate the route before making its policy rules active again.
	if [ "$wg_route_restore_route" -eq 1 ]; then
		if ip -4 route add default dev "$WG_IFACE" table "$wg_route_restore_mark_value"; then
			:
		else
			wg_route_restore_error=$?
			[ "$wg_route_restore_status" -ne 0 ] || wg_route_restore_status=$wg_route_restore_error
			log "failed to restore WireGuard policy route (status=$wg_route_restore_error)"
		fi
	fi
	if [ "$wg_route_restore_primary" -eq 1 ]; then
		if ip -4 rule add pref "$WG_ROUTE_PREF" not fwmark "$wg_route_restore_mark_value" table "$wg_route_restore_mark_value"; then
			:
		else
			wg_route_restore_error=$?
			[ "$wg_route_restore_status" -ne 0 ] || wg_route_restore_status=$wg_route_restore_error
			log "failed to restore WireGuard fwmark rule (status=$wg_route_restore_error)"
		fi
	fi
	if [ "$wg_route_restore_suppress" -eq 1 ]; then
		if ip -4 rule add pref "$WG_ROUTE_SUPPRESS_PREF" table main suppress_prefixlength 0; then
			:
		else
			wg_route_restore_error=$?
			[ "$wg_route_restore_status" -ne 0 ] || wg_route_restore_status=$wg_route_restore_error
			log "failed to restore WireGuard main-table suppress rule (status=$wg_route_restore_error)"
		fi
	fi
	if [ "$wg_route_restore_status" -ne 0 ]; then
		log "WireGuard policy-route rollback incomplete (status=$wg_route_restore_status)"
	fi
	return "$wg_route_restore_status"
}

wg_route_cleanup_mark()
{
	wg_route_cleanup_mark_value=$1
	wg_route_preferences "$wg_route_cleanup_mark_value"
	wg_route_hex=$(printf '0x%x' "$wg_route_cleanup_mark_value") || return 1
	wg_route_rules=$(ip -4 rule show 2>/dev/null) || return $?
	wg_route_table=$(ip -4 route show table "$wg_route_cleanup_mark_value" 2>/dev/null) || return $?

	# A priority may have been reused after startup. Never delete by priority
	# alone if any rule at that priority no longer matches our exact route.
	wg_route_primary_pattern="^$WG_ROUTE_PREF:.*not .*fwmark $wg_route_hex .*lookup $wg_route_cleanup_mark_value([[:space:]]|$)"
	wg_route_suppress_pattern="^$WG_ROUTE_SUPPRESS_PREF:.*lookup main suppress_prefixlength 0([[:space:]]|$)"
	if wg_route_primary_rules=$(printf '%s\n' "$wg_route_rules" | grep -E "^$WG_ROUTE_PREF:"); then
		:
	else
		wg_route_cleanup_status=$?
		[ "$wg_route_cleanup_status" -eq 1 ] || return "$wg_route_cleanup_status"
		wg_route_primary_rules=
	fi
	if wg_route_suppress_rules=$(printf '%s\n' "$wg_route_rules" | grep -E "^$WG_ROUTE_SUPPRESS_PREF:"); then
		:
	else
		wg_route_cleanup_status=$?
		[ "$wg_route_cleanup_status" -eq 1 ] || return "$wg_route_cleanup_status"
		wg_route_suppress_rules=
	fi
	if [ -n "$wg_route_primary_rules" ]; then
		if printf '%s\n' "$wg_route_primary_rules" | grep -Ev "$wg_route_primary_pattern" >/dev/null; then
			log "WireGuard fwmark rule priority $WG_ROUTE_PREF is owned by another route; refusing cleanup"
			return 1
		else
			wg_route_cleanup_status=$?
			[ "$wg_route_cleanup_status" -eq 1 ] || return "$wg_route_cleanup_status"
		fi
	fi
	if [ -n "$wg_route_suppress_rules" ]; then
		if printf '%s\n' "$wg_route_suppress_rules" | grep -Ev "$wg_route_suppress_pattern" >/dev/null; then
			log "WireGuard suppress rule priority $WG_ROUTE_SUPPRESS_PREF is owned by another route; refusing cleanup"
			return 1
		else
			wg_route_cleanup_status=$?
			[ "$wg_route_cleanup_status" -eq 1 ] || return "$wg_route_cleanup_status"
		fi
	fi

	wg_route_route_deleted=0
	wg_route_primary_deleted=0
	wg_route_suppress_deleted=0

	# Do not remove policy rules until the managed default route has been
	# deleted successfully. A route-delete failure must leave the old policy
	# fully intact so stop can be retried.
	if printf '%s\n' "$wg_route_table" | grep -Eq "^default .*dev $WG_IFACE([[:space:]]|$)"; then
		if ip -4 route del default dev "$WG_IFACE" table "$wg_route_cleanup_mark_value"; then
			wg_route_route_deleted=1
		else
			wg_route_cleanup_status=$?
			log "WireGuard route deletion failed (status=$wg_route_cleanup_status); retaining policy rules and fwmark"
			return "$wg_route_cleanup_status"
		fi
	else
		wg_route_cleanup_status=$?
		[ "$wg_route_cleanup_status" -eq 1 ] || return "$wg_route_cleanup_status"
	fi

	if [ -n "$wg_route_primary_rules" ]; then
		if ip -4 rule del pref "$WG_ROUTE_PREF"; then
			wg_route_primary_deleted=1
		else
			wg_route_cleanup_status=$?
			wg_route_restore_cleanup "$wg_route_cleanup_mark_value" "$wg_route_route_deleted" "$wg_route_primary_deleted" "$wg_route_suppress_deleted" || :
			log "WireGuard fwmark-rule deletion failed (status=$wg_route_cleanup_status); restored prior routing state when possible"
			return "$wg_route_cleanup_status"
		fi
	fi
	if [ -n "$wg_route_suppress_rules" ]; then
		if ip -4 rule del pref "$WG_ROUTE_SUPPRESS_PREF"; then
			wg_route_suppress_deleted=1
		else
			wg_route_cleanup_status=$?
			wg_route_restore_cleanup "$wg_route_cleanup_mark_value" "$wg_route_route_deleted" "$wg_route_primary_deleted" "$wg_route_suppress_deleted" || :
			log "WireGuard suppress-rule deletion failed (status=$wg_route_cleanup_status); restored prior routing state when possible"
			return "$wg_route_cleanup_status"
		fi
	fi

	if wg set "$WG_IFACE" fwmark off; then
		return 0
	else
		wg_route_cleanup_status=$?
		wg_route_restore_cleanup "$wg_route_cleanup_mark_value" "$wg_route_route_deleted" "$wg_route_primary_deleted" "$wg_route_suppress_deleted" || :
		log "WireGuard fwmark reset failed (status=$wg_route_cleanup_status); restored prior routing state when possible"
		return "$wg_route_cleanup_status"
	fi
}

# Full-tunnel UDP sockets carry a packet mark that must survive conntrack.
# Keep the mark on both directions and let IPv4 reverse-path filtering see it.
wg_packet_mark_read_address()
{
	wg_packet_mark_address_output=$(ip -o -4 address show dev "$WG_IFACE" 2>/dev/null) || return $?
	wg_packet_mark_address=
	wg_packet_mark_previous=
	for wg_packet_mark_field in $wg_packet_mark_address_output; do
		if [ "$wg_packet_mark_previous" = inet ]; then
			wg_packet_mark_address=${wg_packet_mark_field%%/*}
			break
		fi
		wg_packet_mark_previous=$wg_packet_mark_field
	done
	case "$wg_packet_mark_address" in
		''|*[!0-9.]*) return 1 ;;
	esac
	return 0
}

# Remove only the rules this invocation appended when setup later fails.
wg_packet_mark_remove_added()
{
	wg_packet_mark_remove_mark=$1
	wg_packet_mark_remove_address=$2
	wg_packet_mark_remove_raw=$3
	wg_packet_mark_remove_save=$4
	wg_packet_mark_remove_restore=$5
	wg_packet_mark_remove_status=0

	if [ "$wg_packet_mark_remove_restore" -eq 1 ]; then
		if iptables -t mangle -D PREROUTING -p udp -m connmark --mark "$wg_packet_mark_remove_mark" -j CONNMARK --restore-mark; then :; else
			wg_packet_mark_remove_error=$?
			[ "$wg_packet_mark_remove_status" -ne 0 ] || wg_packet_mark_remove_status=$wg_packet_mark_remove_error
			log "failed to roll back WireGuard connmark restore rule (status=$wg_packet_mark_remove_error)"
		fi
	fi
	if [ "$wg_packet_mark_remove_save" -eq 1 ]; then
		if iptables -t mangle -D POSTROUTING -m mark --mark "$wg_packet_mark_remove_mark" -p udp -j CONNMARK --save-mark; then :; else
			wg_packet_mark_remove_error=$?
			[ "$wg_packet_mark_remove_status" -ne 0 ] || wg_packet_mark_remove_status=$wg_packet_mark_remove_error
			log "failed to roll back WireGuard connmark save rule (status=$wg_packet_mark_remove_error)"
		fi
	fi
	if [ "$wg_packet_mark_remove_raw" -eq 1 ]; then
		if iptables -t raw -D PREROUTING ! -i "$WG_IFACE" -d "$wg_packet_mark_remove_address" -m addrtype ! --src-type LOCAL -j DROP; then :; else
			wg_packet_mark_remove_error=$?
			[ "$wg_packet_mark_remove_status" -ne 0 ] || wg_packet_mark_remove_status=$wg_packet_mark_remove_error
			log "failed to roll back WireGuard source-address guard (status=$wg_packet_mark_remove_error)"
		fi
	fi
	return "$wg_packet_mark_remove_status"
}

wg_packet_mark_up()
{
	wg_packet_mark_value=$1
	wg_packet_mark_raw_added=0
	wg_packet_mark_save_added=0
	wg_packet_mark_restore_added=0
	wg_packet_mark_read_address || return $?

	if iptables -t raw -C PREROUTING ! -i "$WG_IFACE" -d "$wg_packet_mark_address" -m addrtype ! --src-type LOCAL -j DROP; then
		:
	else
		wg_packet_mark_up_status=$?
		[ "$wg_packet_mark_up_status" -eq 1 ] || return "$wg_packet_mark_up_status"
		if iptables -t raw -A PREROUTING ! -i "$WG_IFACE" -d "$wg_packet_mark_address" -m addrtype ! --src-type LOCAL -j DROP; then
			wg_packet_mark_raw_added=1
		else
			wg_packet_mark_up_status=$?
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
	fi

	if iptables -t mangle -C POSTROUTING -m mark --mark "$wg_packet_mark_value" -p udp -j CONNMARK --save-mark; then
		:
	else
		wg_packet_mark_up_status=$?
		if [ "$wg_packet_mark_up_status" -ne 1 ]; then
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
		if iptables -t mangle -A POSTROUTING -m mark --mark "$wg_packet_mark_value" -p udp -j CONNMARK --save-mark; then
			wg_packet_mark_save_added=1
		else
			wg_packet_mark_up_status=$?
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
	fi

	# Restore only conntracks carrying this tunnel's reserved fwmark.
	if iptables -t mangle -C PREROUTING -p udp -m connmark --mark "$wg_packet_mark_value" -j CONNMARK --restore-mark; then
		:
	else
		wg_packet_mark_up_status=$?
		if [ "$wg_packet_mark_up_status" -ne 1 ]; then
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
		if iptables -t mangle -A PREROUTING -p udp -m connmark --mark "$wg_packet_mark_value" -j CONNMARK --restore-mark; then
			wg_packet_mark_restore_added=1
		else
			wg_packet_mark_up_status=$?
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
	fi

	if [ ! -r "$WG_SRC_VALID_MARK_PATH" ]; then
		log "IPv4 src_valid_mark sysctl is unavailable"
		wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
		return 1
	fi
	if IFS= read -r wg_packet_mark_sysctl_value < "$WG_SRC_VALID_MARK_PATH"; then
		:
	else
		wg_packet_mark_up_status=$?
		wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
		return "$wg_packet_mark_up_status"
	fi
	if [ "$wg_packet_mark_sysctl_value" != 1 ]; then
		if printf '1\n' > "$WG_SRC_VALID_MARK_PATH"; then
			:
		else
			wg_packet_mark_up_status=$?
			log "failed to enable IPv4 src_valid_mark (status=$wg_packet_mark_up_status)"
			wg_packet_mark_remove_added "$wg_packet_mark_value" "$wg_packet_mark_address" "$wg_packet_mark_raw_added" "$wg_packet_mark_save_added" "$wg_packet_mark_restore_added" || :
			return "$wg_packet_mark_up_status"
		fi
	fi
	return 0
}

# Teardown is transactional: a failed deletion restores previously removed
# rules and leaves policy routing active so stop can be retried safely.
wg_packet_mark_down()
{
	wg_packet_mark_value=$1
	wg_packet_mark_read_address || return $?
	wg_packet_mark_restore_present=0
	wg_packet_mark_save_present=0
	wg_packet_mark_raw_present=0

	# Teardown is scoped so a pre-existing generic restore rule remains untouched.
	if iptables -t mangle -C PREROUTING -p udp -m connmark --mark "$wg_packet_mark_value" -j CONNMARK --restore-mark; then
		wg_packet_mark_restore_present=1
	else
		wg_packet_mark_down_status=$?
		[ "$wg_packet_mark_down_status" -eq 1 ] || return "$wg_packet_mark_down_status"
	fi
	if iptables -t mangle -C POSTROUTING -m mark --mark "$wg_packet_mark_value" -p udp -j CONNMARK --save-mark; then
		wg_packet_mark_save_present=1
	else
		wg_packet_mark_down_status=$?
		[ "$wg_packet_mark_down_status" -eq 1 ] || return "$wg_packet_mark_down_status"
	fi
	if iptables -t raw -C PREROUTING ! -i "$WG_IFACE" -d "$wg_packet_mark_address" -m addrtype ! --src-type LOCAL -j DROP; then
		wg_packet_mark_raw_present=1
	else
		wg_packet_mark_down_status=$?
		[ "$wg_packet_mark_down_status" -eq 1 ] || return "$wg_packet_mark_down_status"
	fi

	if [ "$wg_packet_mark_restore_present" -eq 1 ]; then
		if iptables -t mangle -D PREROUTING -p udp -m connmark --mark "$wg_packet_mark_value" -j CONNMARK --restore-mark; then :; else
			return $?
		fi
	fi
	if [ "$wg_packet_mark_save_present" -eq 1 ]; then
		if iptables -t mangle -D POSTROUTING -m mark --mark "$wg_packet_mark_value" -p udp -j CONNMARK --save-mark; then :; else
			wg_packet_mark_down_status=$?
			wg_packet_mark_up "$wg_packet_mark_value" || log "failed to restore WireGuard packet-mark rules after teardown failure"
			return "$wg_packet_mark_down_status"
		fi
	fi
	if [ "$wg_packet_mark_raw_present" -eq 1 ]; then
		if iptables -t raw -D PREROUTING ! -i "$WG_IFACE" -d "$wg_packet_mark_address" -m addrtype ! --src-type LOCAL -j DROP; then :; else
			wg_packet_mark_down_status=$?
			wg_packet_mark_up "$wg_packet_mark_value" || log "failed to restore WireGuard packet-mark rules after teardown failure"
			return "$wg_packet_mark_down_status"
		fi
	fi
	return 0
}

wg_route_up()
{
	require_commands grep || return $?
	wg_route_allowed_ips=$(wg show "$WG_IFACE" allowed-ips 2>/dev/null) || return $?
	case "$wg_route_allowed_ips" in
		*"0.0.0.0/0"*) ;;
		*) log "full-tunnel IPv4 AllowedIPs is missing"; return 1 ;;
	esac
	if wg_route_read_mark; then :; else
		log "cannot inspect WireGuard routing fwmark"
		return 1
	fi
	if [ "$WG_ROUTE_MARK" != off ]; then
		if wg_route_is_installed "$WG_ROUTE_MARK"; then
			wg_packet_mark_up "$WG_ROUTE_MARK" || return $?
			return 0
		fi
		log "existing WireGuard fwmark has incomplete policy routing; refusing to overwrite it"
		return 1
	fi

	wg_route_choose_mark || return $?
	WG_ROUTE_STATE_OWNED=1
	if wg set "$WG_IFACE" fwmark "$WG_ROUTE_MARK"; then :; else
		wg_route_start_status=$?
		wg_route_cleanup_mark "$WG_ROUTE_MARK" || :
		return "$wg_route_start_status"
	fi
	if ip -4 route add default dev "$WG_IFACE" table "$WG_ROUTE_MARK"; then :; else
		wg_route_start_status=$?
		wg_route_cleanup_mark "$WG_ROUTE_MARK" || :
		return "$wg_route_start_status"
	fi
	wg_route_preferences "$WG_ROUTE_MARK"
	if ip -4 rule add pref "$WG_ROUTE_PREF" not fwmark "$WG_ROUTE_MARK" table "$WG_ROUTE_MARK"; then :; else
		wg_route_start_status=$?
		wg_route_cleanup_mark "$WG_ROUTE_MARK" || :
		return "$wg_route_start_status"
	fi
	if ip -4 rule add pref "$WG_ROUTE_SUPPRESS_PREF" table main suppress_prefixlength 0; then :; else
		wg_route_start_status=$?
		wg_route_cleanup_mark "$WG_ROUTE_MARK" || :
		return "$wg_route_start_status"
	fi
	if wg_packet_mark_up "$WG_ROUTE_MARK"; then :; else
		wg_route_start_status=$?
		return "$wg_route_start_status"
	fi
	WG_ROUTE_STATE_OWNED=0
	return 0
}

wg_route_down()
{
	if wg_route_read_mark; then :; else
		log "cannot inspect WireGuard routing fwmark during stop"
		return 1
	fi
	if [ "$WG_ROUTE_MARK" = off ]; then
		if wg_route_require_no_orphan_state; then
			return 0
		else
			wg_route_stop_status=$?
			log "refusing to stop WireGuard while orphaned policy state remains with fwmark off (status=$wg_route_stop_status)"
			return "$wg_route_stop_status"
		fi
	fi

	if wg_packet_mark_down "$WG_ROUTE_MARK"; then :; else
		wg_route_stop_status=$?
		log "refusing to remove WireGuard routes while packet-mark cleanup is incomplete (status=$wg_route_stop_status)"
		return "$wg_route_stop_status"
	fi
	if wg_route_cleanup_mark "$WG_ROUTE_MARK"; then
		WG_ROUTE_STATE_OWNED=0
		return 0
	else
		wg_route_stop_status=$?
		if wg_packet_mark_up "$WG_ROUTE_MARK"; then :; else
			log "failed to restore WireGuard packet-mark rules after route teardown failure"
		fi
		return "$wg_route_stop_status"
	fi
}

rollback_start()
{
	if [ "$WG_ROUTE_STATE_OWNED" -eq 1 ]; then
		if wg_route_down; then
			WG_ROUTE_STATE_OWNED=0
		else
			rollback_status=$?
			log "failed to roll back WireGuard policy routing (status=$rollback_status); keeping the interface"
			return "$rollback_status"
		fi
	fi

	if [ "$WG_FIREWALL_ADDED" -eq 1 ]; then
		if iptables -t nat -D POSTROUTING -o wg0 -j MASQUERADE; then
			WG_FIREWALL_ADDED=0
		else
			rollback_status=$?
			log "failed to roll back WireGuard masquerade rule (status=$rollback_status)"
		fi
	fi

	if [ "$WG_INTERFACE_CREATED" -eq 1 ]; then
		if ip link del dev "$WG_IFACE"; then
			WG_INTERFACE_CREATED=0
		else
			rollback_status=$?
			log "failed to remove newly-created WireGuard interface (status=$rollback_status)"
		fi
	fi
}

fail_start()
{
	failure_status=$1
	failure_reason=$2
	log "WireGuard startup failed: $failure_reason (status=$failure_status)"
	rollback_start
	cleanup_private_key || :
	return "$failure_status"
}

start_wg()
{
	if [ "$WG_START_SETTINGS_READY" -ne 1 ]; then
		log "WireGuard startup refused without a complete configuration preflight"
		return 22
	fi
	start_status=0
	interface_status=0
	firewall_status=0
	WG_INTERFACE_CREATED=0
	WG_FIREWALL_ADDED=0
	WG_ROUTE_STATE_OWNED=0

	# Use exclusive private-directory creation; this firmware omits mktemp.
	if create_private_key_file; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot create private-key staging file"
		return $?
	fi
	if printf '%s\n' "$privatekey" > "$WG_KEY_FILE"; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot write private-key staging file"
		return $?
	fi

	if ip link show dev "$WG_IFACE" >/dev/null 2>&1; then
		WG_INTERFACE_CREATED=0
		# An existing interface may have lost its fwmark while stale policy
		# rules survived. Check before changing its address, key or peer.
		if wg_route_read_mark; then :; else
			start_status=$?
			fail_start "$start_status" "cannot inspect existing interface fwmark"
			return $?
		fi
		if [ "$WG_ROUTE_MARK" = off ]; then
			if wg_route_require_no_orphan_state; then :; else
				start_status=$?
				fail_start "$start_status" "orphaned policy state prevents updating an unmarked interface"
				return $?
			fi
		fi
	else
		interface_status=$?
		if [ "$interface_status" -ne 1 ]; then
			fail_start "$interface_status" "cannot inspect interface state"
			return $?
		fi
		# A direct "start" must enforce the same orphan-state gate as restart:
		# externally deleted wg0 can leave policy or packet-mark rules behind.
		if wg_route_require_no_orphan_policy_rules; then
			:
		else
			start_status=$?
			fail_start "$start_status" "orphaned policy-routing state prevents startup"
			return $?
		fi
		if wg_packet_mark_require_no_orphan_rules; then
			:
		else
			start_status=$?
			fail_start "$start_status" "orphaned packet-mark state prevents startup"
			return $?
		fi
		if ip link add dev "$WG_IFACE" type wireguard; then
			WG_INTERFACE_CREATED=1
		else
			start_status=$?
			fail_start "$start_status" "cannot create interface"
			return $?
		fi
	fi

	if ip link set dev "$WG_IFACE" mtu 1420; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot set interface MTU"
		return $?
	fi
	if ip address replace "$localip" dev "$WG_IFACE"; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot configure interface address"
		return $?
	fi
	if wg set "$WG_IFACE" private-key "$WG_KEY_FILE"; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot configure private key"
		return $?
	fi
	if wg set "$WG_IFACE" peer "$peerkey" persistent-keepalive 25 allowed-ips 0.0.0.0/0 endpoint "$peerip"; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot configure peer"
		return $?
	fi
	if cleanup_private_key; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot remove private-key staging file"
		return $?
	fi

	if iptables $WG_FIREWALL_CHECK >/dev/null 2>&1; then
		:
	else
		firewall_status=$?
		if [ "$firewall_status" -ne 1 ]; then
			fail_start "$firewall_status" "cannot inspect masquerade rule"
			return $?
		fi
		if iptables $WG_FIREWALL_RULE; then
			WG_FIREWALL_ADDED=1
		else
			start_status=$?
			fail_start "$start_status" "cannot install masquerade rule"
			return $?
		fi
	fi

	if ip link set dev "$WG_IFACE" up; then
		:
	else
		start_status=$?
		fail_start "$start_status" "cannot bring interface up"
		return $?
	fi
	if wg_route_up; then
		log "WireGuard interface and full-tunnel routes are running"
		return 0
	else
		start_status=$?
		fail_start "$start_status" "cannot install full-tunnel policy routes"
		return $?
	fi
}

wg_start_prepared()
{
	local prepared_start_status

	if start_wg; then
		prepared_start_status=0
	else
		prepared_start_status=$?
	fi
	wg_clear_start_settings
	return "$prepared_start_status"
}

remove_firewall_rules()
{
	removed_count=0
	while :; do
		if iptables $WG_FIREWALL_CHECK >/dev/null 2>&1; then
			:
		else
			firewall_check_status=$?
			if [ "$firewall_check_status" -eq 1 ]; then
				return 0
			fi
			return "$firewall_check_status"
		fi

		# Older releases appended the same MASQUERADE rule on every start.
		# Remove all exact matches, but bound the loop against unexpected
		# firewall behaviour or concurrent rule insertion.
		if [ "$removed_count" -ge 64 ]; then
			log "WireGuard masquerade cleanup exceeded its 64-rule safety bound"
			return 1
		fi
		if iptables $WG_FIREWALL_DELETE; then
			removed_count=$((removed_count + 1))
		else
			return $?
		fi
	done
}

status_wg()
{
	local interface_status

	if require_commands ip; then
		:
	else
		log "cannot inspect WireGuard interface: ip command is unavailable"
		return 4
	fi

	if ip link show dev "$WG_IFACE" >/dev/null 2>&1; then
		return 0
	else
		interface_status=$?
	fi

	if [ "$interface_status" -eq 1 ]; then
		return 3
	fi
	log "cannot inspect WireGuard interface (status=$interface_status)"
	return 4
}

stop_wg()
{
	stop_status=0
	interface_status=0
	firewall_status=0
	require_commands ip wg iptables grep || return $?

	if ip link show dev "$WG_IFACE" >/dev/null 2>&1; then
		if wg_route_down; then :; else
			stop_status=$?
			log "refusing to remove WireGuard interface while policy-route cleanup is incomplete (status=$stop_status)"
			return "$stop_status"
		fi
	else
		interface_status=$?
		[ "$interface_status" -eq 1 ] || return "$interface_status"
		if wg_route_require_no_orphan_policy_rules; then
			:
		else
			interface_status=$?
			[ "$stop_status" -ne 0 ] || stop_status=$interface_status
			log "WireGuard interface is absent but policy-routing state is not clean (status=$interface_status)"
		fi
		if wg_packet_mark_require_no_orphan_rules; then
			:
		else
			packet_mark_status=$?
			[ "$stop_status" -ne 0 ] || stop_status=$packet_mark_status
			log "WireGuard interface is absent but packet-mark state is not clean (status=$packet_mark_status)"
		fi
	fi

	if remove_firewall_rules; then
		:
	else
		firewall_status=$?
		[ "$stop_status" -ne 0 ] || stop_status=$firewall_status
		log "WireGuard masquerade cleanup incomplete (status=$firewall_status)"
	fi

	if ip link show dev "$WG_IFACE" >/dev/null 2>&1; then
		if ip link del dev "$WG_IFACE"; then
			:
		else
			interface_status=$?
			[ "$stop_status" -ne 0 ] || stop_status=$interface_status
			log "failed to delete WireGuard interface (status=$interface_status)"
		fi
	else
		interface_status=$?
		if [ "$interface_status" -ne 1 ]; then
			[ "$stop_status" -ne 0 ] || stop_status=$interface_status
			log "cannot inspect WireGuard interface (status=$interface_status)"
		fi
	fi

	if [ "$stop_status" -eq 0 ]; then
		log "WireGuard interface stopped"
	else
		log "WireGuard stop incomplete (status=$stop_status)"
	fi
	return "$stop_status"
}

case "${1:-}" in
	start|stop|restart)
		wg_lifecycle_lock_run "$1"
		;;
	status)
		# Read-only status must remain available without lifecycle serialization.
		status_wg
		;;
	*)
		echo "Usage: $0 { start | stop | restart | status }" >&2
		exit 2
		;;
esac
