#!/bin/sh

#######################################################################
# (1) run process from superuser root (less security)
# (0) run process from unprivileged user "nobody" (more security)
SVC_ROOT=0

# process priority (0-normal, 19-lowest)
SVC_PRIORITY=3
#######################################################################

SVC_NAME="Aria2"
SVC_PATH="/usr/bin/aria2c"
DIR_LINK="/mnt/aria"
aria_start_settings_ready=0


# aria2c is explicitly daemonized with -D; start-stop-daemon returning only
# confirms that the short-lived launcher exited. Require the child PID.
# Match Aria2 only when its procfs executable and start time agree.
# Linux comm is checked separately from the executable inode.
aria_proc_stat()
{
	aria_stat_pid="$1"
	aria_stat_root="${ARIA_PROC_ROOT:-/proc}"
	aria_stat_dir="$aria_stat_root/$aria_stat_pid"
	[ -d "$aria_stat_dir" ] || return 1
	if IFS= read -r aria_stat_line < "$aria_stat_dir/stat"; then
		:
	else
		[ -d "$aria_stat_dir" ] && return 2
		return 1
	fi
	case "$aria_stat_line" in
		"$aria_stat_pid ("*) ;;
		*) return 2 ;;
	esac
	aria_stat_comm=${aria_stat_line#*(}
	aria_stat_comm=${aria_stat_comm%)*}
	aria_stat_fields=${aria_stat_line##*) }
	if [ "${IFS+x}" = x ]; then
		aria_stat_ifs_set=1
		aria_stat_saved_ifs=$IFS
	else
		aria_stat_ifs_set=0
	fi
	case "$-" in *f*) aria_stat_glob_disabled=1 ;; *) aria_stat_glob_disabled=0 ;; esac
	set -f
	IFS=' '
	set -- $aria_stat_fields
	if [ "$aria_stat_ifs_set" -eq 1 ]; then
		IFS=$aria_stat_saved_ifs
	else
		unset IFS
	fi
	[ "$aria_stat_glob_disabled" -eq 1 ] || set +f
	[ "$#" -ge 20 ] || return 2
	aria_stat_state="$1"
	aria_stat_start_time="${20}"
	case "$aria_stat_state" in
		R|S|D|Z|T|t|X|x|K|W|P|I) ;;
		*) return 2 ;;
	esac
	case "$aria_stat_start_time" in ''|*[!0-9]*) return 2 ;; esac
	case "$aria_stat_start_time" in *[!0]*) ;; *) return 2 ;; esac
	case "$aria_stat_state" in Z|X|x) return 1 ;; esac
	return 0
}

# Accept the installed executable inode or only its exact canonical path
# when the currently running image has been unlinked by atomic replacement.
aria_process_exe_identity_matches()
{
	aria_exe_identity_pid="$1"
	aria_exe_identity_inode="$2"
	aria_exe_identity_root="${ARIA_PROC_ROOT:-/proc}"
	[ -n "$aria_expected_exe" ] && [ -n "$aria_expected_exe_path" ] || return 2
	[ "$aria_exe_identity_inode" = "$aria_expected_exe" ] && return 0
	aria_exe_identity_path=$(readlink "$aria_exe_identity_root/$aria_exe_identity_pid/exe" 2>/dev/null) || {
		[ -d "$aria_exe_identity_root/$aria_exe_identity_pid" ] && return 2
		return 1
	}
	[ "$aria_exe_identity_path" = "$aria_expected_exe_path (deleted)" ] && return 0
	return 3
}

# Resolve the active Aria2 config directory to an inode identity.
# The daemon inherits fd 7 for this directory and uses it for session/DHT
# state; matching only aria2c would also accept unrelated manual instances.
aria_process_config_dir_identity()
{
	aria_config_identity_path="${DIR_LINK}/config"
	[ -n "$DIR_LINK" ] && [ ! -L "$aria_config_identity_path" ] &&
		[ -d "$aria_config_identity_path" ] || return 2
	aria_expected_config_dir_identity=$(stat -L -c '%d:%i' "$aria_config_identity_path" 2>/dev/null) || return 2
	case "$aria_expected_config_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	return 0
}

# Resolve the same managed download directory selected by aria_pin_start_directories().
# During startup/readiness, use the path captured while fd 9 was pinned. A later
# status invocation derives the preferred removable-volume Downloads sibling.
aria_process_download_dir_identity()
{
	if [ -n "${aria_download_expected:-}" ]; then
		aria_download_identity_path="$aria_download_expected"
	else
		aria_download_identity_path="$DIR_LINK/downloads"
		if [ -L "$DIR_LINK" ]; then
			aria_storage_identity_target=$(readlink "$DIR_LINK") || return 2
			aria_identity_media_root="${ARIA_MEDIA_ROOT:-/media}"
			case "$aria_storage_identity_target" in
				"$aria_identity_media_root"/*/aria) ;;
				*) return 2 ;;
			esac
			aria_volume_identity=${aria_storage_identity_target#"$aria_identity_media_root"/}
			aria_volume_identity=${aria_volume_identity%/aria}
			case "$aria_volume_identity" in
				""|.|..|*/*) return 2 ;;
			esac
			aria_volume_identity_root="$aria_identity_media_root/$aria_volume_identity"
			[ ! -L "$aria_volume_identity_root" ] &&
				[ -d "$aria_volume_identity_root" ] || return 2
			aria_sibling_downloads="$aria_volume_identity_root/Downloads"
			[ ! -L "$aria_sibling_downloads" ] || return 2
			if [ -d "$aria_sibling_downloads" ]; then
				aria_download_identity_path="$aria_sibling_downloads"
			fi
		fi
	fi
	[ -n "$aria_download_identity_path" ] &&
		[ ! -L "$aria_download_identity_path" ] &&
		[ -d "$aria_download_identity_path" ] || return 2
	aria_expected_download_dir_identity=$(stat -L -c '%d:%i' "$aria_download_identity_path" 2>/dev/null) || return 2
	case "$aria_expected_download_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	return 0
}

# Count argv tokens whose bytes begin with an option-name prefix. Each
# argv element is NUL-delimited in the hexdump string, so this avoids parsing
# shell text that may contain spaces, newlines or option-looking values.
aria_cmdline_count_option_prefix()
{
	aria_cmdline_option_rest="$aria_identity_cmdline_hex"
	aria_cmdline_option_token=
	aria_cmdline_option_count=0
	# Scan complete hex byte pairs. Searching for "00" as plain text can
	# overlap the low nibble of an adjacent byte and split a token mid-byte.
	while [ -n "$aria_cmdline_option_rest" ]; do
		aria_cmdline_option_byte=${aria_cmdline_option_rest%"${aria_cmdline_option_rest#??}"}
		aria_cmdline_option_rest=${aria_cmdline_option_rest#??}
		if [ "$aria_cmdline_option_byte" = "00" ]; then
			case "$aria_cmdline_option_token" in
				"$1"*) aria_cmdline_option_count=$((aria_cmdline_option_count + 1)) ;;
			esac
			aria_cmdline_option_token=
		else
			aria_cmdline_option_token="${aria_cmdline_option_token}${aria_cmdline_option_byte}"
		fi
	done
	case "$aria_cmdline_option_token" in
		"$1"*) aria_cmdline_option_count=$((aria_cmdline_option_count + 1)) ;;
	esac
}

# Verify the daemon's fixed launch contract, including uniqueness of every
# path-bearing option. aria2 applies the last repeated command-line value;
# accepting the pinned --dir while a later -d/--dir overrides it would let an
# unrelated instance escape the descriptor-pinned download root.
# Status 1 means the PID vanished, 2 means cmdline is unreadable, and 3 means
# the live process has a different launch contract.
aria_process_cmdline_matches()
{
	aria_cmdline_pid="$1"
	aria_cmdline_root="${ARIA_PROC_ROOT:-/proc}"
	aria_cmdline_dir="$aria_cmdline_root/$aria_cmdline_pid"
	aria_cmdline_path="$aria_cmdline_dir/cmdline"
	[ -r "$aria_cmdline_path" ] || {
		[ -d "$aria_cmdline_dir" ] && return 2
		return 1
	}
	aria_cmdline_dump=$(hexdump -v -e '1/1 "%02x"' "$aria_cmdline_path" 2>/dev/null) || {
		[ -d "$aria_cmdline_dir" ] && return 2
		return 1
	}
	aria_identity_cmdline_hex=$(printf '%s' "$aria_cmdline_dump" | tr -d ' \n') || return 2
	[ -n "$aria_identity_cmdline_hex" ] || return 3

	# Long and short aliases must be counted together; required options must
	# occur exactly once, and no alternate --daemon/--no-conf override may hide.
	aria_cmdline_count_option_prefix "2d2d646972"
	aria_cmdline_dir_count=$aria_cmdline_option_count
	aria_cmdline_count_option_prefix "2d64"
	aria_cmdline_dir_count=$((aria_cmdline_dir_count + aria_cmdline_option_count))
	[ "$aria_cmdline_dir_count" -eq 1 ] || return 3
	aria_cmdline_count_option_prefix "2d2d696e7075742d66696c65"
	aria_cmdline_input_count=$aria_cmdline_option_count
	aria_cmdline_count_option_prefix "2d69"
	aria_cmdline_input_count=$((aria_cmdline_input_count + aria_cmdline_option_count))
	[ "$aria_cmdline_input_count" -eq 1 ] || return 3

	aria_cmdline_count_option_prefix "2d2d636f6e662d70617468"
	[ "$aria_cmdline_option_count" -eq 1 ] || return 3
	aria_cmdline_count_option_prefix "2d2d736176652d73657373696f6e"
	[ "$aria_cmdline_option_count" -eq 1 ] || return 3

	# Both DHT state files must stay under the descriptor-pinned config root.
	aria_cmdline_count_option_prefix "2d2d6468742d66696c652d70617468"
	aria_cmdline_dht_path_count=$aria_cmdline_option_count
	aria_cmdline_count_option_prefix "2d2d6468742d66696c652d7061746836"
	[ "$aria_cmdline_option_count" -eq 1 ] || return 3
	[ "$aria_cmdline_dht_path_count" -eq 2 ] || return 3

	aria_cmdline_count_option_prefix "2d2d656e61626c652d727063"
	[ "$aria_cmdline_option_count" -eq 1 ] || return 3
	aria_cmdline_count_option_prefix "2d44"
	aria_cmdline_daemon_count=$aria_cmdline_option_count
	aria_cmdline_count_option_prefix "2d2d6461656d6f6e"
	aria_cmdline_daemon_count=$((aria_cmdline_daemon_count + aria_cmdline_option_count))
	[ "$aria_cmdline_daemon_count" -eq 1 ] || return 3
	aria_cmdline_count_option_prefix "2d2d6e6f2d636f6e66"
	[ "$aria_cmdline_option_count" -eq 0 ] || return 3

	# Exact NUL-bounded token checks prevent a required option string embedded
	# inside an unrelated argument from satisfying the identity contract.
	case "$aria_identity_cmdline_hex" in *"002d4400"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d656e61626c652d7270633d7472756500"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d636f6e662d706174683d2f70726f632f73656c662f66642f3300"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d6469723d2f70726f632f73656c662f66642f392f2e00"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d696e7075742d66696c653d2f70726f632f73656c662f66642f3400"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d736176652d73657373696f6e3d2f70726f632f73656c662f66642f372f696e636f6d706c6574652e6c737400"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d6468742d66696c652d706174683d2f70726f632f73656c662f66642f372f2e2f2e63616368652f61726961322f6468742e64617400"*) ;; *) return 3 ;; esac
	case "$aria_identity_cmdline_hex" in *"002d2d6468742d66696c652d70617468363d2f70726f632f73656c662f66642f372f2e2f2e63616368652f61726961322f646874362e64617400"*) ;; *) return 3 ;; esac
	return 0
}

# Identity status: 0=exact executable/start-time, 1=absent or zombie,
# 2=unreadable procfs or changed PID generation, 3=definite nonmatching image.
aria_process_identity_matches()
{
	aria_identity_pid="$1"
	aria_identity_required_start="$2"
	aria_identity_root="${ARIA_PROC_ROOT:-/proc}"
	case "$aria_identity_pid" in ''|0*|*[!0-9]*) return 1 ;; esac
	aria_identity_dir="$aria_identity_root/$aria_identity_pid"
	aria_proc_stat "$aria_identity_pid"
	aria_identity_stat_status=$?
	[ "$aria_identity_stat_status" -eq 0 ] || return "$aria_identity_stat_status"
	case "$aria_stat_comm" in
		aria2c) ;;
		*) return 3 ;;
	esac
	if [ -z "$aria_expected_exe" ]; then
		aria_expected_exe=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	fi
	case "$aria_expected_exe" in ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;; esac
	if [ -z "$aria_expected_exe_path" ]; then
		aria_expected_exe_path=$(readlink -f "$SVC_PATH" 2>/dev/null) || return 2
		case "$aria_expected_exe_path" in /*) ;; *) return 2 ;; esac
	fi
	aria_actual_exe=$(stat -L -c '%d:%i' "$aria_identity_dir/exe" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	case "$aria_actual_exe" in ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;; esac
	if aria_process_exe_identity_matches "$aria_identity_pid" "$aria_actual_exe"; then
		:
	else
		aria_identity_exe_status=$?
		return "$aria_identity_exe_status"
	fi

	# fd 7 is the pinned managed config directory inherited by aria2c.
	# Compare the fd target inode, so an unrelated manual instance using the
	# same executable but a different config tree is a definite non-match.
	if [ -z "$aria_expected_config_dir_identity" ]; then
		aria_process_config_dir_identity || return 2
		aria_expected_config_dir_identity_initial="$aria_expected_config_dir_identity"
	fi
	aria_identity_config_fd="$aria_identity_dir/fd/7"
	[ -L "$aria_identity_config_fd" ] || {
		[ -d "$aria_identity_dir" ] && return 3
		return 1
	}
	aria_actual_config_dir_identity=$(stat -L -c '%d:%i' "$aria_identity_config_fd" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	case "$aria_actual_config_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	[ "$aria_actual_config_dir_identity" = "$aria_expected_config_dir_identity" ] || return 3

	# argv pins --dir to fd 9, but the inherited descriptor itself must also
	# name the service-selected managed download directory.
	if [ -z "${aria_expected_download_dir_identity:-}" ]; then
		aria_process_download_dir_identity || return 2
		aria_expected_download_dir_identity_initial="$aria_expected_download_dir_identity"
	fi
	aria_identity_download_fd="$aria_identity_dir/fd/9"
	[ -L "$aria_identity_download_fd" ] || {
		[ -d "$aria_identity_dir" ] && return 3
		return 1
	}
	aria_actual_download_dir_identity=$(stat -L -c '%d:%i' "$aria_identity_download_fd" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	case "$aria_actual_download_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	[ "$aria_actual_download_dir_identity" = "$aria_expected_download_dir_identity" ] || return 3
	aria_process_cmdline_matches "$aria_identity_pid" || return $?
	aria_identity_initial_cmdline_hex="$aria_identity_cmdline_hex"

	# execve() preserves PID start_time. Re-read the executable after the
	# generation check so an image switch between procfs observations is seen.
	aria_identity_initial_start_time="$aria_stat_start_time"
	if aria_proc_stat "$aria_identity_pid"; then
		:
	else
		aria_identity_recheck_status=$?
		return "$aria_identity_recheck_status"
	fi
	[ "$aria_stat_comm" = "aria2c" ] || return 3
	[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ] || return 2
	aria_identity_final_exe=$(stat -L -c '%d:%i' "$aria_identity_dir/exe" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	case "$aria_identity_final_exe" in ''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;; esac
	[ "$aria_identity_final_exe" = "$aria_actual_exe" ] || return 3
	if aria_process_exe_identity_matches "$aria_identity_pid" "$aria_identity_final_exe"; then
		:
	else
		aria_identity_exe_status=$?
		return "$aria_identity_exe_status"
	fi

	aria_identity_final_config_dir_identity=$(stat -L -c '%d:%i' "$aria_identity_config_fd" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	[ "$aria_identity_final_config_dir_identity" = "$aria_actual_config_dir_identity" ] || return 3
	aria_identity_final_download_dir_identity=$(stat -L -c '%d:%i' "$aria_identity_download_fd" 2>/dev/null) || {
		[ -d "$aria_identity_dir" ] && return 2
		return 1
	}
	# A descriptor that changes after the initial match is an unstable observation,
	# not proof that the process is unrelated. Keep all lifecycle actions blocked.
	[ "$aria_identity_final_download_dir_identity" = "$aria_actual_download_dir_identity" ] || return 2
	aria_process_download_dir_identity || return 2
	[ "$aria_expected_download_dir_identity" = "$aria_expected_download_dir_identity_initial" ] || return 2
	aria_process_cmdline_matches "$aria_identity_pid" || return $?
	[ "$aria_identity_cmdline_hex" = "$aria_identity_initial_cmdline_hex" ] || return 2
	if aria_proc_stat "$aria_identity_pid"; then
		:
	else
		aria_identity_final_stat_status=$?
		return "$aria_identity_final_stat_status"
	fi
	[ "$aria_stat_comm" = "aria2c" ] || return 3
	[ "$aria_stat_start_time" = "$aria_identity_initial_start_time" ] || return 2

	if [ -n "$aria_identity_required_start" ] &&
	   [ "$aria_stat_start_time" != "$aria_identity_required_start" ]; then
		return 2
	fi
	aria_identity_start_time="$aria_stat_start_time"
	return 0
}

aria_process_state_once()
{
	aria_process_pids=
	aria_process_root="${ARIA_PROC_ROOT:-/proc}"
	[ -d "$aria_process_root" ] &&
		[ -r "$aria_process_root" ] &&
		[ -x "$aria_process_root" ] || return 2
	aria_expected_config_dir_identity=
	aria_expected_config_dir_identity_initial=
	aria_expected_download_dir_identity=
	aria_expected_download_dir_identity_initial=
	# Not-yet-published storage is compatible with a proven-empty inventory.
	# Every live candidate must match both inherited storage-root descriptors.
	if aria_process_config_dir_identity; then
		aria_expected_config_dir_identity_initial="$aria_expected_config_dir_identity"
	fi
	if aria_process_download_dir_identity; then
		aria_expected_download_dir_identity_initial="$aria_expected_download_dir_identity"
	fi
	aria_expected_exe=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	case "$aria_expected_exe" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	aria_expected_exe_path=$(readlink -f "$SVC_PATH" 2>/dev/null) || return 2
	case "$aria_expected_exe_path" in /*) ;; *) return 2 ;; esac
	aria_numeric_found=0
	aria_process_candidates=
	for aria_proc_dir in "$aria_process_root"/[0-9]*; do
		[ -d "$aria_proc_dir" ] || continue
		aria_proc_pid=${aria_proc_dir##*/}
		case "$aria_proc_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		aria_numeric_found=1
		if aria_process_identity_matches "$aria_proc_pid" ""; then
			aria_process_candidates="${aria_process_candidates}${aria_process_candidates:+ }$aria_proc_pid:$aria_identity_start_time"
		else
			aria_identity_status=$?
			case "$aria_identity_status" in
				1|3) ;; # Absent/zombie or a definite unrelated process.
				*) return 2 ;;
			esac
		fi
	done
	[ "$aria_numeric_found" -eq 1 ] || return 2
	[ -n "$aria_process_candidates" ] || return 1

	# A PID validated early in the procfs walk can be recycled or exec-changed
	# while later entries are inspected. Revalidate every captured generation
	# after enumeration and publish only the complete stable identity set.
	aria_scan_verified_pids=
	for aria_scan_entry in $aria_process_candidates; do
		case "$aria_scan_entry" in
			*:*)
				aria_scan_pid=${aria_scan_entry%%:*}
				aria_scan_start=${aria_scan_entry#*:}
				;;
			*) return 2 ;;
		esac
		case "$aria_scan_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		case "$aria_scan_start" in ''|*[!0-9]*) return 2 ;; esac
		aria_scan_dir="$aria_process_root/$aria_scan_pid"
		if aria_process_identity_matches "$aria_scan_pid" "$aria_scan_start"; then
			aria_scan_verified_pids="${aria_scan_verified_pids}${aria_scan_verified_pids:+ }$aria_scan_pid:$aria_scan_start"
		else
			aria_scan_status=$?
			case "$aria_scan_status" in
				1|3)
					# The captured process exited or this PID now runs a
					# definitely unrelated image. Neither may enter the snapshot.
					continue
					;;
				2)
					[ -d "$aria_scan_dir" ] || continue
					# A live PID with changed generation or unreadable identity
					# makes the whole snapshot UNKNOWN.
					aria_process_pids=
					return 2
					;;
				*) return 2 ;;
			esac
		fi
	done

	# The executable identity is needed to distinguish a complete scan from
	# an incomplete one, but storage publication is not needed to prove that
	# no managed daemon exists. Check the candidate set before requiring its
	# config/download directories so an unpublished mount remains ABSENT.
	aria_expected_exe_after=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	[ "$aria_expected_exe_after" = "$aria_expected_exe" ] || return 2
	aria_expected_exe_path_after=$(readlink -f "$SVC_PATH" 2>/dev/null) || return 2
	[ "$aria_expected_exe_path_after" = "$aria_expected_exe_path" ] || return 2
	[ -n "$aria_scan_verified_pids" ] || return 1

	# A live matching process must still be bound to the same managed storage
	# roots captured before and throughout procfs enumeration.
	aria_process_config_dir_identity || return 2
	[ "$aria_expected_config_dir_identity" = "$aria_expected_config_dir_identity_initial" ] || return 2
	aria_process_download_dir_identity || return 2
	[ "$aria_expected_download_dir_identity" = "$aria_expected_download_dir_identity_initial" ] || return 2
	aria_process_pids=$aria_scan_verified_pids
	return 0
}

aria_process_state()
{
	if aria_process_state_once; then
		return 0
	else
		aria_process_state_status=$?
	fi
	case "$aria_process_state_status" in
		1) aria_process_state_once; return $? ;;
		*) return 2 ;;
	esac
}

# Public tri-state probe for the C storage manager: 0=running, 1=absent,
# 2=procfs or ownership cannot be verified.
aria_status()
{
	if aria_process_state; then
		return 0
	else
		aria_status_result=$?
	fi
	case "$aria_status_result" in
		1) return 1 ;;
		*) return 2 ;;
	esac
}

aria_wait_started()
{
	aria_start_attempt=0
	while [ "$aria_start_attempt" -lt 4 ]; do
		if aria_process_state; then
			return 0
		else
			aria_start_state=$?
		fi
		case "$aria_start_state" in
			1) ;;
			*) return 2 ;;
		esac
		aria_start_attempt=$((aria_start_attempt + 1))
		[ "$aria_start_attempt" -lt 4 ] || break
		sleep 1 || return 2
	done
	logger -t "$SVC_NAME" "launcher returned success but daemon did not appear" >/dev/null 2>&1 || true
	return 1
}

aria_signal_identity()
{
	aria_signal_name="$1"
	aria_signal_pid="$2"
	aria_signal_start="$3"
	case "$aria_signal_name" in HUP|TERM|KILL|9) ;; *) return 2 ;; esac
	if aria_process_identity_matches "$aria_signal_pid" "$aria_signal_start"; then
		:
	else
		aria_signal_identity_status=$?
		case "$aria_signal_identity_status" in
			1|3) return 0 ;; # The PID is absent or no longer the target image.
			*) return 2 ;;
		esac
	fi
	if kill "-$aria_signal_name" "$aria_signal_pid" >/dev/null 2>&1; then
		return 0
	else
		aria_signal_status=$?
	fi
	if aria_process_identity_matches "$aria_signal_pid" "$aria_signal_start"; then
		[ "$aria_signal_status" -ne 0 ] || aria_signal_status=1
		return "$aria_signal_status"
	else
		aria_signal_identity_status=$?
		case "$aria_signal_identity_status" in
			1|3) return 0 ;; # The PID is absent or no longer the target image.
			*) return 2 ;;
		esac
	fi
}

aria_signal_snapshot()
{
	aria_snapshot_signal="$1"
	aria_snapshot_pids="$2"
	for aria_snapshot_entry in $aria_snapshot_pids; do
		aria_snapshot_pid=${aria_snapshot_entry%%:*}
		aria_snapshot_start=${aria_snapshot_entry#*:}
		aria_signal_identity "$aria_snapshot_signal" \
			"$aria_snapshot_pid" "$aria_snapshot_start" || return $?
	done
	return 0
}

aria_wait_stopped()
{
	aria_wait_limit="$1"
	case "$aria_wait_limit" in ''|*[!0-9]*) return 2 ;; esac
	aria_wait_count=0
	while :; do
		if aria_process_state; then
			aria_wait_state=0
		else
			aria_wait_state=$?
		fi
		case "$aria_wait_state" in
			1) return 0 ;;
			0) ;;
			*) return 2 ;;
		esac
		[ "$aria_wait_count" -lt "$aria_wait_limit" ] || return 1
		sleep 1 || return 2
		aria_wait_count=$((aria_wait_count + 1))
	done
}


# The C publisher exposes only /mnt/aria -> /media/<single-volume>/aria.
# Pin that managed target for the full daemon lifetime; removable-volume
# roots are writable by their owner, so pathname checks alone are insufficient.
aria_storage_root_fail()
{
	logger -t "$SVC_NAME" "Cannot start: $1" >/dev/null 2>&1 || true
	return 1
}

aria_require_storage_root()
{
	aria_media_root=${1:-/media}
	aria_storage_root="$DIR_LINK"

	if [ ! -L "$aria_storage_root" ]; then
		aria_storage_root_fail "storage root is not the managed media link: $aria_storage_root"
		return 1
	fi
	aria_storage_target=$(readlink "$aria_storage_root") || {
		aria_storage_root_fail "cannot read managed storage link: $aria_storage_root"
		return 1
	}
	case "$aria_storage_target" in
		"$aria_media_root"/*/aria) ;;
		*)
			aria_storage_root_fail "storage link target is outside the managed media layout: $aria_storage_target"
			return 1
			;;
	esac

	aria_volume=${aria_storage_target#"$aria_media_root"/}
	aria_volume=${aria_volume%/aria}
	case "$aria_volume" in
		""|.|..|*/*)
			aria_storage_root_fail "storage link contains an invalid volume name: $aria_storage_target"
			return 1
			;;
	esac
	aria_volume_path="$aria_media_root/$aria_volume"
	if [ -L "$aria_volume_path" ] || [ ! -d "$aria_volume_path" ]; then
		aria_storage_root_fail "storage volume root is missing or symlinked: $aria_volume_path"
		return 1
	fi

	# Reject symlinks in the target leaf or its parents before pinning.
	if ! cd -P "$aria_storage_target"; then
		aria_storage_root_fail "cannot enter managed storage target: $aria_storage_target"
		return 1
	fi
	aria_storage_real_root=$(pwd -P) || {
		aria_storage_root_fail "cannot resolve managed storage target"
		return 1
	}
	if [ "$aria_storage_real_root" != "$aria_storage_target" ]; then
		aria_storage_root_fail "managed storage target resolves through another path: $aria_storage_target"
		return 1
	fi

	# fd 8 is intentionally inherited by aria2 and its daemon child.
	if ! exec 8< .; then
		aria_storage_root_fail "cannot pin managed storage directory"
		return 1
	fi
	aria_fd_identity=$(stat -L -c '%d:%i' /proc/self/fd/8) || {
		aria_storage_root_fail "cannot stat pinned storage directory"
		return 1
	}
	aria_path_identity=$(stat -L -c '%d:%i' "$aria_storage_target") || {
		aria_storage_root_fail "managed storage target disappeared while pinning"
		return 1
	}
	if [ "$aria_fd_identity" != "$aria_path_identity" ] ||
	   [ "$(readlink "$aria_storage_root")" != "$aria_storage_target" ]; then
		aria_storage_root_fail "managed storage target changed while pinning"
		return 1
	fi

	DIR_LINK="/proc/self/fd/8/."
	ARIA_STORAGE_REAL_ROOT="$aria_storage_real_root"
	return 0
}


# Keep these descriptors above the shell's internal script fd (10): ash and
# dash may use fd 10 to read this launcher. fd 8 remains the C-published root.
# Pin the volume root and verify its "aria" child is the exact pinned inode.
aria_pin_volume_root()
{
	aria_volume_real_root=${ARIA_STORAGE_REAL_ROOT%/aria}
	if [ -z "$aria_volume_real_root" ] ||
	   [ "$aria_volume_real_root" = "$ARIA_STORAGE_REAL_ROOT" ]; then
		return 1
	fi

	aria_volume_pin_status=0
	if cd -P "$aria_volume_real_root"; then
		aria_volume_canonical=$(pwd -P) || aria_volume_pin_status=1
		[ "$aria_volume_canonical" = "$aria_volume_real_root" ] ||
			aria_volume_pin_status=1
	else
		aria_volume_pin_status=1
	fi

	if [ "$aria_volume_pin_status" -eq 0 ]; then
		if exec 6< . 2>/dev/null; then
			aria_volume_fd_opened=1
		else
			aria_volume_fd_opened=0
			aria_volume_pin_status=1
		fi
	else
		aria_volume_fd_opened=0
	fi

	if [ "$aria_volume_pin_status" -eq 0 ]; then
		aria_volume_fd_identity=$(stat -L -c '%d:%i' /proc/self/fd/6 2>/dev/null) ||
			aria_volume_pin_status=1
		aria_volume_path_identity=$(stat -L -c '%d:%i' "$aria_volume_real_root" 2>/dev/null) ||
			aria_volume_pin_status=1
		aria_root_fd_identity=$(stat -L -c '%d:%i' /proc/self/fd/8 2>/dev/null) ||
			aria_volume_pin_status=1
		aria_root_child_identity=$(stat -L -c '%d:%i' /proc/self/fd/6/aria 2>/dev/null) ||
			aria_volume_pin_status=1
		if [ "$aria_volume_pin_status" -eq 0 ]; then
			aria_volume_device=${aria_volume_fd_identity%%:*}
			aria_root_device=${aria_root_fd_identity%%:*}
			if [ "$aria_volume_fd_identity" != "$aria_volume_path_identity" ] ||
			   [ "$aria_root_fd_identity" != "$aria_root_child_identity" ] ||
			   [ "$aria_volume_device" != "$aria_root_device" ]; then
				aria_volume_pin_status=1
			fi
		fi
	fi

	# fd 8 pins the service root, so it is the stable cwd restoration anchor.
	if ! cd "$DIR_LINK"; then
		aria_volume_pin_status=1
	fi
	if [ "$aria_volume_pin_status" -ne 0 ]; then
		[ "$aria_volume_fd_opened" -eq 0 ] || exec 6<&-
		logger -t "$SVC_NAME" "Cannot pin the managed storage volume root" >/dev/null 2>&1 || true
		return 1
	fi
	return 0
}

# Open a single child directory and retain its descriptor for daemon-side work.
# Only one-digit descriptors are used: dash/ash reserve fd 10 for script input
# and do not parse multi-digit descriptor redirections as POSIX shell syntax.
aria_pin_storage_directory()
{
	aria_pin_path="$1"
	aria_pin_expected="$2"
	aria_pin_fd="$3"
	aria_pin_parent_fd="$4"
	case "$aria_pin_fd:$aria_pin_parent_fd" in
		7:8|9:8|9:6) ;;
		*) return 1 ;;
	esac

	if [ -L "$aria_pin_path" ]; then
		return 1
	fi
	if [ ! -d "$aria_pin_path" ]; then
		[ -e "$aria_pin_path" ] && return 1
		if ! mkdir "$aria_pin_path"; then
			[ ! -L "$aria_pin_path" ] && [ -d "$aria_pin_path" ] || return 1
		fi
	fi

	aria_pin_status=0
	aria_pin_fd_opened=0
	if cd -P "$aria_pin_path"; then
		aria_pin_canonical=$(pwd -P) || aria_pin_status=1
		[ "$aria_pin_canonical" = "$aria_pin_expected" ] || aria_pin_status=1
	else
		aria_pin_status=1
	fi

	if [ "$aria_pin_status" -eq 0 ]; then
		case "$aria_pin_fd" in
			7) if exec 7< . 2>/dev/null; then aria_pin_fd_opened=1; else aria_pin_status=1; fi ;;
			9) if exec 9< . 2>/dev/null; then aria_pin_fd_opened=1; else aria_pin_status=1; fi ;;
		esac
	fi

	if [ "$aria_pin_status" -eq 0 ]; then
		aria_pin_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/$aria_pin_fd" 2>/dev/null) ||
			aria_pin_status=1
		aria_pin_path_identity=$(stat -L -c '%d:%i' "$aria_pin_path" 2>/dev/null) ||
			aria_pin_status=1
		aria_pin_parent_identity=$(stat -L -c '%d:%i' "/proc/self/fd/$aria_pin_parent_fd" 2>/dev/null) ||
			aria_pin_status=1
		if [ "$aria_pin_status" -eq 0 ]; then
			aria_pin_fd_device=${aria_pin_fd_identity%%:*}
			aria_pin_parent_device=${aria_pin_parent_identity%%:*}
			if [ "$aria_pin_fd_identity" != "$aria_pin_path_identity" ] ||
			   [ "$aria_pin_fd_device" != "$aria_pin_parent_device" ]; then
				aria_pin_status=1
			fi
		fi
	fi

	if ! cd "$DIR_LINK"; then
		aria_pin_status=1
	fi
	if [ "$aria_pin_status" -eq 0 ]; then
		if [ -L "$aria_pin_path" ] || [ ! -d "$aria_pin_path" ]; then
			aria_pin_status=1
		else
			aria_pin_recheck_identity=$(stat -L -c '%d:%i' "$aria_pin_path" 2>/dev/null) ||
				aria_pin_status=1
			[ "$aria_pin_recheck_identity" = "$aria_pin_fd_identity" ] ||
				aria_pin_status=1
		fi
	fi

	if [ "$aria_pin_status" -ne 0 ]; then
		if [ "$aria_pin_fd_opened" -eq 1 ]; then
			case "$aria_pin_fd" in 7) exec 7<&- ;; 9) exec 9<&- ;; esac
		fi
		return 1
	fi
	return 0
}

aria_pin_start_directories()
{
	if ! aria_pin_volume_root; then
		return 1
	fi

	aria_config_path="${DIR_LINK}/config"
	if ! aria_pin_storage_directory "$aria_config_path" \
		"${ARIA_STORAGE_REAL_ROOT}/config" 7 8; then
		exec 6<&-
		logger -t "$SVC_NAME" "Cannot safely pin the Aria2 config directory" >/dev/null 2>&1 || true
		return 1
	fi
	DIR_CFG="/proc/self/fd/7/."

	aria_sibling_downloads="/proc/self/fd/6/Downloads"
	if [ -L "$aria_sibling_downloads" ]; then
		exec 7<&-
		exec 6<&-
		logger -t "$SVC_NAME" "Cannot use a symlinked removable-media Downloads directory" >/dev/null 2>&1 || true
		return 1
	elif [ -d "$aria_sibling_downloads" ]; then
		aria_download_path="$aria_sibling_downloads"
		aria_download_expected="${aria_volume_real_root}/Downloads"
		aria_download_parent_fd=6
	else
		aria_download_path="${DIR_LINK}/downloads"
		aria_download_expected="${ARIA_STORAGE_REAL_ROOT}/downloads"
		aria_download_parent_fd=8
	fi

	if ! aria_pin_storage_directory "$aria_download_path" \
		"$aria_download_expected" 9 "$aria_download_parent_fd"; then
		exec 7<&-
		exec 6<&-
		logger -t "$SVC_NAME" "Cannot safely pin the Aria2 downloads directory" >/dev/null 2>&1 || true
		return 1
	fi
	DIR_DL1="/proc/self/fd/9/."
	exec 6<&-
	return 0
}


# Storage-volume entries are not trusted. Reject symlinked child directories
# before creating files below them or applying recursive permissions.
aria_require_dir()
{
	aria_required_dir="$1"
	if [ -L "$aria_required_dir" ]; then
		logger -t "$SVC_NAME" "Cannot start: storage directory is a symlink: $aria_required_dir" >/dev/null 2>&1 || true
		return 1
	fi
	if [ ! -d "$aria_required_dir" ]; then
		if ! mkdir -p "$aria_required_dir" ||
		   [ -L "$aria_required_dir" ] || [ ! -d "$aria_required_dir" ]; then
			logger -t "$SVC_NAME" "Cannot create safe storage directory: $aria_required_dir" >/dev/null 2>&1 || true
			return 1
		fi
	fi
	return 0
}

ARIA_FILE_OPS=/sbin/storage_file

# A failed no-replace create is a startup race only when the destination
# collision itself is confirmed and the winner is still a safe regular file.
aria_config_create_race_is_safe()
{
	case "${1-}" in
		17) ;;
		*) return 1 ;;
	esac
	"$ARIA_FILE_OPS" exists 7 aria2.conf >/dev/null 2>&1 || return 1
	"$ARIA_FILE_OPS" ensure 7 aria2.conf 0600
}

aria_read_config_snapshot()
{
	aria_config_record=$("$ARIA_FILE_OPS" read 7 aria2.conf && printf '.')
	[ "$?" -eq 0 ] || return 1
	aria_config_contents=${aria_config_record%.}
	return 0
}

aria_generate_rpc_secret()
{
	aria_rpc_secret=$(hexdump -v -n 16 -e '16/1 "%02x"' /dev/urandom 2>/dev/null) || return 1
	case "$aria_rpc_secret" in
		''|*[!0123456789abcdef]*) return 1 ;;
	esac
	[ "${#aria_rpc_secret}" -eq 32 ]
}

aria_read_rpc_secret()
{
	aria_secret_record=$("$ARIA_FILE_OPS" read 7 aria2.rpc-secret 600 && printf '.') || return 1
	aria_secret_contents=${aria_secret_record%.}
	aria_newline='
'
	case "$aria_secret_contents" in *"$aria_newline") ;; *) return 1 ;; esac
	aria_rpc_secret=${aria_secret_contents%"$aria_newline"}
	case "$aria_rpc_secret" in
		''|*[!0123456789abcdef]*) return 1 ;;
	esac
	[ "${#aria_rpc_secret}" -eq 32 ]
}

aria_ensure_rpc_secret_durable()
{
	"$ARIA_FILE_OPS" ensure 7 aria2.rpc-secret 0600
}

aria_load_or_create_rpc_secret()
{
	if "$ARIA_FILE_OPS" exists 7 aria2.rpc-secret >/dev/null 2>&1; then
		if aria_ensure_rpc_secret_durable; then
			:
		else
			aria_secret_ensure_status=$?
			logger -t "$SVC_NAME" "Cannot sync stored RPC secret (status=$aria_secret_ensure_status)" >/dev/null 2>&1 || true
			return "$aria_secret_ensure_status"
		fi
		if ! aria_read_rpc_secret; then
			logger -t "$SVC_NAME" "Cannot start: stored RPC secret is invalid" >/dev/null 2>&1 || true
			return 1
		fi
		return 0
	else
		aria_secret_exists_status=$?
	fi
	[ "$aria_secret_exists_status" -eq 1 ] || {
		logger -t "$SVC_NAME" "Cannot start: RPC secret leaf is unsafe or unreadable" >/dev/null 2>&1 || true
		return 1
	}

	if ! aria_generate_rpc_secret; then
		logger -t "$SVC_NAME" "Cannot start: cannot generate a random RPC secret" >/dev/null 2>&1 || true
		return 1
	fi
	aria_generated_secret=$aria_rpc_secret
	if printf '%s\n' "$aria_generated_secret" | "$ARIA_FILE_OPS" create 7 aria2.rpc-secret 600; then
		aria_rpc_secret=$aria_generated_secret
		return 0
	else
		aria_secret_create_status=$?
	fi
	# Concurrent startup may have atomically created the same leaf first.
	[ "$aria_secret_create_status" -eq 17 ] || {
		logger -t "$SVC_NAME" "Cannot safely publish private RPC secret" >/dev/null 2>&1 || true
		return 1
	}
	if aria_ensure_rpc_secret_durable; then
		:
	else
		aria_secret_ensure_status=$?
		logger -t "$SVC_NAME" "Cannot sync concurrent RPC secret (status=$aria_secret_ensure_status)" >/dev/null 2>&1 || true
		return "$aria_secret_ensure_status"
	fi
	if ! aria_read_rpc_secret; then
		logger -t "$SVC_NAME" "Cannot publish or read the private RPC secret" >/dev/null 2>&1 || true
		return 1
	fi
	return 0
}

aria_last_config_value()
{
	# aria2 1.37.0 splits at the first '=' and matches the option name exactly.
	# Do not trim keys or whitespace: a line such as " rpc-secret=x" is ignored
	# by aria2 and must never be mistaken for an effective RPC credential.
	aria_config_key="$1"
	printf '%s\n' "$aria_config_contents" |
		sed -n "s/^${aria_config_key}=//p" |
		tail -n 1
}

aria_secure_rpc_config()
{
	if ! aria_read_config_snapshot; then
		logger -t "$SVC_NAME" "Cannot start: RPC config is not a safe readable regular file" >/dev/null 2>&1 || true
		return 1
	fi

	aria_rpc_listener_setting=$(aria_last_config_value rpc-listen-all) || return 1
	case "$aria_rpc_listener_setting" in
		true) aria_rpc_listener_all=1 ;;
		false|'') aria_rpc_listener_all=0 ;;
		*) aria_rpc_listener_all=1 ;; # Unknown values must not bypass auth.
	esac

	aria_rpc_secret_setting=$(aria_last_config_value rpc-secret) || return 1
	aria_rpc_user_setting=$(aria_last_config_value rpc-user) || return 1
	aria_rpc_passwd_setting=$(aria_last_config_value rpc-passwd) || return 1
	aria_rpc_authenticated=0
	aria_rpc_secret_nonempty=0
	aria_rpc_user_nonempty=0
	aria_rpc_passwd_nonempty=0
	case "$aria_rpc_secret_setting" in *[![:space:]]*) aria_rpc_secret_nonempty=1 ;; esac
	case "$aria_rpc_user_setting" in *[![:space:]]*) aria_rpc_user_nonempty=1 ;; esac
	case "$aria_rpc_passwd_setting" in *[![:space:]]*) aria_rpc_passwd_nonempty=1 ;; esac
	if [ "$aria_rpc_secret_nonempty" -eq 1 ] ||
	   { [ "$aria_rpc_user_nonempty" -eq 1 ] &&
	     [ "$aria_rpc_passwd_nonempty" -eq 1 ]; }; then
		aria_rpc_authenticated=1
	fi

	if [ "$aria_rpc_authenticated" -eq 1 ]; then
		if ! "$ARIA_FILE_OPS" read 7 aria2.conf 600 >/dev/null; then
			logger -t "$SVC_NAME" "Cannot protect existing RPC credentials" >/dev/null 2>&1 || true
			return 1
		fi
		return 0
	fi
	if [ "$aria_rpc_listener_all" -eq 0 ]; then
		return 0
	fi

	if ! aria_load_or_create_rpc_secret; then
		return 1
	fi
	aria_config_without_secret=$(printf '%s' "$aria_config_contents" |
		sed '/^[[:space:]]*rpc-secret[[:space:]]*=/d') || {
		logger -t "$SVC_NAME" "Cannot prepare authenticated RPC config" >/dev/null 2>&1 || true
		return 1
	}
	{
		printf '%s' "$aria_config_without_secret"
		printf '\n# Migrated by Aria2 launcher: use the token in aria2.rpc-secret for AriaNg.\nrpc-secret=%s\n' "$aria_rpc_secret"
	} | "$ARIA_FILE_OPS" publish 7 aria2.conf 600 || {
		logger -t "$SVC_NAME" "Cannot atomically publish protected RPC config" >/dev/null 2>&1 || true
		return 1
	}
	logger -t "$SVC_NAME" "Migrated unauthenticated all-interface RPC config; set AriaNg RPC Secret Token from aria2.rpc-secret" >/dev/null 2>&1 || true
	return 0
}

aria_select_log_file_descriptor()
{
	aria_use_log_fd=1
	# Match aria2's exact option-key parser: leading whitespace and whitespace
	# before '=' make a line an ignored unknown option, not an effective log.
	if printf '%s\n' "$aria_config_contents" | grep -Eq '^log='; then
		aria_log_setting=$(aria_last_config_value log) || return 1
		case "$aria_log_setting" in
			"$DIR_CFG/aria2.log"|"$DIR_LINK/config/aria2.log"|\
			"/proc/self/fd/7/aria2.log"|"/proc/self/fd/7/./aria2.log")
				aria_use_log_fd=1
				;;
			*)
				# Preserve explicitly configured paths, including an empty log=
				# setting which intentionally disables file logging.
				aria_use_log_fd=0
				;;
		esac
	else
		aria_log_grep_status=$?
		[ "$aria_log_grep_status" -eq 1 ] || return 1
	fi
	return 0
}

# An Aria2 config file lives on removable media. In HTTPS mode the daemon
# runs as root, so never let that untrusted config select an event-hook command.
# The same hooks remain available when the daemon is confined to nobody.
aria_reject_privileged_event_hooks()
{
	[ "$SVC_ROOT" -eq 1 ] || return 0
	if ! aria_read_config_snapshot; then
		logger -t "$SVC_NAME" "Cannot inspect privileged Aria2 event hooks" >/dev/null 2>&1 || true
		return 1
	fi
	if printf '%s\n' "$aria_config_contents" |
		grep -Eq '^[[:space:]]*on-(download-(start|pause|stop|complete|error)|bt-download-complete)[[:space:]]*=[[:space:]]*[^[:space:]]'; then
		logger -t "$SVC_NAME" "Refusing privileged Aria2 event hooks from removable config in root mode" >/dev/null 2>&1 || true
		return 1
	else
		aria_hook_grep_status=$?
	fi
	[ "$aria_hook_grep_status" -eq 1 ] || {
		logger -t "$SVC_NAME" "Cannot inspect privileged Aria2 event hooks (grep status=$aria_hook_grep_status)" >/dev/null 2>&1 || true
		return 1
	}
	return 0
}

aria_read_start_settings()
{
	if aria_pport=$(nvram get_checked aria_pport); then
		:
	else
		aria_nvram_status=$?
		logger -t "$SVC_NAME" "Cannot read NVRAM setting aria_pport (status=$aria_nvram_status)" >/dev/null 2>&1 || true
		return "$aria_nvram_status"
	fi
	if aria_rport=$(nvram get_checked aria_rport); then
		:
	else
		aria_nvram_status=$?
		logger -t "$SVC_NAME" "Cannot read NVRAM setting aria_rport (status=$aria_nvram_status)" >/dev/null 2>&1 || true
		return "$aria_nvram_status"
	fi
	if aria_http_proto=$(nvram get_checked http_proto); then
		:
	else
		aria_nvram_status=$?
		logger -t "$SVC_NAME" "Cannot read NVRAM setting http_proto (status=$aria_nvram_status)" >/dev/null 2>&1 || true
		return "$aria_nvram_status"
	fi

	# Only successful empty reads use the existing defaults.
	[ -n "$aria_rport" ] || aria_rport="6800"
	[ -n "$aria_pport" ] || aria_pport="16888"
	return 0
}

aria_clear_start_settings()
{
	aria_pport=
	aria_rport=
	aria_http_proto=
	aria_start_settings_ready=0
}

aria_prepare_start_settings()
{
	aria_clear_start_settings
	if aria_read_start_settings; then
		aria_start_settings_ready=1
		return 0
	else
		aria_prepare_status=$?
		aria_clear_start_settings
		return "$aria_prepare_status"
	fi
}

# Do not take a verified running daemon offline unless its replacement image
# is still a regular executable at the configured launch path.
aria_require_executable()
{
	if [ -n "$SVC_PATH" ] && [ -f "$SVC_PATH" ] && [ -x "$SVC_PATH" ]; then
		return 0
	fi
	logger -t "$SVC_NAME" "Cannot start or restart: Aria2 executable is missing or not executable ($SVC_PATH)" >/dev/null 2>&1 || true
	return 127
}

# A detached launcher can succeed before its child becomes visible in procfs.
# Roll back any late child without replacing the original readiness failure.
aria_start_rollback()
{
	aria_rollback_primary_status="$1"
	aria_rollback_cleanup_status=0
	aria_rollback_grace_unknown=0
	aria_rollback_final_state=2

	# A detached -D child may appear just after the first stop sees ABSENT.
	# Keep a bounded grace window while the caller retains the lifecycle lock.
	if func_stop; then
		:
	else
		aria_rollback_initial_stop_status=$?
		aria_rollback_cleanup_status=$aria_rollback_initial_stop_status
		[ "$aria_rollback_initial_stop_status" -eq 2 ] &&
			aria_rollback_grace_unknown=1
	fi

	aria_rollback_attempt=0
	while [ "$aria_rollback_attempt" -lt 3 ]; do
		if sleep 1; then
			:
		else
			aria_rollback_wait_status=$?
			[ "$aria_rollback_cleanup_status" -ne 0 ] ||
				aria_rollback_cleanup_status=$aria_rollback_wait_status
			aria_rollback_grace_unknown=1
			aria_rollback_final_state=2
			break
		fi

		if aria_process_state; then
			aria_rollback_probe_state=0
		else
			aria_rollback_probe_state=$?
		fi
		case "$aria_rollback_probe_state" in
			1)
				aria_rollback_final_state=1
				;;
			0)
				# A late child is visible; stop its freshly verified identity.
				aria_rollback_final_state=0
				if func_stop; then
					:
				else
					aria_rollback_retry_stop_status=$?
					[ "$aria_rollback_cleanup_status" -ne 0 ] ||
						aria_rollback_cleanup_status=$aria_rollback_retry_stop_status
					[ "$aria_rollback_retry_stop_status" -eq 2 ] &&
						aria_rollback_grace_unknown=1
				fi
				if aria_process_state; then
					aria_rollback_after_stop_state=0
				else
					aria_rollback_after_stop_state=$?
				fi
				case "$aria_rollback_after_stop_state" in
					1) aria_rollback_final_state=1 ;;
					0) aria_rollback_final_state=0 ;;
					*)
						aria_rollback_final_state=2
						aria_rollback_grace_unknown=1
						[ "$aria_rollback_cleanup_status" -ne 0 ] ||
							aria_rollback_cleanup_status=$aria_rollback_after_stop_state
						;;
				esac
				;;
			*)
				aria_rollback_final_state=2
				aria_rollback_grace_unknown=1
				[ "$aria_rollback_cleanup_status" -ne 0 ] ||
					aria_rollback_cleanup_status=$aria_rollback_probe_state
				;;
		esac
		aria_rollback_attempt=$((aria_rollback_attempt + 1))
	done

	# UNKNOWN is sticky: a later ABSENT sample cannot prove the whole window.
	if [ "$aria_rollback_grace_unknown" -eq 0 ] &&
	   [ "$aria_rollback_final_state" -eq 1 ]; then
		logger -t "$SVC_NAME" "Startup rollback confirmed daemon absence after grace window (stop status=$aria_rollback_cleanup_status)" >/dev/null 2>&1 || true
	else
		logger -t "$SVC_NAME" "Startup rollback could not confirm daemon absence (status=$aria_rollback_cleanup_status state=$aria_rollback_final_state unknown=$aria_rollback_grace_unknown)" >/dev/null 2>&1 || true
	fi
	return "$aria_rollback_primary_status"
}

func_start()
{
	# Procfs must confirm absence before a new daemon can be launched.
	if aria_process_state; then
		return 0
	else
		aria_start_state=$?
	fi
	case "$aria_start_state" in
		1) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot start: daemon identity is unknown" >/dev/null 2>&1 || true; return 2 ;;
	esac

	if aria_require_executable; then
		:
	else
		aria_start_executable_status=$?
		echo "[FAILED]"
		return "$aria_start_executable_status"
	fi

	if [ "${aria_start_settings_ready:-0}" != 1 ]; then
		if aria_read_start_settings; then
			:
		else
			aria_nvram_status=$?
			echo "[FAILED]"
			return "$aria_nvram_status"
		fi
	fi

	# HTTPS only selects TLS credentials. Keep aria2 unprivileged in both modes.
	SVC_ROOT=0
	if [ "$aria_http_proto" != "0" ]; then
		aria_https_enabled=1
	else
		aria_https_enabled=0
	fi

	echo -n "Starting $SVC_NAME:."

	if ! aria_require_storage_root; then
		echo "[FAILED]"
		return 1
	fi

	# Pin config and download directories before any file or permission change.
	if ! aria_pin_start_directories; then
		echo "[FAILED]"
		return 1
	fi

	# Aria2 reopens its DHT state by pathname below HOME. Make the pinned
	# config root private, transfer ownership to the final daemon identity,
	# then reject links and special files before reading or creating any leaf.
	if ! chmod 700 "$DIR_CFG"; then
		logger -t "$SVC_NAME" "Cannot make config directory private" >/dev/null 2>&1 || true
		return 1
	fi
	aria_config_mode=$(stat -L -c '%a' "$DIR_CFG" 2>/dev/null) || {
		logger -t "$SVC_NAME" "Cannot verify config directory permissions" >/dev/null 2>&1 || true
		return 1
	}
	[ "$aria_config_mode" = "700" ] || {
		logger -t "$SVC_NAME" "Config directory is not private (mode=$aria_config_mode)" >/dev/null 2>&1 || true
		return 1
	}
	if [ "$SVC_ROOT" -eq 0 ]; then
		aria_config_owner=nobody
	else
		aria_config_owner=root
	fi
	if ! /sbin/storage_tree_permissions 7 "$aria_config_owner" -; then
		logger -t "$SVC_NAME" "Cannot lock config tree ownership" >/dev/null 2>&1 || true
		return 1
	fi
	if ! /sbin/storage_tree_permissions 7 - -; then
		logger -t "$SVC_NAME" "Unsafe or unavailable config tree" >/dev/null 2>&1 || true
		return 1
	fi

	FILE_CONF="$DIR_CFG/aria2.conf"
	FILE_LIST="$DIR_CFG/incomplete.lst"
	if ! "$ARIA_FILE_OPS" ensure 7 incomplete.lst 0666; then
		logger -t "$SVC_NAME" "Cannot safely create session list" >/dev/null 2>&1 || true
		return 1
	fi

	if "$ARIA_FILE_OPS" exists 7 aria2.conf >/dev/null 2>&1; then
		if "$ARIA_FILE_OPS" ensure 7 aria2.conf 0600; then
			:
		else
			aria_config_ensure_status=$?
			logger -t "$SVC_NAME" "Cannot sync existing config (status=$aria_config_ensure_status)" >/dev/null 2>&1 || true
			return "$aria_config_ensure_status"
		fi
		aria_config_present=1
	else
		aria_config_exists_status=$?
		[ "$aria_config_exists_status" -eq 1 ] || {
			logger -t "$SVC_NAME" "Cannot start: config leaf is unsafe or unreadable" >/dev/null 2>&1 || true
			return 1
		}
		aria_config_present=0
	fi

	if [ "$aria_config_present" -eq 0 ] ; then
		if ! aria_load_or_create_rpc_secret; then return 1; fi
		if "$ARIA_FILE_OPS" create 7 aria2.conf 600 <<EOF

### XML-RPC
rpc-listen-all=true
rpc-allow-origin-all=true
# AriaNg: copy aria2.rpc-secret into the RPC Secret Token setting.
rpc-secret=$aria_rpc_secret
### Common
dir=$DIR_DL1
max-download-limit=0
max-overall-download-limit=0
disable-ipv6=false

### File
file-allocation=trunc
#file-allocation=falloc
#file-allocation=none
no-file-allocation-limit=10M
allow-overwrite=false
auto-file-renaming=true

### Bittorent
bt-enable-lpd=false
#bt-lpd-interface=eth2.2
bt-max-peers=50
bt-max-open-files=100
bt-request-peer-speed-limit=100K
bt-stop-timeout=0
enable-dht=true
#enable-dht6=false
enable-peer-exchange=true
seed-ratio=1.5
#seed-time=60
max-upload-limit=0
max-overall-upload-limit=0

### FTP/HTTP
ftp-pasv=true
ftp-type=binary
timeout=120
connect-timeout=60
split=8
max-concurrent-downloads=3
max-connection-per-server=8
min-split-size=1M
# Verify HTTPS server certificates and hostnames by default.
check-certificate=true

### Log
log=$DIR_CFG/aria2.log
log-level=notice

EOF
		then
			:
		else
			aria_config_create_status=$?
			if ! aria_config_create_race_is_safe "$aria_config_create_status"; then
				logger -t "$SVC_NAME" "Cannot safely create or open default config" >/dev/null 2>&1 || true
				return 1
			fi
		fi
	fi

	# The daemon always runs as nobody. The downloads tree may be a pre-existing
	# sibling or a freshly created fallback, so prepare its writable modes on
	# every start, not only when aria2.conf is first generated.
	if ! /sbin/storage_tree_permissions 9 - 777; then
		logger -t "$SVC_NAME" "Cannot start: unable to set downloads directory permissions" >/dev/null 2>&1
		return 1
	fi

	if ! aria_secure_rpc_config ||
	   ! aria_reject_privileged_event_hooks ||
	   ! aria_select_log_file_descriptor; then
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot validate a safe Aria2 config/log destination" >/dev/null 2>&1 || true
		return 1
	fi

	# Keep DHT routing-table saves beneath the pinned, owner-locked config tree.
	export HOME="$DIR_CFG"
	XDG_CACHE_HOME="$DIR_CFG/.cache"
	export XDG_CACHE_HOME

	aria_exec_mode=exec
if [ "$aria_https_enabled" -eq 1 ]; then
	# Reserve POSIX-shell descriptor slots 5 and 6 for root-opened TLS files.
	# The storage-file helper explicitly preserves them while it installs
	# config/session on fd 3/4. fd 5 is not used for logging in HTTPS mode.
	aria_use_log_fd=0
	if ! exec 5< /etc/storage/https/server.crt; then
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot open HTTPS server certificate" >/dev/null 2>&1 || true
		return 1
	fi
	if ! exec 6< /etc/storage/https/server.key; then
		exec 5<&-
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot open HTTPS server private key" >/dev/null 2>&1 || true
		return 1
	fi
	SSL_OPT="--rpc-secure=true --rpc-certificate=/proc/self/fd/5 --rpc-private-key=/proc/self/fd/6"
	aria_exec_mode=exec-keep-fds
else
	SSL_OPT=
fi

	if [ "$SVC_ROOT" -eq 0 ] ; then
		if ! chmod 777 "${DIR_LINK}" || ! /sbin/storage_tree_permissions 7 nobody - ; then
			logger -t "$SVC_NAME" "Cannot start: unable to set service ownership/permissions" >/dev/null 2>&1
			return 1
		fi
	fi

	set -- -S -N "$SVC_PRIORITY"
	if [ "$SVC_ROOT" -eq 0 ]; then
		set -- "$@" -c nobody
	fi
	set -- "$@" -x "$SVC_PATH" -- \
		-D --enable-rpc=true --conf-path=/proc/self/fd/3 --dir="$DIR_DL1" \
		--input-file=/proc/self/fd/4 --save-session=/proc/self/fd/7/incomplete.lst \
		--dht-file-path="$DIR_CFG/.cache/aria2/dht.dat" \
		--dht-file-path6="$DIR_CFG/.cache/aria2/dht6.dat"
	aria_log_leaf=-
	if [ "$aria_use_log_fd" -eq 1 ]; then
		aria_log_leaf=aria2.log
		set -- "$@" --log=/proc/self/fd/5
	fi
	set -- "$@" --rpc-listen-port="$aria_rport" --listen-port="$aria_pport" --dht-listen-port="$aria_pport"
	if [ -n "$SSL_OPT" ]; then
		set -- "$@" $SSL_OPT
	fi
	if [ "$SVC_ROOT" -eq 0 ]; then
		aria_file_owner=nobody
	else
		aria_file_owner=current
	fi

	if "$ARIA_FILE_OPS" "$aria_exec_mode" 7 aria2.conf incomplete.lst "$aria_log_leaf" "$aria_file_owner" -- start-stop-daemon "$@" 0<&-; then
		if aria_wait_started; then
			echo "[  OK  ]"
			# Logging is best-effort: the daemon is already running and ready.
			logger -t "$SVC_NAME" "daemon is started" >/dev/null 2>&1 || true
			return 0
		else
			aria_readiness_status=$?
			echo "[FAILED]"
			aria_start_rollback "$aria_readiness_status"
			return "$aria_readiness_status"
		fi
	else
		aria_launch_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "daemon start command failed (status=$aria_launch_status)" >/dev/null 2>&1 || true
		aria_start_rollback "$aria_launch_status"
		return "$aria_launch_status"
	fi
}

func_stop()
{
	if aria_process_state; then
		tr_stop_state=0
	else
		tr_stop_state=$?
	fi
	case "$tr_stop_state" in
		1) return 0 ;;
		0) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot stop: daemon identity is unknown" >/dev/null 2>&1 || true; return 2 ;;
	esac
	tr_stop_snapshot="$aria_process_pids"
	echo -n "Stopping $SVC_NAME:."

	if aria_signal_snapshot TERM "$tr_stop_snapshot"; then
		:
	else
		tr_signal_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: TERM failed or process identity became unknown (status=$tr_signal_status)" >/dev/null 2>&1 || true
		return "$tr_signal_status"
	fi
	if aria_wait_stopped 15; then
		echo "[  OK  ]"
		return 0
	else
		tr_wait_status=$?
	fi
	case "$tr_wait_status" in
		1) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot stop: process identity became unknown while waiting" >/dev/null 2>&1 || true; return 2 ;;
	esac

	# Refresh the exact executable/start-time snapshot before escalation.
	if aria_process_state; then
		tr_stop_snapshot="$aria_process_pids"
	else
		tr_stop_state=$?
		[ "$tr_stop_state" -eq 1 ] && { echo "[  OK  ]"; return 0; }
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: daemon identity is unknown before SIGKILL" >/dev/null 2>&1 || true
		return 2
	fi
	if aria_signal_snapshot 9 "$tr_stop_snapshot"; then
		:
	else
		tr_signal_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: SIGKILL failed or process identity became unknown (status=$tr_signal_status)" >/dev/null 2>&1 || true
		return "$tr_signal_status"
	fi
	if aria_wait_stopped 2; then
		echo "[KILLED]"
		logger -t "$SVC_NAME" "Daemon required SIGKILL after graceful stop timeout" >/dev/null 2>&1 || true
		return 0
	else
		tr_wait_status=$?
	fi
	case "$tr_wait_status" in
		1) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot stop: verified daemon remains after SIGKILL" >/dev/null 2>&1 || true; return 1 ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot stop: daemon identity became unknown after SIGKILL" >/dev/null 2>&1 || true; return 2 ;;
	esac
}

func_reload()
{
	if aria_process_state; then
		tr_reload_state=0
	else
		tr_reload_state=$?
	fi
	case "$tr_reload_state" in
		1) echo "Error: $SVC_NAME is not started!"; return 1 ;;
		0) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot reload: daemon identity is unknown" >/dev/null 2>&1 || true; return 2 ;;
	esac
	tr_reload_snapshot="$aria_process_pids"
	echo -n "Reload $SVC_NAME config:."
	tr_reload_status=0
	for tr_reload_entry in $tr_reload_snapshot; do
		tr_reload_pid=${tr_reload_entry%%:*}
		tr_reload_start=${tr_reload_entry#*:}
		if aria_signal_identity HUP "$tr_reload_pid" "$tr_reload_start"; then
			:
		else
			tr_reload_signal_status=$?
			[ "$tr_reload_signal_status" -eq 2 ] && {
				echo "[FAILED]"
				logger -t "$SVC_NAME" "Cannot reload: process identity became unknown" >/dev/null 2>&1 || true
				return 2
			}
			if [ "$tr_reload_status" -eq 0 ]; then
				tr_reload_status=$tr_reload_signal_status
				[ "$tr_reload_status" -ne 0 ] || tr_reload_status=1
			fi
		fi
	done
	if [ "$tr_reload_status" -eq 0 ]; then
		echo "[  OK  ]"
		return 0
	fi
	echo "[FAILED]"
	logger -t "$SVC_NAME" "daemon reload signal failed (status=$tr_reload_status)" >/dev/null 2>&1 || true
	return "$tr_reload_status"
}

func_restart()
{
	# Preflight the replacement image before teardown; a non-executable file
	# can still match a running daemon's inode after an in-place chmod.
	if aria_require_executable; then
		:
	else
		aria_restart_executable_status=$?
		aria_clear_start_settings
		return "$aria_restart_executable_status"
	fi

	# Validate replacement settings while the current daemon is still running.
	if aria_prepare_start_settings; then
		:
	else
		aria_restart_prepare_status=$?
		aria_clear_start_settings
		return "$aria_restart_prepare_status"
	fi
	if func_stop; then
		:
	else
		aria_restart_stop_status=$?
		aria_clear_start_settings
		return "$aria_restart_stop_status"
	fi
	if func_start; then
		aria_restart_start_status=0
	else
		aria_restart_start_status=$?
	fi
	aria_clear_start_settings
	return "$aria_restart_start_status"
}


case "${1:-}" in
start|stop|reload|restart|status)
	;;
*)
	echo "Usage: $0 {start|stop|reload|restart|status}"
	exit 1
	;;
esac

. /sbin/optware_lifecycle_lock.sh || {
	echo "Aria2 lifecycle lock helper is unavailable" >&2
	exit 2
}
aria_lifecycle_lock_file=/tmp/optware-lifecycle.lock
if ! optware_lifecycle_lock_enter_daemon_service "$aria_lifecycle_lock_file"; then
	echo "Aria2 lifecycle operation is busy or the shared lock is unavailable" >&2
	exit 2
fi

aria_lifecycle_action_status=0
case "$1" in
start)
	func_start
	aria_lifecycle_action_status=$?
	;;
stop)
	func_stop
	aria_lifecycle_action_status=$?
	;;
reload)
	func_reload
	aria_lifecycle_action_status=$?
	;;
restart)
	func_restart
	aria_lifecycle_action_status=$?
	;;
status)
	aria_status
	aria_lifecycle_action_status=$?
	;;
esac
if ! optware_lifecycle_lock_leave_daemon_service; then
	echo "Aria2 lifecycle lock release failed" >&2
	[ "$aria_lifecycle_action_status" -ne 0 ] || aria_lifecycle_action_status=2
fi
exit "$aria_lifecycle_action_status"
