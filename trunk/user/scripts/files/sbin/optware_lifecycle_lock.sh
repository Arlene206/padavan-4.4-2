#!/bin/sh
# Serialize Optware/Entware startup and teardown. This lock is intentionally
# separate from storage.lock: the C caller owns storage topology, while this
# shell lock prevents delayed service startup racing with an eject's stop hook.

_optware_lifecycle_lock_validate()
{
	optware_lock_file=${1:-/tmp/optware-lifecycle.lock}

	case "$optware_lock_file" in
	/*) ;;
	*) return 1 ;;
	esac
	optware_lock_dir=${optware_lock_file%/*}
	[ -n "$optware_lock_dir" ] || optware_lock_dir=/

	# The production directory is root-owned sticky /tmp. Test callers may
	# use a private owner-only directory. Never follow a replaceable path.
	if [ -L "$optware_lock_dir" ] || [ ! -d "$optware_lock_dir" ] ||
	   [ -L "$optware_lock_file" ] || [ ! -f "$optware_lock_file" ]; then
		return 1
	fi

	optware_lock_uid=$(id -u 2>/dev/null) || return 1
	optware_lock_dir_owner=$(stat -c %u "$optware_lock_dir" 2>/dev/null) || return 1
	optware_lock_dir_mode=$(stat -c %a "$optware_lock_dir" 2>/dev/null) || return 1
	case "$optware_lock_dir_mode" in
	''|*[!01234567]*) return 1 ;;
	esac
	optware_lock_dir_mode_value=$((0$optware_lock_dir_mode))
	optware_lock_dir_write_bits=$((optware_lock_dir_mode_value & 0022))
	optware_lock_dir_sticky=$((optware_lock_dir_mode_value & 01000))
	if [ "$optware_lock_dir_owner" != "$optware_lock_uid" ] ||
	   { [ "$optware_lock_dir_write_bits" -ne 0 ] &&
	     [ "$optware_lock_dir_sticky" -eq 0 ]; }; then
		return 1
	fi

	optware_lock_owner=$(stat -c %u "$optware_lock_file" 2>/dev/null) || return 1
	optware_lock_links=$(stat -c %h "$optware_lock_file" 2>/dev/null) || return 1
	optware_lock_mode=$(stat -c %a "$optware_lock_file" 2>/dev/null) || return 1
	if [ "$optware_lock_owner" != "$optware_lock_uid" ] ||
	   [ "$optware_lock_links" != 1 ] || [ "$optware_lock_mode" != 600 ]; then
		return 1
	fi

	optware_lock_path_identity=$(stat -c '%d:%i' "$optware_lock_file" 2>/dev/null) || return 1
	return 0
}

_optware_lifecycle_lock_open()
{
	if ! _optware_lifecycle_lock_validate "$1"; then
		return 1
	fi

	# dev_init provisions this inode before mdev. Open only after all
	# ownership, mode, link-count and directory checks have succeeded.
	exec 9>>"$optware_lock_file" || return 1
	optware_lock_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/9" 2>/dev/null) || {
		exec 9>&-
		return 1
	}
	if [ "$optware_lock_fd_identity" != "$optware_lock_path_identity" ]; then
		exec 9>&-
		return 1
	fi
	return 0
}

# Managed Optware service hooks may inherit fd 9 from their orchestration
# parent. Accept it only when it still names the validated lock inode; an
# unrelated descriptor or a replaced lock path is never treated as ownership.
optware_lifecycle_lock_is_inherited()
{
	if ! _optware_lifecycle_lock_validate "$1"; then
		return 1
	fi
	optware_lock_fd_identity=$(stat -L -c '%d:%i' "/proc/self/fd/9" 2>/dev/null) || return 1
	[ "$optware_lock_fd_identity" = "$optware_lock_path_identity" ]
}

optware_lifecycle_lock_acquire()
{
	if ! _optware_lifecycle_lock_open "$1"; then
		return 1
	fi
	if ! flock 9; then
		exec 9>&-
		return 1
	fi
	return 0
}

# Teardown runs below storage.lock. A non-blocking acquire avoids reversing
# the lock order when an Optware startup hook itself requests storage eject.
# In that case eject fails closed and can be retried after startup completes.
optware_lifecycle_lock_try_acquire()
{
	if ! _optware_lifecycle_lock_open "$1"; then
		return 1
	fi
	if ! flock -n 9; then
		exec 9>&-
		return 1
	fi
	return 0
}

# Return 0 only for one complete /proc/mounts row matching the exact
# source device and /opt mountpoint. Return 1 for a different mount entry;
# return 2 when arguments or the mount inventory cannot be trusted.
# Enter the global lifecycle lock for a directly invoked package daemon
# controller. An inherited fd 9 is accepted only when it names the validated
# lock inode; an unrelated fd 9 is rejected instead of being overwritten.
# Direct callers use a non-blocking acquisition because storage teardown
# already owns storage.lock and must never wait in the reverse lock order.
optware_lifecycle_lock_enter_service()
{
	[ "$#" -eq 1 ] || return 2
	optware_lifecycle_service_lock_owned=0

	if optware_lifecycle_lock_is_inherited "$1"; then
		return 0
	fi
	if [ -e "/proc/self/fd/9" ]; then
		return 1
	fi
	if ! optware_lifecycle_lock_try_acquire "$1"; then
		return 1
	fi

	optware_lifecycle_service_lock_owned=1
	return 0
}

# Release only a lock acquired by this service controller. A K95 parent that
# inherited fd 9 remains the owner and releases it after its complete hook run.
optware_lifecycle_lock_leave_service()
{
	[ "$#" -eq 0 ] || return 2
	case "${optware_lifecycle_service_lock_owned:-0}" in
	0)
		return 0
		;;
	1)
		optware_lifecycle_lock_release || return $?
		optware_lifecycle_service_lock_owned=0
		return 0
		;;
	*)
		return 2
		;;
	esac
}

# Router daemon controllers also use fd 9 for a pinned removable-media
# directory. Move their scoped lifecycle-lock reference to stdin (fd 0) so
# fd 9 remains available for the download/watch directory and can be inherited
# by the daemon. The parent K95 hook keeps its own fd 9 copy until it returns.
optware_lifecycle_lock_enter_daemon_service()
{
	[ "$#" -eq 1 ] || return 2
	[ "${optware_lifecycle_daemon_service_lock_active:-0}" = 0 ] || return 2
	if optware_lifecycle_lock_enter_service "$1"; then
		:
	else
		optware_daemon_lock_status=$?
		return "$optware_daemon_lock_status"
	fi

	# fd 9 was already validated/acquired. Duplicate its open-file description
	# to fd 0, then free fd 9 for storage path pinning.
	if ! exec 0>&9; then
		optware_lifecycle_lock_leave_service || :
		return 1
	fi
	if ! exec 9>&-; then
		exec 0>&-
		optware_lifecycle_service_lock_owned=0
		return 1
	fi
	optware_lifecycle_service_lock_owned=0
	optware_lifecycle_daemon_service_lock_active=1
	return 0
}

# Closing this controller's fd 0 copy releases only its reference; a parent
# K95 fd 9 remains locked until that parent finishes its complete hook run.
optware_lifecycle_lock_leave_daemon_service()
{
	[ "$#" -eq 0 ] || return 2
	[ "${optware_lifecycle_daemon_service_lock_active:-0}" = 1 ] || return 1
	exec 0>&- || return 1
	optware_lifecycle_daemon_service_lock_active=0
	return 0
}


# Print mounted/absent for one complete mount inventory. Return 2 when the
# procfs file is unreadable, empty, malformed, or ambiguous; callers must not
# interpret UNKNOWN as an absent mount.
optware_lifecycle_mount_state()
{
	[ "$#" -eq 2 ] || return 2
	[ -n "$1" ] && [ -n "$2" ] || return 2

	_mount_state_result=$(awk -v wanted_mountpoint="$1" -v procfile="$2" '
	BEGIN {
		while ((read_status = (getline line < procfile)) > 0) {
			records++
			$0 = line
			if (NF != 6 || $1 == "" || $2 == "" || $3 == "" ||
			    $4 == "" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/)
				invalid = 1
			else if ($2 == wanted_mountpoint)
				found++
		}
		if (read_status < 0)
			invalid = 1
		close_status = close(procfile)
		if (close_status != 0 || records == 0 || invalid || found > 1)
			print "unknown"
		else if (found == 1)
			print "mounted"
		else
			print "absent"
	}' 9>&- 2>/dev/null) || return 2

	case $_mount_state_result in
	mounted|absent)
		printf '%s\n' "$_mount_state_result"
		return 0
		;;
	*)
		return 2
		;;
	esac
}

optware_lifecycle_mount_matches()
{
	[ "$#" -eq 3 ] || return 2
	[ -n "$1" ] && [ -n "$2" ] && [ -n "$3" ] || return 2
	[ "$2" = "/opt" ] || return 1

	# BusyBox awk 1.24 may collapse nonzero exit values to status 1.
	# Emit an explicit result token so UNKNOWN remains distinct from no match.
	_mount_match_result=$(awk -v wanted_device="$1" -v wanted_mountpoint="$2" '
	{
		records++
		if (NF != 6 || $1 == "" || $2 == "" || $3 == "" ||
		    $4 == "" || $5 !~ /^[0-9]+$/ || $6 !~ /^[0-9]+$/) {
			invalid = 1
			next
		}
		if ($1 == wanted_device && $2 == wanted_mountpoint)
			found++
	}
	END {
		if (records == 0 || invalid || found > 1)
			print "unknown"
		else if (found == 1)
			print "match"
		else
			print "different"
	}' "$3" 2>/dev/null) || return 2

	case $_mount_match_result in
	match) return 0 ;;
	different) return 1 ;;
	unknown) return 2 ;;
	*) return 2 ;;
	esac
}

# Resolve a service-hook symlink only when its canonical target remains
# beneath the mounted Optware root. Package hooks may intentionally link to
# /opt/bin, but a leaf link to a host path must never run as root.
optware_lifecycle_resolve_service_hook()
{
	local _optware_hook_root _optware_hook_path _optware_hook_resolved

	[ "$#" -eq 2 ] || return 2
	_optware_hook_root=$1
	_optware_hook_path=$2

	case "$_optware_hook_path" in
		"$_optware_hook_root"/*) ;;
		*) return 1 ;;
	esac

	# -n plus a sentinel preserves a target pathname ending in newline.
	_optware_hook_resolved=$(readlink -f -n "$_optware_hook_path" && printf '\001') || return 1
	_optware_hook_resolved=${_optware_hook_resolved%?}
	case "$_optware_hook_resolved" in
		"$_optware_hook_root"/*) ;;
		*) return 1 ;;
	esac
	[ -f "$_optware_hook_resolved" ] && [ -x "$_optware_hook_resolved" ] || return 1

	optware_lifecycle_resolved_service_hook=$_optware_hook_resolved
	return 0
}

# Only explicitly marked hooks and the known aria2/transmission S/K
# wrappers receive fd 9. These managed hooks synchronously invoke the daemon
# controllers, which validate this inherited lock inode. Arbitrary user hooks
# and all unrecognized hooks keep the descriptor closed.
optware_lifecycle_run_service()
{
	local _optware_service_exec _optware_service_root

	[ "$#" -ge 2 ] && [ "$#" -le 3 ] || return 1
	_optware_service_exec=$1
	_optware_service_root=${3:-}
	if [ -n "$_optware_service_root" ]; then
		if ! optware_lifecycle_resolve_service_hook "$_optware_service_root" "$1"; then
			logger -t "optware" "refusing service hook outside mounted tree: $1" || :
			return 1
		fi
		_optware_service_exec=$optware_lifecycle_resolved_service_hook
	fi

	_optware_service_lock_marker=$(sed -n '2p' "$_optware_service_exec" 2>/dev/null) || return 1
	if [ "$_optware_service_lock_marker" = "# OPTWARE_LIFECYCLE_LOCK_FD=9" ]; then
		"$_optware_service_exec" "$2"
	else
		case "${1##*/}" in
		S??aria2|S??transmission|K95aria2|K95transmission)
			"$_optware_service_exec" "$2"
			;;
		*)
			"$_optware_service_exec" "$2" 9>&-
			;;
		esac
	fi
}

# Start services in S??* order. If a hook fails, stop that possibly partially
# started hook and every earlier successful hook in reverse order. Positional
# parameters retain complete pathnames (including spaces and newlines), unlike
# parsing `ls` output through command substitution.
# Only marked managed hooks inherit fd 9; arbitrary hooks keep it closed.
optware_lifecycle_start_services()
{
	_optware_service_dir=
	[ "$#" -ge 1 ] && [ "$#" -le 2 ] || return 1
	_optware_service_dir=$1
	_optware_service_root=${2:-}
	if [ -z "$_optware_service_dir" ] || [ ! -d "$_optware_service_dir" ] ||
	   [ ! -r "$_optware_service_dir" ] || [ ! -x "$_optware_service_dir" ]; then
		logger -t "opt-start.sh" "cannot access Optware service directory: $_optware_service_dir" || :
		return 1
	fi
	set --

	for _optware_service in "$_optware_service_dir"/S??*; do
		[ -e "$_optware_service" ] || continue
		[ -f "$_optware_service" ] && [ -x "$_optware_service" ] || continue
		if optware_lifecycle_run_service "$_optware_service" start "$_optware_service_root"; then
			# Prepend so the list is already in reverse start order.
			set -- "$_optware_service" "$@"
			continue
		fi

		logger -t "opt-start.sh" "service start failed: $_optware_service" || :
		# A failing start hook may have changed state before returning nonzero.
		set -- "$_optware_service" "$@"
		_optware_rollback_failed=0
		for _optware_rollback_service in "$@"; do
			if ! optware_lifecycle_run_service "$_optware_rollback_service" stop "$_optware_service_root"; then
				logger -t "opt-start.sh" "service rollback failed: $_optware_rollback_service" || :
				_optware_rollback_failed=1
			fi
		done
		if [ "$_optware_rollback_failed" -ne 0 ]; then
			logger -t "opt-start.sh" "Optware startup rollback was incomplete" || :
		fi
		return 1
	done

	return 0
}
# Stop every executable service in reverse startup order. Continue after an
# individual failure so remaining services still get a chance to release state.
# The caller must keep /opt mounted if any stop operation cannot complete.
optware_lifecycle_stop_services()
{
	_optware_service_dir=
	[ "$#" -ge 1 ] && [ "$#" -le 2 ] || return 1
	_optware_service_dir=$1
	_optware_service_root=${2:-}
	_optware_stop_failed=0

	if [ -z "$_optware_service_dir" ] || [ ! -d "$_optware_service_dir" ]; then
		return 1
	fi

	# Keep reverse S??* startup order without parsing ls output. Prepending
	# complete pathnames to positional parameters preserves spaces/newlines.
	set --
	for _optware_service in "$_optware_service_dir"/S??*; do
		[ -e "$_optware_service" ] || continue
		[ -f "$_optware_service" ] && [ -x "$_optware_service" ] || continue
		set -- "$_optware_service" "$@"
	done

	for _optware_service in "$@"; do
		if ! optware_lifecycle_run_service "$_optware_service" stop "$_optware_service_root"; then
			logger -t "opt-umount.sh" "service stop failed: $_optware_service" || :
			_optware_stop_failed=1
		fi
	done

	return "$_optware_stop_failed"
}
# Return 0 when the exact path is active, 1 when inactive, and 2 when the
# procfs inventory is unreadable or malformed. Never interpret an unknown
# inventory as proof that a swap file is inactive.
_optware_lifecycle_swap_is_active()
{
	[ "$#" -eq 2 ] || return 2

	awk -v wanted="$1" -v procfile="$2" '
	BEGIN {
		while ((read_status = (getline line < procfile)) > 0) {
			records++
			$0 = line
			if (records == 1) {
				if (NF != 5 || $1 != "Filename" || $2 != "Type" ||
				    $3 != "Size" || $4 != "Used" || $5 != "Priority")
					invalid = 1
				continue
			}

			if (NF != 5 || ($2 != "file" && $2 != "partition") ||
			    $3 !~ /^[0-9]+$/ || $4 !~ /^[0-9]+$/ ||
			    $5 !~ /^-?[0-9]+$/) {
				invalid = 1
				continue
			}
			if ($1 == wanted) {
				if (found)
					invalid = 1
				found = 1
			}
		}
		if (read_status < 0)
			invalid = 1
		close_status = close(procfile)
		if (close_status != 0)
			invalid = 1
		if (records == 0 || invalid)
			exit 2
		if (found)
			exit 0
		exit 1
	}' 9>&- 2>/dev/null
}

# Release one exact swap path and verify that it disappeared from a complete
# /proc/swaps snapshot. A successful swapoff command alone is not sufficient.
# The optional inventory path exists only for the host regression harness.
optware_lifecycle_swapoff_file()
{
	[ "$#" -ge 1 ] && [ "$#" -le 2 ] && [ -n "$1" ] || return 1
	_optware_swap_path=$1
	_optware_swaps_file=${2:-/proc/swaps}

	if _optware_lifecycle_swap_is_active "$_optware_swap_path" "$_optware_swaps_file"; then
		if ! swapoff "$_optware_swap_path" 9>&- 2>/dev/null; then
			logger -t "opt-umount.sh" "swapoff failed for $_optware_swap_path" 9>&- || :
			return 1
		fi

		if _optware_lifecycle_swap_is_active "$_optware_swap_path" "$_optware_swaps_file"; then
			logger -t "opt-umount.sh" "swap remains active after swapoff: $_optware_swap_path" 9>&- || :
			return 1
		else
			_optware_swap_state=$?
			if [ "$_optware_swap_state" -ne 1 ]; then
				logger -t "opt-umount.sh" "cannot verify swap release for $_optware_swap_path" 9>&- || :
				return 1
			fi
		fi

		logger -t "opt-umount.sh" "Deactivate swap file $_optware_swap_path SUCCESS!" 9>&- || :
		return 0
	else
		_optware_swap_state=$?
		if [ "$_optware_swap_state" -eq 1 ]; then
			return 0
		fi
		logger -t "opt-umount.sh" "cannot read a complete swap inventory; refusing to unmount $_optware_swap_path" 9>&- || :
		return 1
	fi
}

# Retry one failed /opt unmount, but never report success when both attempts
# fail. Keep fd 9 closed in child processes so they cannot inherit the lock.
optware_lifecycle_umount_opt()
{
	if umount /opt 9>&-; then
		return 0
	fi

	logger -t "opt-umount.sh" "umount /opt FAILED! Device is busy? Retrying." || :
	sleep 1 || :
	if umount /opt 2>/dev/null 9>&-; then
		return 0
	fi

	logger -t "opt-umount.sh" "retry umount /opt FAILED!" || :
	return 1
}

# Preserve NVRAM backend errors instead of collapsing them into an empty
# selector. A missing key remains a successful empty result.
# Report failures when removable-storage startup notification cannot be stored.
# Validate a path beneath the bind-mounted, potentially untrusted /opt tree.
# Existing components must be real directories; an existing leaf must have
# the requested type. Missing components are allowed so callers can create
# them one at a time without mkdir -p following an earlier symlink.
optware_lifecycle_validate_opt_path()
{
	[ "$#" -eq 3 ] || return 2
	_optware_path_root=$1
	_optware_path=$2
	_optware_path_kind=$3

	case "$_optware_path_root" in
		/*) ;;
		*) return 1 ;;
	esac
	case "$_optware_path" in
		"$_optware_path_root"/*) ;;
		*) return 1 ;;
	esac
	case "$_optware_path_kind" in
		directory|file) ;;
		*) return 2 ;;
	esac
	if [ -L "$_optware_path_root" ] || [ ! -d "$_optware_path_root" ]; then
		return 1
	fi

	_optware_path_remaining=${_optware_path#"$_optware_path_root"/}
	_optware_path_current=$_optware_path_root
	while :; do
		case "$_optware_path_remaining" in
			*/*)
				_optware_path_component=${_optware_path_remaining%%/*}
				_optware_path_remaining=${_optware_path_remaining#*/}
				_optware_path_final=0
				;;
			*)
				_optware_path_component=$_optware_path_remaining
				_optware_path_remaining=
				_optware_path_final=1
				;;
		esac
		case "$_optware_path_component" in
			''|.|..) return 1 ;;
		esac
		_optware_path_current="$_optware_path_current/$_optware_path_component"
		[ ! -L "$_optware_path_current" ] || return 1

		if [ "$_optware_path_final" -eq 1 ]; then
			if [ -e "$_optware_path_current" ]; then
				case "$_optware_path_kind" in
					directory) [ -d "$_optware_path_current" ] || return 1 ;;
					file) [ -f "$_optware_path_current" ] || return 1 ;;
				esac
			fi
			return 0
		fi
		if [ -e "$_optware_path_current" ] &&
		   [ ! -d "$_optware_path_current" ]; then
			return 1
		fi
	done
}


# Revalidate the complete path from the mounted /opt root immediately before
# executing removable-media service hooks. Mount-time validation alone is not
# sufficient: /opt/etc or /opt/etc/init.d may have been replaced afterwards.
optware_lifecycle_run_services_checked()
{
	local _optware_checked_root _optware_checked_path _optware_checked_action

	[ "$#" -eq 3 ] || return 2
	_optware_checked_root=$1
	_optware_checked_path=$2
	_optware_checked_action=$3

	if ! optware_lifecycle_validate_opt_path \
		"$_optware_checked_root" "$_optware_checked_path" directory; then
		logger -t "optware" "refusing service hooks through an unsafe path: $_optware_checked_path" || :
		return 1
	fi
	if [ ! -d "$_optware_checked_path" ] ||
	   [ ! -r "$_optware_checked_path" ] ||
	   [ ! -x "$_optware_checked_path" ]; then
		logger -t "optware" "service hook directory is unavailable: $_optware_checked_path" || :
		return 1
	fi

	case "$_optware_checked_action" in
		start) optware_lifecycle_start_services "$_optware_checked_path" "$_optware_checked_root" ;;
		stop) optware_lifecycle_stop_services "$_optware_checked_path" "$_optware_checked_root" ;;
		*) return 2 ;;
	esac
}


# Remove a staged default hook and its private sibling directory.
_optware_lifecycle_remove_default_stage()
{
	[ "$#" -eq 2 ] || return 2
	local _optware_stage_dir=$1
	local _optware_stage_file=$2
	local _optware_stage_status=0

	if [ -e "$_optware_stage_file" ] || [ -L "$_optware_stage_file" ]; then
		rm -f "$_optware_stage_file" || _optware_stage_status=1
	fi
	if [ -d "$_optware_stage_dir" ] && [ ! -L "$_optware_stage_dir" ]; then
		rmdir "$_optware_stage_dir" || _optware_stage_status=1
	fi
	return "$_optware_stage_status"
}

# Publish firmware-generated defaults without truncating an existing file.
# The private sibling directory keeps the staged inode on the target filesystem;
# ln -T installs it only if the final name is still absent.
optware_lifecycle_create_default_file()
{
	[ "$#" -eq 3 ] || return 2
	local _optware_default_root=$1
	local _optware_default_target=$2
	local _optware_default_mode=$3
	local _optware_default_parent
	local _optware_default_stage_dir
	local _optware_default_stage_file
	local _optware_default_stage_attempt=0
	local _optware_default_stage_status
	local _optware_default_stage_created=0

	case "$_optware_default_mode" in
		600|644|755) ;;
		*) return 2 ;;
	esac
	case "$_optware_default_target" in
		/*/*) _optware_default_parent=${_optware_default_target%/*} ;;
		*) return 1 ;;
	esac
	optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_parent" directory || return 1
	optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_target" file || return 1

	# Existing regular files are user-owned and must not be overwritten.
	if [ -e "$_optware_default_target" ] || [ -L "$_optware_default_target" ]; then
		[ -f "$_optware_default_target" ] && [ ! -L "$_optware_default_target" ]
		return $?
	fi

	while [ "$_optware_default_stage_attempt" -lt 16 ]; do
		_optware_default_stage_dir="${_optware_default_target}.optware-default.$$.${_optware_default_stage_attempt}"
		optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_stage_dir" directory || return 1
		# Avoid a noisy mkdir failure for a known stale candidate. The exclusive
		# mkdir below remains the race-safe ownership test.
		if [ -e "$_optware_default_stage_dir" ] || [ -L "$_optware_default_stage_dir" ]; then
			if [ -d "$_optware_default_stage_dir" ] && [ ! -L "$_optware_default_stage_dir" ]; then
				_optware_default_stage_attempt=$((_optware_default_stage_attempt + 1))
				continue
			fi
			return 1
		fi
		if (umask 077; mkdir "$_optware_default_stage_dir" 2>/dev/null); then
			_optware_default_stage_created=1
			break
		else
			_optware_default_stage_status=$?
		fi
		# A concurrent creator may have won after the absence check.
		if [ -d "$_optware_default_stage_dir" ] && [ ! -L "$_optware_default_stage_dir" ]; then
			_optware_default_stage_attempt=$((_optware_default_stage_attempt + 1))
			continue
		fi
		return "$_optware_default_stage_status"
	done
	# Exhausting every candidate means none of the directories is ours.
	# Never write into a stale or concurrently-created stage directory.
	[ "$_optware_default_stage_created" -eq 1 ] || return 1
	_optware_default_stage_file="$_optware_default_stage_dir/content"
	if ! optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_stage_file" file; then
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi
	if ! (umask 077; cat > "$_optware_default_stage_file"); then
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi
	if ! chmod "$_optware_default_mode" "$_optware_default_stage_file"; then
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi
	if ! optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_stage_file" file ||
	   ! optware_lifecycle_validate_opt_path "$_optware_default_root" "$_optware_default_target" file; then
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi

	# Another writer may have won the race. Preserve a regular file; reject
	# symlinks, directories and every other non-regular destination.
	if [ -e "$_optware_default_target" ] || [ -L "$_optware_default_target" ]; then
		if [ -f "$_optware_default_target" ] && [ ! -L "$_optware_default_target" ]; then
			_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file"
			return $?
		fi
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi
	if ! ln -T "$_optware_default_stage_file" "$_optware_default_target"; then
		if [ -f "$_optware_default_target" ] && [ ! -L "$_optware_default_target" ]; then
			_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file"
			return $?
		fi
		_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file" || :
		return 1
	fi
	_optware_lifecycle_remove_default_stage "$_optware_default_stage_dir" "$_optware_default_stage_file"
}

# Preserve pre-existing custom S10 hooks. Create only a missing symlink and use
# ln -sT so a destination-directory race cannot redirect the new link.
optware_lifecycle_ensure_service_link()
{
	[ "$#" -eq 3 ] || return 2
	local _optware_link_root=$1
	local _optware_link_path=$2
	local _optware_link_target=$3
	local _optware_link_parent

	case "$_optware_link_path" in
		/*/*) _optware_link_parent=${_optware_link_path%/*} ;;
		*) return 1 ;;
	esac
	optware_lifecycle_validate_opt_path "$_optware_link_root" "$_optware_link_parent" directory || return 1
	optware_lifecycle_validate_opt_path "$_optware_link_root" "$_optware_link_target" file || return 1

	if [ -L "$_optware_link_path" ]; then
		return 0
	fi
	if [ -e "$_optware_link_path" ]; then
		[ -f "$_optware_link_path" ] && return 0
		return 1
	fi
	if ln -sT "$_optware_link_target" "$_optware_link_path"; then
		return 0
	fi
	# A concurrent regular hook or symlink is user-owned; never replace it.
	if [ -L "$_optware_link_path" ] || [ -f "$_optware_link_path" ]; then
		return 0
	fi
	return 1
}

# Atomically publish a host symlink without following or entering a
# destination directory that appears after validation.
optware_lifecycle_publish_host_link()
{
	[ "$#" -eq 2 ] || return 2
	local optware_host_link_target=$1
	local optware_host_link_dest=$2
	local optware_host_link_stage="${optware_host_link_dest}.optware-link.$$"

	[ -n "$optware_host_link_target" ] && [ -n "$optware_host_link_dest" ] || return 2
	[ ! -e "$optware_host_link_stage" ] && [ ! -L "$optware_host_link_stage" ] || return 1
	if ! ln -sT "$optware_host_link_target" "$optware_host_link_stage"; then
		return 1
	fi
	if ! mv -fT "$optware_host_link_stage" "$optware_host_link_dest"; then
		if ! rm -f "$optware_host_link_stage"; then
			return 1
		fi
		return 1
	fi
	return 0
}

# Preserve the host localtime entry across separate Optware mount/teardown processes.
# A sibling backup retains the exact file or symlink; an exclusive marker represents prior absence.
optware_lifecycle_save_host_localtime()
{
	[ "$#" -eq 1 ] && [ -n "$1" ] || return 2
	local optware_localtime_path=$1
	local optware_localtime_backup="${1}.optware-backup"
	local optware_localtime_absent="${1}.optware-absent"
	local optware_localtime_old_umask

	if [ -e "$optware_localtime_backup" ] || [ -L "$optware_localtime_backup" ] ||
	   [ -e "$optware_localtime_absent" ] || [ -L "$optware_localtime_absent" ]; then
		return 1
	fi
	if [ -L "$optware_localtime_path" ] || [ -f "$optware_localtime_path" ]; then
		mv -fT "$optware_localtime_path" "$optware_localtime_backup"
		return $?
	fi
	[ ! -e "$optware_localtime_path" ] || return 1
	optware_localtime_old_umask=$(umask) || return 1
	umask 077 || return 1
	if ! (set -C; : > "$optware_localtime_absent"); then
		umask "$optware_localtime_old_umask" || :
		return 1
	fi
	umask "$optware_localtime_old_umask" || return 1
	return 0
}

optware_lifecycle_restore_host_localtime()
{
	[ "$#" -eq 1 ] && [ -n "$1" ] || return 2
	local optware_localtime_path=$1
	local optware_localtime_backup="${1}.optware-backup"
	local optware_localtime_absent="${1}.optware-absent"
	local optware_localtime_has_backup=0
	local optware_localtime_has_absent=0

	if [ -e "$optware_localtime_backup" ] || [ -L "$optware_localtime_backup" ]; then
		optware_localtime_has_backup=1
	fi
	if [ -e "$optware_localtime_absent" ] || [ -L "$optware_localtime_absent" ]; then
		optware_localtime_has_absent=1
	fi
	[ "$optware_localtime_has_backup" -eq 0 ] || [ "$optware_localtime_has_absent" -eq 0 ] || return 1

	if [ "$optware_localtime_has_backup" -eq 1 ]; then
		[ -f "$optware_localtime_backup" ] || [ -L "$optware_localtime_backup" ] || return 1
		mv -fT "$optware_localtime_backup" "$optware_localtime_path" || return 1
		return 0
	fi
	if [ "$optware_localtime_has_absent" -eq 1 ]; then
		[ -f "$optware_localtime_absent" ] && [ ! -L "$optware_localtime_absent" ] || return 1
		if [ -L "$optware_localtime_path" ]; then
			rm -f "$optware_localtime_path" || return 1
		elif [ -e "$optware_localtime_path" ]; then
			return 1
		fi
		rm -f "$optware_localtime_absent" || return 1
	fi
	return 0
}

# Return 0 when a regular/legacy-missing localtime leaf may be linked to
# the host, 2 when an Optware-managed symlink must be left alone, and 1 when
# the non-symlink path is unsafe. In particular, do not create a host ->
# /opt/etc/localtime link when Entware already points that leaf back to the
# host's /etc/localtime or to a zoneinfo symlink.
optware_lifecycle_localtime_source_state()
{
	[ "$#" -eq 2 ] && [ -n "$1" ] && [ -n "$2" ] || return 3
	[ ! -L "$2" ] || return 2
	optware_lifecycle_validate_opt_path "$1" "$2" file
}

# Distinguish a missing optional /opt directory from an unsafe symlink.
# Return 0 for a real directory, 1 when absent/not a directory, and 3 for a symlink.
optware_lifecycle_check_opt_source()
{
	[ "$#" -eq 1 ] && [ -n "$1" ] || return 2
	[ ! -L "$1" ] || return 3
	[ -d "$1" ] || return 1
	return 0
}

optware_lifecycle_request_mount_start()
{
	[ "$#" -eq 0 ] || return 2
	nvram settmp usb_opt_start=1
}

optware_lifecycle_read_enable_mode()
{
	[ "$#" -eq 0 ] || return 2
	_optware_enable_value=$(nvram get_checked optw_enable) || {
		_optware_enable_status=$?
		return "$_optware_enable_status"
	}
	[ -n "$_optware_enable_value" ] || return 0
	printf '%s\n' "$_optware_enable_value"
}

# Run a package bootstrapper without leaking the lifecycle lock to it.
# Preserve the updater's exit status so the startup caller can fail closed.
optware_lifecycle_run_package_updater()
{
	[ "$#" -eq 1 ] && [ -n "$1" ] || return 2
	if "$1" 9>&-; then
		return 0
	else
		_optware_updater_status=$?
		return "$_optware_updater_status"
	fi
}

optware_lifecycle_lock_release()
{
	# Callers must close fd 9 in child commands to avoid inherited locks.
	exec 9>&-
}
