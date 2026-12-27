#ifndef PADAVAN_LAN_RESTART_POLICY_H
#define PADAVAN_LAN_RESTART_POLICY_H
#include <errno.h>
/* Return the first failed stop's errno in service-stop order. */
static inline int
lan_restart_stop_errno(int stop_status, int saved_errno)
{
	if (stop_status == 0)
		return 0;
	if (stop_status > 0)
		return stop_status;
	return saved_errno > 0 ? saved_errno : EIO;
}
/* Remote logger participates only when LAN restart stopped it. */
/* Keep the initiating errno across AP rollback and monitor resume. */
static inline int
lan_restart_abort_errno(int operation_status, int operation_errno,
			int recovery_status, int recovery_errno)
{
	int saved_errno = lan_restart_stop_errno(operation_status, operation_errno);

	if (saved_errno > 0)
		return saved_errno;
	saved_errno = lan_restart_stop_errno(recovery_status, recovery_errno);
	return saved_errno > 0 ? saved_errno : EIO;
}

/* Remote logger participates only when LAN restart stopped it. */
static inline int
lan_restart_ancillary_stop_error(int log_remote,
				 int logger_status, int logger_errno,
				 int lltd_status, int lltd_errno,
				 int infosvr_status, int infosvr_errno,
				 int networkmap_status, int networkmap_errno)
{
	if (log_remote && logger_status != 0)
		return logger_errno > 0 ? logger_errno : EIO;
	if (lltd_status != 0)
		return lltd_errno > 0 ? lltd_errno : EIO;
	if (infosvr_status != 0)
		return infosvr_errno > 0 ? infosvr_errno : EIO;
	if (networkmap_status != 0)
		return networkmap_errno > 0 ? networkmap_errno : EIO;
	return 0;
}
/*
 * stop_lan() receives the target mode. If the previous AP DHCP client cannot
 * be stopped, no bridge/address teardown occurred; do not install router-mode
 * LAN settings or start DNSMasq with the target router configuration.
 */
static inline int
lan_restart_router_interface_restore_required(int is_ap_mode,
                                              int interface_teardown_started)
{
	return !is_ap_mode && interface_teardown_started;
}

static inline int
lan_restart_dnsmasq_restore_allowed(int is_ap_mode,
                                    int interface_teardown_started)
{
	return is_ap_mode || interface_teardown_started;
}

#endif /* PADAVAN_LAN_RESTART_POLICY_H */
