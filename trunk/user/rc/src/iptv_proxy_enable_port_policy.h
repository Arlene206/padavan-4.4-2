#ifndef PADAVAN_IPTV_PROXY_ENABLE_PORT_POLICY_H
#define PADAVAN_IPTV_PROXY_ENABLE_PORT_POLICY_H

#include <errno.h>

/*
 * udpxy and xupnpd use their *_enable_x NVRAM selectors as HTTP ports.
 * Preserve the legacy disabled range (0..1023), but do not silently
 * reinterpret negative values as disabled configuration.
 */
#define IPTV_PROXY_ENABLE_PORT_MIN 1024
#define IPTV_PROXY_ENABLE_PORT_MAX 65535

static inline int
iptv_proxy_enable_port_status(int configured_port, int *enabled_out)
{
	if (!enabled_out)
		return EINVAL;

	*enabled_out = 0;
	if (configured_port < 0 ||
	    configured_port > IPTV_PROXY_ENABLE_PORT_MAX)
		return ERANGE;

	*enabled_out = configured_port >= IPTV_PROXY_ENABLE_PORT_MIN;
	return 0;
}


/*
 * XUPnPD and UDPXY both bind HTTP listeners. The web UI rejects duplicate
 * enabled ports, but NVRAM can be changed without that form validation.
 * Preserve the legacy disabled range while enforcing the same rule here.
 */
static inline int
iptv_proxy_enabled_ports_distinct_status(int first_port, int second_port)
{
	int first_enabled = 0, second_enabled = 0;
	int status;

	status = iptv_proxy_enable_port_status(first_port, &first_enabled);
	if (status != 0)
		return status;
	status = iptv_proxy_enable_port_status(second_port, &second_enabled);
	if (status != 0)
		return status;
	if (first_enabled && second_enabled && first_port == second_port)
		return EADDRINUSE;
	return 0;
}

#endif /* PADAVAN_IPTV_PROXY_ENABLE_PORT_POLICY_H */
