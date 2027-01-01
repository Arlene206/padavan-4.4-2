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

/*
 * A bounded stop operation can report a compensated error after the
 * previous daemon has exited. A complete merged inventory is authoritative
 * before either restart or mode-switch startup launches a replacement.
 */
static inline int
sshd_start_after_stop_allowed(int stop_status,
			      enum process_presence process_state)
{
	(void)stop_status;
	return process_state == PROCESS_PRESENCE_ABSENT;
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

/* Map the saved selector to the daemon that startup must leave running. */
static inline const char *
sshd_process_name_for_mode(int sshd_mode)
{
	if (sshd_mode == 1)
		return "dropbear";
	if (sshd_mode == 2)
		return "sshd";
	return NULL;
}

/* Any unknown backend makes the combined inventory unknown. */
static inline enum process_presence
sshd_process_presence_merge(enum process_presence dropbear_state,
			    enum process_presence openssh_state)
{
	if ((dropbear_state != PROCESS_PRESENCE_ABSENT &&
	     dropbear_state != PROCESS_PRESENCE_RUNNING &&
	     dropbear_state != PROCESS_PRESENCE_UNKNOWN) ||
	    (openssh_state != PROCESS_PRESENCE_ABSENT &&
	     openssh_state != PROCESS_PRESENCE_RUNNING &&
	     openssh_state != PROCESS_PRESENCE_UNKNOWN))
		return PROCESS_PRESENCE_UNKNOWN;
	if (dropbear_state == PROCESS_PRESENCE_UNKNOWN ||
	    openssh_state == PROCESS_PRESENCE_UNKNOWN)
		return PROCESS_PRESENCE_UNKNOWN;
	if (dropbear_state == PROCESS_PRESENCE_RUNNING ||
	    openssh_state == PROCESS_PRESENCE_RUNNING)
		return PROCESS_PRESENCE_RUNNING;
	return PROCESS_PRESENCE_ABSENT;
}

/*
 * A merged two-backend inventory is retryable only when every UNKNOWN
 * backend reports EAGAIN. Do not let one transient scan mask a permanent
 * error from the other backend; malformed or missing errors fail closed.
 */
static inline int
sshd_process_inventory_error(enum process_presence dropbear_state,
			     int dropbear_error,
			     enum process_presence openssh_state,
			     int openssh_error)
{
	if ((dropbear_state != PROCESS_PRESENCE_ABSENT &&
	     dropbear_state != PROCESS_PRESENCE_RUNNING &&
	     dropbear_state != PROCESS_PRESENCE_UNKNOWN) ||
	    (openssh_state != PROCESS_PRESENCE_ABSENT &&
	     openssh_state != PROCESS_PRESENCE_RUNNING &&
	     openssh_state != PROCESS_PRESENCE_UNKNOWN))
		return EIO;

	if (dropbear_state == PROCESS_PRESENCE_UNKNOWN &&
	    dropbear_error != EAGAIN)
		return dropbear_error > 0 ? dropbear_error : EIO;
	if (openssh_state == PROCESS_PRESENCE_UNKNOWN &&
	    openssh_error != EAGAIN)
		return openssh_error > 0 ? openssh_error : EIO;

	if (dropbear_state == PROCESS_PRESENCE_UNKNOWN ||
	    openssh_state == PROCESS_PRESENCE_UNKNOWN)
		return EAGAIN;
	return EIO;
}

/*
 * Validate the selected SSH backend's installed executable before any
 * lifecycle path stops an existing daemon. mode 0 intentionally needs no
 * binary; modes 1/2 require a regular file with execute permission.
 */
static inline int
sshd_binary_preflight_status(int sshd_mode, int stat_error,
                             int is_regular, int access_error)
{
	if (sshd_mode == 0)
		return 0;
	if (sshd_mode != 1 && sshd_mode != 2)
		return EINVAL;
	if (stat_error != 0)
		return stat_error > 0 ? stat_error : EIO;
	if (!is_regular)
		return EACCES;
	if (access_error != 0)
		return access_error > 0 ? access_error : EIO;
	return 0;
}

/* An existing listener is idempotent only when it is the selected backend. */
static inline int
sshd_start_already_satisfied(int sshd_mode,
			     enum process_presence dropbear_state,
			     enum process_presence openssh_state)
{
	if (sshd_mode == 1)
		return dropbear_state == PROCESS_PRESENCE_RUNNING &&
		       openssh_state == PROCESS_PRESENCE_ABSENT;
	if (sshd_mode == 2)
		return openssh_state == PROCESS_PRESENCE_RUNNING &&
		       dropbear_state == PROCESS_PRESENCE_ABSENT;
	return 0;
}

/* Disabled mode also requires that neither daemon reappeared during restart. */
static inline int
sshd_restart_mode_postcondition(int sshd_mode,
				enum process_presence dropbear_state,
				enum process_presence openssh_state)
{
	if (sshd_mode == 0)
		return dropbear_state == PROCESS_PRESENCE_ABSENT &&
		       openssh_state == PROCESS_PRESENCE_ABSENT;
	return sshd_start_already_satisfied(sshd_mode, dropbear_state,
					    openssh_state);
}


/*
 * A final SSH restart snapshot is part of the security boundary. If it is
 * unknown, or shows a running process that does not satisfy the configured
 * backend, attempt a fail-closed stop. Also stop after a failed start even
 * when the selected process happens to be visible: the launch result itself
 * did not establish a trustworthy postcondition.
 */
static inline int
sshd_restart_final_state_requires_stop(int start_status,
                                       int mode_postcondition_satisfied,
                                       enum process_presence after_state)
{
	if (after_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (after_state == PROCESS_PRESENCE_UNKNOWN)
		return 1;
	if (after_state != PROCESS_PRESENCE_RUNNING)
		return 1;
	return start_status != 0 || !mode_postcondition_satisfied;
}

#endif
