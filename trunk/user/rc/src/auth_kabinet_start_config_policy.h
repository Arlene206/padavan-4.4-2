#ifndef AUTH_KABINET_START_CONFIG_POLICY_H
#define AUTH_KABINET_START_CONFIG_POLICY_H

#include <errno.h>
#include <string.h>

#include "ap_mode_read_policy.h"
#include "wan_ifname_policy.h"
#include "wan_nvram_status_policy.h"

#define AUTH_KABINET_CONFIG_TEXT_SIZE 32
#define AUTH_KABINET_CONFIG_IFNAME_SIZE 16

struct auth_kabinet_start_config {
	char route_mode[AUTH_KABINET_CONFIG_TEXT_SIZE];
	char proto[AUTH_KABINET_CONFIG_TEXT_SIZE];
	char ifname[AUTH_KABINET_CONFIG_IFNAME_SIZE];
	char auth_mode_text[16];
	int is_ap_mode;
	int auth_mode;
	int is_configured;
};

typedef int (*auth_kabinet_start_config_read_value_fn)(
	void *context, const char *name, char *value, size_t value_size);

/*
 * All four selectors are read by the caller's active NVRAM transaction.
 * wan_auth_mode is deliberately the shared key: the web UI publishes it in
 * the same transaction as wan_auth_host and wan_auth_pass. wan0_auth_mode
 * is a later WAN-runtime copy and can belong to a different generation.
 */
static inline int
auth_kabinet_start_config_read_with(
	auth_kabinet_start_config_read_value_fn read_value, void *context,
	struct auth_kabinet_start_config *config)
{
	struct auth_kabinet_start_config candidate;
	char checked_ifname[AUTH_KABINET_CONFIG_IFNAME_SIZE];
	int status, configured_mode = 0;

	if (!config)
		return EINVAL;
	memset(config, 0, sizeof(*config));
	memset(&candidate, 0, sizeof(candidate));
	if (!read_value)
		return EINVAL;

	status = read_value(context, "wan_route_x", candidate.route_mode,
			    sizeof(candidate.route_mode));
	if (status == 0)
		status = read_value(context, "wan0_proto", candidate.proto,
				    sizeof(candidate.proto));
	if (status == 0)
		status = read_value(context, "wan0_ifname_t", candidate.ifname,
				    sizeof(candidate.ifname));
	if (status == 0)
		status = read_value(context, "wan_auth_mode",
				    candidate.auth_mode_text,
				    sizeof(candidate.auth_mode_text));
	if (status != 0)
		goto out;

	status = rc_ap_mode_read_status(
		candidate.route_mode[0] ? 1 : 0, 0,
		candidate.route_mode[0] ? candidate.route_mode : NULL,
		&candidate.is_ap_mode);
	if (status != 0)
		goto out;
	if (candidate.is_ap_mode) {
		status = 0;
		goto out;
	}

	status = wan_ifname_copy(checked_ifname, sizeof(checked_ifname),
				 candidate.ifname);
	if (status != 0)
		goto out;

	if (strcmp(candidate.proto, "dhcp") != 0 &&
	    strcmp(candidate.proto, "static") != 0) {
		if (strcmp(candidate.proto, "pppoe") == 0 ||
		    strcmp(candidate.proto, "pptp") == 0 ||
		    strcmp(candidate.proto, "l2tp") == 0) {
			status = 0;
			goto out;
		}
		status = EINVAL;
		goto out;
	}

	status = rc_wan_nvram_parse_int_value(candidate.auth_mode_text,
					     &configured_mode);
	status = rc_wan_nvram_auth_mode_status(status, configured_mode,
					       &candidate.auth_mode);
	if (status != 0)
		goto out;

	candidate.is_configured = candidate.auth_mode == 1;
	status = 0;

out:
	if (status == 0)
		*config = candidate;
	else
		memset(config, 0, sizeof(*config));
	memset(&candidate, 0, sizeof(candidate));
	memset(checked_ifname, 0, sizeof(checked_ifname));
	return status;
}

#endif /* AUTH_KABINET_START_CONFIG_POLICY_H */
