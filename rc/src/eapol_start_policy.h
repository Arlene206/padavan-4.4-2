#ifndef PADAVAN_EAPOL_START_POLICY_H
#define PADAVAN_EAPOL_START_POLICY_H

#include <errno.h>

typedef int (*wpa_eapol_start_operation)(void *context);
typedef int (*wpa_eapol_stop_operation)(void *context);

/*
 * A daemon start command can fail after creating a background process. Always
 * run the supplied stop operation on failure, but keep the launch error and
 * errno as the primary result so rollback cannot mask the cause.
 */
static inline int
wpa_eapol_start_with_rollback(wpa_eapol_start_operation start,
                              wpa_eapol_stop_operation stop,
                              void *context, int *rollback_status)
{
    int start_status, start_errno;

    if (!start || !stop || !rollback_status) {
        errno = EINVAL;
        return EINVAL;
    }

    *rollback_status = 0;
    errno = 0;
    start_status = start(context);
    if (start_status == 0)
        return 0;

    start_errno = errno > 0 ? errno :
                  (start_status > 0 ? start_status : EIO);
    *rollback_status = stop(context);
    errno = start_errno;
    return start_status;
}

#endif /* PADAVAN_EAPOL_START_POLICY_H */
