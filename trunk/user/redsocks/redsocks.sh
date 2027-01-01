#!/bin/bash
# Github: https://github.com/SuzukiHonoka
# Made by starx.

BINARY_NAME="redsocks"
BIN_DIR="/usr/bin"
STORAGE_DIR="/etc/storage"
#BINARY_PATH="$STORAGE_DIR/$BINARY_NAME/$BINARY_NAME"
BINARY_PATH="$BIN_DIR/$BINARY_NAME"
RED_SOCKS_PROC_ROOT="${RED_SOCKS_PROC_ROOT:-/proc}"
REDSOCKS_DIR="$STORAGE_DIR/$BINARY_NAME"
REDSOCKS_CONF="$REDSOCKS_DIR/$BINARY_NAME.conf"
CNZONE_FILE="$REDSOCKS_DIR/cn.zone"
CNZONE_URL="https://www.ipdeny.com/ipblocks/data/countries/cn.zone"
CHAIN_NAME="REDSOCKS"
SET_NAME="china"
LOCK="/tmp/set_lock"
MODE=false

SOCKS5_IP="192.168.31.99"
SOCKS5_PORT="10808"
REMOTE_IP="127.0.0.1"

ARG1=$1
ARG2=$2
ARG3=$3

func_redsocks(){
cd $REDSOCKS_DIR
$BINARY_PATH $REDSOCKS_CONF
}

func_save(){
/sbin/mtd_storage.sh save
}

# Capture PID, kernel start time and executable identity before signalling.
# /proc/PID/stat field 22 fences PID reuse; the executable link prevents a
# same-comm process from being mistaken for the configured Redsocks binary.
declare -a redsocks_pids=()
declare -A redsocks_identity_start=()

redsocks_read_stat_identity()
{
	local pid="$1" stat_line stat_fields_raw
	local -a stat_fields
	case "$pid" in ''|0*|*[!0-9]*) return 2 ;; esac
	[ "${#pid}" -le 10 ] || return 2
	if ! IFS= read -r stat_line < "$RED_SOCKS_PROC_ROOT/$pid/stat"; then
		[ -d "$RED_SOCKS_PROC_ROOT/$pid" ] && return 2
		return 1
	fi
	if [[ ! "$stat_line" =~ ^([0-9]+)\ \((.*)\)\ (.*)$ ]]; then return 2; fi
	[ "${BASH_REMATCH[1]}" = "$pid" ] || return 2
	redsocks_stat_comm=${BASH_REMATCH[2]}
	stat_fields_raw=${BASH_REMATCH[3]}
	read -r -a stat_fields <<< "$stat_fields_raw"
	[ "${#stat_fields[@]}" -ge 20 ] || return 2
	case "${stat_fields[0]}" in R|S|D|Z|T|t|X|x|K|W|P|I) ;; *) return 2 ;; esac
	case "${stat_fields[19]}" in
		''|*[!0-9]*) return 2 ;;
		*[1-9]*) ;;
		*) return 2 ;;
	esac
	redsocks_stat_state="${stat_fields[0]}"
	redsocks_stat_start_time="${stat_fields[19]}"
	return 0
}

redsocks_read_identity()
{
	local pid="$1" expected_exe actual_exe final_exe first_comm first_state first_start status
	redsocks_read_stat_identity "$pid"
	status=$?
	[ "$status" -eq 0 ] || return "$status"
	first_comm="$redsocks_stat_comm"
	first_state="$redsocks_stat_state"
	first_start="$redsocks_stat_start_time"
	case "$first_state" in Z|X|x) return 1 ;; esac
	[ "$first_comm" = "$BINARY_NAME" ] || return 2
	expected_exe=$(readlink -f "$BINARY_PATH" 2>/dev/null) || return 2
	actual_exe=$(readlink "$RED_SOCKS_PROC_ROOT/$pid/exe" 2>/dev/null) || {
		[ -d "$RED_SOCKS_PROC_ROOT/$pid" ] && return 2
		return 1
	}
	[ "$actual_exe" = "$expected_exe" ] ||
		[ "$actual_exe" = "$expected_exe (deleted)" ] || return 2
	# stat and exe are separate procfs reads. Reject a PID recycled while
	# collecting identity instead of combining metadata from two processes.
	redsocks_read_stat_identity "$pid"
	status=$?
	[ "$status" -eq 0 ] || return "$status"
	[ "$redsocks_stat_comm" = "$first_comm" ] &&
		[ "$redsocks_stat_start_time" = "$first_start" ] || return 2
	case "$redsocks_stat_state" in Z|X|x) return 1 ;; esac

	# start_time does not change across execve(). Re-read /proc/PID/exe after
	# the generation check and require it to match the image sampled above.
	final_exe=$(readlink "$RED_SOCKS_PROC_ROOT/$pid/exe" 2>/dev/null) || {
		[ -d "$RED_SOCKS_PROC_ROOT/$pid" ] && return 2
		return 1
	}
	[ "$final_exe" = "$actual_exe" ] || return 2

	# Also bracket that last executable observation with a fresh generation
	# read so same-binary PID reuse cannot inherit the earlier start_time.
	redsocks_read_stat_identity "$pid"
	status=$?
	[ "$status" -eq 0 ] || return "$status"
	[ "$redsocks_stat_comm" = "$first_comm" ] &&
		[ "$redsocks_stat_start_time" = "$first_start" ] || return 2
	case "$redsocks_stat_state" in Z|X|x) return 1 ;; esac
	redsocks_identity_start_time="$first_start"
	return 0
}


# Revalidate the complete candidate set only after every initial candidate has
# been inspected. A later PID's procfs reads can overlap reuse of an earlier
# PID; keep the public snapshot empty until all saved generations still match.
redsocks_validate_candidates()
{
	local candidate pid saved_start status
	local -a verified_pids=()
	local -A verified_starts=()

	redsocks_pids=()
	redsocks_identity_start=()
	for candidate in "$@"; do
		case "$candidate" in
			*:* )
				pid=${candidate%%:*}
				saved_start=${candidate#*:}
				;;
			*) return 2 ;;
		esac
		case "$pid" in ''|0*|1|*[!0-9]*) return 2 ;; esac
		[ "${#pid}" -le 10 ] || return 2
		case "$saved_start" in ''|*[!0-9]*) return 2 ;; esac

		if redsocks_read_identity "$pid"; then
			[ "$redsocks_identity_start_time" = "$saved_start" ] || {
				redsocks_pids=()
				redsocks_identity_start=()
				return 2
			}
			verified_pids+=("$pid")
			verified_starts["$pid"]="$redsocks_identity_start_time"
		else
			status=$?
			[ -d "$RED_SOCKS_PROC_ROOT/$pid" ] || continue
			case "$status" in
				1)
					case "$redsocks_stat_state" in Z|X|x) continue ;; esac
					;;
			esac
			return 2
		fi
	done

	redsocks_pids=( "${verified_pids[@]}" )
	for pid in "${verified_pids[@]}"; do
		redsocks_identity_start["$pid"]="${verified_starts[$pid]}"
	done
	[ "${#redsocks_pids[@]}" -gt 0 ] && return 0
	return 1
}


# pidof status 1 is ambiguous on BusyBox. Confirm absence from a complete
# procfs snapshot before allowing a new daemon to start or a stop to succeed.
redsocks_procfs_state()
{
	local pid proc_dir proc_listing numeric_found=0 status postscan_output
	local candidate_start
	local -a candidate_ids=()
	local -A seen_pids=()

	redsocks_pids=()
	redsocks_identity_start=()
	[ -d "$RED_SOCKS_PROC_ROOT" ] &&
		[ -r "$RED_SOCKS_PROC_ROOT" ] &&
		[ -x "$RED_SOCKS_PROC_ROOT" ] || return 2
	proc_listing=$(ls -1 "$RED_SOCKS_PROC_ROOT" 2>/dev/null) || return 2
	[ -n "$proc_listing" ] || return 2

	while IFS= read -r pid; do
		case "$pid" in
			''|*[!0-9]*) continue ;;
			0*) return 2 ;;
		esac
		proc_dir="$RED_SOCKS_PROC_ROOT/$pid"
		[ -d "$proc_dir" ] || continue
		numeric_found=1

		if redsocks_read_stat_identity "$pid"; then
			status=0
		else
			status=$?
		fi
		case "$status" in
			0) ;;
			1) continue ;;
			*)
				[ -d "$proc_dir" ] || continue
				return 2
				;;
		esac
		case "$redsocks_stat_state" in Z|X|x) continue ;; esac
		[ "$redsocks_stat_comm" = "$BINARY_NAME" ] || continue

		if redsocks_read_identity "$pid"; then
			status=0
		else
			status=$?
		fi
		case "$status" in
			0)
				[ -z "${seen_pids[$pid]+present}" ] || return 2
				seen_pids["$pid"]=1
				candidate_start="$redsocks_identity_start_time"
				candidate_ids+=("$pid:$candidate_start")
				;;
			1) continue ;;
			*)
				[ -d "$proc_dir" ] || continue
				return 2
				;;
		esac
	done <<EOF
$proc_listing
EOF

	[ "$numeric_found" -eq 1 ] || return 2
	if [ "${#candidate_ids[@]}" -gt 0 ]; then
		if redsocks_validate_candidates "${candidate_ids[@]}"; then
			return 0
		else
			status=$?
			[ "$status" -eq 1 ] || return 2
		fi
	fi

	# Close the start race, including candidates that vanished during the
	# second pass: ABSENT is valid only when a fresh pidof also proves absence.
	if postscan_output=$(pidof "$BINARY_NAME" 2>/dev/null); then
		return 2
	else
		status=$?
	fi
	[ "$status" -eq 1 ] && [ -z "$postscan_output" ] && return 1
	return 2
}

redsocks_process_state()
{
	local pid status candidate_start
	local -a parsed_pids=() candidate_ids=()
	local -A seen_pids=()

	redsocks_pids=()
	redsocks_identity_start=()
	if redsocks_pid_output=$(pidof "$BINARY_NAME" 2>/dev/null); then
		redsocks_pid_status=0
	else
		redsocks_pid_status=$?
	fi
	case "$redsocks_pid_status" in
	0)
		[ -n "$redsocks_pid_output" ] || return 2
		case "$redsocks_pid_output" in *[!0123456789\ ]*) return 2 ;; esac
		read -r -a parsed_pids <<< "$redsocks_pid_output"
		[ "${#parsed_pids[@]}" -gt 0 ] || return 2
		for pid in "${parsed_pids[@]}"; do
			case "$pid" in ''|0*|1|*[!0-9]*) return 2 ;; esac
			[ "${#pid}" -le 10 ] || return 2
			[ -z "${seen_pids[$pid]+present}" ] || return 2
			seen_pids["$pid"]=1
			redsocks_read_identity "$pid"
			status=$?
			[ "$status" -eq 0 ] || return 2
			candidate_start="$redsocks_identity_start_time"
			candidate_ids+=("$pid:$candidate_start")
		done
		if redsocks_validate_candidates "${candidate_ids[@]}"; then
			return 0
		else
			status=$?
		fi
		# pidof initially claimed a live candidate; if it vanished while the
		# full set was being revalidated, keep this sample UNKNOWN and retry on
		# the next lifecycle poll rather than authorizing a new start/cleanup.
		return 2
		;;
	1)
		[ -z "$redsocks_pid_output" ] || return 2
		redsocks_procfs_state
		return $?
		;;
	*) return 2 ;;
	esac
}

# Only signal members of func_stop's original PID/start-time snapshot. A
# replacement daemon or recycled PID makes the stop UNKNOWN rather than
# allowing a name-wide killall to hit an unrelated process.
redsocks_signal_snapshot()
{
	local requested_signal="$1" pid status
	if redsocks_process_state; then
		:
	else
		status=$?
		[ "$status" -eq 1 ] && return 0
		return 2
	fi
	for pid in "${redsocks_pids[@]}"; do
		[ -n "${redsocks_target_start[$pid]+present}" ] || return 2
		[ "${redsocks_identity_start[$pid]}" = "${redsocks_target_start[$pid]}" ] || return 2
	done
	for pid in "${redsocks_pids[@]}"; do
		redsocks_read_identity "$pid" || return 2
		[ "$redsocks_identity_start_time" = "${redsocks_target_start[$pid]}" ] || return 2
		kill "-$requested_signal" "$pid" >/dev/null 2>&1 || :
	done
	return 0
}

redsocks_wait_stopped()
{
	redsocks_wait=0
	while [ "$redsocks_wait" -lt 5 ]; do
		if redsocks_process_state; then
			redsocks_state=0
		else
			redsocks_state=$?
		fi
		case "$redsocks_state" in
			1) return 0 ;;
			0) ;;
			*) return 2 ;;
		esac
		sleep 1 || return 2
		redsocks_wait=$((redsocks_wait + 1))
	done
	if redsocks_process_state; then
		return 1
	else
		redsocks_state=$?
	fi
	case "$redsocks_state" in
		1) return 0 ;;
		0) return 1 ;;
		*) return 2 ;;
	esac
}

redsocks_wait_started()
{
	redsocks_wait=0
	while [ "$redsocks_wait" -lt 5 ]; do
		if redsocks_process_state; then
			return 0
		else
			redsocks_state=$?
		fi
		case "$redsocks_state" in
			1) ;;
			*) return 2 ;;
		esac
		redsocks_wait=$((redsocks_wait + 1))
		[ "$redsocks_wait" -lt 5 ] || break
		sleep 1 || return 2
	done
	return 1
}

# daemon=on makes a successful command exit only a launch acknowledgement.
# Do not report STARTED until pidof confirms the detached child is present.
# A detached child can appear after the final readiness probe. Reconcile
# with the same PID/start-time-fenced stop path and preserve the primary error.
redsocks_start_rollback()
{
	local primary_status="$1" cleanup_status=0 grace_unknown=0
	local final_state=2 probe_state after_state attempt wait_status retry_status

	# A detached daemonizer's child can appear after the first stop scan.
	# Keep probing and stop late children from fresh PID/start-time snapshots.
	# UNKNOWN is sticky across the complete grace window.
	if func_stop; then
		:
	else
		cleanup_status=$?
	fi
	if redsocks_process_state; then
		final_state=0
	else
		final_state=$?
	fi
	[ "$final_state" -ne 2 ] || grace_unknown=1

	attempt=0
	while [ "$attempt" -lt 3 ]; do
		if sleep 1; then
			:
		else
			wait_status=$?
			[ "$cleanup_status" -ne 0 ] || cleanup_status=$wait_status
			grace_unknown=1
			final_state=2
			break
		fi
		if redsocks_process_state; then
			probe_state=0
		else
			probe_state=$?
		fi
		case "$probe_state" in
			1) final_state=1 ;;
			0)
				final_state=0
				if func_stop; then
					:
				else
					retry_status=$?
					[ "$cleanup_status" -ne 0 ] || cleanup_status=$retry_status
				fi
				if redsocks_process_state; then
					after_state=0
				else
					after_state=$?
				fi
				case "$after_state" in
					1) final_state=1 ;;
					0) final_state=0 ;;
					*)
						final_state=2
						grace_unknown=1
						[ "$cleanup_status" -ne 0 ] || cleanup_status=$after_state
						;;
				esac
				;;
			*)
				final_state=2
				grace_unknown=1
				[ "$cleanup_status" -ne 0 ] || cleanup_status=$probe_state
				;;
		esac
		attempt=$((attempt + 1))
	done

	if [ "$grace_unknown" -eq 0 ] && [ "$final_state" -eq 1 ]; then
		logger -t "$BINARY_NAME" "startup rollback confirmed daemon absence after grace window (stop status=$cleanup_status)"
	else
		logger -t "$BINARY_NAME" "startup rollback incomplete (status=$cleanup_status state=$final_state unknown=$grace_unknown)"
	fi
	return "$primary_status"
}

redsocks_start_and_verify()
{
	func_redsocks
	redsocks_launch_status=$?
	if [ "$redsocks_launch_status" -ne 0 ]; then
		logger -t "$BINARY_NAME" "launch failed (status=$redsocks_launch_status)"
		redsocks_start_rollback "$redsocks_launch_status"
		return "$redsocks_launch_status"
	fi

	if redsocks_wait_started; then
		return 0
	else
		redsocks_readiness_status=$?
	fi
	case "$redsocks_readiness_status" in
		1)
			logger -t "$BINARY_NAME" "startup timed out; daemon did not become RUNNING"
			redsocks_start_rollback 1
			return $?
			;;
		*)
			logger -t "$BINARY_NAME" "startup state is UNKNOWN; refusing success (status=$redsocks_readiness_status)"
			redsocks_start_rollback 2
			return $?
			;;
	esac
}

redsocks_config_paths_validate()
{
	local config_parent
	[ -n "$REDSOCKS_DIR" ] && [ -n "$REDSOCKS_CONF" ] || return 1
	config_parent=$(dirname "$REDSOCKS_DIR") || return 1
	[ "$REDSOCKS_CONF" = "$REDSOCKS_DIR/$BINARY_NAME.conf" ] || return 1
	[ -d "$config_parent" ] && [ ! -L "$config_parent" ] || return 1
	if [ -L "$REDSOCKS_DIR" ] ||
	   { [ -e "$REDSOCKS_DIR" ] && [ ! -d "$REDSOCKS_DIR" ]; }; then
		return 1
	fi
	if [ -L "$REDSOCKS_CONF" ] ||
	   { [ -e "$REDSOCKS_CONF" ] && [ ! -f "$REDSOCKS_CONF" ]; }; then
		return 1
	fi
	return 0
}

func_start(){
MODE=true
local redsocks_config_tmp_dir="" redsocks_config_tmp="" redsocks_config_status redsocks_save_status
	if [ ! -f "$REDSOCKS_CONF" ] && [ -z "$ARG2" ] && [ -z "$ARG3" ]; then
		logger -t "$BINARY_NAME" "CONFIG FILE NOT FOUND"
		return 0
	fi
	# Do not take a healthy daemon offline until its replacement executable
	# has been verified. A missing image otherwise fails only after func_stop.
	if [ ! -f "$BINARY_PATH" ] || [ ! -x "$BINARY_PATH" ]; then
		logger -t "$BINARY_NAME" "Redsocks executable is missing or not executable: $BINARY_PATH"
		return 127
	fi
	redsocks_config_paths_validate || {
		logger -t "$BINARY_NAME" "unsafe Redsocks config directory or target path"
		return 1
	}
	if [ ! -f "$REDSOCKS_CONF" ]; then
		if [ -z "$ARG2" ] || [ -z "$ARG3" ]; then
			logger -t "$BINARY_NAME" "both SOCKS5 server address and port are required"
			return 2
		fi
		SOCKS5_IP=$ARG2
		if ! redsocks_ipv4_valid "$SOCKS5_IP"; then
			logger -t "$BINARY_NAME" "invalid SOCKS5 server IPv4 address"
			return 2
		fi
		if SOCKS5_PORT=$(redsocks_port_normalize "$ARG3"); then
			:
		else
			logger -t "$BINARY_NAME" "invalid SOCKS5 server port"
			return 2
		fi

		# Create/revalidate the config directory before reserving a private stage.
		if [ ! -d "$REDSOCKS_DIR" ]; then
			if ! mkdir -m 700 "$REDSOCKS_DIR"; then
				[ -d "$REDSOCKS_DIR" ] && [ ! -L "$REDSOCKS_DIR" ] || return 1
			fi
		fi
		redsocks_config_paths_validate || {
			logger -t "$BINARY_NAME" "Redsocks config path changed during directory preparation"
			return 1
		}
		# Keep an existing config directory private too; do this before daemon changes.
		chmod 700 "$REDSOCKS_DIR"
		redsocks_config_status=$?
		if [ "$redsocks_config_status" -ne 0 ]; then
			logger -t "$BINARY_NAME" "cannot secure Redsocks config directory"
			return "$redsocks_config_status"
		fi

		# mkdir is the exclusive reservation primitive: unlike noclobber
		# redirection it refuses a pre-existing symlink at the stage path.
		redsocks_config_tmp_dir="$REDSOCKS_DIR/.${BINARY_NAME}.conf.$$"
		if ! mkdir -m 700 "$redsocks_config_tmp_dir"; then
			logger -t "$BINARY_NAME" "cannot reserve private Redsocks config staging directory"
			return 1
		fi
		redsocks_config_tmp="$redsocks_config_tmp_dir/config"
		if ( umask 077; : > "$redsocks_config_tmp" ) 2>/dev/null; then
			:
		else
			rm -f "$redsocks_config_tmp"
			rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "cannot reserve private Redsocks config staging file"
			return 1
		fi
	fi

	if redsocks_process_state; then
		if ! func_stop; then
			[ -z "$redsocks_config_tmp" ] || rm -f "$redsocks_config_tmp"
			[ -z "$redsocks_config_tmp_dir" ] || rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "existing process could not be stopped; refusing duplicate launch"
			return 1
		fi
		logger -t "$BINARY_NAME" "ALREADY RUNNING: KILLED"
	else
		redsocks_state=$?
		if [ "$redsocks_state" -ne 1 ]; then
			[ -z "$redsocks_config_tmp" ] || rm -f "$redsocks_config_tmp"
			[ -z "$redsocks_config_tmp_dir" ] || rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "process inventory unknown; refusing duplicate launch"
			return 1
		fi
	fi

	if [ -n "$redsocks_config_tmp" ]; then
		cat > "$redsocks_config_tmp" <<EOF
base {
log_debug = off;
log_info = off;
redirector = iptables;
daemon = on;
redsocks_conn_max = 10000;
rlimit_nofile = 10240;
}
redsocks {
local_ip = 0.0.0.0;
local_port = 12345;
ip = $SOCKS5_IP;
port = $SOCKS5_PORT;
type = socks5;
}
EOF
		redsocks_config_status=$?
		if [ "$redsocks_config_status" -ne 0 ]; then
			rm -f "$redsocks_config_tmp"
			rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "cannot write Redsocks config staging file"
			return "$redsocks_config_status"
		fi
		redsocks_config_paths_validate || {
			rm -f "$redsocks_config_tmp"
			rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "Redsocks config path changed before publication"
			return 1
		}
		# link(2) publishes only if the destination name is still absent; unlike
		# shell redirection it never follows a symlink created after preflight.
		if ln "$redsocks_config_tmp" "$REDSOCKS_CONF"; then
			:
		else
			redsocks_config_status=$?
			rm -f "$redsocks_config_tmp"
			rmdir "$redsocks_config_tmp_dir"
			logger -t "$BINARY_NAME" "Redsocks config destination appeared before publication"
			return "$redsocks_config_status"
		fi
		if ! rm -f "$redsocks_config_tmp"; then
			logger -t "$BINARY_NAME" "Redsocks config staging file cleanup failed"
			return 1
		fi
		if ! rmdir "$redsocks_config_tmp_dir"; then
			logger -t "$BINARY_NAME" "Redsocks config staging directory cleanup failed"
			return 1
		fi
		if func_save; then
			logger -t "$BINARY_NAME" "CONFIG FILE SAVED."
		else
			redsocks_save_status=$?
			if redsocks_config_paths_validate &&
			   [ -f "$REDSOCKS_CONF" ] && [ ! -L "$REDSOCKS_CONF" ]; then
				if ! rm -f "$REDSOCKS_CONF"; then
					logger -t "$BINARY_NAME" "cannot remove unpersisted generated config"
				fi
			else
				logger -t "$BINARY_NAME" "config path changed after persistence failure; preserving current path"
			fi
			logger -t "$BINARY_NAME" "CONFIG FILE SAVE FAILED (status=$redsocks_save_status)"
			return "$redsocks_save_status"
		fi
		redsocks_start_and_verify || return $?
	else
		redsocks_start_and_verify || return $?
		logger -t "$BINARY_NAME" "STARTED."
	fi
}

redsocks_port_normalize()
{
	local port="$1" numeric
	[[ "$port" =~ ^[0-9]{1,5}$ ]] || return 1
	numeric=$((10#$port))
	[ "$numeric" -ge 1 ] && [ "$numeric" -le 65535 ] || return 1
	printf '%s\n' "$numeric"
}

redsocks_ipv4_valid()
{
	local address="$1" octet
	local -a octets
	[[ "$address" =~ ^[0-9]{1,3}(\.[0-9]{1,3}){3}$ ]] || return 1
	IFS=. read -r -a octets <<< "$address"
	[ "${#octets[@]}" -eq 4 ] || return 1
	for octet in "${octets[@]}"; do
		# iptables/libxtables parses IPv4 components with base 0.
		case "$octet" in 0) ;; 0*) return 1 ;; esac
		[ "$octet" -le 255 ] 2>/dev/null || return 1
	done
	return 0
}

redsocks_iptables_delete_all()
{
	local table="$1" check_status attempt=0
	shift
	while [ "$attempt" -lt 64 ]; do
		if iptables -t "$table" -C "$@" >/dev/null 2>&1; then
			if iptables -t "$table" -D "$@" >/dev/null 2>&1; then
				:
			else
				return $?
			fi
		else
			check_status=$?
			[ "$check_status" -eq 1 ] && return 0
			return "$check_status"
		fi
		attempt=$((attempt + 1))
	done
	if iptables -t "$table" -C "$@" >/dev/null 2>&1; then
		return 1
	else
		check_status=$?
		[ "$check_status" -eq 1 ] && return 0
		return "$check_status"
	fi
}

func_clean()
{
	redsocks_iptables_delete_all nat PREROUTING -p tcp -j "$CHAIN_NAME" || return $?
	redsocks_iptables_delete_all nat OUTPUT -p tcp -j "$CHAIN_NAME" || return $?
	if iptables -t nat -S "$CHAIN_NAME" >/dev/null 2>&1; then
		iptables -t nat -F "$CHAIN_NAME" >/dev/null 2>&1 || return $?
		iptables -t nat -X "$CHAIN_NAME" >/dev/null 2>&1 || return $?
	else
		redsocks_chain_status=$?
		[ "$redsocks_chain_status" -eq 1 ] && return 0
		return "$redsocks_chain_status"
	fi
	return 0
}

redsocks_iptables_rollback()
{
	local original_status="$1" cleanup_status
	if func_clean; then
		:
	else
		cleanup_status=$?
		logger -t "$BINARY_NAME" "firewall rollback failed (status=$cleanup_status; original=$original_status)"
	fi
	return "$original_status"
}

redsocks_iptables_add_rule()
{
	local add_status
	if iptables -t nat -A "$@" >/dev/null 2>&1; then
		return 0
	else
		add_status=$?
	fi
	redsocks_iptables_rollback "$add_status"
}

redsocks_iptables_add_rule_once()
{
	local check_status
	if iptables -t nat -C "$@" >/dev/null 2>&1; then
		return 0
	else
		check_status=$?
	fi
	case "$check_status" in
		1) redsocks_iptables_add_rule "$@" ;;
		*) redsocks_iptables_rollback "$check_status" ;;
	esac
}

redsocks_create_zone_stage()
{
	local attempt stage_dir stage_file
	[ -d "$REDSOCKS_DIR" ] && [ ! -L "$REDSOCKS_DIR" ] || return 1
	attempt=0
	while [ "$attempt" -lt 16 ]; do
		stage_dir="$REDSOCKS_DIR/.cn.zone.stage.$$.$attempt"
		if ( umask 077; mkdir "$stage_dir" ) 2>/dev/null; then
			stage_file="$stage_dir/file"
			if ( umask 077; set -C; : > "$stage_file" ) 2>/dev/null &&
			   chmod 600 "$stage_file"; then
				printf '%s\n' "$stage_file"
				return 0
			fi
			rm -f "$stage_file" >/dev/null 2>&1 || :
			rmdir "$stage_dir" >/dev/null 2>&1 || :
			return 1
		fi
		attempt=$((attempt + 1))
	done
	return 1
}

redsocks_cleanup_zone_stage()
{
	local stage_file stage_dir
	stage_file=$1
	case "$stage_file" in
		"$REDSOCKS_DIR"/.cn.zone.stage.*/file) ;;
		*) return 1 ;;
	esac
	stage_dir=${stage_file%/*}
	[ ! -L "$stage_dir" ] && [ -d "$stage_dir" ] || return 1
	if [ -L "$stage_file" ] || { [ -e "$stage_file" ] && [ ! -f "$stage_file" ]; }; then
		return 1
	fi
	if [ -e "$stage_file" ] && ! rm -f "$stage_file"; then
		return 1
	fi
	rmdir "$stage_dir"
}


# /tmp is a sticky, root-owned tmpfs provisioned before hotplug. The marker
# must remain inside that trusted directory and must never follow an untrusted
# symlink or accept a hard link to another file.
redsocks_set_marker_parent_validate()
{
	local marker_parent metadata owner mode
	[ -n "$LOCK" ] || return 1
	marker_parent=$(dirname "$LOCK") || return 1
	[ -d "$marker_parent" ] && [ ! -L "$marker_parent" ] && [ -O "$marker_parent" ] || return 1
	metadata=$(stat -c '%u %a' "$marker_parent" 2>/dev/null) || return 1
	read -r owner mode <<< "$metadata"
	[ "$owner" = "$EUID" ] && [ "$mode" = 1777 ]
}

redsocks_set_marker_validate()
{
	local metadata owner links mode
	redsocks_set_marker_parent_validate || return 1
	[ -f "$LOCK" ] && [ ! -L "$LOCK" ] && [ -O "$LOCK" ] || return 1
	metadata=$(stat -c '%u %h %a' "$LOCK" 2>/dev/null) || return 1
	read -r owner links mode <<< "$metadata"
	[ "$owner" = "$EUID" ] && [ "$links" = 1 ] || return 1
	case "$mode" in ''|*[!0-7]*) return 1 ;; esac
	if [ "$mode" != 600 ]; then
		chmod 600 "$LOCK" || return $?
	fi
	metadata=$(stat -c '%u %h %a' "$LOCK" 2>/dev/null) || return 1
	read -r owner links mode <<< "$metadata"
	[ "$owner" = "$EUID" ] && [ "$links" = 1 ] && [ "$mode" = 600 ]
}

# O_EXCL-style creation avoids following a pre-existing or dangling symlink.
# A racing creator is accepted only after the complete marker policy passes.
redsocks_set_marker_ensure()
{
	local create_status
	redsocks_set_marker_parent_validate || return 1
	if [ -L "$LOCK" ] || [ -e "$LOCK" ]; then
		redsocks_set_marker_validate
		return $?
	fi
	if ( umask 077; set -C; : > "$LOCK" ) 2>/dev/null; then
		if chmod 600 "$LOCK"; then
			:
		else
			create_status=$?
			if [ ! -L "$LOCK" ] && [ -O "$LOCK" ]; then
				rm -f "$LOCK" >/dev/null 2>&1 || :
			fi
			return "$create_status"
		fi
	else
		create_status=$?
		if [ -L "$LOCK" ] || [ -e "$LOCK" ]; then
			redsocks_set_marker_validate || return 1
			return 0
		fi
		return "$create_status"
	fi
	redsocks_set_marker_validate
}

redsocks_ipset_replace_from_zone()
{
	local stage_set="rs_tmp_$_$RANDOM" ipset_entry ipset_status
	local entry_count=0 swapped=0

	# Populate a private replacement set first. Never flush a live chain or
	# destroy the referenced "china" set while parsing/importing untrusted data.
	if ipset -N "$stage_set" hash:net; then
		:
	else
		return $?
	fi
	while IFS= read -r ipset_entry || [ -n "$ipset_entry" ]; do
		[ -n "$ipset_entry" ] || continue
		entry_count=$((entry_count + 1))
		if ipset -A "$stage_set" "$ipset_entry"; then
			:
		else
			ipset_status=$?
			ipset destroy "$stage_set" >/dev/null 2>&1 ||
				logger -t "$BINARY_NAME" "cannot remove incomplete Redsocks ipset staging set"
			return "$ipset_status"
		fi
	done < "$CNZONE_FILE"
	if [ "$entry_count" -eq 0 ]; then
		ipset destroy "$stage_set" >/dev/null 2>&1 ||
			logger -t "$BINARY_NAME" "cannot remove empty Redsocks ipset staging set"
		logger -t "$BINARY_NAME" "country-zone cache contains no usable network entries"
		return 1
	fi

	# Swap is atomic for an existing referenced set; rename handles first boot.
	if ipset list "$SET_NAME" >/dev/null 2>&1; then
		if ipset -W "$stage_set" "$SET_NAME"; then
			swapped=1
		else
			ipset_status=$?
			ipset destroy "$stage_set" >/dev/null 2>&1 ||
				logger -t "$BINARY_NAME" "cannot remove failed Redsocks ipset replacement"
			return "$ipset_status"
		fi
	else
		if ipset -E "$stage_set" "$SET_NAME"; then
			stage_set=""
		else
			ipset_status=$?
			ipset destroy "$stage_set" >/dev/null 2>&1 ||
				logger -t "$BINARY_NAME" "cannot remove failed Redsocks ipset staging set"
			return "$ipset_status"
		fi
	fi

	if redsocks_set_marker_ensure; then
		:
	else
		ipset_status=$?
		if [ "$swapped" -eq 1 ]; then
			if ipset -W "$stage_set" "$SET_NAME"; then
				ipset destroy "$stage_set" >/dev/null 2>&1 ||
					logger -t "$BINARY_NAME" "cannot remove rolled-back Redsocks ipset staging set"
			else
				logger -t "$BINARY_NAME" "Redsocks ipset rollback failed after marker publication error"
			fi
		else
			ipset destroy "$SET_NAME" >/dev/null 2>&1 ||
				logger -t "$BINARY_NAME" "cannot remove unmarked Redsocks ipset replacement"
		fi
		return "$ipset_status"
	fi

	# After a successful swap this name holds the previous set; its references
	# remain attached to SET_NAME, so removing the old contents is now safe.
	if [ -n "$stage_set" ]; then
		ipset destroy "$stage_set" >/dev/null 2>&1 ||
			logger -t "$BINARY_NAME" "cannot remove superseded Redsocks ipset"
	fi
	logger -t "$BINARY_NAME" "SET LOCKED"
	return 0
}

func_iptables()
{
	local config_parent ipset_status zone_tmp wget_status publish_status zone_updated marker_ready
	if [ -n "$ARG2" ]; then
		REMOTE_IP="$ARG2"
	else
		logger -t "$BINARY_NAME" "REMOTE_IP NOT FOUND!"
		return 2
	fi
	if ! redsocks_ipv4_valid "$REMOTE_IP"; then
		logger -t "$BINARY_NAME" "invalid REMOTE_IP: $REMOTE_IP"
		return 2
	fi
	# Keep cache downloads and staging under the validated private storage directory.
	config_parent=$(dirname "$REDSOCKS_DIR") || return 1
	[ -d "$config_parent" ] && [ ! -L "$config_parent" ] || return 1
	if [ -L "$REDSOCKS_DIR" ] ||
	   { [ -e "$REDSOCKS_DIR" ] && [ ! -d "$REDSOCKS_DIR" ]; }; then
		return 1
	fi
	if [ ! -d "$REDSOCKS_DIR" ]; then
		mkdir -m 700 "$REDSOCKS_DIR" || return $?
	fi
	redsocks_config_paths_validate || return 1
	chmod 700 "$REDSOCKS_DIR" || return $?
	[ "$CNZONE_FILE" = "$REDSOCKS_DIR/cn.zone" ] || return 1
	if [ -L "$CNZONE_FILE" ] ||
	   { [ -e "$CNZONE_FILE" ] && [ ! -f "$CNZONE_FILE" ]; }; then
		logger -t "$BINARY_NAME" "unsafe country-zone cache path"
		return 1
	fi

	# Reject hostile marker entries before downloading or removing firewall rules.
	redsocks_set_marker_parent_validate || {
		logger -t "$BINARY_NAME" "unsafe Redsocks ipset marker directory"
		return 1
	}
	if redsocks_set_marker_validate; then
		marker_ready=1
	else
		if [ -L "$LOCK" ] || [ -e "$LOCK" ]; then
			logger -t "$BINARY_NAME" "unsafe Redsocks ipset marker; refusing firewall changes"
			return 1
		fi
		marker_ready=0
	fi
	# The marker is only a persistence hint. An ipset can be cleared while
	# /tmp still contains the marker; verify the live set before trusting it.
	if [ "$marker_ready" -eq 1 ] &&
	   ! ipset list "$SET_NAME" >/dev/null 2>&1; then
		logger -t "$BINARY_NAME" "Redsocks ipset marker is stale; rebuilding missing live set"
		marker_ready=0
	fi

	zone_updated=0
	if [ ! -s "$CNZONE_FILE" ]; then
		# The firmware BusyBox disables CONFIG_MKTEMP. Reserve a private sibling
		# directory with bounded exclusive mkdir attempts and stage mode 0600.
		if zone_tmp=$(redsocks_create_zone_stage); then
			:
		else
			logger -t "$BINARY_NAME" "cannot reserve private country-zone staging file"
			return 1
		fi
		if wget -O "$zone_tmp" "$CNZONE_URL"; then
			:
		else
			wget_status=$?
			redsocks_cleanup_zone_stage "$zone_tmp" ||
				logger -t "$BINARY_NAME" "cannot remove incomplete country-zone staging file"
			return "$wget_status"
		fi
		if [ ! -s "$zone_tmp" ]; then
			redsocks_cleanup_zone_stage "$zone_tmp" ||
				logger -t "$BINARY_NAME" "cannot remove empty country-zone staging file"
			return 1
		fi
		if [ -L "$CNZONE_FILE" ] ||
		   { [ -e "$CNZONE_FILE" ] && [ ! -f "$CNZONE_FILE" ]; }; then
			redsocks_cleanup_zone_stage "$zone_tmp" ||
				logger -t "$BINARY_NAME" "cannot remove unpublished country-zone staging file"
			logger -t "$BINARY_NAME" "country-zone cache path changed during download"
			return 1
		fi
		if mv -f "$zone_tmp" "$CNZONE_FILE"; then
			:
		else
			publish_status=$?
			redsocks_cleanup_zone_stage "$zone_tmp" ||
				logger -t "$BINARY_NAME" "cannot remove unpublished country-zone staging file"
			return "$publish_status"
		fi
		if ! redsocks_cleanup_zone_stage "$zone_tmp"; then
			logger -t "$BINARY_NAME" "cannot remove country-zone staging directory"
			return 1
		fi
		if [ -L "$CNZONE_FILE" ] || [ ! -f "$CNZONE_FILE" ] || [ ! -s "$CNZONE_FILE" ]; then
			logger -t "$BINARY_NAME" "country-zone cache changed during publication"
			return 1
		fi
		zone_updated=1
	fi

	# A missing cache must refresh the in-memory set even when its marker survived.
	if [ "$zone_updated" -eq 1 ]; then
		marker_ready=0
	fi
	if [ "$marker_ready" -eq 0 ]; then
		if redsocks_ipset_replace_from_zone; then
			:
		else
			ipset_status=$?
			return "$ipset_status"
		fi
	fi

	# Keep the active NAT policy until both the replacement set and its cache
	# persistence have succeeded.
	if [ "$zone_updated" -eq 1 ]; then
		func_save || return $?
	fi
	func_clean || return $?

	iptables -t nat -N "$CHAIN_NAME" >/dev/null 2>&1 || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d "$REMOTE_IP" -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 0.0.0.0/8 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 10.0.0.0/8 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 127.0.0.0/8 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 169.254.0.0/16 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 172.16.0.0/12 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 192.168.0.0/16 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 224.0.0.0/4 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -d 240.0.0.0/4 -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -m set --match-set "$SET_NAME" dst -j RETURN || return $?
	redsocks_iptables_add_rule "$CHAIN_NAME" -p tcp -j REDIRECT --to-ports 12345 || return $?
	redsocks_iptables_add_rule_once PREROUTING -p tcp -j "$CHAIN_NAME" || return $?
	redsocks_iptables_add_rule_once OUTPUT -p tcp -j "$CHAIN_NAME" || return $?
	return 0
}

func_stop(){
	local pid
	local -A redsocks_target_start=()
	if redsocks_process_state; then
		redsocks_state=0
	else
		redsocks_state=$?
	fi
	case "$redsocks_state" in
		1) return 0 ;;
		0) ;;
		*)
			logger -t "$BINARY_NAME" "process inventory unknown; refusing stop"
			return 1
			;;
	esac
	for pid in "${redsocks_pids[@]}"; do
		redsocks_target_start["$pid"]="${redsocks_identity_start[$pid]}"
	done
	if ! redsocks_signal_snapshot TERM; then
		logger -t "$BINARY_NAME" "daemon identity changed before TERM; refusing signal"
		return 1
	fi
	if redsocks_wait_stopped; then
		logger -t "$BINARY_NAME" "KILLED"
		return 0
	else
		redsocks_wait_status=$?
	fi
	case "$redsocks_wait_status" in
		1) ;;
		*)
			logger -t "$BINARY_NAME" "TERM postcondition unknown; refusing KILL escalation"
			return 1
			;;
	esac
	if ! redsocks_signal_snapshot KILL; then
		logger -t "$BINARY_NAME" "daemon identity changed before KILL; refusing escalation"
		return 1
	fi
	if redsocks_wait_stopped; then
		logger -t "$BINARY_NAME" "KILLED"
		return 0
	fi
	logger -t "$BINARY_NAME" "process remains running or unknown after KILL"
	return 1
}

func_restart()
{
	# func_start owns the stop/start transaction, but it intentionally treats
	# an unconfigured start as a no-op. Do not stop a live daemon and then turn
	# that no-op into a false-success restart.
	if [ ! -f "$REDSOCKS_CONF" ] && [ -z "$ARG2" ] && [ -z "$ARG3" ]; then
		logger -t "$BINARY_NAME" "restart refused: config file is missing"
		return 1
	fi
	func_start
}

if [ "${RED_SOCKS_TEST_MODE:-0}" != 1 ]; then
case "$ARG1" in
start)
	func_start
	;;
stop)
	func_stop
	;;
iptables)
	func_iptables
	;;
clean)
	func_clean
	;;
restart)
	func_restart
	;;
*)
	echo "Usage: $0 {start [ ARG2:Server IP ARG3:Server PORT ]|stop|iptables [ ARG1:Server IP ]|restart}"
	exit 1
	;;
esac
fi
