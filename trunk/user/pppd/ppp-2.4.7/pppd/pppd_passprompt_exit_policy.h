#ifndef PADAVAN_PPPD_PASSPROMPT_EXIT_POLICY_H
#define PADAVAN_PPPD_PASSPROMPT_EXIT_POLICY_H
#include <sys/wait.h>

/* Only an observed, normal zero exit may publish a prompted PAP password. */
static inline int
pppd_passprompt_exit_succeeded(int wait_succeeded, int wait_status)
{
    if (!wait_succeeded || !WIFEXITED(wait_status))
        return 0;
    return WEXITSTATUS(wait_status) == 0;
}
#endif /* PADAVAN_PPPD_PASSPROMPT_EXIT_POLICY_H */
