#ifndef START_STOP_DAEMON_USER_POLICY_H
#define START_STOP_DAEMON_USER_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

typedef int (*start_stop_daemon_initgroups_fn)(const char *user_name, gid_t primary_gid);

static inline int
start_stop_daemon_chuid_requires_group_reset(
	uid_t requested_uid, gid_t requested_gid,
	uid_t effective_uid, gid_t effective_gid)
{
	return (requested_uid != (uid_t)-1 && requested_uid != effective_uid) ||
	       (requested_gid != (gid_t)-1 && requested_gid != effective_gid);
}

typedef int (*start_stop_daemon_setgroups_fn)(size_t group_count, const gid_t *groups);

static inline int
start_stop_daemon_prepare_supplementary_groups(
	const char *user_name, gid_t primary_gid,
	start_stop_daemon_initgroups_fn initgroups_call,
	start_stop_daemon_setgroups_fn setgroups_call)
{
	if (user_name && user_name[0]) {
		if (!initgroups_call) {
			errno = EINVAL;
			return -1;
		}
		return initgroups_call(user_name, primary_gid);
	}
	if (!setgroups_call) {
		errno = EINVAL;
		return -1;
	}
	return setgroups_call(0U, NULL);
}

/* UID credentials can change without changing a process PID generation. */
static inline int
start_stop_daemon_user_snapshot_result(uid_t first_uid, uid_t verified_uid,
                                       uid_t expected_uid)
{
	if (first_uid != verified_uid) {
		errno = EAGAIN;
		return -1;
	}
	errno = 0;
	return verified_uid == expected_uid ? 1 : 0;
}

#endif /* START_STOP_DAEMON_USER_POLICY_H */
