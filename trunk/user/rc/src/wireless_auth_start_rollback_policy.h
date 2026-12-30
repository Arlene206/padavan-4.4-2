#ifndef PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H
#define PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H

/*
 * A failed 802.1X launch may leave a partial daemon and active AP VIFs.
 * Keep the authenticator alive until every interface in its band is confirmed
 * down; otherwise the remaining AP could be exposed without authentication.
 */
static inline int
wireless_auth_cleanup_authenticator_allowed(int radio_stop_status)
{
    return radio_stop_status == 0;
}

/*
 * The band shutdown is attempted first. If it is uncertain, the authenticator
 * cleanup is skipped (-ECANCELED) and the radio error remains the primary
 * rollback failure. Only after confirmed radio shutdown can auth-stop failure
 * become the primary cleanup error.
 */
static inline int
wireless_auth_start_rollback_status(int start_status,
                                    int auth_stop_status,
                                    int radio_stop_status)
{
    if (start_status == 0)
        return 0;
    if (radio_stop_status != 0)
        return radio_stop_status;
    return auth_stop_status;
}

/*
 * The rollback status gives an unconfirmed radio stop precedence over an
 * authenticator-stop failure. Select errno from that same primary operation.
 */
static inline int
wireless_auth_start_rollback_operation_errno(int radio_stop_status,
                                             int radio_stop_errno,
                                             int auth_stop_errno)
{
    return radio_stop_status != 0 ? radio_stop_errno : auth_stop_errno;
}

/* Do not launch another radio's authenticator after an unverified rollback. */
static inline int
wireless_auth_start_next_band_allowed(int fatal_rollback_status)
{
    return fatal_rollback_status == 0;
}

#endif /* PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H */
