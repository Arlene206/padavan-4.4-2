#ifndef PADAVAN_BUSYBOX_INIT_SPAWN_POLICY_H
#define PADAVAN_BUSYBOX_INIT_SPAWN_POLICY_H

#include <sys/types.h>

/*
 * init_action.pid is later passed to waitpid() and kill(). Never let fork()
 * failure (-1) escape into that field: negative kill() targets have group-wide
 * semantics, and -1 can signal every process except PID 1.
 */
static inline pid_t init_spawn_action_pid(pid_t fork_result)
{
	return fork_result > 0 ? fork_result : 0;
}

#endif /* PADAVAN_BUSYBOX_INIT_SPAWN_POLICY_H */
