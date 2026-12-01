#ifndef UDPXY_WAIT_CHILDREN_POLICY_H
#define UDPXY_WAIT_CHILDREN_POLICY_H

#include <sys/wait.h>

/* WNOHANG polling can be skipped without SIGCHLD; blocking reap must not. */
static inline int
udpxy_wait_children_skip_poll(int child_exit_pending, int options)
{
    return !child_exit_pending && (options & WNOHANG) != 0;
}

#endif /* UDPXY_WAIT_CHILDREN_POLICY_H */
