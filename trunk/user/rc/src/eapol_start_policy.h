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

/*
 * When publishing a new configuration fails after the old services have
 * stopped, the previous on-disk configuration is still intact. Restore the
 * supplicant first and only start its CLI handler after that succeeds. Each
 * failed start is rolled back so callers never leave a partial service pair.
 */
static inline int
wpa_eapol_restore_service_pair(wpa_eapol_start_operation start_supplicant,
                               void *supplicant_context,
                               wpa_eapol_start_operation start_cli,
                               void *cli_context,
                               wpa_eapol_stop_operation stop,
                               int *supplicant_cleanup_status,
                               int *cli_cleanup_status)
{
    int status;

    if (!start_supplicant || !start_cli || !stop ||
        !supplicant_cleanup_status || !cli_cleanup_status) {
        errno = EINVAL;
        return EINVAL;
    }

    *supplicant_cleanup_status = 0;
    *cli_cleanup_status = 0;
    status = wpa_eapol_start_with_rollback(
        start_supplicant, stop, supplicant_context,
        supplicant_cleanup_status);
    if (status != 0)
        return status;

    return wpa_eapol_start_with_rollback(
        start_cli, stop, cli_context, cli_cleanup_status);
}

/*
 * A prior daemon pair may be restored only after the failed new launch has
 * been fully cleaned up. Otherwise an orphaned process could keep using the
 * newly published configuration while a competing pair is started.
 */
static inline int
wpa_eapol_should_restore_previous_after_cleanup(int cleanup_status)
{
    return cleanup_status == 0;
}

/* Report recovery failures before the original launch error. */
static inline int
wpa_eapol_failed_start_result(int launch_status, int cleanup_status,
                              int restore_status)
{
    if (launch_status == 0)
        return EINVAL;
    if (cleanup_status != 0)
        return cleanup_status;
    if (restore_status != 0)
        return restore_status;
    return launch_status;
}

#endif /* PADAVAN_EAPOL_START_POLICY_H */
