#ifndef BUSYBOX_CROND_CHILD_WAIT_POLICY_H
#define BUSYBOX_CROND_CHILD_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define CROND_WAIT_MAX_EINTR_RETRIES 8U

enum crond_child_wait_state {
    CROND_CHILD_WAIT_RUNNING = 0,
    CROND_CHILD_WAIT_FINISHED,
    CROND_CHILD_WAIT_UNKNOWN
};

typedef pid_t (*crond_waitpid_callback)(pid_t child, int options, void *context);

/*
 * Poll one tracked cron child without treating a transient wait error as
 * proof that the job has exited. ECHILD means another reaper already consumed
 * the status; all other failures preserve the running state for a later poll.
 */
static inline enum crond_child_wait_state
crond_poll_child(pid_t child, crond_waitpid_callback wait_child, void *context)
{
    unsigned int interruptions = 0;
    pid_t waited;

    if (child <= 0 || !wait_child) {
        errno = EINVAL;
        return CROND_CHILD_WAIT_UNKNOWN;
    }

    for (;;) {
        errno = 0;
        waited = wait_child(child, WNOHANG, context);
        if (waited == child)
            return CROND_CHILD_WAIT_FINISHED;
        if (waited == 0)
            return CROND_CHILD_WAIT_RUNNING;
        if (waited > 0) {
            errno = ECHILD;
            return CROND_CHILD_WAIT_UNKNOWN;
        }
        if (errno == ECHILD)
            return CROND_CHILD_WAIT_FINISHED;
        if (errno != EINTR) {
            if (errno == 0)
                errno = ECHILD;
            return CROND_CHILD_WAIT_UNKNOWN;
        }
        if (interruptions >= CROND_WAIT_MAX_EINTR_RETRIES) {
            errno = EINTR;
            return CROND_CHILD_WAIT_UNKNOWN;
        }
        ++interruptions;
    }
}

/* Reclaim a retired crontab only after every tracked job/sendmail child exits. */
static inline int
crond_cronfile_should_reclaim(int deleted, int has_running)
{
    return deleted != 0 && has_running == 0;
}

/* A replacement crontab must not duplicate the same still-running job. */
static inline int
crond_retired_job_blocks_restart(int deleted, pid_t old_pid, int same_user,
                                 int same_command, int same_shell,
                                 int same_schedule)
{
    return deleted != 0 && old_pid > 0 && same_user && same_command &&
           same_shell && same_schedule;
}

#endif /* BUSYBOX_CROND_CHILD_WAIT_POLICY_H */
