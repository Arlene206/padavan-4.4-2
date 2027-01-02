#ifndef IPV6_RESTART_POLICY_H
#define IPV6_RESTART_POLICY_H

#include <errno.h>

/*
 * Do not perform a destructive global address flush until the replacement
 * LAN address has been derived from a complete, published NVRAM snapshot.
 * Keep the flush result separate: callers can still reload the bridge address
 * after a partial flush failure without losing the original flush status.
 */
typedef int (*ipv6_restart_forwarding_disable_fn)(void *context);

/*
 * Contain router forwarding before a restart can fail while reading
 * configuration or stopping a service. Router restarts do not need this
 * preliminary write; AP-safe restarts must perform it and propagate failure.
 */
static inline int
ipv6_restart_ensure_forwarding_containment(
	int forwarding_enabled,
	ipv6_restart_forwarding_disable_fn disable_forwarding,
	void *context)
{
	if (forwarding_enabled != 0 && forwarding_enabled != 1)
		return EINVAL;
	if (forwarding_enabled)
		return 0;
	if (!disable_forwarding)
		return EINVAL;
	return disable_forwarding(context);
}

typedef int (*ipv6_restart_action_fn)(void);

static inline int
ipv6_restart_prepare_lan_address_flush(
	ipv6_restart_action_fn prepare_lan_snapshot,
	ipv6_restart_action_fn clear_global_addresses,
	int *clear_status_out)
{
	int status;

	if (!prepare_lan_snapshot || !clear_global_addresses ||
	    !clear_status_out)
		return EINVAL;

	*clear_status_out = 0;
	status = prepare_lan_snapshot();
	if (status != 0)
		return status;

	*clear_status_out = clear_global_addresses();
	return 0;
}

/* Keep the last applied IPv6 mode until the whole restart succeeds. */
static inline int
ipv6_restart_should_publish_type(int restart_status)
{
	return restart_status == 0;
}

/*
 * Do not tear down or reconfigure global IPv6 state while the DHCPv6 client
 * may still own callbacks that publish address and resolver state.
 */
static inline int
ipv6_restart_may_continue_after_dhcp6c_stop(int stop_status)
{
	return stop_status == 0;
}

/*
 * A held DNSMasq lifecycle lock serializes configuration changes, but does not
 * prove that the previous daemon stop succeeded. Do not start a second
 * instance while the old daemon's state is uncertain.
 */
static inline int
ipv6_restart_may_start_dnsmasq_after_stop(int stop_status)
{
	return stop_status == 0;
}

#endif /* IPV6_RESTART_POLICY_H */
