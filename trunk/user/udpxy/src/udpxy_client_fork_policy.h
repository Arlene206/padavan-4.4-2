/* Classify the three possible fork(2) outcomes without treating -1 as parent. */
#ifndef UDPXY_CLIENT_FORK_POLICY_H
#define UDPXY_CLIENT_FORK_POLICY_H

#include <errno.h>
#include <sys/types.h>

enum udpxy_client_fork_action {
    UDPXY_CLIENT_FORK_FAILED = -1,
    UDPXY_CLIENT_FORK_CHILD = 0,
    UDPXY_CLIENT_FORK_PARENT = 1
};

static int
udpxy_client_fork_classify(pid_t child_pid, int fork_errno)
{
    if (child_pid < 0) {
        errno = (fork_errno != 0) ? fork_errno : EAGAIN;
        return UDPXY_CLIENT_FORK_FAILED;
    }
    return (child_pid == 0) ? UDPXY_CLIENT_FORK_CHILD :
                              UDPXY_CLIENT_FORK_PARENT;
}

#endif
