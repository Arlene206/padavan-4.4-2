#!/bin/sh
# Allocate a private sibling stage using exclusive mkdir and a bounded PID namespace.
ss_create_private_stage_dir() {
	[ "$#" -eq 2 ] || return 2
	SS_PRIVATE_STAGE_DIR=""
	local ss_stage_parent="$1"
	local ss_stage_prefix="$2"
	local ss_stage_saved_umask=""
	local ss_stage_pid=""
	local ss_stage_rest=""
	local ss_stage_attempt=0
	local ss_stage_candidate=""
	local ss_stage_status=0

	case "$ss_stage_prefix" in
		''|*[!A-Za-z0-9_-]*) return 1 ;;
	esac
	[ -d "$ss_stage_parent" ] && [ ! -L "$ss_stage_parent" ] || return 1
	if ss_stage_saved_umask=$(umask); then :; else return $?; fi
	if umask 077; then :; else return $?; fi
	if IFS=' ' read -r ss_stage_pid ss_stage_rest < /proc/self/stat; then
		:
	else
		ss_stage_status=$?
		umask "$ss_stage_saved_umask" || return $?
		return "$ss_stage_status"
	fi
	case "$ss_stage_pid" in
		''|*[!0-9]*)
			umask "$ss_stage_saved_umask" || return $?
			return 1
			;;
	esac

	while [ "$ss_stage_attempt" -lt 32 ]; do
		ss_stage_candidate="$ss_stage_parent/.${ss_stage_prefix}.${ss_stage_pid}.${ss_stage_attempt}"
		if mkdir "$ss_stage_candidate" 2>/dev/null; then
			if [ ! -d "$ss_stage_candidate" ] || [ -L "$ss_stage_candidate" ]; then
				rmdir "$ss_stage_candidate" 2>/dev/null || :
				umask "$ss_stage_saved_umask" || return $?
				return 1
			fi
			if umask "$ss_stage_saved_umask"; then
				SS_PRIVATE_STAGE_DIR="$ss_stage_candidate"
				return 0
			else
				ss_stage_status=$?
				rmdir "$ss_stage_candidate" 2>/dev/null || :
				return "$ss_stage_status"
			fi
		else
			ss_stage_status=$?
			if [ ! -e "$ss_stage_candidate" ] && [ ! -L "$ss_stage_candidate" ]; then
				umask "$ss_stage_saved_umask" || return $?
				return "$ss_stage_status"
			fi
		fi
		ss_stage_attempt=$((ss_stage_attempt + 1))
	done
	umask "$ss_stage_saved_umask" || return $?
	return 1
}

# Remove only explicitly named children; unexpected directories are never recursed.
ss_cleanup_private_stage_dir() {
	[ "$#" -ge 1 ] || return 2
	local ss_cleanup_stage_dir="$1"
	shift
	local ss_cleanup_name=""
	local ss_cleanup_path=""
	local ss_cleanup_status=0

	[ -d "$ss_cleanup_stage_dir" ] && [ ! -L "$ss_cleanup_stage_dir" ] || return 1
	for ss_cleanup_name; do
		case "$ss_cleanup_name" in
			''|.|..|*/*) return 1 ;;
		esac
		ss_cleanup_path="$ss_cleanup_stage_dir/$ss_cleanup_name"
		if [ -e "$ss_cleanup_path" ] || [ -L "$ss_cleanup_path" ]; then
			if [ -f "$ss_cleanup_path" ] || [ -L "$ss_cleanup_path" ]; then
				rm -f "$ss_cleanup_path" || {
					ss_cleanup_status=$?
					return "$ss_cleanup_status"
				}
			else
				return 1
			fi
		fi
	done
	rmdir "$ss_cleanup_stage_dir"
}

# Remove only an explicitly owned DNSMasq directive. Near-matches remain.
ss_dnsmasq_remove_exact_directive() {
	[ "$#" -eq 2 ] || return 2
	local ss_dnsmasq_config_file="$1"
	local ss_dnsmasq_expected="$2"
	local ss_dnsmasq_config_dir=""
	local ss_dnsmasq_stage_dir=""
	local ss_dnsmasq_tmp_file=""
	local ss_dnsmasq_match=""
	local ss_dnsmasq_status=0

	[ -n "$ss_dnsmasq_config_file" ] && [ -n "$ss_dnsmasq_expected" ] || return 2
	[ -f "$ss_dnsmasq_config_file" ] || return 0
	[ ! -L "$ss_dnsmasq_config_file" ] || return 1
	[ -r "$ss_dnsmasq_config_file" ] && [ -w "$ss_dnsmasq_config_file" ] || return 1

	if ss_dnsmasq_match=$(awk -v expected="$ss_dnsmasq_expected" '
		{ line = $0; sub(/^[[:space:]]*/, "", line); sub(/[[:space:]]*$/, "", line); if (line == expected) found = 1 }
		END { print found ? 1 : 0 }
	' "$ss_dnsmasq_config_file"); then
		:
	else
		ss_dnsmasq_status=$?
		return "$ss_dnsmasq_status"
	fi
	[ "$ss_dnsmasq_match" = "1" ] || return 0

	ss_dnsmasq_config_dir="${ss_dnsmasq_config_file%/*}"
	if [ "$ss_dnsmasq_config_dir" = "$ss_dnsmasq_config_file" ]; then
		ss_dnsmasq_config_dir=.
	elif [ -z "$ss_dnsmasq_config_dir" ]; then
		ss_dnsmasq_config_dir=/
	fi
	ss_create_private_stage_dir "$ss_dnsmasq_config_dir" shadowsocks-dnsmasq-edit || return 1
	ss_dnsmasq_stage_dir="$SS_PRIVATE_STAGE_DIR"
	ss_dnsmasq_tmp_file="$ss_dnsmasq_stage_dir/config.rewrite"
	if cp -p "$ss_dnsmasq_config_file" "$ss_dnsmasq_tmp_file"; then :; else
		ss_dnsmasq_status=$?
		ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite || :
		return "$ss_dnsmasq_status"
	fi
	if awk -v expected="$ss_dnsmasq_expected" '
		{ line = $0; sub(/^[[:space:]]*/, "", line); sub(/[[:space:]]*$/, "", line); if (line != expected) print $0 }
	' "$ss_dnsmasq_config_file" > "$ss_dnsmasq_tmp_file"; then :; else
		ss_dnsmasq_status=$?
		ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite || :
		return "$ss_dnsmasq_status"
	fi

	if cmp -s "$ss_dnsmasq_config_file" "$ss_dnsmasq_tmp_file"; then
		ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite
		return $?
	else
		ss_dnsmasq_status=$?
		if [ "$ss_dnsmasq_status" -ne 1 ]; then
			ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite || :
			return "$ss_dnsmasq_status"
		fi
	fi
	if mv -f "$ss_dnsmasq_tmp_file" "$ss_dnsmasq_config_file"; then
		ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite
		return $?
	else
		ss_dnsmasq_status=$?
		ss_cleanup_private_stage_dir "$ss_dnsmasq_stage_dir" config.rewrite || :
		return "$ss_dnsmasq_status"
	fi
}