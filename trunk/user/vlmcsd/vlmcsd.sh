#!/bin/sh

PROCESS_LIFECYCLE_LIB="${PROCESS_LIFECYCLE_LIB:-/usr/lib/process_lifecycle.sh}"
if [ ! -r "$PROCESS_LIFECYCLE_LIB" ]; then
	logger -st "vlmcsd" "process lifecycle helper is unavailable"
	exit 127
fi
. "$PROCESS_LIFECYCLE_LIB" || exit 127

# The detached launcher can report success before its child appears in procfs.
# Reconcile with the identity-checked stop path without masking the readiness error.
vlmcsd_start_rollback()
{
	vlmcsd_rollback_primary_status="$1"
	vlmcsd_rollback_cleanup_status=0
	vlmcsd_rollback_unknown=0
	vlmcsd_rollback_state=2

	# The daemonizing child can appear just after the first stop scan.
	if func_stop; then
		:
	else
		vlmcsd_rollback_status=$?
		vlmcsd_rollback_cleanup_status=$vlmcsd_rollback_status
		[ "$vlmcsd_rollback_status" -eq 2 ] && vlmcsd_rollback_unknown=1
	fi

	vlmcsd_rollback_attempt=0
	while [ "$vlmcsd_rollback_attempt" -lt 3 ]; do
		if sleep 1; then :; else
			vlmcsd_rollback_wait_status=$?
			[ "$vlmcsd_rollback_cleanup_status" -ne 0 ] || vlmcsd_rollback_cleanup_status=$vlmcsd_rollback_wait_status
			vlmcsd_rollback_unknown=1
			vlmcsd_rollback_state=2
			break
		fi
		if pl_process_state vlmcsd; then vlmcsd_rollback_probe=0; else vlmcsd_rollback_probe=$?; fi
		case "$vlmcsd_rollback_probe" in
			1) vlmcsd_rollback_state=1 ;;
			0)
				vlmcsd_rollback_state=0
				# A late child is stopped by the existing identity-safe helper.
				if func_stop; then :; else
					vlmcsd_rollback_status=$?
					[ "$vlmcsd_rollback_cleanup_status" -ne 0 ] || vlmcsd_rollback_cleanup_status=$vlmcsd_rollback_status
					[ "$vlmcsd_rollback_status" -eq 2 ] && vlmcsd_rollback_unknown=1
				fi
				if pl_process_state vlmcsd; then vlmcsd_rollback_after_stop=0; else vlmcsd_rollback_after_stop=$?; fi
				case "$vlmcsd_rollback_after_stop" in
					1) vlmcsd_rollback_state=1 ;;
					0) vlmcsd_rollback_state=0 ;;
					*)
						vlmcsd_rollback_state=2
						vlmcsd_rollback_unknown=1
						[ "$vlmcsd_rollback_cleanup_status" -ne 0 ] || vlmcsd_rollback_cleanup_status=$vlmcsd_rollback_after_stop
						;;
				esac
				;;
			*)
				vlmcsd_rollback_state=2
				vlmcsd_rollback_unknown=1
				[ "$vlmcsd_rollback_cleanup_status" -ne 0 ] || vlmcsd_rollback_cleanup_status=$vlmcsd_rollback_probe
				;;
		esac
		vlmcsd_rollback_attempt=$((vlmcsd_rollback_attempt + 1))
	done

	# UNKNOWN in any grace probe invalidates the complete absence proof.
	if [ "$vlmcsd_rollback_unknown" -eq 0 ] && [ "$vlmcsd_rollback_state" -eq 1 ]; then
		logger -st "vlmcsd" "KMS Activation server startup rollback confirmed absence after grace window."
	else
		logger -st "vlmcsd" "KMS Activation server startup rollback incomplete (status=$vlmcsd_rollback_cleanup_status state=$vlmcsd_rollback_state unknown=$vlmcsd_rollback_unknown)."
	fi
	return "$vlmcsd_rollback_primary_status"
}

func_start(){
	if pl_process_state vlmcsd; then
		logger -st "vlmcsd" "KMS Activation server is already running."
		return 0
	else
		process_status=$?
	fi
	if [ "$process_status" -ne 1 ]; then
		logger -st "vlmcsd" "KMS Activation server state is unknown; refusing duplicate launch."
		return 2
	fi

	if vlmcsd 8>&- -A 30d -R 30d; then
		if pl_wait_started vlmcsd 1 4 1; then
			logger -st "vlmcsd" "KMS Activation server is running."
			return 0
		else
			readiness_status=$?
			if [ "$readiness_status" -eq 1 ]; then
				logger -st "vlmcsd" "KMS Activation server startup timed out; no daemon process appeared."
			else
				logger -st "vlmcsd" "KMS Activation server startup state could not be verified (status=$readiness_status)."
			fi
			vlmcsd_start_rollback "$readiness_status"
			return "$readiness_status"
		fi
	else
		launch_status=$?
		logger -st "vlmcsd" "KMS Activation server launch failed (status=$launch_status)."
		vlmcsd_start_rollback "$launch_status"
		return "$launch_status"
	fi
}

func_stop(){
	if pl_stop_named vlmcsd 3 2; then
		logger -st "vlmcsd" "KMS Activation server stopped."
		return 0
	else
		stop_status=$?
		logger -st "vlmcsd" "KMS Activation server stop failed (status=$stop_status)."
		return "$stop_status"
	fi
}

func_restart()
{
	if func_stop; then
		:
	else
		restart_stop_status=$?
		if pl_process_state vlmcsd; then
			restart_process_state=0
		else
			restart_process_state=$?
		fi
		case "$restart_process_state" in
			1)
				logger -st "vlmcsd" "Stop reported status=$restart_stop_status, but complete process inventory confirms absence; continuing restart."
				;;
			0)
				logger -st "vlmcsd" "Restart aborted because the previous daemon is still running (stop_status=$restart_stop_status)."
				return "$restart_stop_status"
				;;
			*)
				logger -st "vlmcsd" "Restart aborted because previous daemon absence is unknown (stop_status=$restart_stop_status, state=$restart_process_state)."
				return "$restart_stop_status"
				;;
		esac
	fi

	func_start
}

# Keep process inventory, launch readiness, rollback and stop inside one
# per-daemon lock. PID 1 and direct rc commands can both revoke this listener.
vlmcsd_run_locked()
{
	vlmcsd_action="$1"
	if pl_lifecycle_lock_acquire vlmcsd; then
		:
	else
		vlmcsd_lock_status=$?
		logger -st "vlmcsd" "Cannot acquire KMS Activation server lifecycle lock (status=$vlmcsd_lock_status)."
		return "$vlmcsd_lock_status"
	fi

	vlmcsd_action_status=0
	case "$vlmcsd_action" in
		start)
			func_start || vlmcsd_action_status=$?
			;;
		stop)
			func_stop || vlmcsd_action_status=$?
			;;
		restart)
			func_restart || vlmcsd_action_status=$?
			;;
	esac

	if pl_lifecycle_lock_release; then
		:
	else
		vlmcsd_release_status=$?
		logger -st "vlmcsd" "Cannot release KMS Activation server lifecycle lock (status=$vlmcsd_release_status)."
		[ "$vlmcsd_action_status" -ne 0 ] || vlmcsd_action_status=$vlmcsd_release_status
	fi
	return "$vlmcsd_action_status"
}

case "$1" in
start|stop|restart)
	vlmcsd_run_locked "$1"
	;;
*)
	echo "Usage: $0 { start | stop | restart }"
	exit 1
	;;
esac
