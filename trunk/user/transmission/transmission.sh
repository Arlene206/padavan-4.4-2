#!/bin/sh

#######################################################################
# (1) run process from superuser root (less security)
# (0) run process from unprivileged user "nobody" (more security)
SVC_ROOT=0

# process priority (0-normal, 19-lowest)
SVC_PRIORITY=5
#######################################################################

SVC_NAME="Transmission"
SVC_PATH="/usr/bin/transmission-daemon"
DIR_LINK="/mnt/transmission"
TRANSMISSION_FILE_OPS="/sbin/storage_file"
TRANSMISSION_TREE_PERMISSIONS="/sbin/storage_tree_permissions"

# Transmission 3.00 verifies HTTPS tracker certificates by default. Clear an
# inherited opt-out so no caller can silently disable certificate validation.
unset TR_CURL_SSL_NO_VERIFY

transmission_start_fail()
{
	# A failed noclobber open does not transfer ownership of a pre-existing path.
	if [ "$CONFIG_TMP_OWNED" = "1" ] && [ -n "$CONFIG_TMP" ]; then
		rm -f "$CONFIG_TMP" >/dev/null 2>&1 || true
	fi
	CONFIG_TMP=""
	CONFIG_TMP_OWNED=0
	logger -t "$SVC_NAME" "Cannot start: $1" >/dev/null 2>&1 || true
	echo "[FAILED]"
	return 1
}

# Do not take the active daemon offline unless its replacement image is
# present as a regular executable at the exact launch path.
transmission_require_executable()
{
	if [ -n "$SVC_PATH" ] && [ -f "$SVC_PATH" ] && [ -x "$SVC_PATH" ]; then
		return 0
	fi
	logger -t "$SVC_NAME" "Cannot start or restart: Transmission executable is missing or not executable ($SVC_PATH)" >/dev/null 2>&1 || true
	return 127
}
transmission_require_storage_root()
{
    # The C storage publisher deliberately exposes /mnt/transmission as a
    # symlink to one fixed leaf on a mounted removable volume. Accept only
    # that exact shape; do not permit an arbitrary path or symlinked parent.
    transmission_media_root=${1:-/media}
    transmission_storage_root="$DIR_LINK"
    if [ ! -L "$transmission_storage_root" ]; then
        transmission_start_fail "storage root is not the managed media link: $transmission_storage_root"
        return 1
    fi
    transmission_storage_target=$(readlink "$transmission_storage_root") || {
        transmission_start_fail "cannot read managed storage link: $transmission_storage_root"
        return 1
    }
    case "$transmission_storage_target" in
        "$transmission_media_root"/*/transmission) ;;
        *)
            transmission_start_fail "storage link target is outside the managed media layout: $transmission_storage_target"
            return 1
            ;;
    esac
    transmission_volume=${transmission_storage_target#"$transmission_media_root"/}
    transmission_volume=${transmission_volume%/transmission}
    case "$transmission_volume" in
        ""|.|..|*/*)
            transmission_start_fail "storage link contains an invalid volume name: $transmission_storage_target"
            return 1
            ;;
    esac
    transmission_volume_path="$transmission_media_root/$transmission_volume"
    if [ -L "$transmission_volume_path" ] || [ ! -d "$transmission_volume_path" ]; then
        transmission_start_fail "storage volume root is missing or symlinked: $transmission_volume_path"
        return 1
    fi

    # Resolve the target before opening it. The physical path must be exactly
    # the managed path, which rejects symlinks in the target or its parents.
    if ! cd -P "$transmission_storage_target"; then
        transmission_start_fail "cannot enter managed storage target: $transmission_storage_target"
        return 1
    fi
    transmission_storage_real_root=$(pwd -P) || {
        transmission_start_fail "cannot resolve managed storage target"
        return 1
    }
    if [ "$transmission_storage_real_root" != "$transmission_storage_target" ]; then
        transmission_start_fail "managed storage target resolves through another path: $transmission_storage_target"
        return 1
    fi

    # Opening '.' pins the exact directory inode. The daemon inherits this
    # non-CLOEXEC fd across its normal daemon fork; all later paths use it.
    if ! exec 8< .; then
        transmission_start_fail "cannot pin managed storage directory"
        return 1
    fi
    transmission_fd_identity=$(stat -L -c '%d:%i' /proc/self/fd/8) || {
        transmission_start_fail "cannot stat pinned storage directory"
        return 1
    }
    transmission_path_identity=$(stat -L -c '%d:%i' "$transmission_storage_target") || {
        transmission_start_fail "managed storage target disappeared while pinning"
        return 1
    }
    if [ "$transmission_fd_identity" != "$transmission_path_identity" ] ||
       [ "$(readlink "$transmission_storage_root")" != "$transmission_storage_target" ]; then
        transmission_start_fail "managed storage target changed while pinning"
        return 1
    fi

    DIR_LINK="/proc/self/fd/8/."
    TRANSMISSION_STORAGE_REAL_ROOT="$transmission_storage_real_root"
    return 0
}

transmission_require_dir()
{
	# Storage volumes can contain attacker-controlled directory entries. Never
	# follow a config/download path symlink as root before chown/chmod or writes.
	if [ -L "$1" ]; then
		transmission_start_fail "required directory is a symlink: $1"
		return 1
	fi
	if [ ! -d "$1" ]; then
		if ! mkdir -p "$1" || [ -L "$1" ] || [ ! -d "$1" ]; then
			transmission_start_fail "cannot create required directory: $1"
			return 1
		fi
	fi
	return 0
}

# Pin the volume parent while selecting a sibling Downloads directory.
transmission_pin_volume_root()
{
	transmission_volume_real_root=${TRANSMISSION_STORAGE_REAL_ROOT%/transmission}
	if [ -z "$transmission_volume_real_root" ] ||
	   [ "$transmission_volume_real_root" = "$TRANSMISSION_STORAGE_REAL_ROOT" ]; then
		return 1
	fi
	transmission_volume_status=0
	if cd -P "$transmission_volume_real_root"; then
		transmission_volume_canonical=$(pwd -P) || transmission_volume_status=1
		[ "$transmission_volume_canonical" = "$transmission_volume_real_root" ] || transmission_volume_status=1
	else
		transmission_volume_status=1
	fi
	if [ "$transmission_volume_status" -eq 0 ]; then
		if exec 4< . 2>/dev/null; then transmission_volume_opened=1; else transmission_volume_opened=0; transmission_volume_status=1; fi
	else
		transmission_volume_opened=0
	fi
	if [ "$transmission_volume_status" -eq 0 ]; then
		transmission_volume_fd_id=$(stat -L -c '%d:%i' /proc/self/fd/4 2>/dev/null) || transmission_volume_status=1
		transmission_volume_path_id=$(stat -L -c '%d:%i' "$transmission_volume_real_root" 2>/dev/null) || transmission_volume_status=1
		transmission_root_fd_id=$(stat -L -c '%d:%i' /proc/self/fd/8 2>/dev/null) || transmission_volume_status=1
		transmission_root_child_id=$(stat -L -c '%d:%i' /proc/self/fd/4/transmission 2>/dev/null) || transmission_volume_status=1
		if [ "$transmission_volume_status" -eq 0 ]; then
			[ "$transmission_volume_fd_id" = "$transmission_volume_path_id" ] || transmission_volume_status=1
			[ "$transmission_root_fd_id" = "$transmission_root_child_id" ] || transmission_volume_status=1
			[ "${transmission_volume_fd_id%%:*}" = "${transmission_root_fd_id%%:*}" ] || transmission_volume_status=1
		fi
	fi
	if ! cd "$DIR_LINK"; then transmission_volume_status=1; fi
	if [ "$transmission_volume_status" -ne 0 ]; then
		[ "$transmission_volume_opened" -eq 0 ] || exec 4<&-
		transmission_start_fail "cannot safely pin managed volume parent"
		return 1
	fi
	return 0
}

# Pin a direct child directory by canonical path, inode identity and device.
# fd 8 is the service root; fd 4 is the temporary volume parent.
transmission_pin_storage_directory()
{
	transmission_pin_path="$1"
	transmission_pin_expected="$2"
	transmission_pin_fd="$3"
	transmission_pin_parent="$4"
	case "$transmission_pin_fd:$transmission_pin_parent" in
		5:8|6:8|6:4|7:8|9:8) ;;
		*) return 1 ;;
	esac
	if [ -L "$transmission_pin_path" ]; then return 1; fi
	if [ ! -d "$transmission_pin_path" ]; then
		[ -e "$transmission_pin_path" ] && return 1
		if ! mkdir "$transmission_pin_path"; then
			[ ! -L "$transmission_pin_path" ] && [ -d "$transmission_pin_path" ] || return 1
		fi
	fi
	transmission_pin_status=0
	transmission_pin_opened=0
	if cd -P "$transmission_pin_path"; then
		transmission_pin_canonical=$(pwd -P) || transmission_pin_status=1
		[ "$transmission_pin_canonical" = "$transmission_pin_expected" ] || transmission_pin_status=1
	else
		transmission_pin_status=1
	fi
	if [ "$transmission_pin_status" -eq 0 ]; then
		case "$transmission_pin_fd" in
			5) if exec 5< . 2>/dev/null; then transmission_pin_opened=1; else transmission_pin_status=1; fi ;;
			6) if exec 6< . 2>/dev/null; then transmission_pin_opened=1; else transmission_pin_status=1; fi ;;
			7) if exec 7< . 2>/dev/null; then transmission_pin_opened=1; else transmission_pin_status=1; fi ;;
			9) if exec 9< . 2>/dev/null; then transmission_pin_opened=1; else transmission_pin_status=1; fi ;;
		esac
	fi
	if [ "$transmission_pin_status" -eq 0 ]; then
		transmission_pin_fd_id=$(stat -L -c '%d:%i' "/proc/self/fd/$transmission_pin_fd" 2>/dev/null) || transmission_pin_status=1
		transmission_pin_path_id=$(stat -L -c '%d:%i' "$transmission_pin_path" 2>/dev/null) || transmission_pin_status=1
		transmission_pin_parent_id=$(stat -L -c '%d:%i' "/proc/self/fd/$transmission_pin_parent" 2>/dev/null) || transmission_pin_status=1
		if [ "$transmission_pin_status" -eq 0 ]; then
			[ "$transmission_pin_fd_id" = "$transmission_pin_path_id" ] || transmission_pin_status=1
			[ "${transmission_pin_fd_id%%:*}" = "${transmission_pin_parent_id%%:*}" ] || transmission_pin_status=1
		fi
	fi
	if ! cd "$DIR_LINK"; then transmission_pin_status=1; fi
	if [ "$transmission_pin_status" -eq 0 ]; then
		if [ -L "$transmission_pin_path" ] || [ ! -d "$transmission_pin_path" ]; then
			transmission_pin_status=1
		else
			transmission_pin_recheck=$(stat -L -c '%d:%i' "$transmission_pin_path" 2>/dev/null) || transmission_pin_status=1
			[ "$transmission_pin_recheck" = "$transmission_pin_fd_id" ] || transmission_pin_status=1
		fi
	fi
	if [ "$transmission_pin_status" -ne 0 ]; then
		if [ "$transmission_pin_opened" -eq 1 ]; then
			case "$transmission_pin_fd" in 5) exec 5<&- ;; 6) exec 6<&- ;; 7) exec 7<&- ;; 9) exec 9<&- ;; esac
		fi
		return 1
	fi
	return 0
}

transmission_pin_start_directories()
{
	if ! transmission_pin_volume_root; then return 1; fi
	transmission_config_path="${DIR_LINK}/config"
	if ! transmission_pin_storage_directory "$transmission_config_path" "${TRANSMISSION_STORAGE_REAL_ROOT}/config" 5 8; then
		exec 4<&-
		transmission_start_fail "cannot safely pin config directory"
		return 1
	fi
	DIR_CFG="/proc/self/fd/5/."

	transmission_sibling_downloads="/proc/self/fd/4/Downloads"
	if [ -L "$transmission_sibling_downloads" ]; then
		exec 5<&-; exec 4<&-
		transmission_start_fail "refusing symlinked sibling Downloads directory"
		return 1
	elif [ -d "$transmission_sibling_downloads" ]; then
		transmission_download_path="$transmission_sibling_downloads"
		transmission_download_expected="${transmission_volume_real_root}/Downloads"
		transmission_download_parent=4
	else
		transmission_download_path="${DIR_LINK}/downloads"
		transmission_download_expected="${TRANSMISSION_STORAGE_REAL_ROOT}/downloads"
		transmission_download_parent=8
	fi
	if ! transmission_pin_storage_directory "$transmission_download_path" "$transmission_download_expected" 6 "$transmission_download_parent"; then
		exec 5<&-; exec 4<&-
		transmission_start_fail "cannot safely pin downloads directory"
		return 1
	fi
	DIR_DL1="/proc/self/fd/6/."

	if ! transmission_pin_storage_directory "${DIR_LINK}/incomplete" "${TRANSMISSION_STORAGE_REAL_ROOT}/incomplete" 7 8; then
		exec 6<&-; exec 5<&-; exec 4<&-
		transmission_start_fail "cannot safely pin incomplete directory"
		return 1
	fi
	DIR_DL2="/proc/self/fd/7/."

	if ! transmission_pin_storage_directory "${DIR_LINK}/watch" "${TRANSMISSION_STORAGE_REAL_ROOT}/watch" 9 8; then
		exec 7<&-; exec 6<&-; exec 5<&-; exec 4<&-
		transmission_start_fail "cannot safely pin watch directory"
		return 1
	fi
	DIR_DL3="/proc/self/fd/9/."
	exec 4<&-
	return 0
}



# Count command-line option tokens by their NUL-delimited prefix.
# The output is consumed by transmission_process_cmdline_matches below.
transmission_cmdline_count_option_prefix()
{
	transmission_cmdline_option_prefix="00$1"
	transmission_cmdline_option_rest="$transmission_identity_cmdline_hex"
	transmission_cmdline_option_count=0
	while :; do
		case "$transmission_cmdline_option_rest" in
			*"$transmission_cmdline_option_prefix"*) ;;
			*) break ;;
		esac
		transmission_cmdline_option_rest=${transmission_cmdline_option_rest#*"$transmission_cmdline_option_prefix"}
		transmission_cmdline_option_count=$((transmission_cmdline_option_count + 1))
		case "$transmission_cmdline_option_rest" in
			*00*) transmission_cmdline_option_rest=${transmission_cmdline_option_rest#*00} ;;
			*) break ;;
		esac
	done
}

# Bind the service identity to its config, log and pidfile arguments as well as
# its executable. Process command-line options are not merely descriptive:
# Transmission 3.00's getConfigDir() selects the first -g, while parse_args()
# applies later -w, -e and -x values to the live session. A matching pinned
# option anywhere in argv is therefore insufficient.
# Procfs cmdline is NUL-delimited; hex keeps argument boundaries exact without
# relying on shell word splitting or embedded text.
# Return 1 when the PID vanished, 2 when cmdline is unreadable, and 3 when a
# live process has a different launch contract.
transmission_process_cmdline_matches()
{
	transmission_cmdline_pid="$1"
	transmission_cmdline_root="${TRANSMISSION_PROC_ROOT:-/proc}"
	transmission_cmdline_dir="$transmission_cmdline_root/$transmission_cmdline_pid"
	transmission_cmdline_path="$transmission_cmdline_dir/cmdline"
	[ -r "$transmission_cmdline_path" ] || {
		[ -d "$transmission_cmdline_dir" ] && return 2
		return 1
	}
	# Use the BusyBox hexdump applet shipped by the firmware. The image does
	# not include the separate od applet used on the host during development.
	transmission_cmdline_dump=$(hexdump -v -e '1/1 "%02x"' "$transmission_cmdline_path" 2>/dev/null) || {
		[ -d "$transmission_cmdline_dir" ] && return 2
		return 1
	}
	transmission_identity_cmdline_hex=$(printf '%s' "$transmission_cmdline_dump" | tr -d ' 
') || return 2
	[ -n "$transmission_identity_cmdline_hex" ] || return 3

	# Require exactly one config-dir, logfile and pid-file option across their
	# short and long aliases. This rejects both an earlier -g that changes the
	# selected config root and later options that redirect logs or the pidfile.
	transmission_cmdline_count_option_prefix "2d67"
	transmission_config_option_count=$transmission_cmdline_option_count
	transmission_cmdline_count_option_prefix "2d2d636f6e6669672d646972"
	transmission_config_option_count=$((transmission_config_option_count + transmission_cmdline_option_count))
	[ "$transmission_config_option_count" -eq 1 ] || return 3

	transmission_cmdline_count_option_prefix "2d65"
	transmission_log_option_count=$transmission_cmdline_option_count
	transmission_cmdline_count_option_prefix "2d2d6c6f6766696c65"
	transmission_log_option_count=$((transmission_log_option_count + transmission_cmdline_option_count))
	[ "$transmission_log_option_count" -eq 1 ] || return 3

	transmission_cmdline_count_option_prefix "2d78"
	transmission_pid_option_count=$transmission_cmdline_option_count
	transmission_cmdline_count_option_prefix "2d2d7069642d66696c65"
	transmission_pid_option_count=$((transmission_pid_option_count + transmission_cmdline_option_count))
	[ "$transmission_pid_option_count" -eq 1 ] || return 3

	# The storage manager pins only the configured roots. Reject command-line
	# overrides that can redirect downloaded data, incomplete data or watch
	# input outside those roots, including their long/short aliases.
	transmission_cmdline_count_option_prefix "2d77"
	transmission_download_option_count=$transmission_cmdline_option_count
	transmission_cmdline_count_option_prefix "2d2d646f776e6c6f61642d646972"
	transmission_download_option_count=$((transmission_download_option_count + transmission_cmdline_option_count))
	[ "$transmission_download_option_count" -eq 0 ] || return 3

	transmission_cmdline_count_option_prefix "2d63"
	transmission_watch_option_count=$transmission_cmdline_option_count
	transmission_cmdline_count_option_prefix "2d2d77617463682d646972"
	transmission_watch_option_count=$((transmission_watch_option_count + transmission_cmdline_option_count))
	[ "$transmission_watch_option_count" -eq 0 ] || return 3

	transmission_cmdline_count_option_prefix "2d2d696e636f6d706c6574652d646972"
	[ "$transmission_cmdline_option_count" -eq 0 ] || return 3
	transmission_cmdline_count_option_prefix "2d2d6e6f2d696e636f6d706c6574652d646972"
	[ "$transmission_cmdline_option_count" -eq 0 ] || return 3

	# Each required option must be immediately followed by the expected,
	# NUL-terminated value; the exact sequence also rejects attached-value forms.
	case "$transmission_identity_cmdline_hex" in *"002d67002f70726f632f73656c662f66642f352f2e00"*) ;; *) return 3 ;; esac
	case "$transmission_identity_cmdline_hex" in *"002d65002f70726f632f73656c662f66642f3300"*) ;; *) return 3 ;; esac
	case "$transmission_identity_cmdline_hex" in *"002d78002f70726f632f73656c662f66642f352f2e2f7472616e736d697373696f6e2e70696400"*) ;; *) return 3 ;; esac
	return 0
}

# Match Transmission only when its procfs executable and start time agree.
# Linux truncates TASK_COMM_LEN to 15 bytes ("transmission-da").
transmission_proc_stat()
{
	transmission_stat_pid="$1"
	transmission_stat_root="${TRANSMISSION_PROC_ROOT:-/proc}"
	transmission_stat_dir="$transmission_stat_root/$transmission_stat_pid"
	[ -d "$transmission_stat_dir" ] || return 1
	if IFS= read -r transmission_stat_line < "$transmission_stat_dir/stat"; then
		:
	else
		[ -d "$transmission_stat_dir" ] && return 2
		return 1
	fi
	case "$transmission_stat_line" in
		"$transmission_stat_pid ("*) ;;
		*) return 2 ;;
	esac
	transmission_stat_comm=${transmission_stat_line#*(}
	transmission_stat_comm=${transmission_stat_comm%)*}
	transmission_stat_fields=${transmission_stat_line##*) }
	if [ "${IFS+x}" = x ]; then
		transmission_stat_ifs_set=1
		transmission_stat_saved_ifs=$IFS
	else
		transmission_stat_ifs_set=0
	fi
	case "$-" in *f*) transmission_stat_glob_disabled=1 ;; *) transmission_stat_glob_disabled=0 ;; esac
	set -f
	IFS=' '
	set -- $transmission_stat_fields
	if [ "$transmission_stat_ifs_set" -eq 1 ]; then
		IFS=$transmission_stat_saved_ifs
	else
		unset IFS
	fi
	[ "$transmission_stat_glob_disabled" -eq 1 ] || set +f
	[ "$#" -ge 20 ] || return 2
	transmission_stat_state="$1"
	transmission_stat_start_time="${20}"
	case "$transmission_stat_state" in
		R|S|D|Z|T|t|X|x|K|W|P|I) ;;
		*) return 2 ;;
	esac
	case "$transmission_stat_start_time" in ''|*[!0-9]*) return 2 ;; esac
	case "$transmission_stat_start_time" in *[!0]*) ;; *) return 2 ;; esac
	case "$transmission_stat_state" in Z|X|x) return 1 ;; esac
	return 0
}

# Resolve the currently managed config directory to an inode identity.
# The daemon inherits fd 5 for this exact directory; binary identity alone
# would also accept a manually launched Transmission instance on another root.
transmission_process_config_dir_identity()
{
	transmission_config_identity_path="${DIR_LINK}/config"
	[ -n "$DIR_LINK" ] && [ ! -L "$transmission_config_identity_path" ] &&
		[ -d "$transmission_config_identity_path" ] || return 2
	transmission_expected_config_dir_identity=$(stat -L -c '%d:%i' "$transmission_config_identity_path" 2>/dev/null) || return 2
	case "$transmission_expected_config_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	return 0
}

# Identity status: 0=exact executable/start-time, 1=absent or zombie,
# 2=unreadable procfs or changed PID generation, 3=definite nonmatching image.
transmission_process_identity_matches()
{
	transmission_identity_pid="$1"
	transmission_identity_required_start="$2"
	transmission_identity_root="${TRANSMISSION_PROC_ROOT:-/proc}"
	case "$transmission_identity_pid" in ''|0*|*[!0-9]*) return 1 ;; esac
	transmission_identity_dir="$transmission_identity_root/$transmission_identity_pid"
	transmission_proc_stat "$transmission_identity_pid"
	transmission_identity_stat_status=$?
	[ "$transmission_identity_stat_status" -eq 0 ] || return "$transmission_identity_stat_status"
	case "$transmission_stat_comm" in
		transmission-da|transmission-daemon) ;;
		*) return 3 ;;
	esac
	if [ -z "$transmission_expected_exe" ]; then
		transmission_expected_exe=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	fi
	transmission_actual_exe=$(stat -L -c '%d:%i' "$transmission_identity_dir/exe" 2>/dev/null) || {
		[ -d "$transmission_identity_dir" ] && return 2
		return 1
	}
	[ "$transmission_actual_exe" = "$transmission_expected_exe" ] || return 3

	# fd 5 is pinned to DIR_LINK/config before start-stop-daemon launches the
	# daemon. Compare its inode, not just the argv spelling: another instance
	# using the same binary from a different config root is not our service.
	if [ -z "$transmission_expected_config_dir_identity" ]; then
		transmission_process_config_dir_identity || return 2
	fi
	transmission_identity_config_fd="$transmission_identity_dir/fd/5"
	[ -L "$transmission_identity_config_fd" ] || {
		[ -d "$transmission_identity_dir" ] && return 3
		return 1
	}
	transmission_actual_config_dir_identity=$(stat -L -c '%d:%i' "$transmission_identity_config_fd" 2>/dev/null) || {
		[ -d "$transmission_identity_dir" ] && return 2
		return 1
	}
	case "$transmission_actual_config_dir_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	[ "$transmission_actual_config_dir_identity" = "$transmission_expected_config_dir_identity" ] || return 3
	transmission_process_cmdline_matches "$transmission_identity_pid" || return $?
	transmission_identity_initial_cmdline_hex="$transmission_identity_cmdline_hex"

	# /proc/PID/stat and /proc/PID/exe are independent reads. Revalidate the
	# start_time after resolving the executable before accepting this identity.
	transmission_identity_initial_start_time="$transmission_stat_start_time"
	if transmission_proc_stat "$transmission_identity_pid"; then
		:
	else
		transmission_identity_recheck_status=$?
		return "$transmission_identity_recheck_status"
	fi
	case "$transmission_stat_comm" in
		transmission-da|transmission-daemon) ;;
		*) return 3 ;;
	esac
	[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ] || return 2

	# Re-read both identity-bearing handles after the PID-generation check.
	# This catches same-PID exec changes and config-fd replacement as well as
	# a PID recycled while the procfs observations were in progress.
	transmission_identity_final_exe=$(stat -L -c '%d:%i' "$transmission_identity_dir/exe" 2>/dev/null) || {
		[ -d "$transmission_identity_dir" ] && return 2
		return 1
	}
	[ "$transmission_identity_final_exe" = "$transmission_actual_exe" ] || return 3
	transmission_identity_final_config_dir_identity=$(stat -L -c '%d:%i' "$transmission_identity_config_fd" 2>/dev/null) || {
		[ -d "$transmission_identity_dir" ] && return 2
		return 1
	}
	[ "$transmission_identity_final_config_dir_identity" = "$transmission_actual_config_dir_identity" ] || return 3
	transmission_process_cmdline_matches "$transmission_identity_pid" || return $?
	[ "$transmission_identity_cmdline_hex" = "$transmission_identity_initial_cmdline_hex" ] || return 2
	if transmission_proc_stat "$transmission_identity_pid"; then
		:
	else
		transmission_identity_final_stat_status=$?
		return "$transmission_identity_final_stat_status"
	fi
	case "$transmission_stat_comm" in
		transmission-da|transmission-daemon) ;;
		*) return 3 ;;
	esac
	[ "$transmission_stat_start_time" = "$transmission_identity_initial_start_time" ] || return 2

	if [ -n "$transmission_identity_required_start" ] &&
	   [ "$transmission_stat_start_time" != "$transmission_identity_required_start" ]; then
		return 2
	fi
	transmission_identity_start_time="$transmission_stat_start_time"
	return 0
}

transmission_process_state_once()
{
	transmission_process_pids=
	transmission_process_root="${TRANSMISSION_PROC_ROOT:-/proc}"
	[ -d "$transmission_process_root" ] &&
		[ -r "$transmission_process_root" ] &&
		[ -x "$transmission_process_root" ] || return 2
	transmission_expected_config_dir_identity=
	transmission_process_config_dir_identity || return 2
	transmission_expected_config_dir_identity_initial="$transmission_expected_config_dir_identity"
	transmission_expected_exe=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	case "$transmission_expected_exe" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	transmission_numeric_found=0
	transmission_process_candidates=
	for transmission_proc_dir in "$transmission_process_root"/[0-9]*; do
		[ -d "$transmission_proc_dir" ] || continue
		transmission_proc_pid=${transmission_proc_dir##*/}
		case "$transmission_proc_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		transmission_numeric_found=1
		if transmission_process_identity_matches "$transmission_proc_pid" ""; then
			transmission_process_candidates="${transmission_process_candidates}${transmission_process_candidates:+ }$transmission_proc_pid:$transmission_identity_start_time"
		else
			transmission_identity_status=$?
			case "$transmission_identity_status" in
				1|3) ;; # Absent/zombie or a definite unrelated process.
				*) return 2 ;;
			esac
		fi
	done
	[ "$transmission_numeric_found" -eq 1 ] || return 2

	# Keep the public list empty until every saved generation has been checked
	# again after later procfs entries have completed their executable lookup.
	transmission_scan_verified_pids=
	for transmission_scan_entry in $transmission_process_candidates; do
		case "$transmission_scan_entry" in
			*:* )
				transmission_scan_pid=${transmission_scan_entry%%:*}
				transmission_scan_start=${transmission_scan_entry#*:}
				;;
			*) return 2 ;;
		esac
		case "$transmission_scan_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		case "$transmission_scan_start" in ''|*[!0-9]*) return 2 ;; esac
		transmission_scan_dir="$transmission_process_root/$transmission_scan_pid"
		if transmission_process_identity_matches "$transmission_scan_pid" "$transmission_scan_start"; then
			transmission_scan_verified_pids="${transmission_scan_verified_pids}${transmission_scan_verified_pids:+ }$transmission_scan_pid:$transmission_identity_start_time"
		else
			transmission_scan_identity_status=$?
			case "$transmission_scan_identity_status" in
				1|3)
					# The captured process exited or this PID now runs a
					# definitely unrelated image. Neither may enter the snapshot.
					continue
					;;
				2)
					[ -d "$transmission_scan_dir" ] || continue
					# A live PID with changed generation or unreadable identity
					# makes the whole snapshot UNKNOWN.
					return 2
					;;
				*) return 2 ;;
			esac
		fi
	done

	transmission_process_config_dir_identity || return 2
	[ "$transmission_expected_config_dir_identity" = "$transmission_expected_config_dir_identity_initial" ] || return 2
	transmission_expected_exe_after=$(stat -L -c '%d:%i' "$SVC_PATH" 2>/dev/null) || return 2
	[ "$transmission_expected_exe_after" = "$transmission_expected_exe" ] || return 2
	transmission_process_pids=$transmission_scan_verified_pids
	[ -n "$transmission_process_pids" ] && return 0
	return 1
}

transmission_process_state()
{
	if transmission_process_state_once; then
		return 0
	else
		transmission_process_state_status=$?
	fi
	case "$transmission_process_state_status" in
		1) transmission_process_state_once; return $? ;;
		*) return 2 ;;
	esac
}

transmission_wait_started()
{
	transmission_start_attempt=0
	while [ "$transmission_start_attempt" -lt 4 ]; do
		if transmission_process_state; then
			return 0
		else
			transmission_start_state=$?
		fi
		case "$transmission_start_state" in
			1) ;;
			*) return 2 ;;
		esac
		transmission_start_attempt=$((transmission_start_attempt + 1))
		[ "$transmission_start_attempt" -lt 4 ] || break
		sleep 1 || return 2
	done
	logger -t "$SVC_NAME" "launcher returned success but daemon did not appear" >/dev/null 2>&1 || true
	return 1
}

transmission_signal_identity()
{
	transmission_signal_name="$1"
	transmission_signal_pid="$2"
	transmission_signal_start="$3"
	case "$transmission_signal_name" in HUP|TERM|KILL|9) ;; *) return 2 ;; esac
	if transmission_process_identity_matches "$transmission_signal_pid" "$transmission_signal_start"; then
		:
	else
		transmission_signal_identity_status=$?
		case "$transmission_signal_identity_status" in
			1|3) return 0 ;; # The PID is absent or no longer the target image.
			*) return 2 ;;
		esac
	fi
	if kill "-$transmission_signal_name" "$transmission_signal_pid" >/dev/null 2>&1; then
		return 0
	else
		transmission_signal_status=$?
	fi
	if transmission_process_identity_matches "$transmission_signal_pid" "$transmission_signal_start"; then
		[ "$transmission_signal_status" -ne 0 ] || transmission_signal_status=1
		return "$transmission_signal_status"
	else
		transmission_signal_identity_status=$?
		case "$transmission_signal_identity_status" in
			1|3) return 0 ;; # The PID is absent or no longer the target image.
			*) return 2 ;;
		esac
	fi
}

transmission_signal_snapshot()
{
	transmission_snapshot_signal="$1"
	transmission_snapshot_pids="$2"
	for transmission_snapshot_entry in $transmission_snapshot_pids; do
		transmission_snapshot_pid=${transmission_snapshot_entry%%:*}
		transmission_snapshot_start=${transmission_snapshot_entry#*:}
		transmission_signal_identity "$transmission_snapshot_signal" \
			"$transmission_snapshot_pid" "$transmission_snapshot_start" || return $?
	done
	return 0
}

transmission_wait_stopped()
{
	transmission_wait_limit="$1"
	case "$transmission_wait_limit" in ''|*[!0-9]*) return 2 ;; esac
	transmission_wait_count=0
	while :; do
		if transmission_process_state; then
			transmission_wait_state=0
		else
			transmission_wait_state=$?
		fi
		case "$transmission_wait_state" in
			1) return 0 ;;
			0) ;;
			*) return 2 ;;
		esac
		[ "$transmission_wait_count" -lt "$transmission_wait_limit" ] || return 1
		sleep 1 || return 2
		transmission_wait_count=$((transmission_wait_count + 1))
	done
}

transmission_ensure_settings_durable()
{
	"$TRANSMISSION_FILE_OPS" ensure 5 settings.json 600
}

transmission_publish_settings_file()
{
	# Use the shared descriptor-relative publisher so file data is synced and
	# the directory entry is synced after atomic publication.
	if [ "$transmission_settings_present" -eq 0 ]; then
		if "$TRANSMISSION_FILE_OPS" create 5 settings.json 600 < "$CONFIG_TMP"; then
			:
		else
			transmission_settings_publish_status=$?
			# Only EEXIST can be a concurrent creator. In particular, do not
			# hide EIO/EINTR when publication became visible but is not durable.
			if [ "$transmission_settings_publish_status" -ne 17 ] ||
			   ! "$TRANSMISSION_FILE_OPS" exists 5 settings.json; then
				return "$transmission_settings_publish_status"
			fi
			if transmission_ensure_settings_durable; then
				:
			else
				transmission_settings_publish_status=$?
				return "$transmission_settings_publish_status"
			fi
		fi
	else
		if "$TRANSMISSION_FILE_OPS" publish 5 settings.json 600 < "$CONFIG_TMP"; then
			:
		else
			return $?
		fi
	fi

	[ -s "$CONFIG_FILE" ] || return 1
	if ! rm -f "$CONFIG_TMP"; then
		return 1
	fi
	CONFIG_TMP=""
	CONFIG_TMP_OWNED=0
	return 0
}

# A detached launcher may return before its process becomes visible in procfs.
# Stop a late child without allowing cleanup failure to mask readiness failure.
transmission_start_rollback()
{
	transmission_rollback_primary_status="$1"
	transmission_rollback_cleanup_status=0
	transmission_rollback_grace_unknown=0
	transmission_rollback_final_state=2

	# A detached daemon can become visible just after the first stop sees
	# ABSENT. Keep a bounded grace window under the lifecycle lock.
	if func_stop; then
		:
	else
		transmission_rollback_initial_stop_status=$?
		transmission_rollback_cleanup_status=$transmission_rollback_initial_stop_status
		[ "$transmission_rollback_initial_stop_status" -eq 2 ] &&
			transmission_rollback_grace_unknown=1
	fi

	transmission_rollback_attempt=0
	while [ "$transmission_rollback_attempt" -lt 3 ]; do
		if sleep 1; then
			:
		else
			transmission_rollback_wait_status=$?
			[ "$transmission_rollback_cleanup_status" -ne 0 ] ||
				transmission_rollback_cleanup_status=$transmission_rollback_wait_status
			transmission_rollback_grace_unknown=1
			transmission_rollback_final_state=2
			break
		fi

		if transmission_process_state; then
			transmission_rollback_probe_state=0
		else
			transmission_rollback_probe_state=$?
		fi
		case "$transmission_rollback_probe_state" in
			1)
				transmission_rollback_final_state=1
				;;
			0)
				# A late child is visible; stop its freshly verified identity.
				transmission_rollback_final_state=0
				if func_stop; then
					:
				else
					transmission_rollback_retry_stop_status=$?
					[ "$transmission_rollback_cleanup_status" -ne 0 ] ||
						transmission_rollback_cleanup_status=$transmission_rollback_retry_stop_status
					[ "$transmission_rollback_retry_stop_status" -eq 2 ] &&
						transmission_rollback_grace_unknown=1
				fi
				if transmission_process_state; then
					transmission_rollback_after_stop_state=0
				else
					transmission_rollback_after_stop_state=$?
				fi
				case "$transmission_rollback_after_stop_state" in
					1) transmission_rollback_final_state=1 ;;
					0) transmission_rollback_final_state=0 ;;
					*)
						transmission_rollback_final_state=2
						transmission_rollback_grace_unknown=1
						[ "$transmission_rollback_cleanup_status" -ne 0 ] ||
							transmission_rollback_cleanup_status=$transmission_rollback_after_stop_state
						;;
				esac
				;;
			*)
				transmission_rollback_final_state=2
				transmission_rollback_grace_unknown=1
				[ "$transmission_rollback_cleanup_status" -ne 0 ] ||
					transmission_rollback_cleanup_status=$transmission_rollback_probe_state
				;;
		esac
		transmission_rollback_attempt=$((transmission_rollback_attempt + 1))
	done

	# UNKNOWN is sticky: a later ABSENT sample cannot prove the whole window.
	if [ "$transmission_rollback_grace_unknown" -eq 0 ] &&
	   [ "$transmission_rollback_final_state" -eq 1 ]; then
		logger -t "$SVC_NAME" "Startup rollback confirmed daemon absence after grace window (stop status=$transmission_rollback_cleanup_status)" >/dev/null 2>&1 || true
	else
		logger -t "$SVC_NAME" "Startup rollback could not confirm daemon absence (status=$transmission_rollback_cleanup_status state=$transmission_rollback_final_state unknown=$transmission_rollback_grace_unknown)" >/dev/null 2>&1 || true
	fi
	return "$transmission_rollback_primary_status"
}

func_start()
{
	# Avoid treating an inherited environment variable as our cleanup target.
	CONFIG_TMP=""
	CONFIG_TMP_OWNED=0
	# Refuse duplicate launch on an exact executable identity; UNKNOWN is
	# never interpreted as a clean absence.
	if transmission_process_state; then
		return 0
	else
		tr_start_state=$?
	fi
	case "$tr_start_state" in
		1) ;;
		*) transmission_start_fail "cannot verify existing daemon identity"; return 2 ;;
	esac

	if transmission_require_executable; then
		:
	else
		tr_executable_status=$?
		echo "[FAILED]"
		return "$tr_executable_status"
	fi

	echo -n "Starting $SVC_NAME:."
	
	transmission_require_storage_root || return 1

	
	if tr_pport=$(nvram get_checked trmd_pport); then
		:
	else
		tr_nvram_status=$?
		transmission_start_fail "cannot read NVRAM setting trmd_pport (status=$tr_nvram_status)"
		return "$tr_nvram_status"
	fi
	if tr_rport=$(nvram get_checked trmd_rport); then
		:
	else
		tr_nvram_status=$?
		transmission_start_fail "cannot read NVRAM setting trmd_rport (status=$tr_nvram_status)"
		return "$tr_nvram_status"
	fi

	# Pin writable service directories only after required port settings have
	# been read successfully; failed NVRAM must not mutate storage paths.
	transmission_pin_start_directories || return 1

	# Transmission reopens settings.json during startup and shutdown. Lock the
	# pinned config directory before checking or generating that leaf so an
	# untrusted volume user cannot replace it between validation and open.
	if ! chmod 700 "$DIR_CFG"; then
		transmission_start_fail "cannot lock config directory"
		return 1
	fi
	transmission_config_mode=$(stat -L -c '%a' "$DIR_CFG") || {
		transmission_start_fail "cannot verify config directory permissions"
		return 1
	}
	if [ "$transmission_config_mode" != 700 ]; then
		transmission_start_fail "config directory is not private (mode=$transmission_config_mode)"
		return 1
	fi

	# Transmission 3.00 reopens these config-relative directories by pathname.
	# Lock the config tree to the daemon account before strict validation.
	# The permission walker changes each directory owner before scanning its
	# children, closing the media-owner race left by chmod 0700 alone.
	if [ "$SVC_ROOT" -eq 0 ]; then
		if ! /sbin/storage_tree_permissions 5 nobody -; then
			transmission_start_fail "cannot lock config tree ownership"
			return 1
		fi
	fi

	# Create the required private config directories without following symlinks.
	for transmission_private_dir in resume torrents blocklists; do
		if ! "$TRANSMISSION_FILE_OPS" ensure-dir 5 "$transmission_private_dir" 0700; then
			transmission_start_fail "unsafe or unavailable config subdirectory: $transmission_private_dir"
			return 1
		fi
	done

	# Transmission keeps reopening resume, torrent metadata and blocklist
	# leaves by pathname. Reject links and special nodes anywhere in the
	# existing config tree before reading settings or starting the daemon.
	if ! "$TRANSMISSION_TREE_PERMISSIONS" 5 - -; then
		transmission_start_fail "unsafe or unavailable config tree"
		return 1
	fi

	if ! chmod 777 "$DIR_DL3"; then
		transmission_start_fail "cannot set watch directory permissions"
		return 1
	fi
	

	
	# Generate default settings into a private same-directory file, then publish atomically.
	CONFIG_FILE="$DIR_CFG/settings.json"
	transmission_settings_present=0
	if "$TRANSMISSION_FILE_OPS" exists 5 settings.json; then
		transmission_settings_present=1
		if transmission_ensure_settings_durable; then
			:
		else
			transmission_settings_status=$?
			transmission_start_fail "cannot sync existing settings (status=$transmission_settings_status)"
			return "$transmission_settings_status"
		fi
	else
		transmission_settings_status=$?
		if [ "$transmission_settings_status" -ne 1 ]; then
			transmission_start_fail "settings leaf is unsafe or unreadable"
			return "$transmission_settings_status"
		fi
	fi
	if [ "$transmission_settings_present" -eq 0 ] || [ ! -s "$CONFIG_FILE" ]; then
		CONFIG_TMP="${CONFIG_FILE}.tmp.$$"
		CONFIG_TMP_OWNED=0
		if ! (umask 077; set -C; : > "$CONFIG_TMP") 2>/dev/null; then
			transmission_start_fail "cannot create private settings staging file"
			return 1
		fi
		CONFIG_TMP_OWNED=1
		if tr_user=$(nvram get_checked http_username); then
			:
		else
			tr_nvram_status=$?
			transmission_start_fail "cannot read NVRAM setting http_username (status=$tr_nvram_status)"
			return "$tr_nvram_status"
		fi
		if tr_pass=$(nvram get_checked http_passwd); then
			:
		else
			tr_nvram_status=$?
			transmission_start_fail "cannot read NVRAM setting http_passwd (status=$tr_nvram_status)"
			return "$tr_nvram_status"
		fi
		if ! "$SVC_PATH" -w "$DIR_DL1" --incomplete-dir "$DIR_DL2" -c "$DIR_DL3" --no-incomplete-dir -y -L 90 -l 30 --no-utp -M -t -u "$tr_user" -v "$tr_pass" -P "$tr_pport" -p "$tr_rport" -x /var/run/transmission.pid -d 2>"$CONFIG_TMP"; then
			transmission_start_fail "default settings generator failed"
			return 1
		fi
		if [ ! -s "$CONFIG_TMP" ] || ! grep -q '"umask": 18,' "$CONFIG_TMP"; then
			transmission_start_fail "default settings output is empty or lacks the expected umask"
			return 1
		fi
		if ! sed -i 's|"umask": 18,|"umask": 0,|g' "$CONFIG_TMP"; then
			transmission_start_fail "default settings transform failed"
			return 1
		fi
		if [ ! -s "$CONFIG_TMP" ] || ! grep -q '"umask": 0,' "$CONFIG_TMP"; then
			transmission_start_fail "default settings transform output is empty or has an invalid umask"
			return 1
		fi
		if transmission_publish_settings_file; then
			:
		else
			transmission_settings_publish_status=$?
			transmission_start_fail "default settings publication failed (status=$transmission_settings_publish_status)"
			return "$transmission_settings_publish_status"
		fi
	fi
	if ! "$TRANSMISSION_FILE_OPS" exists 5 settings.json || [ ! -s "$CONFIG_FILE" ]; then
		transmission_start_fail "published settings are missing, unsafe or empty"
		return 1
	fi
	
	svc_user=""
	
	# check start-stop-daemon stuff
	if [ $SVC_ROOT -eq 0 ] ; then
		if ! chmod 777 "${DIR_LINK}"; then
			transmission_start_fail "cannot set transmission storage directory permissions"
			return 1
		fi
		if ! /sbin/storage_tree_permissions 5 nobody -; then
			transmission_start_fail "cannot assign config directory ownership"
			return 1
		fi
		if ! /sbin/storage_tree_permissions 7 nobody -; then
			transmission_start_fail "cannot assign incomplete directory ownership"
			return 1
		fi
		if ! /sbin/storage_tree_permissions 6 - 777; then
			transmission_start_fail "cannot set download directory permissions"
			return 1
		fi
		svc_user=" -c nobody"
	fi
	
	if [ "$SVC_ROOT" -eq 0 ]; then
		transmission_file_owner=nobody
	else
		transmission_file_owner=current
	fi

	# The removable-media log leaf is untrusted. Open it relative to pinned
	# fd 8 without following symlinks, then let the daemon inherit that fd.
	if "$TRANSMISSION_FILE_OPS" exec-leaf 8 transmission.log "$transmission_file_owner" -- \
		start-stop-daemon -S -N $SVC_PRIORITY$svc_user -x "$SVC_PATH" -- \
		-g "$DIR_CFG" -P "$tr_pport" -p "$tr_rport" -e /proc/self/fd/3 -x "$DIR_CFG/transmission.pid" 0<&-; then
		if transmission_wait_started; then
			echo "[  OK  ]"
			# Logging is best-effort: the daemon is already running and ready.
			logger -t "$SVC_NAME" "daemon is started" >/dev/null 2>&1 || true
			return 0
		else
			transmission_readiness_status=$?
			echo "[FAILED]"
			transmission_start_rollback "$transmission_readiness_status"
			return "$transmission_readiness_status"
		fi
	else
		transmission_launch_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "daemon start command failed (status=$transmission_launch_status)" >/dev/null 2>&1 || true
		transmission_start_rollback "$transmission_launch_status"
		return "$transmission_launch_status"
	fi
}

func_restart()
{
	# Preflight before func_stop: the executable bit may have changed while
	# the still-running daemon continues to match its original inode.
	if transmission_require_executable; then
		:
	else
		tr_restart_executable_status=$?
		echo "[FAILED]"
		return "$tr_restart_executable_status"
	fi

	if func_stop; then
		:
	else
		tr_restart_stop_status=$?
		return "$tr_restart_stop_status"
	fi
	if func_start; then
		return 0
	else
		tr_restart_start_status=$?
		return "$tr_restart_start_status"
	fi
}

func_stop()
{
	if transmission_process_state; then
		tr_stop_state=0
	else
		tr_stop_state=$?
	fi
	case "$tr_stop_state" in
		1) return 0 ;;
		0) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot stop: daemon identity is unknown" >/dev/null 2>&1 || true; return 2 ;;
	esac
	tr_stop_snapshot="$transmission_process_pids"
	echo -n "Stopping $SVC_NAME:."

	if transmission_signal_snapshot TERM "$tr_stop_snapshot"; then
		:
	else
		tr_signal_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: TERM failed or process identity became unknown (status=$tr_signal_status)" >/dev/null 2>&1 || true
		return "$tr_signal_status"
	fi
	if transmission_wait_stopped 25; then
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
	if transmission_process_state; then
		tr_stop_snapshot="$transmission_process_pids"
	else
		tr_stop_state=$?
		[ "$tr_stop_state" -eq 1 ] && { echo "[  OK  ]"; return 0; }
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: daemon identity is unknown before SIGKILL" >/dev/null 2>&1 || true
		return 2
	fi
	if transmission_signal_snapshot 9 "$tr_stop_snapshot"; then
		:
	else
		tr_signal_status=$?
		echo "[FAILED]"
		logger -t "$SVC_NAME" "Cannot stop: SIGKILL failed or process identity became unknown (status=$tr_signal_status)" >/dev/null 2>&1 || true
		return "$tr_signal_status"
	fi
	if transmission_wait_stopped 2; then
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
	if transmission_process_state; then
		tr_reload_state=0
	else
		tr_reload_state=$?
	fi
	case "$tr_reload_state" in
		1) return 0 ;;
		0) ;;
		*) echo "[FAILED]"; logger -t "$SVC_NAME" "Cannot reload: daemon identity is unknown" >/dev/null 2>&1 || true; return 2 ;;
	esac
	tr_reload_snapshot="$transmission_process_pids"
	echo -n "Reload $SVC_NAME config:."
	tr_reload_status=0
	for tr_reload_entry in $tr_reload_snapshot; do
		tr_reload_pid=${tr_reload_entry%%:*}
		tr_reload_start=${tr_reload_entry#*:}
		if transmission_signal_identity HUP "$tr_reload_pid" "$tr_reload_start"; then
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


func_status()
{
	# Exit status is the tri-state identity contract: 0=managed daemon,
	# 1=confirmed absence, 2=an incomplete/unknown process inventory.
	transmission_process_state
}


case "${1:-}" in
status|start|stop|reload|restart)
	;;
*)
	echo "Usage: $0 {status|start|stop|reload|restart}"
	exit 1
	;;
esac

. /sbin/optware_lifecycle_lock.sh || {
	echo "Transmission lifecycle lock helper is unavailable" >&2
	exit 2
}
transmission_lifecycle_lock_file=/tmp/optware-lifecycle.lock
if ! optware_lifecycle_lock_enter_daemon_service "$transmission_lifecycle_lock_file"; then
	echo "Transmission lifecycle operation is busy or the shared lock is unavailable" >&2
	exit 2
fi

transmission_lifecycle_action_status=0
case "$1" in
status)
	func_status
	transmission_lifecycle_action_status=$?
	;;
start)
	func_start
	transmission_lifecycle_action_status=$?
	;;
stop)
	func_stop
	transmission_lifecycle_action_status=$?
	;;
reload)
	func_reload
	transmission_lifecycle_action_status=$?
	;;
restart)
	func_restart
	transmission_lifecycle_action_status=$?
	;;
esac
if ! optware_lifecycle_lock_leave_daemon_service; then
	echo "Transmission lifecycle lock release failed" >&2
	[ "$transmission_lifecycle_action_status" -ne 0 ] || transmission_lifecycle_action_status=2
fi
exit "$transmission_lifecycle_action_status"

