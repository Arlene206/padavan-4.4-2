#!/bin/sh

dir_storage="${DROPBEAR_STORAGE_DIR:-/etc/storage/dropbear}"
rsa_key="$dir_storage/rsa_host_key"
dss_key="$dir_storage/dss_host_key"
ecdsa_key="$dir_storage/ecdsa_host_key"
ed25519_key="$dir_storage/ed25519_host_key"
extra_args="$dir_storage/extra_args"
old_pattern="${DROPBEAR_OLD_KEY_PREFIX:-/etc/storage/dropbear_}"
dropbear_bin="${DROPBEAR_BIN:-/usr/sbin/dropbear}"
dropbearkey_bin="${DROPBEAR_KEYGEN_BIN:-/usr/bin/dropbearkey}"

func_log()
{
	logger -t "dropbear" "$1"
}

func_storage_dir_check()
{
	if [ -L "$dir_storage" ] ||
	   { [ -e "$dir_storage" ] && [ ! -d "$dir_storage" ]; }; then
		func_log "Refusing unsafe host-key storage directory"
		return 1
	fi
	return 0
}

func_storage_dir_prepare()
{
	func_storage_dir_check || return $?
	if [ ! -d "$dir_storage" ]; then
		if mkdir -p -m 700 "$dir_storage"; then :; else
			storage_status=$?
			func_log "cannot create key storage (status=$storage_status)"
			return "$storage_status"
		fi
	fi
	# Recheck after creation so a replaced path is not accepted.
	func_storage_dir_check || return $?
	storage_owner=$(stat -c '%u' "$dir_storage" 2>/dev/null) || {
		func_log "cannot inspect host-key storage directory owner"
		return 1
	}
	process_owner=$(id -u 2>/dev/null) || {
		func_log "cannot inspect daemon launcher owner"
		return 1
	}
	case "$process_owner" in
		''|*[!0-9]*)
			func_log "invalid daemon launcher owner identity"
			return 1
			;;
	esac
	if [ "$storage_owner" != "$process_owner" ]; then
		func_log "Refusing host-key storage directory owned by another user"
		return 1
	fi
	if chmod 700 "$dir_storage"; then
		return 0
	else
		storage_status=$?
		func_log "cannot make host-key storage directory private (status=$storage_status)"
		return "$storage_status"
	fi
}


# Read one complete live Dropbear procfs generation. Return 0=verified,
# 1=absent/definite mismatch, 2=UNKNOWN/incomplete procfs metadata.
dropbear_process_stat_identity_read()
{
	if IFS= read -r dropbear_identity_stat_line < "$dropbear_identity_dir/stat"; then
		:
	else
		[ -d "$dropbear_identity_dir" ] && return 2
		return 1
	fi
	case "$dropbear_identity_stat_line" in
		"$dropbear_identity_pid ("*") "*) ;;
		*) return 2 ;;
	esac
	dropbear_identity_fields=${dropbear_identity_stat_line##*) }
	set -- $dropbear_identity_fields
	[ "$#" -ge 20 ] || return 2
	dropbear_identity_state="$1"
	dropbear_identity_start_time="${20}"
	case "$dropbear_identity_state" in
		R|S|D|Z|T|t|X|x|K|W|P|I) ;;
		*) return 2 ;;
	esac
	case "$dropbear_identity_start_time" in ''|*[!0-9]*) return 2 ;; esac
	case "$dropbear_identity_start_time" in *[1-9]*) ;; *) return 2 ;; esac
	case "$dropbear_identity_state" in Z|X|x) return 1 ;; esac
	dropbear_identity_comm=${dropbear_identity_stat_line#*(}
	dropbear_identity_comm=${dropbear_identity_comm%)*}
	[ "$dropbear_identity_comm" = dropbear ] || return 1
	return 0
}

# Match only when comm, start time, and executable all belong to one PID
# generation. During an in-place firmware/package upgrade, the old daemon can
# still reference the unlinked executable inode. Keep identifying that process
# by the exact configured executable path plus procfs' " (deleted)" suffix.
# Bracket both executable metadata reads with identical start-time snapshots.
dropbear_process_identity_matches()
{
	dropbear_identity_pid="$1"
	dropbear_identity_required_start="$2"
	dropbear_identity_root="${DROPBEAR_PROC_ROOT:-/proc}"
	case "$dropbear_identity_pid" in ''|0*|*[!0-9]*) return 1 ;; esac
	dropbear_identity_dir="$dropbear_identity_root/$dropbear_identity_pid"
	[ -d "$dropbear_identity_dir" ] || return 1
	if dropbear_process_stat_identity_read; then
		:
	else
		return $?
	fi
	dropbear_identity_start_before="$dropbear_identity_start_time"
	if [ -n "$dropbear_identity_required_start" ] &&
	   [ "$dropbear_identity_start_before" != "$dropbear_identity_required_start" ]; then
		return 1
	fi
	[ -n "$dropbear_expected_exe" ] && [ -n "$dropbear_expected_exe_path" ] || return 2
	dropbear_identity_actual_exe=$(stat -L -c '%d:%i' "$dropbear_identity_dir/exe" 2>/dev/null) || {
		[ -d "$dropbear_identity_dir" ] && return 2
		return 1
	}
	if [ "$dropbear_identity_actual_exe" != "$dropbear_expected_exe" ]; then
		dropbear_identity_actual_exe_path=$(readlink "$dropbear_identity_dir/exe" 2>/dev/null) || {
			[ -d "$dropbear_identity_dir" ] && return 2
			return 1
		}
		[ "$dropbear_identity_actual_exe_path" = "$dropbear_expected_exe_path (deleted)" ] || return 1
	fi
	if dropbear_process_stat_identity_read; then
		:
	else
		return $?
	fi
	[ "$dropbear_identity_start_before" = "$dropbear_identity_start_time" ] || return 1

	# starttime does not change across execve(). Re-read the executable after
	# the generation check and require the same inode observed above.
	dropbear_identity_final_exe=$(stat -L -c '%d:%i' "$dropbear_identity_dir/exe" 2>/dev/null) || {
		[ -d "$dropbear_identity_dir" ] && return 2
		return 1
	}
	case "$dropbear_identity_final_exe" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	[ "$dropbear_identity_final_exe" = "$dropbear_identity_actual_exe" ] || return 1
	if [ "$dropbear_identity_final_exe" != "$dropbear_expected_exe" ]; then
		dropbear_identity_final_exe_path=$(readlink "$dropbear_identity_dir/exe" 2>/dev/null) || {
			[ -d "$dropbear_identity_dir" ] && return 2
			return 1
		}
		[ "$dropbear_identity_final_exe_path" = "$dropbear_expected_exe_path (deleted)" ] || return 1
	fi

	# Bracket the final executable observation with one more generation read;
	# a same-binary PID reuse after the preceding check must not inherit it.
	if dropbear_process_stat_identity_read; then
		:
	else
		return $?
	fi
	[ "$dropbear_identity_start_before" = "$dropbear_identity_start_time" ] || return 1
	return 0
}

# Return 0=verified RUNNING, 1=verified ABSENT, 2=UNKNOWN/incomplete procfs.
# Publish only exact executable identities; a comm-only match is ignored.
dropbear_process_state()
{
	dropbear_process_pids=
	dropbear_expected_exe=
	dropbear_expected_exe_path=
	dropbear_process_root="${DROPBEAR_PROC_ROOT:-/proc}"
	if [ ! -d "$dropbear_process_root" ] ||
	   [ ! -r "$dropbear_process_root" ] ||
	   [ ! -x "$dropbear_process_root" ]; then
		return 2
	fi
	dropbear_expected_exe=$(stat -L -c '%d:%i' "$dropbear_bin" 2>/dev/null) || return 2
	case "$dropbear_expected_exe" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	dropbear_expected_exe_path=$(readlink -f "$dropbear_bin" 2>/dev/null) || return 2
	[ -n "$dropbear_expected_exe_path" ] || return 2
	dropbear_process_candidates=
	for dropbear_proc_dir in "$dropbear_process_root"/[0-9]*; do
		[ -d "$dropbear_proc_dir" ] || continue
		dropbear_proc_pid=${dropbear_proc_dir##*/}
		case "$dropbear_proc_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		if dropbear_process_identity_matches "$dropbear_proc_pid" ""; then
			dropbear_process_candidates="${dropbear_process_candidates}${dropbear_process_candidates:+ }$dropbear_proc_pid:$dropbear_identity_start_time"
		else
			dropbear_identity_status=$?
			case "$dropbear_identity_status" in
				1) ;;
				*) return 2 ;;
			esac
		fi
	done

	# A PID checked early in the procfs walk can be recycled while later
	# executables are inspected. Revalidate the captured generations before
	# publishing any part of the process snapshot.
	dropbear_scan_verified_pids=
	for dropbear_scan_entry in $dropbear_process_candidates; do
		case "$dropbear_scan_entry" in
			*:* )
				dropbear_scan_pid=${dropbear_scan_entry%%:*}
				dropbear_scan_start=${dropbear_scan_entry#*:}
				;;
			*) return 2 ;;
		esac
		case "$dropbear_scan_pid" in ''|0*|*[!0-9]*) return 2 ;; esac
		case "$dropbear_scan_start" in ''|*[!0-9]*) return 2 ;; esac
		dropbear_scan_dir="$dropbear_process_root/$dropbear_scan_pid"
		if dropbear_process_identity_matches "$dropbear_scan_pid" "$dropbear_scan_start"; then
			dropbear_scan_verified_pids="${dropbear_scan_verified_pids}${dropbear_scan_verified_pids:+ }$dropbear_scan_pid:$dropbear_identity_start_time"
		else
			[ -d "$dropbear_scan_dir" ] || continue
			# An extant changed or unreadable candidate invalidates the snapshot.
			return 2
		fi
	done

	dropbear_expected_exe_after=$(stat -L -c '%d:%i' "$dropbear_bin" 2>/dev/null) || return 2
	case "$dropbear_expected_exe_after" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	[ "$dropbear_expected_exe_after" = "$dropbear_expected_exe" ] || return 2
	dropbear_expected_exe_path_after=$(readlink -f "$dropbear_bin" 2>/dev/null) || return 2
	[ -n "$dropbear_expected_exe_path_after" ] || return 2
	[ "$dropbear_expected_exe_path_after" = "$dropbear_expected_exe_path" ] || return 2

	[ -n "$dropbear_scan_verified_pids" ] || return 1
	dropbear_process_pids=$dropbear_scan_verified_pids
	return 0
}

dropbear_wait_stopped()
{
	dropbear_wait_limit="$1"
	dropbear_wait_attempt=0
	while :; do
		if dropbear_process_state; then dropbear_wait_state=0; else dropbear_wait_state=$?; fi
		case "$dropbear_wait_state" in
			1) return 0 ;;
			0) ;;
			*) return 2 ;;
		esac
		[ "$dropbear_wait_attempt" -lt "$dropbear_wait_limit" ] || return 1
		sleep 1 || return 2
		dropbear_wait_attempt=$((dropbear_wait_attempt + 1))
	done
}

# Validate key ownership before any chmod, rotation, or key parser can touch it.
func_key_owner_check()
{
	key_owner_path="$1"
	if [ -L "$key_owner_path" ] ||
	   { [ -e "$key_owner_path" ] && [ ! -f "$key_owner_path" ]; }; then
		func_log "refusing unsafe host-key path: $key_owner_path"
		return 1
	fi
	if [ ! -e "$key_owner_path" ]; then
		return 0
	fi
	key_owner_links=$(stat -c '%u:%h' "$key_owner_path" 2>/dev/null)
	key_owner_stat_status=$?
	if [ "$key_owner_stat_status" -ne 0 ]; then
		func_log "cannot inspect host-key owner/link count (status=$key_owner_stat_status): $key_owner_path"
		return "$key_owner_stat_status"
	fi
	case "$key_owner_links" in
		*:*) ;;
		*)
			func_log "invalid host-key owner/link metadata: $key_owner_path"
			return 2
			;;
	esac
	key_owner=${key_owner_links%%:*}
	key_links=${key_owner_links#*:}
	key_expected_owner=$(id -u 2>/dev/null)
	key_owner_uid_status=$?
	if [ "$key_owner_uid_status" -ne 0 ]; then
		func_log "cannot determine effective service UID (status=$key_owner_uid_status): $key_owner_path"
		return "$key_owner_uid_status"
	fi
	case "$key_expected_owner" in
		''|*[!0-9]*)
			func_log "invalid effective service UID while validating host key"
			return 2
			;;
	esac
	case "$key_owner" in
		''|*[!0-9]*)
			func_log "invalid host-key owner metadata: $key_owner_path"
			return 2
			;;
	esac
	if [ "$key_owner" != "$key_expected_owner" ]; then
		func_log "refusing host key owned by a different user: $key_owner_path"
		return 1
	fi
	case "$key_links" in
		1) return 0 ;;
		''|*[!0-9]*)
			func_log "invalid host-key link count: $key_owner_path"
			return 2
			;;
		*)
			func_log "refusing multiply-linked host key: $key_owner_path"
			return 1
			;;
	esac
}

func_validate_key()
{
	key_type="$1"
	key_file="$2"
	func_key_owner_check "$key_file" || return $?
	if [ ! -s "$key_file" ]; then
		func_log "existing $key_type host key is empty"
		return 1
	fi
	if "$dropbearkey_bin" -y -f "$key_file" >/dev/null 2>&1; then
		return 0
	else
		key_validation_status=$?
		func_log "existing $key_type host key is invalid (status=$key_validation_status)"
		return "$key_validation_status"
	fi
}

func_keygen()
{
	key_type="$1"
	key_file="$2"
	if "$dropbearkey_bin" -t "$key_type" -f "$key_file"; then
		:
	else
		keygen_status=$?
		func_log "host-key generation failed for $key_type (status=$keygen_status)"
		return "$keygen_status"
	fi
	if func_validate_key "$key_type" "$key_file"; then :; else
		key_validation_status=$?
		return "$key_validation_status"
	fi
	if chmod 600 "$key_file"; then
		return 0
	else
		chmod_status=$?
		func_log "host-key permission update failed for $key_type (status=$chmod_status)"
		return "$chmod_status"
	fi
}

# Refuse unsafe destinations before touching any persistent host key.
func_key_rotation_preflight()
{
	key_rotation_name="$1"
	key_rotation_target="$dir_storage/$key_rotation_name"
	if [ -L "$key_rotation_target" ] ||
	   { [ -e "$key_rotation_target" ] && [ ! -f "$key_rotation_target" ]; }; then
		func_log "Refusing unsafe host-key path during rotation: $key_rotation_name"
		return 1
	fi
	if [ -f "$key_rotation_target" ]; then
		key_rotation_metadata=$(stat -c '%u:%h' "$key_rotation_target" 2>/dev/null) || {
			func_log "Cannot inspect host-key metadata during rotation: $key_rotation_name"
			return 1
		}
		case "$key_rotation_metadata" in
			"$key_rotation_owner:1") ;;
			*)
				func_log "Refusing unowned or multiply-linked host key during rotation: $key_rotation_name"
				return 1
				;;
		esac
	fi
	return 0
}

# Roll back each published name. A manifest marker distinguishes original
# keys from destinations that were absent before rotation began.
func_restore_key_rotation()
{
	key_rotation_restore_failed=0
	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		key_rotation_target="$dir_storage/$key_rotation_name"
		key_rotation_backup="$key_stage_dir/old_$key_rotation_name"
		key_rotation_marker="$key_stage_dir/had_$key_rotation_name"
		if [ -f "$key_rotation_backup" ]; then
			if [ -e "$key_rotation_target" ] || [ -L "$key_rotation_target" ]; then
				if rm -f "$key_rotation_target"; then :; else
					key_rotation_rollback_status=$?
					func_log "Cannot remove failed new host key $key_rotation_name during rollback (status=$key_rotation_rollback_status)"
					key_rotation_restore_failed=1
					continue
				fi
			fi
			if mv "$key_rotation_backup" "$key_rotation_target"; then :; else
				key_rotation_rollback_status=$?
				func_log "Cannot restore previous host key $key_rotation_name (status=$key_rotation_rollback_status)"
				key_rotation_restore_failed=1
			fi
		elif [ -f "$key_rotation_marker" ]; then
			if [ ! -f "$key_rotation_target" ] || [ -L "$key_rotation_target" ]; then
				func_log "Previous host key $key_rotation_name is missing from target and rollback storage"
				key_rotation_restore_failed=1
			fi
		else
			if [ -e "$key_rotation_target" ] || [ -L "$key_rotation_target" ]; then
				if rm -f "$key_rotation_target"; then :; else
					key_rotation_rollback_status=$?
					func_log "Cannot remove new host key $key_rotation_name during rollback (status=$key_rotation_rollback_status)"
					key_rotation_restore_failed=1
				fi
			fi
		fi
	done
	[ "$key_rotation_restore_failed" -eq 0 ]
}

func_key_rotation_cleanup()
{
	if rm -rf "$key_stage_dir"; then
		return 0
	else
		key_rotation_cleanup_status=$?
		func_log "Cannot remove host-key rotation staging directory $key_stage_dir (status=$key_rotation_cleanup_status)"
		return "$key_rotation_cleanup_status"
	fi
}

func_recover_key_rotation()
{
	key_rotation_owner=$(id -u 2>/dev/null) || {
		func_log "Cannot inspect host-key recovery owner"
		return 1
	}
	case "$key_rotation_owner" in
		''|*[!0-9]*) func_log "Invalid host-key recovery owner identity"; return 1 ;;
	esac

	for key_recovery_dir in "$dir_storage"/.newkeys.*; do
		[ -e "$key_recovery_dir" ] || [ -L "$key_recovery_dir" ] || continue
		if [ -L "$key_recovery_dir" ] || [ ! -d "$key_recovery_dir" ]; then
			func_log "Refusing unsafe abandoned host-key staging path: $key_recovery_dir"
			return 1
		fi
		key_recovery_owner=$(stat -c '%u' "$key_recovery_dir" 2>/dev/null) || {
			func_log "Cannot inspect abandoned host-key staging owner: $key_recovery_dir"
			return 1
		}
		if [ "$key_recovery_owner" != "$key_rotation_owner" ]; then
			func_log "Refusing abandoned host-key staging directory owned by another user"
			return 1
		fi
		if chmod 700 "$key_recovery_dir"; then :; else
			key_recovery_status=$?
			func_log "Cannot restrict abandoned host-key staging directory (status=$key_recovery_status)"
			return "$key_recovery_status"
		fi

		key_rotation_committed="$key_recovery_dir/rotation_committed"
		key_rotation_started="$key_recovery_dir/rotation_started"
		for key_recovery_marker in "$key_rotation_committed" "$key_rotation_started"; do
			if [ -L "$key_recovery_marker" ] ||
			   { [ -e "$key_recovery_marker" ] && [ ! -f "$key_recovery_marker" ]; }; then
				func_log "Refusing unsafe host-key recovery marker: $key_recovery_marker"
				return 1
			fi
		done

		key_stage_dir="$key_recovery_dir"
		if [ -f "$key_rotation_committed" ]; then
			# Publication completed; only obsolete backups remain to clean.
			func_key_rotation_cleanup || return $?
			continue
		fi

		key_recovery_has_backup=0
		for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
			key_recovery_backup="$key_recovery_dir/old_$key_rotation_name"
			key_recovery_had="$key_recovery_dir/had_$key_rotation_name"
			for key_recovery_file in "$key_recovery_backup" "$key_recovery_had"; do
				if [ -L "$key_recovery_file" ] ||
				   { [ -e "$key_recovery_file" ] && [ ! -f "$key_recovery_file" ]; }; then
					func_log "Refusing unsafe host-key recovery file: $key_recovery_file"
					return 1
				fi
			done
			if [ -f "$key_recovery_backup" ]; then
				key_recovery_metadata=$(stat -c '%u:%h' "$key_recovery_backup" 2>/dev/null) || {
					func_log "Cannot inspect abandoned host-key backup: $key_recovery_backup"
					return 1
				}
				case "$key_recovery_metadata" in
					"$key_rotation_owner:1") ;;
					*) func_log "Refusing unowned or multiply-linked host-key backup: $key_recovery_backup"; return 1 ;;
				esac
				key_recovery_has_backup=1
			fi
		done

		if [ -f "$key_rotation_started" ] || [ "$key_recovery_has_backup" -eq 1 ]; then
			if func_restore_key_rotation; then
				func_key_rotation_cleanup || return $?
			else
				func_log "Interrupted host-key rotation could not be rolled back; recovery data retained in $key_recovery_dir"
				return 1
			fi
		else
			# No destination was moved: this is an interrupted generation-only stage.
			func_key_rotation_cleanup || return $?
		fi
	done
	return 0
}

func_createkeys()
{
	func_storage_dir_prepare || return $?

	key_rotation_owner=$(id -u 2>/dev/null) || {
		func_log "Cannot inspect host-key rotation owner"
		return 1
	}
	case "$key_rotation_owner" in
		''|*[!0-9]*)
			func_log "Invalid host-key rotation owner identity"
			return 1
			;;
	esac
	func_recover_key_rotation || return $?

	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		func_key_rotation_preflight "$key_rotation_name" || return $?
	done

	# The temporary-file applet is disabled in this firmware's BusyBox.
	# Exclusive mkdir under the private parent atomically allocates the stage.
	key_rotation_attempt=0
	key_stage_dir=""
	while [ "$key_rotation_attempt" -lt 10 ]; do
		key_stage_dir="$dir_storage/.newkeys.$.$key_rotation_attempt"
		if (umask 077; mkdir "$key_stage_dir" 2>/dev/null); then
			break
		fi
		key_stage_dir=""
		key_rotation_attempt=$((key_rotation_attempt + 1))
	done
	if [ -z "$key_stage_dir" ]; then
		func_log "Cannot create private host-key rotation staging directory"
		return 1
	fi
	if [ -z "$key_stage_dir" ] || [ -L "$key_stage_dir" ] || [ ! -d "$key_stage_dir" ]; then
		func_log "Refusing invalid host-key rotation staging directory"
		return 1
	fi
	if chmod 700 "$key_stage_dir"; then :; else
		key_rotation_stage_status=$?
		func_log "Cannot restrict host-key rotation staging directory (status=$key_rotation_stage_status)"
		func_key_rotation_cleanup || :
		return "$key_rotation_stage_status"
	fi

	# Generate and validate the complete replacement set before moving originals.
	func_keygen rsa "$key_stage_dir/new_rsa_host_key"
	key_rotation_status=$?
	[ "$key_rotation_status" -eq 0 ] || {
		func_key_rotation_cleanup || :
		return "$key_rotation_status"
	}
	func_keygen dss "$key_stage_dir/new_dss_host_key"
	key_rotation_status=$?
	[ "$key_rotation_status" -eq 0 ] || {
		func_key_rotation_cleanup || :
		return "$key_rotation_status"
	}
	func_keygen ecdsa "$key_stage_dir/new_ecdsa_host_key"
	key_rotation_status=$?
	[ "$key_rotation_status" -eq 0 ] || {
		func_key_rotation_cleanup || :
		return "$key_rotation_status"
	}
	func_keygen ed25519 "$key_stage_dir/new_ed25519_host_key"
	key_rotation_status=$?
	[ "$key_rotation_status" -eq 0 ] || {
		func_key_rotation_cleanup || :
		return "$key_rotation_status"
	}

	# A key generator must leave an owned, singly-linked regular file behind.
	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		key_rotation_generated="$key_stage_dir/new_$key_rotation_name"
		if [ -L "$key_rotation_generated" ] || [ ! -f "$key_rotation_generated" ]; then
			func_log "Dropbear generated an unsafe staged host key: $key_rotation_name"
			func_key_rotation_cleanup || :
			return 1
		fi
		key_rotation_metadata=$(stat -c '%u:%h' "$key_rotation_generated" 2>/dev/null) || {
			key_rotation_status=1
			func_log "Cannot inspect staged host-key metadata: $key_rotation_name"
			func_key_rotation_cleanup || :
			return "$key_rotation_status"
		}
		case "$key_rotation_metadata" in
			"$key_rotation_owner:1") ;;
			*)
				func_log "Refusing unowned or multiply-linked staged host key: $key_rotation_name"
				func_key_rotation_cleanup || :
				return 1
				;;
		esac
	done

	# Record the old set before the first backup move, including absent names.
	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		if [ -f "$dir_storage/$key_rotation_name" ]; then
			if : > "$key_stage_dir/had_$key_rotation_name"; then :; else
				key_rotation_status=$?
				func_log "Cannot record host-key rotation manifest (status=$key_rotation_status)"
				func_key_rotation_cleanup || :
				return "$key_rotation_status"
			fi
		fi
	done
	if : > "$key_stage_dir/rotation_started"; then :; else
		key_rotation_status=$?
		func_log "Cannot mark host-key rotation start (status=$key_rotation_status)"
		func_key_rotation_cleanup || :
		return "$key_rotation_status"
	fi

	# Back up the complete previous set. On any failed move restore moved keys.
	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		if [ -f "$dir_storage/$key_rotation_name" ]; then
			if mv "$dir_storage/$key_rotation_name" "$key_stage_dir/old_$key_rotation_name"; then :; else
				key_rotation_status=$?
				if func_restore_key_rotation; then
					func_key_rotation_cleanup || :
				else
					func_log "Host-key backup rollback incomplete; recovery files retained in $key_stage_dir"
				fi
				return "$key_rotation_status"
			fi
		fi
	done

	# Same-filesystem renames publish each validated key. Roll back every name if
	# one publish fails; retain staging/backups if rollback itself is incomplete.
	for key_rotation_name in rsa_host_key dss_host_key ecdsa_host_key ed25519_host_key; do
		if mv "$key_stage_dir/new_$key_rotation_name" "$dir_storage/$key_rotation_name"; then :; else
			key_rotation_status=$?
			if func_restore_key_rotation; then
				func_key_rotation_cleanup || :
			else
				func_log "Host-key publication rollback incomplete; recovery files retained in $key_stage_dir"
			fi
			return "$key_rotation_status"
		fi
	done

	if : > "$key_stage_dir/rotation_committed"; then :; else
		key_rotation_status=$?
		func_log "Cannot record completed host-key rotation (status=$key_rotation_status)"
		if func_restore_key_rotation; then
			func_key_rotation_cleanup || :
		else
			func_log "Host-key completion rollback incomplete; recovery files retained in $key_stage_dir"
		fi
		return "$key_rotation_status"
	fi
	func_key_rotation_cleanup
}

func_get_extra_args()
{
	func_storage_dir_prepare || return $?

	# Never follow a persistent symlink or treat a FIFO/device as an argument
	# file: this script runs with the privileges of the SSH daemon.
	if [ -L "$extra_args" ] ||
	   { [ -e "$extra_args" ] && [ ! -f "$extra_args" ]; }; then
		func_log "Refusing unsafe daemon-argument file"
		return 1
	fi

	if [ ! -e "$extra_args" ]; then
		# noclobber gives creation O_EXCL semantics, while umask keeps the
		# persisted control file private from the first byte.
		if (umask 077; set -C; printf '%s\n' "-p 22" > "$extra_args"); then :; else
			create_status=$?
			# A concurrent legitimate launcher may have created the file.
			if [ ! -e "$extra_args" ] && [ ! -L "$extra_args" ]; then
				func_log "cannot create daemon-argument file (status=$create_status)"
				return "$create_status"
			fi
		fi
	fi

	if [ -L "$extra_args" ] || [ ! -f "$extra_args" ]; then
		func_log "Refusing replaced or non-regular daemon-argument file"
		return 1
	fi
	args_metadata=$(stat -c '%u:%h' "$extra_args" 2>/dev/null) || {
		func_log "cannot inspect daemon-argument file"
		return 1
	}
	process_owner=$(id -u 2>/dev/null) || {
		func_log "cannot inspect daemon launcher owner"
		return 1
	}
	case "$process_owner" in
		''|*[!0-9]*)
			func_log "invalid daemon launcher owner identity"
			return 1
			;;
	esac
	case "$args_metadata" in
		"$process_owner:1") ;;
		*)
			func_log "Refusing unowned or multiply-linked daemon-argument file"
			return 1
			;;
	esac
	if chmod 600 "$extra_args"; then :; else
		args_chmod_status=$?
		func_log "cannot restrict daemon-argument file (status=$args_chmod_status)"
		return "$args_chmod_status"
	fi
	cat "$extra_args"
}

# Complete only missing host-key types. Startup must never rotate the other
# host identities just because one algorithm's key is absent.
func_ensure_key()
{
	ensure_key_type="$1"
	ensure_key_path="$2"
	func_key_owner_check "$ensure_key_path" || return $?
	if [ -L "$ensure_key_path" ] ||
	   { [ -e "$ensure_key_path" ] && [ ! -f "$ensure_key_path" ]; }; then
		func_log "Refusing unsafe host-key path for $ensure_key_type"
		return 1
	fi
	if [ -f "$ensure_key_path" ]; then
		ensure_key_links=$(stat -c '%h' "$ensure_key_path" 2>/dev/null)
		ensure_key_stat_status=$?
		if [ "$ensure_key_stat_status" -ne 0 ]; then
			func_log "Cannot inspect $ensure_key_type host-key link count (status=$ensure_key_stat_status)"
			return "$ensure_key_stat_status"
		fi
		case "$ensure_key_links" in
			1) ;;
			''|*[!0-9]*)
				func_log "Invalid $ensure_key_type host-key link count"
				return 2
				;;
			*)
				func_log "Refusing multiply-linked $ensure_key_type host key"
				return 1
				;;
		esac
		if chmod 600 "$ensure_key_path"; then :; else
			ensure_key_chmod_status=$?
			func_log "Cannot restrict existing $ensure_key_type host key (status=$ensure_key_chmod_status)"
			return "$ensure_key_chmod_status"
		fi
		func_validate_key "$ensure_key_type" "$ensure_key_path"
		return $?
	fi
	func_keygen "$ensure_key_type" "$ensure_key_path"
}

func_ensurekeys()
{
	func_storage_dir_prepare || return $?
	func_recover_key_rotation || return $?
	func_ensure_key rsa "$rsa_key" || return $?
	func_ensure_key dss "$dss_key" || return $?
	func_ensure_key ecdsa "$ecdsa_key" || return $?
	func_ensure_key ed25519 "$ed25519_key"
}

# A daemonizing launcher can return before its child is visible in procfs.
# Keep a bounded grace window under the caller's lifecycle lock and stop a late
# child only through the process-generation checked func_stop path.
dropbear_start_rollback()
{
	dropbear_rollback_primary_status="$1"
	dropbear_rollback_cleanup_status=0
	dropbear_rollback_grace_unknown=0
	dropbear_rollback_final_state=2

	if func_stop; then
		:
	else
		dropbear_rollback_initial_stop_status=$?
		dropbear_rollback_cleanup_status=$dropbear_rollback_initial_stop_status
		[ "$dropbear_rollback_initial_stop_status" -eq 2 ] &&
			dropbear_rollback_grace_unknown=1
	fi

	dropbear_rollback_attempt=0
	while [ "$dropbear_rollback_attempt" -lt 3 ]; do
		if sleep 1; then
			:
		else
			dropbear_rollback_wait_status=$?
			[ "$dropbear_rollback_cleanup_status" -ne 0 ] ||
				dropbear_rollback_cleanup_status=$dropbear_rollback_wait_status
			dropbear_rollback_grace_unknown=1
			dropbear_rollback_final_state=2
			break
		fi

		if dropbear_process_state; then
			dropbear_rollback_probe_state=0
		else
			dropbear_rollback_probe_state=$?
		fi
		case "$dropbear_rollback_probe_state" in
			1)
				dropbear_rollback_final_state=1
				;;
			0)
				dropbear_rollback_final_state=0
				if func_stop; then
					:
				else
					dropbear_rollback_retry_stop_status=$?
					[ "$dropbear_rollback_cleanup_status" -ne 0 ] ||
						dropbear_rollback_cleanup_status=$dropbear_rollback_retry_stop_status
					[ "$dropbear_rollback_retry_stop_status" -eq 2 ] &&
						dropbear_rollback_grace_unknown=1
				fi
				if dropbear_process_state; then
					dropbear_rollback_after_stop_state=0
				else
					dropbear_rollback_after_stop_state=$?
				fi
				case "$dropbear_rollback_after_stop_state" in
					1) dropbear_rollback_final_state=1 ;;
					0) dropbear_rollback_final_state=0 ;;
					*)
						dropbear_rollback_final_state=2
						dropbear_rollback_grace_unknown=1
						[ "$dropbear_rollback_cleanup_status" -ne 0 ] ||
							dropbear_rollback_cleanup_status=$dropbear_rollback_after_stop_state
						;;
				esac
				;;
			*)
				dropbear_rollback_final_state=2
				dropbear_rollback_grace_unknown=1
				[ "$dropbear_rollback_cleanup_status" -ne 0 ] ||
					dropbear_rollback_cleanup_status=$dropbear_rollback_probe_state
				;;
		esac
		dropbear_rollback_attempt=$((dropbear_rollback_attempt + 1))
	done

	# UNKNOWN is sticky: a later ABSENT sample cannot prove the whole window.
	if [ "$dropbear_rollback_grace_unknown" -eq 0 ] &&
	   [ "$dropbear_rollback_final_state" -eq 1 ]; then
		func_log "startup rollback confirmed daemon absence after grace window (stop status=$dropbear_rollback_cleanup_status)"
	else
		func_log "startup rollback could not confirm daemon absence (status=$dropbear_rollback_cleanup_status state=$dropbear_rollback_final_state unknown=$dropbear_rollback_grace_unknown)"
	fi
	return "$dropbear_rollback_primary_status"
}

func_start()
{
	# Do not launch another listener, or mutate key/config state, unless an
	# incomplete process inventory has been ruled out.
	dropbear_process_state
	process_status=$?
	case "$process_status" in
	0) return 0 ;;
	1) ;;
	*)
		func_log "cannot verify existing daemon state; refusing start"
		return 2
		;;
	esac

	# A non-executable image can still be stat'ed and therefore look ABSENT to
	# the procfs identity scan. Reject it before creating storage or host keys.
	if [ ! -f "$dropbear_bin" ] || [ ! -x "$dropbear_bin" ]; then
		func_log "Dropbear executable is missing or not executable: $dropbear_bin"
		return 127
	fi

	func_storage_dir_prepare || return $?
	args=$(func_get_extra_args)
	args_status=$?
	if [ "$args_status" -ne 0 ]; then
		func_log "cannot read daemon arguments (status=$args_status)"
		return "$args_status"
	fi
	for i in rsa_host_key dss_host_key ecdsa_host_key; do
		old_key="${old_pattern}_${i}"
		if [ -f "$old_key" ]; then
			if mv -n "$old_key" "$dir_storage/$i"; then :; else
				move_status=$?
				func_log "cannot migrate host key $old_key (status=$move_status)"
				return "$move_status"
			fi
		fi
	done
	func_ensurekeys
	key_status=$?
	[ "$key_status" -eq 0 ] || return "$key_status"

	# Keep the persisted whitespace-separated extra_args convention without xargs
	# exit-status translation or pathname expansion.
	if [ -n "$1" ]; then
		args="$1 $args"
	fi
	# Disable pathname expansion only while splitting the legacy extra_args
	# string. set -f is a shell-wide option; leaking it past func_start makes
	# later procfs scans iterate the literal "[0-9]*" instead of numeric PIDs.
	case "$-" in
		*f*) dropbear_start_noglob_was_set=1 ;;
		*) dropbear_start_noglob_was_set=0 ;;
	esac
	set -f
	set -- $args
	[ "$dropbear_start_noglob_was_set" -eq 1 ] || set +f
	if "$dropbear_bin" "$@"; then
		:
	else
		launch_status=$?
		func_log "daemon launch failed (status=$launch_status)"
		dropbear_start_rollback "$launch_status"
		return "$launch_status"
	fi

	attempt=0
	while :; do
		dropbear_process_state
		process_status=$?
		case "$process_status" in
		0) return 0 ;;
		1) ;;
		*)
			func_log "cannot verify daemon startup postcondition"
			dropbear_start_rollback 2
			return 2
			;;
		esac
		if [ "$attempt" -ge 3 ]; then
			func_log "launcher returned success but daemon did not appear"
			dropbear_start_rollback 1
			return 1
		fi
		attempt=$((attempt + 1))
		sleep 1 || return 2
	done
}

func_stop()
{
	if dropbear_process_state; then dropbear_stop_state=0; else dropbear_stop_state=$?; fi
	case "$dropbear_stop_state" in
		1) return 0 ;;
		0) ;;
		*) func_log "cannot verify daemon state; refusing stop"; return 2 ;;
	esac
	dropbear_stop_snapshot="$dropbear_process_pids"
	for dropbear_stop_entry in $dropbear_stop_snapshot; do
		dropbear_stop_pid=${dropbear_stop_entry%%:*}
		dropbear_stop_start=${dropbear_stop_entry#*:}
		if dropbear_process_identity_matches "$dropbear_stop_pid" "$dropbear_stop_start"; then
			if kill -TERM "$dropbear_stop_pid" 2>/dev/null; then :
			else
				dropbear_signal_status=$?
				if dropbear_process_identity_matches "$dropbear_stop_pid" "$dropbear_stop_start"; then
					func_log "TERM failed for verified daemon PID $dropbear_stop_pid (status=$dropbear_signal_status)"
					return "$dropbear_signal_status"
				else
					dropbear_identity_status=$?
					[ "$dropbear_identity_status" -eq 1 ] || return 2
				fi
			fi
		else
			dropbear_identity_status=$?
			[ "$dropbear_identity_status" -eq 1 ] || return 2
		fi
	done
	if dropbear_wait_stopped 5; then return 0; else dropbear_wait_status=$?; fi
	[ "$dropbear_wait_status" -eq 1 ] || return 2
	if dropbear_process_state; then dropbear_stop_snapshot="$dropbear_process_pids"
	else
		dropbear_stop_state=$?
		[ "$dropbear_stop_state" -eq 1 ] && return 0
		return 2
	fi
	for dropbear_stop_entry in $dropbear_stop_snapshot; do
		dropbear_stop_pid=${dropbear_stop_entry%%:*}
		dropbear_stop_start=${dropbear_stop_entry#*:}
		if dropbear_process_identity_matches "$dropbear_stop_pid" "$dropbear_stop_start"; then
			if kill -KILL "$dropbear_stop_pid" 2>/dev/null; then :
			else
				dropbear_signal_status=$?
				if dropbear_process_identity_matches "$dropbear_stop_pid" "$dropbear_stop_start"; then
					func_log "KILL failed for verified daemon PID $dropbear_stop_pid (status=$dropbear_signal_status)"
					return "$dropbear_signal_status"
				else
					dropbear_identity_status=$?
					[ "$dropbear_identity_status" -eq 1 ] || return 2
				fi
			fi
		else
			dropbear_identity_status=$?
			[ "$dropbear_identity_status" -eq 1 ] || return 2
		fi
	done
	if dropbear_wait_stopped 2; then return 0; else dropbear_wait_status=$?; fi
	case "$dropbear_wait_status" in
		1) func_log "verified daemon remained after bounded TERM/KILL waits"; return 1 ;;
		*) func_log "daemon state became unknown during stop"; return 2 ;;
	esac
}

action_status=0
case "$1" in
start)
	func_start "$2"
	action_status=$?
	;;
stop)
	func_stop
	action_status=$?
	;;
newkeys)
	func_createkeys
	action_status=$?
	;;
*)
	echo "Usage: $0 {start|stop|newkeys}"
	action_status=1
	;;
esac
exit "$action_status"
