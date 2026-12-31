#ifndef VPN_CLIENT_RESTART_POLICY_H
#define VPN_CLIENT_RESTART_POLICY_H

#include <errno.h>
#include <stddef.h>

/* A forced VPN-client stop can remove the xl2tpd instance shared with WAN
 * L2TP or the L2TP VPN server. Restore it after a later teardown failure. */
static inline int
vpn_client_restart_should_restore_shared_xl2tpd(int xl2tpd_was_stopped,
                                                int wan_l2tp_active,
                                                int vpn_server_l2tp_active)
{
	return xl2tpd_was_stopped &&
		(wan_l2tp_active || vpn_server_l2tp_active);
}

/* A failed firewall refresh must not re-publish the shared VPN server listener. */
static inline int
vpn_client_restart_restore_allows_server_listener(int firewall_status)
{
	return firewall_status == 0;
}

/* An unreadable dependency snapshot is not evidence that xl2tpd is unused. */
static inline int
vpn_client_restart_should_attempt_restore_shared_xl2tpd(
    int xl2tpd_was_stopped, int dependency_read_status,
    int wan_l2tp_active, int vpn_server_l2tp_active)
{
    return xl2tpd_was_stopped &&
        (dependency_read_status != 0 || wan_l2tp_active ||
         vpn_server_l2tp_active);
}


/*
 * OpenVPN client startup keeps legacy positive error returns for config
 * failures, while the RC lifecycle contract uses negative status plus errno.
 * A positive status > 1 is itself an errno fallback; positive 1 is ambiguous
 * with the legacy boolean failure and therefore falls back to EIO.
 */
static inline int
vpn_client_openvpn_start_status_normalize(int start_status, int start_errno,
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

	*failure_errno_out = start_errno > 0 ? start_errno :
		(start_status > 1 ? start_status : EIO);
	return start_status > 0 ? -1 : start_status;
}

#endif /* VPN_CLIENT_RESTART_POLICY_H */

