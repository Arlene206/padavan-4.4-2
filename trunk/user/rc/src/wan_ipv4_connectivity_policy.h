#ifndef WAN_IPV4_CONNECTIVITY_POLICY_H
#define WAN_IPV4_CONNECTIVITY_POLICY_H

#include <errno.h>

/*
 * get_interface_addr4() uses INADDR_ANY for both a missing address and
 * failed interface probes. Only EADDRNOTAVAIL means a confirmed no-address
 * state; other errno values must remain UNKNOWN to callers.
 */
static inline int
wan_ipv4_address_lookup_status(int lookup_status, int address_is_available,
                               int *available)
{
	if (!available)
		return EINVAL;
	*available = 0;
	if (lookup_status == EADDRNOTAVAIL)
		return 0;
	if (lookup_status != 0)
		return lookup_status > 0 ? lookup_status : EIO;
	if (address_is_available != 0 && address_is_available != 1)
		return EINVAL;
	*available = address_is_available;
	return 0;
}


/* A checked but empty/invalid gateway is absent; a failed read is UNKNOWN. */
static inline int
wan_ipv4_gateway_lookup_status(int read_status, int gateway_is_available,
                               int *available)
{
	if (!available)
		return EINVAL;
	*available = 0;
	if (read_status != 0)
		return read_status > 0 ? read_status : EIO;
	if (gateway_is_available != 0 && gateway_is_available != 1)
		return EINVAL;
	*available = gateway_is_available;
	return 0;
}


/*
 * Do not turn a transient address/gateway failure into an OFF LED. A down
 * physical link or confirmed missing gateway/address is a known OFF state.
 * The caller's previous LED state is left untouched on UNKNOWN.
 */
static inline int
wan_ipv4_led_state_status(int link_up,
                          int gateway_status, int gateway_is_available,
                          int address_status, int address_is_available,
                          int *led_state)
{
	if (!led_state)
		return EINVAL;
	if (link_up != 0 && link_up != 1)
		return EINVAL;
	if (!link_up) {
		*led_state = 0;
		return 0;
	}
	if (gateway_status != 0)
		return gateway_status > 0 ? gateway_status : EIO;
	if (gateway_is_available != 0 && gateway_is_available != 1)
		return EINVAL;
	if (!gateway_is_available) {
		*led_state = 0;
		return 0;
	}
	if (address_status != 0)
		return address_status > 0 ? address_status : EIO;
	if (address_is_available != 0 && address_is_available != 1)
		return EINVAL;
	*led_state = address_is_available;
	return 0;
}


enum wan_ipv4_ip_interface_source {
	WAN_IPV4_IP_INTERFACE_MANUAL = 0,
	WAN_IPV4_IP_INTERFACE_CONFIGURED = 1,
	WAN_IPV4_IP_INTERFACE_PPP = 2
};

/* Select the legacy lookup device from one coherent WAN configuration tuple. */
static inline int
wan_ipv4_ip_interface_source_resolve(int only_broadband_wan,
                                     int is_usb_modem,
                                     int is_ppp_protocol,
                                     int configured_ppp_index,
                                     int *source)
{
	if (!source || (is_usb_modem != 0 && is_usb_modem != 1) ||
	    (is_ppp_protocol != 0 && is_ppp_protocol != 1))
		return EINVAL;
	*source = WAN_IPV4_IP_INTERFACE_MANUAL;
	if (!only_broadband_wan && is_usb_modem) {
		*source = WAN_IPV4_IP_INTERFACE_CONFIGURED;
		return 0;
	}
	if (is_ppp_protocol)
		*source = configured_ppp_index >= 0 ?
			WAN_IPV4_IP_INTERFACE_CONFIGURED :
			WAN_IPV4_IP_INTERFACE_PPP;
	return 0;
}
#endif /* WAN_IPV4_CONNECTIVITY_POLICY_H */
