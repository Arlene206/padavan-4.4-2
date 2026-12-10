#ifndef PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H
#define PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H

#include <sys/types.h>
#include <unistd.h>

/*
 * A delayed SIGKILL is authorized only for a positive PID with a captured
 * generation that procfs has just confirmed is still current. Vanished,
 * reused, and unreadable process IDs must be skipped.
 */
/* sleep() returns the unslept remainder when a handled signal interrupts it. */
static inline void init_delayed_kill_wait(unsigned int seconds)
{
	while (seconds != 0)
		seconds = sleep(seconds);
}

static inline int
init_delayed_kill_is_authorized(pid_t pid,
                                unsigned long long expected_start_time,
                                int generation_status)
{
	return pid > 0 && expected_start_time != 0 && generation_status == 1;
}

#endif /* PADAVAN_BUSYBOX_INIT_DELAYED_KILL_POLICY_H */
