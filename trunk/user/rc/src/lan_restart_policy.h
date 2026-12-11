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
#endif /* PADAVAN_LAN_RESTART_POLICY_H */
