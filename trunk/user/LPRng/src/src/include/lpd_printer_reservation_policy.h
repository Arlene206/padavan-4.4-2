#ifndef LPD_PRINTER_RESERVATION_POLICY_H
#define LPD_PRINTER_RESERVATION_POLICY_H

#include <errno.h>
#include <stddef.h>

typedef int (*lpd_printer_busy_set_fn)(int busy, void *context);
typedef int (*lpd_printer_owner_set_fn)(const char *owner, void *context);

static inline int
lpd_printer_reservation_rollback(lpd_printer_busy_set_fn set_busy,
                                 lpd_printer_owner_set_fn set_owner,
                                 void *context)
{
    if (set_busy(0, context) != 0)
        return errno != 0 ? errno : EIO;
    if (set_owner("", context) != 0)
        return errno != 0 ? errno : EIO;
    return 0;
}

/* Publish busy first; compensate while the caller still owns the printer lock. */
static inline int
lpd_printer_reservation_publish(lpd_printer_busy_set_fn set_busy,
                                lpd_printer_owner_set_fn set_owner,
                                const char *owner, void *context,
                                int *rollback_error)
{
    int saved_errno;

    if (rollback_error != NULL)
        *rollback_error = 0;
    if (set_busy == NULL || set_owner == NULL || owner == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (set_busy(1, context) == 0 && set_owner(owner, context) == 0)
        return 0;

    saved_errno = errno != 0 ? errno : EIO;
    if (rollback_error != NULL)
        *rollback_error = lpd_printer_reservation_rollback(set_busy,
                                                           set_owner,
                                                           context);
    else
        (void)lpd_printer_reservation_rollback(set_busy, set_owner, context);
    errno = saved_errno;
    return -1;
}

#endif /* LPD_PRINTER_RESERVATION_POLICY_H */
