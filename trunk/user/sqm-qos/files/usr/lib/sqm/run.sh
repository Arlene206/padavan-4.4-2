#!/bin/sh

# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
#       Copyright (C) 2012-4 Michael D. Taht, Toke Høiland-Jørgensen, Sebastian Moeller


. /etc_ro/sqm.conf

# Checked NVRAM reads keep backend failures distinct from absent keys.
# A missing key remains a successful read with an empty value.
sqm_nvram_read() {
    if SQM_NVRAM_VALUE=$(nvram get "$1"); then
        return 0
    else
        sqm_nvram_read_status=$?
        [ "$sqm_nvram_read_status" -ne 0 ] || sqm_nvram_read_status=1
        echo "sqm: cannot read NVRAM key $1 (status=$sqm_nvram_read_status)" >&2
        return "$sqm_nvram_read_status"
    fi
}

sqm_nvram_export() {
    [ "$#" -eq 2 ] || return 2
    sqm_nvram_read "$2" || return $?
    export "$1=$SQM_NVRAM_VALUE"
}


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
nvram set hw_nat_mode=0 || return $?
nvram commit || return $?
rmmod hw_nat || return $?
}

runmode_2(){
local vlanenable
local vlanid

# Read VLAN selectors before changing the persisted HW-NAT mode or modules.
sqm_nvram_read vlan_filter || return $?
vlanenable="$SQM_NVRAM_VALUE"
case "$vlanenable" in
    '')
        # An absent legacy vlan_filter key means VLAN mode is disabled.
        vlanenable=0
        ;;
    *[!0-9]*)
        echo "sqm: invalid vlan_filter value" >&2
        return 2
        ;;
esac
while [ "$vlanenable" != "0" ] && [ "${vlanenable#0}" != "$vlanenable" ]; do
    vlanenable=${vlanenable#0}
done
if [ "$vlanenable" != "0" ]; then
    sqm_nvram_read vlan_vid_cpu || return $?
    vlanid="$SQM_NVRAM_VALUE"
    case "$vlanid" in
        ''|*[!0-9]*)
            echo "sqm: invalid vlan_vid_cpu value" >&2
            return 2
            ;;
    esac
fi

export IFACE="br0"
nvram set hw_nat_mode=2 || return $?
nvram commit || return $?
rmmod hw_nat || return $?
if [ "$vlanenable" != "0" ]; then
    modprobe -q hw_nat wan_vid="$vlanid" || return $?
else
    modprobe hw_nat || return $?
fi
iwpriv ra0 set hw_nat_register=0 || return $?
iwpriv rai0 set hw_nat_register=0 || return $?
iwpriv rax0 set hw_nat_register=0 || return $?
}

runmode_3(){
export IFACE="br0"
nvram set hw_nat_mode=0 || return $?
nvram commit || return $?
rmmod hw_nat || return $?
}

runmode_4(){
export IFACE
nvram set hw_nat_mode=2 || return $?
nvram commit || return $?
rmmod hw_nat || return $?
modprobe hw_nat || return $?
iwpriv ra0 set hw_nat_register=0 || return $?
iwpriv rai0 set hw_nat_register=0 || return $?
iwpriv rax0 set hw_nat_register=0 || return $?
}


start_sqm_section() {
    local runmode
    local sqm_enabled

    # Selector reads are prerequisites: a backend error must not look like a
    # disabled service or an empty interface.
    sqm_nvram_read sqm_flag || return $?
    runmode="$SQM_NVRAM_VALUE"
    case "$runmode" in
        1) IFACE=eth2 ;;
        2|3) IFACE=br0 ;;
        *) sqm_nvram_read sqm_active || return $?
           IFACE="$SQM_NVRAM_VALUE" ;;
    esac
    if ! sqm_iface_name_is_valid "$IFACE"; then
        echo "sqm: invalid configured interface name" >&2
        return 2
    fi
    [ -z "$RUN_IFACE" ] || [ "$RUN_IFACE" = "$IFACE" ] || return 0

    sqm_nvram_read sqm_enable || return $?
    sqm_enabled="$SQM_NVRAM_VALUE"
    case "$sqm_enabled" in
        '')
            # A missing legacy selector is the normal disabled default.
            return 0
            ;;
        *[!0-9]*)
            echo "sqm: invalid sqm_enable value" >&2
            return 2
            ;;
    esac
    # Preserve numeric legacy values such as 01 while rejecting malformed
    # selectors before the shell test can silently treat them as disabled.
    while [ "${sqm_enabled#0}" != "$sqm_enabled" ]; do
        sqm_enabled=${sqm_enabled#0}
    done
    [ "$sqm_enabled" = "1" ] || return 0

    [ ! -L "$SQM_STATE_DIR" ] || {
        echo "sqm: state directory must not be a symlink" >&2
        return 1
    }
    if [ -L "${SQM_STATE_DIR}/${IFACE}.state" ]; then
        echo "sqm: state file must not be a symlink" >&2
        return 1
    fi
    if [ -e "${SQM_STATE_DIR}/${IFACE}.state" ] &&
       [ ! -f "${SQM_STATE_DIR}/${IFACE}.state" ]; then
        echo "sqm: state file must be a regular file" >&2
        return 1
    fi
    [ -f "${SQM_STATE_DIR}/${IFACE}.state" ] && return 0

    # Read the complete shaping configuration before changing hardware mode,
    # modules, qdiscs or state files. Every CLI status remains observable.
    sqm_nvram_export DOWNLINK sqm_up_speed || return $?
    sqm_nvram_export UPLINK sqm_down_speed || return $?
    sqm_nvram_export LLAM sqm_linklayer_adaptation_mechanism || return $?
    sqm_nvram_export LINKLAYER sqm_linklayer || return $?
    sqm_nvram_export OVERHEAD sqm_overhead || return $?
    sqm_nvram_export STAB_MTU sqm_tcMTU || return $?
    sqm_nvram_export STAB_TSIZE sqm_tcTSIZE || return $?
    sqm_nvram_export STAB_MPU sqm_tcMPU || return $?
    sqm_nvram_export ILIMIT sqm_ilimit || return $?
    sqm_nvram_export ELIMIT sqm_elimit || return $?
    sqm_nvram_export ITARGET sqm_itarget || return $?
    sqm_nvram_export ETARGET sqm_etarget || return $?
    sqm_nvram_export IECN sqm_ingress_ecn || return $?
    sqm_nvram_export EECN sqm_egress_ecn || return $?
    sqm_nvram_export IQDISC_OPTS sqm_iqdisc_opts || return $?
    sqm_nvram_export EQDISC_OPTS sqm_eqdisc_opts || return $?
    sqm_nvram_export TARGET sqm_target || return $?
    sqm_nvram_export SHAPER_BURST sqm_shaper_burst || return $?
    sqm_nvram_export HTB_QUANTUM_FUNCTION sqm_htb_quantum_function || return $?
    sqm_nvram_export QDISC sqm_qdisc || return $?
    sqm_nvram_export SCRIPT sqm_script || return $?

    # Keep the legacy names and preserve caller-supplied debug overrides.
    sqm_nvram_export ZERO_DSCP_INGRESS sqm_squash_dscp || return $?
    sqm_nvram_export IGNORE_DSCP_INGRESS sqm_squash_ingress || return $?
    if [ -z "${SQM_DEBUG:-}" ]; then
        sqm_nvram_export SQM_DEBUG sqm_debug_log || return $?
    fi
    if [ -z "${SQM_VERBOSITY_MAX:-}" ]; then
        sqm_nvram_export SQM_VERBOSITY_MAX sqm_log_level || return $?
    fi
    export SQM_VERBOSITY_MIN

    # The qos UCI names are historically inverted; retain their old mapping.
    if [ "$runmode" = "1" ]; then
        runmode_1 || return $?
    elif [ "$runmode" = "2" ]; then
        runmode_2 || return $?
    elif [ "$runmode" = "3" ]; then
        runmode_3 || return $?
    else
        runmode_4 || return $?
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
