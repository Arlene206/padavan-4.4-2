#!/bin/sh
# Stable flock-backed serialization for every mutating Shadowsocks action.
# Keep the lock inode permanently: unlinking an active flock file splits locks.

ss_lifecycle_lock_path()
{
	printf '%s\n' '/tmp/.shadowsocks.lifecycle.lock'
}

ss_lifecycle_lock_prepare()
{
	[ "$#" -eq 1 ] || return 1
	ss_lock_file="$1"
	[ -n "$ss_lock_file" ] || return 1
	ss_lock_dir=$(dirname "$ss_lock_file") || return 1
	[ -n "$ss_lock_dir" ] || ss_lock_dir=/
	if [ -L "$ss_lock_dir" ] || [ ! -d "$ss_lock_dir" ]; then return 1; fi
	ss_lock_uid=$(id -u) || return 1
	ss_lock_dir_info=$(stat -c '%u %a' "$ss_lock_dir") || return 1
	set -- $ss_lock_dir_info
	[ "$#" -eq 2 ] && [ "$1" = "$ss_lock_uid" ] || return 1
	ss_lock_dir_mode=$((0$2))
	if [ $((ss_lock_dir_mode & 0022)) -ne 0 ] && [ $((ss_lock_dir_mode & 01000)) -eq 0 ]; then return 1; fi
	if [ -L "$ss_lock_file" ]; then return 1; fi
	if [ ! -e "$ss_lock_file" ]; then
		(umask 077; set -C; : > "$ss_lock_file") 2>/dev/null || :
	fi
	if [ -L "$ss_lock_file" ] || [ ! -f "$ss_lock_file" ]; then return 1; fi
	ss_lock_file_info=$(stat -c '%u %a %h' "$ss_lock_file") || return 1
	set -- $ss_lock_file_info
	[ "$#" -eq 3 ] && [ "$1" = "$ss_lock_uid" ] && [ "$2" = 600 ] && [ "$3" = 1 ] || return 1
	return 0
}

ss_lifecycle_lock_execute()
{
	[ "$#" -ge 3 ] || return 1
	ss_lock_file="$1"
	ss_lock_wait_seconds="$2"
	shift 2
	case "$ss_lock_wait_seconds" in ''|*[!0-9]*) return 1 ;; esac
	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then return 1; fi
	ss_lock_old_umask=$(umask) || return 1
	umask 077
	if ! exec 9>>"$ss_lock_file"; then
		umask "$ss_lock_old_umask"
		return 1
	fi
	umask "$ss_lock_old_umask"
	ss_lock_attempt=0
	while :; do
		if flock -n 9; then break; else ss_lock_flock_status=$?; fi
		case "$ss_lock_flock_status" in
			1) ;; # Another lifecycle operation owns the stable lock inode.
			127) exec 9>&-; return 127 ;;
			*) exec 9>&-; return "$ss_lock_flock_status" ;;
		esac
		if [ "$ss_lock_attempt" -ge "$ss_lock_wait_seconds" ]; then exec 9>&-; return 1; fi
		ss_lock_attempt=$((ss_lock_attempt + 1))
		if sleep 1; then :; else
			ss_lock_sleep_status=$?
			exec 9>&-
			return "$ss_lock_sleep_status"
		fi
	done
	if "$@"; then ss_lock_action_status=0; else ss_lock_action_status=$?; fi
	exec 9>&-
	return "$ss_lock_action_status"
}
