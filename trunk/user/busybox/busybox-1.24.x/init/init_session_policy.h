#ifndef PADAVAN_BUSYBOX_INIT_SESSION_POLICY_H
#define PADAVAN_BUSYBOX_INIT_SESSION_POLICY_H

#include <errno.h>
#include <sys/types.h>

/*
 * PID 1 may already be the session and process-group leader when init starts.
 * Linux then reports EPERM for setsid(), although the required identity is
 * already established. No other identity or error is safe to ignore.
 */
static inline int init_router_session_identity_matches(pid_t pid,
						       pid_t process_group,
						       pid_t session_id)
{
	return pid == (pid_t)1 &&
	       process_group == pid &&
	       session_id == pid;
}

static inline int init_setsid_failure_is_tolerable(int error,
						    pid_t pid,
						    pid_t process_group,
						    pid_t session_id)
{
	return error == EPERM &&
	       init_router_session_identity_matches(pid, process_group, session_id);
}

#endif /* PADAVAN_BUSYBOX_INIT_SESSION_POLICY_H */
