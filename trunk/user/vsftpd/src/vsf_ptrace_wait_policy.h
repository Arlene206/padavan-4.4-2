#ifndef VSF_PTRACE_WAIT_POLICY_H
#define VSF_PTRACE_WAIT_POLICY_H

#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

/*
 * ECHILD means waitpid() no longer recognizes this as a child. Forget the
 * numeric PID before cleanup can signal it after the ID has been reused.
 */
static inline int
vsf_ptrace_wait_error_forgets_child(int wait_result, int wait_errno,
                                    pid_t *tracked_pid)
{
  if (wait_result != -1 || wait_errno != ECHILD || !tracked_pid)
  {
    return 0;
  }
  *tracked_pid = (pid_t) -1;
  return 1;
}

/*
 * A terminal wait status has already reaped the exact child. Forget its PID
 * before generic cleanup can signal a newly allocated process with that ID.
 * Stopped ptrace events retain ownership and must still be cleaned up.
 */
static inline int
vsf_ptrace_wait_status_forgets_child(int wait_result, int wait_status,
                                     pid_t *tracked_pid)
{
  if (wait_result <= 0 || !tracked_pid ||
      *tracked_pid != (pid_t) wait_result ||
      (!WIFEXITED(wait_status) && !WIFSIGNALED(wait_status)))
  {
    return 0;
  }
  *tracked_pid = (pid_t) -1;
  return 1;
}

#endif /* VSF_PTRACE_WAIT_POLICY_H */
