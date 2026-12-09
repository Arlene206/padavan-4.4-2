#ifndef PPTPD_MANAGER_POLICY_H
#define PPTPD_MANAGER_POLICY_H
#include <errno.h>

/* Return failures to pptpd.c, which owns companion daemons such as BCrelay. */
static inline int
pptpd_manager_error_status(int saved_errno)
{
    errno = saved_errno > 0 ? saved_errno : EIO;
    return -1;
}
#endif
