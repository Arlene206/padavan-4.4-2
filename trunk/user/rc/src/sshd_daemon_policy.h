#ifndef PADAVAN_SSHD_DAEMON_POLICY_H
#define PADAVAN_SSHD_DAEMON_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "process_presence_start_policy.h"


/*
 * Read sshd_enable without collapsing an NVRAM backend error into the
 * historical disabled default. Missing/empty keeps mode zero; malformed,
 * out-of-range and inconsistent API results are rejected.
 */
static inline int
sshd_nvram_mode_status(int api_result, int saved_errno,
                       const char *value, int *mode)
{
    const char *cursor;
    char *end;
    long parsed;

    if (!mode)
        return EINVAL;
    if (api_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (api_result == 0) {
        if (value)
            return EIO;
        *mode = 0;
        return 0;
    }
    if (api_result != 1 || !value)
        return EIO;

    cursor = value;
    while (*cursor && isspace((unsigned char)*cursor))
        ++cursor;
    if (!*cursor) {
        *mode = 0;
        return 0;
    }

    errno = 0;
    parsed = strtol(cursor, &end, 10);
    if (end == cursor)
        return EINVAL;
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
        return ERANGE;
    while (*end && isspace((unsigned char)*end))
        ++end;
    if (*end)
        return EINVAL;

    /* sshd_enable supports only 0=disabled, 1=Dropbear and 2=OpenSSH. */
    if (parsed < 0 || parsed > 2)
        return EINVAL;

    *mode = (int)parsed;
    return 0;
}

/* Direct starts also require a complete inventory confirming absence. */
static inline int
sshd_start_allowed(enum process_presence process_state)
{
	return process_state == PROCESS_PRESENCE_ABSENT;
}

/* UNKNOWN initial inventory must never trigger a name-based stop. */
static inline int
sshd_restart_before_state_allows_stop(enum process_presence process_state)
{
	return process_state == PROCESS_PRESENCE_ABSENT ||
	       process_state == PROCESS_PRESENCE_RUNNING;
}

/* Stop only when the initial inventory confirms a running daemon. */
static inline int
sshd_restart_requires_stop(enum process_presence process_state)
{
	return process_state == PROCESS_PRESENCE_RUNNING;
}

/* A detached launcher is successful only after its daemon is confirmed RUNNING. */
static inline int
sshd_start_postcondition(int launcher_status,
			 enum process_presence process_state)
{
	return process_presence_start_postcondition(launcher_status, process_state);
}

/* Restart only after both the stop command and process inventory confirm absence. */
static inline int
sshd_restart_can_start(int stop_status, enum process_presence process_state)
{
	return stop_status == 0 && process_state == PROCESS_PRESENCE_ABSENT;
}

/* Preserve a conservative warning when startup rollback cannot prove absence. */
static inline int
sshd_failed_start_preserve_running_state(enum process_presence after_stop)
{
	return after_stop != PROCESS_PRESENCE_ABSENT;
}

/* An unknown before/after state requires conservative firewall reconciliation. */
static inline int
sshd_firewall_refresh_required(enum process_presence before,
			       enum process_presence after)
{
	return before == PROCESS_PRESENCE_UNKNOWN ||
	       after == PROCESS_PRESENCE_UNKNOWN || before != after;
}

/* Fail closed if public SSH remains or its postcondition is unknown after a failed firewall refresh. */
static inline int
sshd_firewall_failure_requires_stop(int firewall_status,
			    enum process_presence after_state)
{
	return firewall_status != 0 &&
	       after_state != PROCESS_PRESENCE_ABSENT;
}

/* Keep process inventory and stop targeting on the same selected daemon. */
static inline const char *
sshd_process_name_for_binaries(int dropbear_available, int openssh_available)
{
	if (dropbear_available)
		return "dropbear";
	if (openssh_available)
		return "sshd";
	return NULL;
}

/* Never select a daemon name when either binary inspection is uncertain. */
static inline int
sshd_process_name_status(int dropbear_status, int dropbear_available,
                         int openssh_status, int openssh_available,
                         const char **process_name)
{
	if (!process_name)
		return EINVAL;
	*process_name = NULL;
	if (dropbear_status != 0)
		return dropbear_status > 0 ? dropbear_status : EIO;
	if (openssh_status != 0)
		return openssh_status > 0 ? openssh_status : EIO;
	*process_name = sshd_process_name_for_binaries(
		dropbear_available, openssh_available);
	return 0;
}

#endif
