#ifndef VPN_SERVER_RESTART_POLICY_H
#define VPN_SERVER_RESTART_POLICY_H

#include <errno.h>
#include <stddef.h>

/* Preserve the first failure while still attempting independent restoration. */
static inline int
vpn_server_restart_first_error(int current_status, int next_status)
{
    return current_status != 0 ? current_status : next_status;
}

/*
 * Keep the errno associated with the first failed restart phase. The status
 * alone is aggregated separately, so a later start/restore error must not
 * replace the diagnostic errno from an earlier firewall/UPnP failure.
 */
static inline int
vpn_server_restart_first_errno(int current_status, int current_errno,
                               int next_errno)
{
    if (current_status != 0)
        return current_errno > 0 ? current_errno : EIO;
    return next_errno > 0 ? next_errno : EIO;
}
/* Preserve a checked-read failure while fail-closed teardown runs. */
static inline int
vpn_server_restart_read_failure_errno(int read_status, int read_errno)
{
    if (read_status > 0)
        return read_status;
    return read_errno > 0 ? read_errno : EIO;
}

/* Capture a real restore failure before diagnostics can overwrite errno.
 * Positive process-presence results are successful and carry no failure errno.
 */
static inline int
vpn_server_restart_restore_failure_errno(int restore_status, int restore_errno)
{
    if (restore_status >= 0)
        return 0;
    return restore_errno > 0 ? restore_errno : EIO;
}

/* Unverified WAN remote-service readiness must not expose a VPN listener. */
static inline int
vpn_server_restart_wan_allows_start(int remote_service_status)
{
    return remote_service_status == 0;
}

/* Do not launch a remote-facing VPN listener until core firewall rules applied. */
static inline int
vpn_server_restart_firewall_allows_start(int firewall_rules_status)
{
    return firewall_rules_status == 0;
}

/* Shared-daemon recovery must not bypass the core firewall or failed server start gate. */
static inline int
vpn_server_restart_restore_allows_server_listener(int firewall_rules_status,
                                                   int server_start_status)
{
    return vpn_server_restart_firewall_allows_start(firewall_rules_status) &&
           server_start_status == 0;
}

typedef int (*vpn_server_stop_step_fn)(void *context);

/*
 * Shared xl2tpd can outlive a VPN-server stop because WAN L2TP or VPNC may
 * still own it. Always run the restoration callback, even after a partial
 * stop failure; that callback decides whether a shared stop was attempted.
 */
static inline int
vpn_server_stop_restore_run(vpn_server_stop_step_fn stop,
                            vpn_server_stop_step_fn restore,
                            void *context)
{
    int stop_status, restore_status;

    if (stop == NULL || restore == NULL)
        return EINVAL;

    stop_status = stop(context);
    restore_status = restore(context);
    return vpn_server_restart_first_error(stop_status, restore_status);
}

/* Restore a shared L2TP transport when teardown may have stopped it and a
 * WAN L2TP or VPNC client still depends on the daemon. */
static inline int
vpn_server_restart_should_restore_shared_xl2tpd(int stop_attempted,
						int wan_l2tp_enabled,
						int vpnc_l2tp_enabled)
{
    return stop_attempted && (wan_l2tp_enabled || vpnc_l2tp_enabled);
}

typedef int (*vpn_openvpn_restart_step_fn)(void);

/* Stop, fence callback leases, and only then launch the replacement daemon. */
static inline int
vpn_openvpn_server_restart_run(vpn_openvpn_restart_step_fn stop,
                               vpn_openvpn_restart_step_fn clear_lease,
                               vpn_openvpn_restart_step_fn start)
{
    int status;

    if (stop == NULL || clear_lease == NULL || start == NULL)
        return EINVAL;

    status = stop();
    if (status != 0)
        return status;

    status = clear_lease();
    if (status != 0)
        return status;

    return start();
}

static inline int
vpn_server_restart_should_attempt_restore_shared_xl2tpd(int stop_attempted,
							int dependency_read_status,
							int wan_l2tp_enabled,
							int vpnc_l2tp_enabled)
{
	return stop_attempted &&
	       (dependency_read_status != 0 ||
		wan_l2tp_enabled || vpnc_l2tp_enabled);
}


/*
 * start_openvpn_server() has legacy positive (boolean) failure returns from
 * configuration writers. They are not errno values: convert them to the
 * normal -1/errno contract used by VPN boot-service aggregation.
 */
static inline int
vpn_server_openvpn_start_status_normalize(int start_status, int start_errno,
                                          int *failure_errno_out)
{
    if (failure_errno_out == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (start_status == 0) {
        *failure_errno_out = 0;
        return 0;
    }

    *failure_errno_out = start_errno > 0 ? start_errno : EIO;
    return start_status > 0 ? -1 : start_status;
}

#endif /* VPN_SERVER_RESTART_POLICY_H */
