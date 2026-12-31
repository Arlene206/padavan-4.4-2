#ifndef PADAVAN_IPTV_PROXY_UDPXY_NVRAM_SNAPSHOT_POLICY_H
#define PADAVAN_IPTV_PROXY_UDPXY_NVRAM_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "iptv_proxy_enable_port_policy.h"
#include "iptv_proxy_udpxy_option_policy.h"
#include "wan_nvram_status_policy.h"

struct iptv_proxy_udpxy_nvram_snapshot {
	int port;
	int port_enabled;
	unsigned int clients;
	unsigned int mcast_refresh;
};

/*
 * Read the enable port and, when needed, UDPXY options from one NVRAM
 * transaction. The first pass can request only the enable port so a disabled
 * service remains a no-op and process/interface preflights still precede
 * option validation. A later enabled-service pass captures all launch values
 * together, preventing mixed configuration generations.
 */
static inline int
iptv_proxy_udpxy_nvram_snapshot_read(
	struct iptv_proxy_udpxy_nvram_snapshot *snapshot,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context, int read_launch_options)
{
	char port_text[16], clients_text[16], refresh_text[16];
	int api_result, saved_errno, status, end_status;

	if (!snapshot) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(snapshot, 0, sizeof(*snapshot));
	if (!begin_transaction || !get_value || !end_transaction ||
	    (read_launch_options != 0 && read_launch_options != 1)) {
		errno = EINVAL;
		return EINVAL;
	}

	memset(port_text, 0, sizeof(port_text));
	memset(clients_text, 0, sizeof(clients_text));
	memset(refresh_text, 0, sizeof(refresh_text));

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0) {
		errno = status;
		return status;
	}

	status = rc_wan_nvram_copy_value(
		get_value, context, "udpxy_enable_x",
		port_text, sizeof(port_text));
	if (status == 0)
		status = rc_wan_nvram_parse_int_value(port_text, &snapshot->port);
	if (status == 0)
		status = iptv_proxy_enable_port_status(
			snapshot->port, &snapshot->port_enabled);

	if (status == 0 && snapshot->port_enabled && read_launch_options) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "udpxy_clients",
			clients_text, sizeof(clients_text));
		if (status == 0)
			status = iptv_proxy_udpxy_clients_status(
				clients_text, &snapshot->clients);
		if (status == 0)
			status = rc_wan_nvram_copy_value(
				get_value, context, "udpxy_renew_period",
				refresh_text, sizeof(refresh_text));
		if (status == 0)
			status = iptv_proxy_udpxy_mcast_refresh_status(
				refresh_text, &snapshot->mcast_refresh);
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;

	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		errno = status;
		return status;
	}
	return 0;
}

#endif /* PADAVAN_IPTV_PROXY_UDPXY_NVRAM_SNAPSHOT_POLICY_H */
