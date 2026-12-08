#!/bin/sh

# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
#       Copyright (C) 2012-4 Michael D. Taht, Toke Høiland-Jørgensen, Sebastian Moeller


. /etc_ro/sqm.conf

ACTION="${1:-start}"
RUN_IFACE="$2"
SQM_LIFECYCLE_LOCK_FILE=/tmp/.sqm-qos.lifecycle.lock
SQM_LIFECYCLE_LOCK_WAIT_SECONDS=30

# SQM has no resident daemon: these files describe qdisc/IFB state.
# This observer is deliberately read-only.
sqm_status() {
    local state_file
    local found=0
    [ -n "${SQM_STATE_DIR}" ] && [ "${SQM_STATE_DIR}" != "/" ] || return 4
    [ ! -L "${SQM_STATE_DIR}" ] || return 4
    if [ ! -e "${SQM_STATE_DIR}" ]; then return 3; fi
    [ -d "${SQM_STATE_DIR}" ] && [ -r "${SQM_STATE_DIR}" ] && [ -x "${SQM_STATE_DIR}" ] || return 4
    for state_file in "${SQM_STATE_DIR}"/*.state; do
        [ ! -L "${state_file}" ] || return 4
        [ -e "${state_file}" ] || continue
        [ -f "${state_file}" ] && [ -r "${state_file}" ] || return 4
        found=1
    done
    [ "${found}" -eq 1 ] && return 0
    return 3
}

if [ "$ACTION" = "status" ]; then
    sqm_status
    exit $?
fi

if ! . "$SQM_LIB_DIR/functions.sh"; then
    echo "sqm: cannot load lifecycle validation helpers" >&2
    exit 1
fi
if [ -n "$RUN_IFACE" ] && ! sqm_iface_name_is_valid "$RUN_IFACE"; then
    echo "sqm: invalid requested interface name" >&2
    exit 2
fi

# Boot and delayed autostart can both enter this coordinator. Serialize all
# qdisc mutations and state-file publication/deletion through one stable inode.
sqm_lifecycle_lock_acquire() {
    sqm_lock_file=$SQM_LIFECYCLE_LOCK_FILE
    case "$sqm_lock_file" in
        /*/*) sqm_lock_dir=${sqm_lock_file%/*} ;;
        *) return 1 ;;
    esac
    [ -n "$sqm_lock_dir" ] || sqm_lock_dir=/
    if [ -L "$sqm_lock_dir" ] || [ ! -d "$sqm_lock_dir" ]; then
        echo "sqm: unsafe lifecycle lock directory" >&2
        return 1
    fi

    sqm_lock_uid=$(id -u 2>/dev/null) || return 1
    case "$sqm_lock_uid" in ''|*[!0-9]*) return 1 ;; esac
    sqm_lock_dir_info=$(stat -c '%u %a' "$sqm_lock_dir" 2>/dev/null) || return 1
    set -- $sqm_lock_dir_info
    # CI and other unprivileged callers legitimately use root-owned,
    # sticky /tmp. Accept only the current user or root as directory owner;
    # writable shared parents still require sticky protection below.
    if [ "$#" -ne 2 ] ||
       { [ "$1" != "$sqm_lock_uid" ] && [ "$1" != 0 ]; }; then
        echo "sqm: lifecycle lock directory owner is unsafe" >&2
        return 1
    fi
    case "$2" in ''|*[!01234567]*) return 1 ;; esac
    sqm_lock_dir_mode=$((0$2))
    if [ $((sqm_lock_dir_mode & 0022)) -ne 0 ] &&
       [ $((sqm_lock_dir_mode & 01000)) -eq 0 ]; then
        echo "sqm: lifecycle lock directory lacks sticky protection" >&2
        return 1
    fi

    if [ -L "$sqm_lock_file" ]; then
        echo "sqm: lifecycle lock file must not be a symlink" >&2
        return 1
    fi
    if [ ! -e "$sqm_lock_file" ]; then
        (umask 077; set -C; : > "$sqm_lock_file") 2>/dev/null || :
    fi
    if [ -L "$sqm_lock_file" ] || [ ! -f "$sqm_lock_file" ]; then
        echo "sqm: lifecycle lock file is not regular" >&2
        return 1
    fi
    sqm_lock_file_info=$(stat -c '%u %a %h' "$sqm_lock_file" 2>/dev/null) || return 1
    set -- $sqm_lock_file_info
    if [ "$#" -ne 3 ] || [ "$1" != "$sqm_lock_uid" ] ||
       [ "$2" != 600 ] || [ "$3" != 1 ]; then
        echo "sqm: lifecycle lock owner, mode or link count is unsafe" >&2
        return 1
    fi

    if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
        echo "sqm: lifecycle lock FD 9 is already occupied" >&2
        return 1
    fi
    if ! exec 9>>"$sqm_lock_file"; then
        echo "sqm: cannot open lifecycle lock file" >&2
        return 1
    fi

    sqm_lock_attempt=0
    while :; do
        if flock -n 9; then
            return 0
        else
            sqm_flock_status=$?
        fi
        case "$sqm_flock_status" in
            1) ;;
            127)
                exec 9>&-
                echo "sqm: flock is unavailable; refusing unlocked lifecycle action" >&2
                return 127
                ;;
            *)
                exec 9>&-
                echo "sqm: flock failed (status=$sqm_flock_status)" >&2
                return "$sqm_flock_status"
                ;;
        esac
        if [ "$sqm_lock_attempt" -ge "$SQM_LIFECYCLE_LOCK_WAIT_SECONDS" ]; then
            exec 9>&-
            echo "sqm: timed out waiting for lifecycle lock" >&2
            return 1
        fi
        sqm_lock_attempt=$((sqm_lock_attempt + 1))
        if ! sleep 1; then
            exec 9>&-
            echo "sqm: sleep failed while waiting for lifecycle lock" >&2
            return 1
        fi
    done
}

stop_statefile() {
    local f="$1"
    # Inactive is an idempotent success. Never source symlinks or non-files.
    if [ ! -e "$f" ] && [ ! -L "$f" ]; then return 0; fi
    [ -f "$f" ] && [ -r "$f" ] && [ ! -L "$f" ] || return 1
    (
        . "$f" || exit $?
        [ -n "$IFACE" ] && [ -n "$SCRIPT" ] || exit 1
        IFACE=$IFACE SCRIPT=$SCRIPT SQM_DEBUG=$SQM_DEBUG \
            SQM_DEBUG_LOG=$SQM_DEBUG_LOG \
            OUTPUT_TARGET=$OUTPUT_TARGET ${SQM_LIB_DIR}/stop-sqm
    )
}

runmode_1(){
export IFACE="eth2"
nvram set hw_nat_mode=0
nvram commit
rmmod hw_nat
}

runmode_2(){
export IFACE="br0"
nvram set hw_nat_mode=2
nvram commit
rmmod hw_nat
vlanenable="$(nvram get vlan_filter )"
if [ "$vlanenable" -ne 0 ]; then
vlanid="$(nvram get vlan_vid_cpu )"
modprobe -q hw_nat wan_vid="$vlanid"
else
modprobe hw_nat
fi 
iwpriv ra0 set hw_nat_register=0
iwpriv rai0 set hw_nat_register=0
iwpriv rax0 set hw_nat_register=0
}

runmode_3(){
export IFACE="br0"
nvram set hw_nat_mode=0
nvram commit
rmmod hw_nat
}

runmode_4(){
export IFACE
nvram set hw_nat_mode=2
nvram commit
rmmod hw_nat
modprobe hw_nat
iwpriv ra0 set hw_nat_register=0
iwpriv rai0 set hw_nat_register=0
iwpriv rax0 set hw_nat_register=0
}


start_sqm_section() {
    runmode="$(nvram get sqm_flag)"
    local section="sqm_"

    # Resolve the interface before scoped filtering or state-marker lookup.
    case "$runmode" in
        1) IFACE=eth2 ;;
        2|3) IFACE=br0 ;;
        *) IFACE="$(nvram get sqm_active)" ;;
    esac
    if ! sqm_iface_name_is_valid "$IFACE"; then
        echo "sqm: invalid configured interface name" >&2
        return 2
    fi
    [ -z "$RUN_IFACE" ] || [ "$RUN_IFACE" = "$IFACE" ] || return 0
    [ "$(nvram get sqm_enable)" -eq 1 ] || return 0
    [ ! -L "$SQM_STATE_DIR" ] || {
        echo "sqm: state directory must not be a symlink" >&2
        return 1
    }
    [ -f "${SQM_STATE_DIR}/${IFACE}.state" ] && return 0

    export DOWNLINK=$(nvram get sqm_up_speed)
    export UPLINK=$(nvram get sqm_down_speed)
    export LLAM=$(nvram get sqm_linklayer_adaptation_mechanism)
    export LINKLAYER=$(nvram get sqm_linklayer)
    export OVERHEAD=$(nvram get sqm_overhead)
    export STAB_MTU=$(nvram get sqm_tcMTU)
    export STAB_TSIZE=$(nvram get sqm_tcTSIZE)
    export STAB_MPU=$(nvram get sqm_tcMPU)
    export ILIMIT=$(nvram get sqm_ilimit)
    export ELIMIT=$(nvram get sqm_elimit)
    export ITARGET=$(nvram get sqm_itarget)
    export ETARGET=$(nvram get sqm_etarget)
    export IECN=$(nvram get sqm_ingress_ecn)
    export EECN=$(nvram get sqm_egress_ecn)
    export IQDISC_OPTS=$(nvram get sqm_iqdisc_opts)
    export EQDISC_OPTS=$(nvram get sqm_eqdisc_opts)
    export TARGET=$(nvram get sqm_target)
    export SHAPER_BURST=$(nvram get sqm_shaper_burst)
    export HTB_QUANTUM_FUNCTION=$(nvram get sqm_htb_quantum_function)
    export QDISC=$(nvram get sqm_qdisc)
    export SCRIPT=$(nvram get sqm_script)

    # The UCI names for these two variables are confusing and should have been
    # changed ages ago. For now, keep the bad UCI names but use meaningful
    # variable names in the scripts to not break user configs.
    export ZERO_DSCP_INGRESS=$(nvram get sqm_squash_dscp)
    export IGNORE_DSCP_INGRESS=$(nvram get sqm_squash_ingress)

    # If SQM_DEBUG or SQM_VERBOSITY_* were passed in via the command line make
    # them available to the other scripts this allows to override sqm's log
    # level as set in the GUI for quick debugging without GUI accesss.
    export SQM_DEBUG=${SQM_DEBUG:-$(nvram get sqm_debug_log)}
    export SQM_VERBOSITY_MAX=${SQM_VERBOSITY_MAX:-$(nvram get sqm_log_level)}
    export SQM_VERBOSITY_MIN
    
if [ "$runmode" = "1" ]; then
	runmode_1
elif [ "$runmode" = "2" ]; then
	runmode_2
elif [ "$runmode" = "3" ]; then
	runmode_3
else   
	runmode_4
fi

    "${SQM_LIB_DIR}/start-sqm"
}

sqm_stop_all() {
    [ ! -L "$SQM_STATE_DIR" ] || {
        echo "sqm: state directory must not be a symlink" >&2
        return 1
    }
    if [ -z "$RUN_IFACE" ]; then
        # Continue across interfaces while preserving the first failure.
        stop_status=0
        for f in "${SQM_STATE_DIR}"/*.state; do
            if stop_statefile "$f"; then
                :
            else
                current_status=$?
                [ "$stop_status" -ne 0 ] || stop_status=$current_status
            fi
        done
        return "$stop_status"
    fi
    stop_statefile "${SQM_STATE_DIR}/${RUN_IFACE}.state"
}

sqm_start_all() {
    # Stopping consumes state files; qdisc metadata generation is start-only.
    if [ ! -d "${SQM_QDISC_STATE_DIR}" ]; then
        ${SQM_LIB_DIR}/update-available-qdiscs
    fi
    start_sqm_section
}

sqm_lifecycle_run_action() {
    case "$ACTION" in
        start)
            sqm_start_all
            ;;
        stop)
            sqm_stop_all
            ;;
        restart)
            # Keep teardown and replacement under the same inter-process lock.
            if sqm_stop_all; then
                sqm_start_all
            else
                restart_stop_status=$?
                echo "sqm: restart aborted because stop failed (status=$restart_stop_status)" >&2
                return "$restart_stop_status"
            fi
            ;;
        *)
            return 2
            ;;
    esac
}

case "$ACTION" in
    start|stop|restart) ;;
    *)
        echo "Usage: $0 { start | stop | restart | status } [interface]" >&2
        exit 2
        ;;
esac

if sqm_lifecycle_lock_acquire; then
    :
else
    lock_status=$?
    exit "$lock_status"
fi
if sqm_lifecycle_run_action; then
    action_status=0
else
    action_status=$?
fi
exec 9>&-
exit "$action_status"
