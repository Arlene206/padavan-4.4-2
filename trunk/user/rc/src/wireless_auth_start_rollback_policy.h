#ifndef PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H
#define PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H

/*
 * An 802.1X start failure may leave partially created daemon/radio state.
 * Rollback is complete only when both the authenticator and every radio
 * interface are verified stopped. Preserve the first cleanup error.
 */
static inline int
wireless_auth_start_rollback_status(int start_status,
                                    int auth_stop_status,
                                    int radio_stop_status)
{
    if (start_status == 0)
        return 0;
    if (auth_stop_status != 0)
        return auth_stop_status;
    return radio_stop_status;
}

/* Do not launch another radio's authenticator after an unverified rollback. */
static inline int
wireless_auth_start_next_band_allowed(int fatal_rollback_status)
{
    return fatal_rollback_status == 0;
}


#endif /* PADAVAN_WIRELESS_AUTH_START_ROLLBACK_POLICY_H */
