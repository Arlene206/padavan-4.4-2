#ifndef WIRELESS_RESTART_POLICY_H
#define WIRELESS_RESTART_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>

/*
 * system(3) returns a wait status on success and -1 with errno when the
 * command could not be started or waited for. Preserve the radio-restart
 * convention: wait statuses stay non-negative, while launcher failures are
 * returned as negative errno values for fail-closed callers.
 */
static inline int
wireless_restart_system_status(int system_status, int saved_errno)
{
    if (system_status >= 0)
        return system_status;

    return -(saved_errno > 0 ? saved_errno : EIO);
}

/*
 * Prepare a replacement radio configuration before any running radio
 * services are stopped. Preserve the generator's status convention:
 * negative values are failures, while non-negative values retain their
 * existing caller semantics.
 */
typedef int (*wireless_restart_config_generator)(int disable_autoscan);

static inline int
wireless_restart_preflight(int need_reload_conf,
                           wireless_restart_config_generator generate_config)
{
    if (!need_reload_conf)
        return 0;

    if (!generate_config)
        return -EINVAL;

    return generate_config(0);
}

/*
 * A radio restart brings AP, WDS and AP-client interfaces back as one logical
 * configuration. Capture scheduled radio targets, both band mode selectors
 * and the bridge/router selector in one NVRAM transaction, then pass those
 * values through every interface start instead of re-reading a newer
 * generation at each stage.
 */
typedef struct wireless_restart_apcli_start_snapshot {
    int valid;
    int mode_x;
    int ssid_configured;
    int is_wisp;
    int is_ap_mode;
    int sta_auto;
} wireless_restart_apcli_start_snapshot_t;

typedef int (*wireless_restart_snapshot_begin_fn)(void *context);
typedef int (*wireless_restart_snapshot_mode_fn)(void *context,
                                                 const char *name, int *value);
typedef int (*wireless_restart_snapshot_ap_mode_fn)(void *context,
                                                    int *is_ap_mode);
typedef int (*wireless_restart_snapshot_radio_fn)(void *context,
                                                  int is_5g, int *radio_on);
typedef int (*wireless_restart_snapshot_apcli_fn)(
    void *context, int is_5g, int radio_on, int check_ap_mode,
    int mode_x, int is_ap_mode,
    wireless_restart_apcli_start_snapshot_t *snapshot);
typedef int (*wireless_restart_snapshot_end_fn)(void *context);

typedef struct wireless_restart_start_snapshot_ops {
    wireless_restart_snapshot_begin_fn begin;
    wireless_restart_snapshot_mode_fn read_mode;
    wireless_restart_snapshot_ap_mode_fn read_ap_mode;
    wireless_restart_snapshot_radio_fn read_radio_target;
    wireless_restart_snapshot_apcli_fn read_apcli;
    wireless_restart_snapshot_end_fn end;
} wireless_restart_start_snapshot_ops_t;

static inline void
wireless_restart_apcli_start_snapshot_reset(
    wireless_restart_apcli_start_snapshot_t *snapshot)
{
    if (!snapshot)
        return;
    snapshot->valid = 0;
    snapshot->mode_x = 0;
    snapshot->ssid_configured = 0;
    snapshot->is_wisp = 0;
    snapshot->is_ap_mode = 0;
    snapshot->sta_auto = 0;
}

static inline int
wireless_restart_apcli_start_snapshot_validate(
    const wireless_restart_apcli_start_snapshot_t *snapshot,
    int mode_x, int radio_on, int check_ap_mode)
{
    if (!snapshot || (radio_on != 0 && radio_on != 1) ||
        (check_ap_mode != 0 && check_ap_mode != 1))
        return EINVAL;
    if (snapshot->valid != 1 || mode_x < 0 || mode_x > 4 ||
        snapshot->mode_x != mode_x ||
        (snapshot->ssid_configured != 0 && snapshot->ssid_configured != 1) ||
        (snapshot->is_wisp != 0 && snapshot->is_wisp != 1) ||
        (snapshot->is_ap_mode != 0 && snapshot->is_ap_mode != 1))
        return EINVAL;
    if ((!radio_on || (mode_x != 3 && mode_x != 4) ||
         !snapshot->ssid_configured) &&
        (snapshot->ssid_configured || snapshot->is_wisp ||
         snapshot->is_ap_mode || snapshot->sta_auto))
        return EINVAL;
    if ((!check_ap_mode &&
         (snapshot->is_ap_mode || snapshot->sta_auto)) ||
        (!snapshot->is_wisp && snapshot->is_ap_mode))
        return EINVAL;
    return 0;
}

static inline int
wireless_restart_apcli_start_snapshot_copy(
    const wireless_restart_apcli_start_snapshot_t *snapshot,
    int mode_snapshot, int radio_on, int check_ap_mode,
    int *mode_x, int *ssid_configured, int *is_wisp,
    int *is_ap_mode, int *sta_auto)
{
    int status;

    if (!mode_x || !ssid_configured || !is_wisp || !is_ap_mode ||
        !sta_auto)
        return EINVAL;
    *mode_x = 0;
    *ssid_configured = 0;
    *is_wisp = 0;
    *is_ap_mode = 0;
    *sta_auto = 0;

    status = wireless_restart_apcli_start_snapshot_validate(
        snapshot, mode_snapshot, radio_on, check_ap_mode);
    if (status != 0)
        return status;

    *mode_x = snapshot->mode_x;
    *ssid_configured = snapshot->ssid_configured;
    *is_wisp = snapshot->is_wisp;
    *is_ap_mode = snapshot->is_ap_mode;
    *sta_auto = snapshot->sta_auto;
    return 0;
}

static inline int
wireless_restart_snapshot_operation_status(int operation_status,
                                           int operation_errno)
{
    if (operation_status == 0)
        return 0;
    if (operation_status > 0)
        return operation_status;
    return operation_errno > 0 ? operation_errno : EIO;
}

/*
 * Capture AP/WDS/AP-client selectors for both bands in the same NVRAM
 * transaction. AP-client SSID, WISP and AutoConnect values must not be read
 * later using a second transaction after the radios have been stopped.
 */
static inline int
wireless_restart_start_snapshot_read(
    const wireless_restart_start_snapshot_ops_t *operations,
    void *context, int include_5g,
    int resolve_wl_radio_target, int resolve_rt_radio_target,
    int *wl_radio_on, int *rt_radio_on, int rt_check_ap_mode,
    int *wl_mode_x, int *rt_mode_x, int *is_ap_mode,
    wireless_restart_apcli_start_snapshot_t *wl_apcli,
    wireless_restart_apcli_start_snapshot_t *rt_apcli)
{
    int wl_mode = 0, rt_mode = 0, ap_mode = 0;
    int wl_radio, rt_radio;
    int status, operation_status, operation_errno, end_status;
    wireless_restart_apcli_start_snapshot_t wl_snapshot;
    wireless_restart_apcli_start_snapshot_t rt_snapshot;

    wireless_restart_apcli_start_snapshot_reset(&wl_snapshot);
    wireless_restart_apcli_start_snapshot_reset(&rt_snapshot);
    if (!wl_radio_on || !rt_radio_on || !wl_mode_x || !rt_mode_x ||
        !is_ap_mode || !wl_apcli || !rt_apcli)
        return EINVAL;
    wl_radio = *wl_radio_on;
    rt_radio = *rt_radio_on;
    *wl_radio_on = 0;
    *rt_radio_on = 0;
    *wl_mode_x = 0;
    *rt_mode_x = 0;
    *is_ap_mode = 0;
    wireless_restart_apcli_start_snapshot_reset(wl_apcli);
    wireless_restart_apcli_start_snapshot_reset(rt_apcli);

    if (!operations || !operations->begin || !operations->read_mode ||
        !operations->read_ap_mode || !operations->read_radio_target ||
        !operations->read_apcli || !operations->end ||
        (include_5g != 0 && include_5g != 1) ||
        (resolve_wl_radio_target != 0 && resolve_wl_radio_target != 1) ||
        (resolve_rt_radio_target != 0 && resolve_rt_radio_target != 1) ||
        (wl_radio != 0 && wl_radio != 1) ||
        (rt_radio != 0 && rt_radio != 1) ||
        (rt_check_ap_mode != 0 && rt_check_ap_mode != 1) ||
        (!include_5g && (wl_radio || resolve_wl_radio_target)))
        return EINVAL;

    errno = 0;
    operation_status = operations->begin(context);
    operation_errno = errno;
    status = wireless_restart_snapshot_operation_status(
        operation_status, operation_errno);
    if (status != 0)
        goto failed_without_transaction;

    if (include_5g) {
        errno = 0;
        operation_status = operations->read_mode(
            context, "wl_mode_x", &wl_mode);
        operation_errno = errno;
        status = wireless_restart_snapshot_operation_status(
            operation_status, operation_errno);
        if (status != 0)
            goto close_transaction;
    }

    errno = 0;
    operation_status = operations->read_mode(
        context, "rt_mode_x", &rt_mode);
    operation_errno = errno;
    status = wireless_restart_snapshot_operation_status(
        operation_status, operation_errno);
    if (status != 0)
        goto close_transaction;

    errno = 0;
    operation_status = operations->read_ap_mode(context, &ap_mode);
    operation_errno = errno;
    status = wireless_restart_snapshot_operation_status(
        operation_status, operation_errno);
    if (status != 0)
        goto close_transaction;

    if (resolve_wl_radio_target) {
        errno = 0;
        operation_status = operations->read_radio_target(
            context, 1, &wl_radio);
        operation_errno = errno;
        status = wireless_restart_snapshot_operation_status(
            operation_status, operation_errno);
        if (status != 0)
            goto close_transaction;
    }

    if (resolve_rt_radio_target) {
        errno = 0;
        operation_status = operations->read_radio_target(
            context, 0, &rt_radio);
        operation_errno = errno;
        status = wireless_restart_snapshot_operation_status(
            operation_status, operation_errno);
        if (status != 0)
            goto close_transaction;
    }

    if (include_5g) {
        errno = 0;
        operation_status = operations->read_apcli(
            context, 1, wl_radio, 1, wl_mode, ap_mode, &wl_snapshot);
        operation_errno = errno;
        status = wireless_restart_snapshot_operation_status(
            operation_status, operation_errno);
        if (status != 0)
            goto close_transaction;
    }

    errno = 0;
    operation_status = operations->read_apcli(
        context, 0, rt_radio, rt_check_ap_mode, rt_mode, ap_mode,
        &rt_snapshot);
    operation_errno = errno;
    status = wireless_restart_snapshot_operation_status(
        operation_status, operation_errno);

close_transaction:
    errno = 0;
    end_status = operations->end(context);
    operation_errno = errno;
    if (status == 0)
        status = wireless_restart_snapshot_operation_status(
            end_status, operation_errno);

    if (status == 0 &&
        (wl_mode < 0 || wl_mode > 4 || rt_mode < 0 || rt_mode > 4 ||
         (ap_mode != 0 && ap_mode != 1) ||
         (wl_radio != 0 && wl_radio != 1) ||
         (rt_radio != 0 && rt_radio != 1)))
        status = EINVAL;
    if (status == 0 && include_5g)
        status = wireless_restart_apcli_start_snapshot_validate(
            &wl_snapshot, wl_mode, wl_radio, 1);
    if (status == 0)
        status = wireless_restart_apcli_start_snapshot_validate(
            &rt_snapshot, rt_mode, rt_radio, rt_check_ap_mode);
    if (status != 0)
        goto failed_without_transaction;

    *wl_radio_on = wl_radio;
    *rt_radio_on = rt_radio;
    *wl_mode_x = wl_mode;
    *rt_mode_x = rt_mode;
    *is_ap_mode = ap_mode;
    if (include_5g)
        *wl_apcli = wl_snapshot;
    *rt_apcli = rt_snapshot;
    errno = 0;
    return 0;

failed_without_transaction:
    *wl_radio_on = 0;
    *rt_radio_on = 0;
    *wl_mode_x = 0;
    *rt_mode_x = 0;
    *is_ap_mode = 0;
    wireless_restart_apcli_start_snapshot_reset(wl_apcli);
    wireless_restart_apcli_start_snapshot_reset(rt_apcli);
    errno = status;
    return status;
}
/*
 * Publish the driver reload marker after the old radio services have stopped
 * but before new interfaces are started. If NVRAM publication fails, keep
 * starting the radio to avoid leaving it down, while retaining an error in
 * the restart result so the notification reports the incomplete transaction.
 */
typedef int (*wireless_restart_marker_writer)(const char *name, int value);

static inline int
wireless_restart_publish_marker(int need_reload_conf, const char *marker_name,
                                wireless_restart_marker_writer write_marker)
{
    if (!need_reload_conf)
        return 0;

    if (!marker_name || !marker_name[0] || !write_marker)
        return -EINVAL;

    return write_marker(marker_name, 1);
}

/*
 * Determine whether a wireless restart interrupted the selected AP-client WAN.
 * A DBDC configuration reload restarts both bands even when only one band's
 * notification initiated it. Unknown WISP identities never trigger a guess.
 */
static inline int
wireless_restart_apcli_wan_reconnect_required(int primary_is_5g,
                                               int primary_radio_on,
                                               int wisp_band,
                                               int peer_restarted,
                                               int peer_radio_on)
{
    int peer_is_5g;

    if ((primary_is_5g != 0 && primary_is_5g != 1) ||
        (wisp_band != 0 && wisp_band != 1))
        return 0;

    peer_is_5g = primary_is_5g ? 0 : 1;
    if (!!primary_radio_on && wisp_band == primary_is_5g)
        return 1;

    return !!peer_restarted && !!peer_radio_on &&
           wisp_band == peer_is_5g;
}


enum {
    WIRELESS_RESTART_APCLI_WAN_KEEP = 0,
    WIRELESS_RESTART_APCLI_WAN_STOP = 1,
    WIRELESS_RESTART_APCLI_WAN_RECONNECT = 2
};

static inline int
wireless_restart_apcli_wan_transition_action(int primary_is_5g,
                                              int primary_radio_on,
                                              int wisp_band,
                                              int peer_restarted,
                                              int peer_radio_on,
                                              int primary_startup_succeeded,
                                              int peer_startup_succeeded)
{
    int peer_is_5g;

    if ((primary_is_5g != 0 && primary_is_5g != 1) ||
        (primary_radio_on != 0 && primary_radio_on != 1) ||
        (wisp_band != 0 && wisp_band != 1) ||
        (peer_restarted != 0 && peer_restarted != 1) ||
        (peer_radio_on != 0 && peer_radio_on != 1) ||
        (primary_startup_succeeded != 0 && primary_startup_succeeded != 1) ||
        (peer_startup_succeeded != 0 && peer_startup_succeeded != 1))
        return WIRELESS_RESTART_APCLI_WAN_KEEP;

    if (wisp_band == primary_is_5g)
        return primary_radio_on && primary_startup_succeeded ?
            WIRELESS_RESTART_APCLI_WAN_RECONNECT :
            WIRELESS_RESTART_APCLI_WAN_STOP;

    peer_is_5g = primary_is_5g ? 0 : 1;
    if (peer_restarted && wisp_band == peer_is_5g)
        return peer_radio_on && peer_startup_succeeded ?
            WIRELESS_RESTART_APCLI_WAN_RECONNECT :
            WIRELESS_RESTART_APCLI_WAN_STOP;

    return WIRELESS_RESTART_APCLI_WAN_KEEP;
}

/* Keep mode, WISP identity and wan0_ifname within one NVRAM generation. */
typedef int (*wireless_restart_apcli_snapshot_begin_fn)(void *context);
typedef int (*wireless_restart_apcli_snapshot_mode_fn)(void *context, int *is_ap_mode);
typedef int (*wireless_restart_apcli_snapshot_wisp_fn)(void *context, const char **wisp_ifname);
typedef int (*wireless_restart_apcli_snapshot_man_fn)(void *context, char *man_ifname, size_t man_ifname_size);
typedef int (*wireless_restart_apcli_snapshot_end_fn)(void *context);

typedef struct wireless_restart_apcli_snapshot_ops {
    wireless_restart_apcli_snapshot_begin_fn begin;
    wireless_restart_apcli_snapshot_mode_fn read_ap_mode;
    wireless_restart_apcli_snapshot_wisp_fn read_wisp;
    wireless_restart_apcli_snapshot_man_fn read_man;
    wireless_restart_apcli_snapshot_end_fn end;
} wireless_restart_apcli_snapshot_ops_t;

static inline int
wireless_restart_apcli_snapshot_operation_status(int operation_status, int operation_errno)
{
    if (operation_status == 0)
        return 0;
    if (operation_status == INT_MIN)
        return EIO;
    if (operation_status > 0)
        return operation_status;
    if (operation_status < -1)
        return -operation_status;
    return operation_errno > 0 ? operation_errno : EIO;
}

static inline int
wireless_restart_apcli_wan_snapshot_read(
    const wireless_restart_apcli_snapshot_ops_t *operations, void *context,
    int include_man_without_wisp, int *is_ap_mode,
    char *man_ifname, size_t man_ifname_size, const char **p_wisp_ifname)
{
    int operation_status, operation_errno, status, end_status;

    if (!operations || !operations->begin || !operations->read_wisp ||
        !operations->read_man || !operations->end ||
        (is_ap_mode && !operations->read_ap_mode) ||
        (include_man_without_wisp != 0 && include_man_without_wisp != 1) ||
        !man_ifname || man_ifname_size == 0 || !p_wisp_ifname)
        return EINVAL;

    if (is_ap_mode)
        *is_ap_mode = 0;
    man_ifname[0] = '\0';
    *p_wisp_ifname = NULL;

    errno = 0;
    operation_status = operations->begin(context);
    operation_errno = errno;
    status = wireless_restart_apcli_snapshot_operation_status(operation_status, operation_errno);
    if (status != 0)
        goto failed;

    if (is_ap_mode) {
        errno = 0;
        operation_status = operations->read_ap_mode(context, is_ap_mode);
        operation_errno = errno;
        status = wireless_restart_apcli_snapshot_operation_status(operation_status, operation_errno);
        if (status == 0 && *is_ap_mode != 0 && *is_ap_mode != 1)
            status = EINVAL;
        if (status != 0)
            goto finish;
    }

    /* AP mode has no router-only AP-client WAN actions. */
    if (!is_ap_mode || !*is_ap_mode) {
        errno = 0;
        operation_status = operations->read_wisp(context, p_wisp_ifname);
        operation_errno = errno;
        status = wireless_restart_apcli_snapshot_operation_status(operation_status, operation_errno);
        if (status == 0 && (include_man_without_wisp || *p_wisp_ifname)) {
            errno = 0;
            operation_status = operations->read_man(context, man_ifname, man_ifname_size);
            operation_errno = errno;
            status = wireless_restart_apcli_snapshot_operation_status(operation_status, operation_errno);
        }
    }

finish:
    errno = 0;
    operation_status = operations->end(context);
    operation_errno = errno;
    end_status = wireless_restart_apcli_snapshot_operation_status(operation_status, operation_errno);
    if (status == 0)
        status = end_status;
    if (status != 0)
        goto failed;

    errno = 0;
    return 0;

failed:
    if (is_ap_mode)
        *is_ap_mode = 0;
    man_ifname[0] = '\0';
    *p_wisp_ifname = NULL;
    errno = status;
    return status;
}

/*
 * A failed stop can leave a radio only partly shut down. Recovery must try
 * every interface start independently; one failed AP start must not suppress
 * the WDS/AP-client attempts. The caller retains the original stop error.
 */
typedef int (*wireless_restart_restore_step)(void *context);

typedef struct wireless_restart_restore_ops {
    wireless_restart_restore_step start_ap;
    wireless_restart_restore_step start_wds;
    wireless_restart_restore_step start_apcli;
} wireless_restart_restore_ops_t;

static inline int
wireless_restart_restore_interfaces(
    const wireless_restart_restore_ops_t *operations, void *context)
{
    int status = 0;
    int step_status;

    if (!operations || !operations->start_ap || !operations->start_wds ||
        !operations->start_apcli)
        return -EINVAL;

    step_status = operations->start_ap(context);
    if (status == 0 && step_status != 0)
        status = step_status;

    step_status = operations->start_wds(context);
    if (status == 0 && step_status != 0)
        status = step_status;

    step_status = operations->start_apcli(context);
    if (status == 0 && step_status != 0)
        status = step_status;

    return status;
}

/*
 * Preserve the first error while a stop-failure rollback proceeds through
 * interface restoration, guest-isolation reconciliation and WAN recovery.
 * A later cleanup error must not hide an earlier failed recovery stage.
 */
static inline int
wireless_restart_rollback_status(int first_status, int later_status)
{
    return first_status != 0 ? first_status : later_status;
}


/*
 * A failed 802.1X launch can leave a partially spawned authenticator. Keep
 * its initial stop error primary, but trigger the band-aware fail-closed
 * retry even when the first full-band stop itself succeeded.
 */
static inline int
wireless_restart_auth_start_cleanup_authenticator_allowed(int band_status)
{
    return band_status == 0;
}

static inline int
wireless_restart_auth_start_cleanup_status(int band_status,
                                            int authenticator_status)
{
    return wireless_restart_rollback_status(band_status, authenticator_status);
}

static inline int
wireless_restart_auth_start_cleanup_requires_fail_closed(
    int band_status, int authenticator_status)
{
    return band_status != 0 || authenticator_status != 0;
}

typedef int (*wireless_restart_restore_failure_step)(void *context);
typedef void (*wireless_restart_restore_failure_cleanup_step)(
    void *context, int status);

typedef struct wireless_restart_restore_failure_ops {
    wireless_restart_restore_failure_step restore_band;
    wireless_restart_restore_failure_step stop_band;
    wireless_restart_restore_failure_step stop_authenticator;
    wireless_restart_restore_failure_cleanup_step fail_closed;
} wireless_restart_restore_failure_ops_t;

/*
 * A stop failure can leave a radio partially shut down. If restoring every
 * interface and its shared isolation policy is unsuccessful, stop the whole
 * band before stopping its authenticator. Never stop the authenticator while
 * an interface may still be active, which could leave an open AP. Retry the
 * ordered cleanup through fail_closed when either stage is uncertain.
 */
static inline int
wireless_restart_restore_after_stop_failure(
    const wireless_restart_restore_failure_ops_t *operations,
    void *context, int *cleanup_status)
{
    int restore_status;

    if (!operations || !operations->restore_band || !operations->stop_band ||
        !operations->stop_authenticator || !operations->fail_closed ||
        !cleanup_status)
        return -EINVAL;

    *cleanup_status = 0;
    restore_status = operations->restore_band(context);
    if (restore_status == 0)
        return 0;

    *cleanup_status = operations->stop_band(context);
    if (*cleanup_status != 0) {
        operations->fail_closed(context, *cleanup_status);
        return wireless_restart_rollback_status(restore_status,
                                                *cleanup_status);
    }

    *cleanup_status = operations->stop_authenticator(context);
    if (*cleanup_status != 0)
        operations->fail_closed(context, *cleanup_status);

    return wireless_restart_rollback_status(restore_status, *cleanup_status);
}

/*
 * A failed startup rollback gets one full-band shutdown retry. A successful
 * retry confirms the final stopped state; otherwise preserve the first stop
 * failure for the caller's guest fail-closed recovery decision.
 */
static inline int
wireless_restart_stop_retry_status(int first_status, int retry_status)
{
    if (retry_status == 0)
        return 0;

    return first_status != 0 ? first_status : retry_status;
}

/* Match errno to the stop status selected by wireless_restart_stop_retry_status. */
static inline int
wireless_restart_stop_retry_errno(int first_status, int first_errno,
                                  int retry_status, int retry_errno)
{
    if (retry_status == 0)
        return 0;

    return first_status != 0 ? first_errno : retry_errno;
}

typedef int (*wireless_restart_peer_restore_step)(void *context);
typedef void (*wireless_restart_peer_fail_closed_step)(
    void *context, int status);

typedef struct wireless_restart_peer_restore_ops {
    wireless_restart_peer_restore_step restore_band;
    wireless_restart_peer_restore_step start_authenticator;
    wireless_restart_peer_restore_step stop_authenticator;
    wireless_restart_peer_restore_step stop_interfaces;
    wireless_restart_peer_fail_closed_step fail_closed;
} wireless_restart_peer_restore_ops_t;

typedef int (*wireless_restart_peer_cleanup_step)(void *context);

typedef struct wireless_restart_peer_fail_closed_ops {
    wireless_restart_peer_cleanup_step stop_authenticator;
    wireless_restart_peer_cleanup_step stop_interfaces;
    wireless_restart_peer_cleanup_step reconcile_guest_isolation;
} wireless_restart_peer_fail_closed_ops_t;

/*
 * A failed DBDC peer rollback may leave the main AP or authenticator active.
 * Fail-closed recovery therefore retries both teardown stages before removing
 * guest interfaces and reapplying their isolation policy. Always run every
 * independent cleanup and preserve the first recovery error.
 */
static inline int
wireless_restart_peer_fail_closed_run(
    const wireless_restart_peer_fail_closed_ops_t *operations,
    void *context, int *authenticator_status, int *interface_status,
    int *guest_isolation_status)
{
    int status;

    if (!operations || !operations->stop_authenticator ||
        !operations->stop_interfaces ||
        !operations->reconcile_guest_isolation ||
        !authenticator_status || !interface_status ||
        !guest_isolation_status)
        return -EINVAL;

    /*
     * Keep the authenticator alive until the radio interfaces are confirmed
     * down. Stopping it first could leave a partially restored AP running
     * without its 802.1X authentication daemon.
     */
    *interface_status = operations->stop_interfaces(context);
    if (*interface_status == 0)
        *authenticator_status = operations->stop_authenticator(context);
    else
        *authenticator_status = -ECANCELED;
    *guest_isolation_status = operations->reconcile_guest_isolation(context);

    status = wireless_restart_rollback_status(
        *interface_status, *authenticator_status);
    return wireless_restart_rollback_status(status, *guest_isolation_status);
}

/*
 * Restore the independently stopped DBDC peer without masking the first
 * recovery error. If its authenticator cannot start, stop the partial daemon
 * and all peer VIFs; fail closed if either cleanup cannot be confirmed.
 */
static inline int
wireless_restart_peer_restore_run(
    const wireless_restart_peer_restore_ops_t *operations,
    void *context, int *auth_start_status, int *auth_cleanup_status,
    int *interface_cleanup_status)
{
    int status;

    if (!operations || !operations->restore_band ||
        !operations->start_authenticator ||
        !operations->stop_authenticator || !operations->stop_interfaces ||
        !operations->fail_closed || !auth_start_status ||
        !auth_cleanup_status || !interface_cleanup_status)
        return -EINVAL;

    *auth_start_status = 0;
    *auth_cleanup_status = 0;
    *interface_cleanup_status = 0;

    status = operations->restore_band(context);
    if (status != 0) {
        /*
         * The peer band is not ready for 802.1X if any interface failed to
         * restore. Remove partially started interfaces instead of exposing
         * a half-restored radio with an authenticator attached.
         */
        *interface_cleanup_status = operations->stop_interfaces(context);
        if (*interface_cleanup_status != 0)
            operations->fail_closed(context, *interface_cleanup_status);

        return wireless_restart_rollback_status(
            status, *interface_cleanup_status);
    }

    *auth_start_status = operations->start_authenticator(context);
    if (*auth_start_status != 0) {
        /*
         * A peer authenticator must remain available while any restored VIF
         * may still be active. Confirm interface teardown first; if it fails,
         * skip the initial daemon stop and let fail-closed recovery retry the
         * band shutdown before stopping 802.1X.
         */
        *interface_cleanup_status = operations->stop_interfaces(context);
        if (*interface_cleanup_status == 0)
            *auth_cleanup_status = operations->stop_authenticator(context);
        else
            *auth_cleanup_status = -ECANCELED;

        if (*interface_cleanup_status != 0)
            operations->fail_closed(context, *interface_cleanup_status);
        else if (*auth_cleanup_status != 0)
            operations->fail_closed(context, *auth_cleanup_status);

        status = wireless_restart_rollback_status(
            status, *auth_start_status);
        status = wireless_restart_rollback_status(
            status, *interface_cleanup_status);
        status = wireless_restart_rollback_status(
            status, *auth_cleanup_status);
    }

    return status;
}


/*
 * A radio can be restored after an authenticator stop only when that stop
 * reached the confirmed STOPPED postcondition. A failed or unattempted peer
 * stop must leave that band's interfaces down during a DBDC rollback.
 */
static inline int
wireless_restart_authenticator_stop_status(int command_status,
                                           int process_absent,
                                           int process_running,
                                           int scan_error)
{
    if (process_absent)
        return 0;
    if (command_status != 0)
        return command_status < 0 ? command_status : -EIO;
    if (process_running)
        return -EBUSY;
    return -(scan_error > 0 ? scan_error : EIO);
}

/*
 * Match errno to the failed stop postcondition. The caller restores this
 * value after diagnostics so logging cannot hide a command/scan failure.
 */
static inline int
wireless_restart_authenticator_stop_errno(int command_status,
                                          int command_errno,
                                          int process_running,
                                          int scan_error)
{
    if (command_status != 0)
        return command_errno > 0 ? command_errno :
            (command_status > 0 ? command_status : EIO);
    if (process_running)
        return EBUSY;
    return scan_error > 0 ? scan_error : EIO;
}
enum {
	WIRELESS_RESTART_AUTH_RESTORE_PRIMARY = 1U,
	WIRELESS_RESTART_AUTH_RESTORE_PEER = 2U
};

static inline unsigned int
wireless_restart_auth_restore_mask(int primary_stop_status,
				   int peer_stop_attempted,
				   int peer_stop_status)
{
	unsigned int mask = 0;

	if (peer_stop_attempted != 0 && peer_stop_attempted != 1)
		return 0;

	if (primary_stop_status == 0)
		mask |= WIRELESS_RESTART_AUTH_RESTORE_PRIMARY;
	if (peer_stop_attempted && peer_stop_status == 0)
		mask |= WIRELESS_RESTART_AUTH_RESTORE_PEER;

	return mask;
}


/*
 * Preserve the failed startup operation through later radio rollback.
 * Negative errno-style statuses remain exact, positive errno statuses are
 * normalized, and legacy -1 results are resolved from the captured errno.
 */
static inline int
wireless_restart_failure_status(int operation_status, int operation_errno)
{
    if (operation_status == 0)
        return 0;
    if (operation_status == INT_MIN)
        return -EIO;
    if (operation_status < 0 && operation_status != -1)
        return operation_status;
    if (operation_status > 0)
        return -operation_status;
    return -(operation_errno > 0 ? operation_errno : EIO);
}

static inline int
wireless_restart_failure_errno(int operation_status, int operation_errno)
{
    if (operation_status == 0)
        return 0;
    if (operation_status == INT_MIN)
        return EIO;
    if (operation_status < 0 && operation_status != -1)
        return -operation_status;
    if (operation_status > 0)
        return operation_status;
    return operation_errno > 0 ? operation_errno : EIO;
}

/* Preserve the earliest failed stage when later recovery work also fails. */
static inline int
wireless_restart_first_failure_errno(int first_errno, int operation_status,
                                     int operation_errno)
{
    if (first_errno > 0)
        return first_errno;
    return wireless_restart_failure_errno(operation_status, operation_errno);
}

/*
 * system() wait statuses describe child failure, not errno. Only a -1
 * launcher/wait failure carries errno; a nonzero child status maps to EIO.
 */
static inline int
wireless_restart_system_failure_errno(int system_status, int saved_errno)
{
    if (system_status == 0)
        return 0;
    if (system_status < 0 && saved_errno > 0)
        return saved_errno;
    return EIO;
}

#endif /* WIRELESS_RESTART_POLICY_H */
