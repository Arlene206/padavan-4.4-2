#ifndef IPV6_RESTART_POLICY_H
#define IPV6_RESTART_POLICY_H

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
