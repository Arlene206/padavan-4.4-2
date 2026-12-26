#!/bin/sh
# Securely create /tmp/dnsmasq.dom before privileged DNSMasq/shadowsocks writers.
# /tmp is sticky and world-writable; its child must be owner-controlled.
dnsmasq_dom_mode_parts()
{
	dnsmasq_dom_mode=$1
	case "$dnsmasq_dom_mode" in ''|*[!0-7]*) return 1 ;; esac
	case "${#dnsmasq_dom_mode}" in
		3) dnsmasq_dom_special=0; dnsmasq_dom_permissions=$dnsmasq_dom_mode ;;
		4) dnsmasq_dom_special=${dnsmasq_dom_mode%???}; dnsmasq_dom_permissions=${dnsmasq_dom_mode#?} ;;
		*) return 1 ;;
	esac
	case "$dnsmasq_dom_special" in
		0) dnsmasq_dom_sticky=0 ;;
		1) dnsmasq_dom_sticky=1 ;;
		*) return 1 ;;
	esac
	dnsmasq_dom_group=${dnsmasq_dom_permissions%?}
	dnsmasq_dom_group=${dnsmasq_dom_group#?}
	dnsmasq_dom_world=${dnsmasq_dom_permissions#??}
	case "$dnsmasq_dom_group" in 2|3|6|7) dnsmasq_dom_group_write=1 ;; *) dnsmasq_dom_group_write=0 ;; esac
	case "$dnsmasq_dom_world" in 2|3|6|7) dnsmasq_dom_world_write=1 ;; *) dnsmasq_dom_world_write=0 ;; esac
	return 0
}

dnsmasq_dom_prepare()
{
	dnsmasq_dom_stage=0
	case "$#" in
		0) dnsmasq_dom_parent=/tmp ;;
		1)
			if [ "$1" = "--stage" ]; then
				dnsmasq_dom_parent=/tmp
				dnsmasq_dom_stage=1
			else
				dnsmasq_dom_parent=$1
			fi
			;;
		2)
			[ "$1" = "--stage" ] || return 2
			dnsmasq_dom_parent=$2
			dnsmasq_dom_stage=1
			;;
		*) return 2 ;;
	esac
	case "$dnsmasq_dom_parent" in /*) ;; *) return 1 ;; esac
	[ -n "$dnsmasq_dom_parent" ] || return 1
	[ ! -L "$dnsmasq_dom_parent" ] && [ -d "$dnsmasq_dom_parent" ] || return 1

	# Refuse symlink aliases in any path component; production passes literal /tmp.
	dnsmasq_dom_parent_real=$(CDPATH= cd -P "$dnsmasq_dom_parent" 2>/dev/null && pwd -P) || return 1
	[ "$dnsmasq_dom_parent_real" = "$dnsmasq_dom_parent" ] || return 1
	[ "$dnsmasq_dom_parent_real" != / ] || return 1
	dnsmasq_dom_uid=$(id -u 2>/dev/null) || return 1
	case "$dnsmasq_dom_uid" in ''|*[!0-9]*) return 1 ;; esac
	dnsmasq_dom_parent_owner=$(stat -c %u "$dnsmasq_dom_parent_real" 2>/dev/null) || return 1
	[ "$dnsmasq_dom_parent_owner" = "$dnsmasq_dom_uid" ] || return 1
	dnsmasq_dom_parent_mode=$(stat -c %a "$dnsmasq_dom_parent_real" 2>/dev/null) || return 1
	dnsmasq_dom_mode_parts "$dnsmasq_dom_parent_mode" || return 1
	# A shared parent is trusted only when the sticky bit protects its entries.
	if [ "$dnsmasq_dom_sticky" -ne 1 ]; then
		if [ "$dnsmasq_dom_group_write" -eq 1 ] || [ "$dnsmasq_dom_world_write" -eq 1 ]; then return 1; fi
	fi

	dnsmasq_dom_directory="$dnsmasq_dom_parent_real/dnsmasq.dom"
	# Test -L first so dangling symlinks are rejected too.
	if [ -L "$dnsmasq_dom_directory" ]; then
		return 1
	elif [ -e "$dnsmasq_dom_directory" ]; then
		[ -d "$dnsmasq_dom_directory" ] || return 1
	else
		# mkdir is atomic. Clear umask only for this operation so mode is exact.
		dnsmasq_dom_old_umask=$(umask) || return 1
		umask 000 || return 1
		if mkdir -m 755 "$dnsmasq_dom_directory" 2>/dev/null; then
			dnsmasq_dom_mkdir_status=0
		else
			dnsmasq_dom_mkdir_status=$?
		fi
		umask "$dnsmasq_dom_old_umask" || return 1
		if [ "$dnsmasq_dom_mkdir_status" -ne 0 ]; then
			# Another creator may have won; validate its object below.
			[ ! -L "$dnsmasq_dom_directory" ] && [ -d "$dnsmasq_dom_directory" ] || return 1
		fi
	fi

	[ ! -L "$dnsmasq_dom_directory" ] && [ -d "$dnsmasq_dom_directory" ] || return 1
	dnsmasq_dom_directory_owner=$(stat -c %u "$dnsmasq_dom_directory" 2>/dev/null) || return 1
	[ "$dnsmasq_dom_directory_owner" = "$dnsmasq_dom_uid" ] || return 1
	dnsmasq_dom_directory_mode=$(stat -c %a "$dnsmasq_dom_directory" 2>/dev/null) || return 1
	dnsmasq_dom_mode_parts "$dnsmasq_dom_directory_mode" || return 1
	# Never repair a writable existing directory: it could hold attacker entries.
	[ "$dnsmasq_dom_sticky" -eq 0 ] || return 1
	[ "$dnsmasq_dom_group_write" -eq 0 ] && [ "$dnsmasq_dom_world_write" -eq 0 ] || return 1
	if [ "$dnsmasq_dom_directory_mode" != 755 ]; then
		chmod 755 "$dnsmasq_dom_directory" || return 1
	fi
	[ ! -L "$dnsmasq_dom_directory" ] && [ -d "$dnsmasq_dom_directory" ] || return 1
	[ "$(stat -c %u "$dnsmasq_dom_directory" 2>/dev/null)" = "$dnsmasq_dom_uid" ] || return 1
	[ "$(stat -c %a "$dnsmasq_dom_directory" 2>/dev/null)" = 755 ] || return 1
	if [ "$dnsmasq_dom_stage" -eq 1 ]; then
		# Allocate a private sibling directory atomically, without relying on mktemp.
		umask 077 || return 1
		dnsmasq_dom_attempt=0
		while [ "$dnsmasq_dom_attempt" -lt 16 ]; do
			dnsmasq_dom_stage_dir="$dnsmasq_dom_directory/.gfwlist-stage.$$.${dnsmasq_dom_attempt}"
			if mkdir -m 700 "$dnsmasq_dom_stage_dir" 2>/dev/null; then
				[ ! -L "$dnsmasq_dom_stage_dir" ] && [ -d "$dnsmasq_dom_stage_dir" ] || {
					rmdir "$dnsmasq_dom_stage_dir" 2>/dev/null
					return 1
				}
				[ "$(stat -c %u "$dnsmasq_dom_stage_dir" 2>/dev/null)" = "$dnsmasq_dom_uid" ] || {
					rmdir "$dnsmasq_dom_stage_dir" 2>/dev/null
					return 1
				}
				[ "$(stat -c %a "$dnsmasq_dom_stage_dir" 2>/dev/null)" = 700 ] || {
					rmdir "$dnsmasq_dom_stage_dir" 2>/dev/null
					return 1
				}
				if ! printf '%s\n' "$dnsmasq_dom_stage_dir/gfwlist_list.conf"; then
					# Do not report success or leak an unusable private stage.
					rmdir "$dnsmasq_dom_stage_dir" 2>/dev/null
					return 1
				fi
				return 0
			fi
			dnsmasq_dom_attempt=$((dnsmasq_dom_attempt + 1))
		done
		return 1
	fi
	return 0
}
dnsmasq_dom_prepare "$@"
