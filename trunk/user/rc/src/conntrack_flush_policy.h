#ifndef RC_CONNTRACK_FLUSH_POLICY_H
#define RC_CONNTRACK_FLUSH_POLICY_H
#include <errno.h>
typedef int (*rc_conntrack_flush_write_fn)(const char *path, const char *value);

/*
 * A conntrack flush destroys all tracked sessions. Run it only after every
 * prerequisite of the requested netfilter refresh completed successfully.
 */
static inline int
rc_conntrack_flush_should_run(int router_mode_status, int nat_modules_status,
                              int firewall_status)
{
	return router_mode_status == 0 && nat_modules_status == 0 &&
	       firewall_status == 0;
}
static inline int
rc_conntrack_flush_apply(const char *ip, rc_conntrack_flush_write_fn write_file)
{
	if (!write_file)
		return EINVAL;
	return write_file("/proc/net/nf_conntrack", ip ? ip : "f");
}
#endif
