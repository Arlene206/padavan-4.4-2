#ifndef PADAVAN_XUPNPD_NVRAM_SETTINGS_POLICY_H
#define PADAVAN_XUPNPD_NVRAM_SETTINGS_POLICY_H

#include <errno.h>
#include <string.h>

#include "iptv_proxy_enable_port_policy.h"
#include "wan_nvram_status_policy.h"
#include "xupnpd_config_file.h"

struct xupnpd_nvram_settings {
	int http_port;
	int http_enabled;
	char lan_addr[16];
	int udpxy_port;
	int udpxy_enabled;
};

/*
 * Capture XUPnPD settings under one NVRAM transaction. The port-only pass
 * preserves disabled-service and preflight behavior; the full pass reads the
 * LAN/UDPXY tuple only after service preflights have succeeded.
 */
static inline int
xupnpd_nvram_settings_snapshot_read(
	struct xupnpd_nvram_settings *settings,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context, int read_launch_config)
{
	char http_port_text[16], udpxy_port_text[16], integration_text[8];
	int api_result, saved_errno, status, end_status;
	int udpxy_port = 0, http_enabled = 0;
	int udpxy_port_enabled = 0, integration_enabled = 0;

	if (!settings) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(settings, 0, sizeof(*settings));
	if (!begin_transaction || !get_value || !end_transaction ||
	    (read_launch_config != 0 && read_launch_config != 1)) {
		errno = EINVAL;
		return EINVAL;
	}

	memset(http_port_text, 0, sizeof(http_port_text));
	memset(udpxy_port_text, 0, sizeof(udpxy_port_text));
	memset(integration_text, 0, sizeof(integration_text));

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		goto failed;

	status = rc_wan_nvram_copy_value(
		get_value, context, "xupnpd_enable_x",
		http_port_text, sizeof(http_port_text));
	if (status == 0)
		status = rc_wan_nvram_parse_int_value(
			http_port_text, &settings->http_port);
	if (status == 0)
		status = iptv_proxy_enable_port_status(
			settings->http_port, &http_enabled);

	if (status == 0 && http_enabled && read_launch_config) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "lan_ipaddr_t",
			settings->lan_addr, sizeof(settings->lan_addr));
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "udpxy_enable_x",
				udpxy_port_text, sizeof(udpxy_port_text));
		if (status == 0)
			status = rc_wan_nvram_parse_int_value(
				udpxy_port_text, &udpxy_port);
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "xupnpd_udpxy",
				integration_text, sizeof(integration_text));
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto failed;

	settings->http_enabled = http_enabled;
	if (!http_enabled || !read_launch_config)
		return 0;

	status = iptv_proxy_enable_port_status(udpxy_port, &udpxy_port_enabled);
	if (status == 0)
		status = iptv_proxy_enabled_ports_distinct_status(
			settings->http_port, udpxy_port);
	if (status == 0 && !xupnpd_config_valid_ipv4(settings->lan_addr))
		status = EINVAL;
	if (status == 0)
		status = xupnpd_config_boolean_status(
			integration_text, &integration_enabled);
	if (status != 0)
		goto failed;

	settings->udpxy_port = udpxy_port;
	settings->udpxy_enabled = integration_enabled;
	return 0;

failed:
	memset(settings, 0, sizeof(*settings));
	errno = status;
	return status;
}

#endif /* PADAVAN_XUPNPD_NVRAM_SETTINGS_POLICY_H */
