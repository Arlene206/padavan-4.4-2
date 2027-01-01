#ifndef PADAVAN_SAMBA_WINS_CONFIG_SNAPSHOT_POLICY_H
#define PADAVAN_SAMBA_WINS_CONFIG_SNAPSHOT_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#include "ap_mode_read_policy.h"
#include "samba_config_mode_policy.h"
#include "wan_nvram_status_policy.h"

#define SAMBA_WINS_NVRAM_VALUE_SIZE 4097

struct samba_wins_config_snapshot {
	int wins_enabled;
	int is_ap_mode;
	int dhcp_enabled;
	int local_master;
	char workgroup[SAMBA_WINS_NVRAM_VALUE_SIZE];
	char hostname[SAMBA_WINS_NVRAM_VALUE_SIZE];
	char dhcp_wins[SAMBA_WINS_NVRAM_VALUE_SIZE];
};

typedef int (*samba_wins_hostname_validator_fn)(const char *hostname);

/*
 * Read a legacy nvram_match(key, "1") option without collapsing backend
 * errors into the missing-key default.
 */
static inline int
samba_wins_nvram_boolean_option_status(
	rc_wan_nvram_get_fn get_value, void *context, const char *name,
	int missing_value, int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!get_value || !name || !enabled ||
	    (missing_value != 0 && missing_value != 1))
		return EINVAL;

	errno = 0;
	api_result = get_value(context, name, &value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0) {
		if (value)
			return EIO;
		*enabled = missing_value;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*enabled = strcmp(value, "1") == 0;
	return 0;
}

/* Preserve dnsmasq's AP DHCP rule: lan_dhcpd_x and lan_proto_x != "1". */
static inline int
samba_wins_nvram_invmatch_option_status(
	rc_wan_nvram_get_fn get_value, void *context, const char *name,
	const char *match_value, int missing_matches, int *matches)
{
	char *value = NULL;
	int api_result, saved_errno, status;

	if (!get_value || !name || !match_value || !matches ||
	    (missing_matches != 0 && missing_matches != 1))
		return EINVAL;

	errno = 0;
	api_result = get_value(context, name, &value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0) {
		if (value)
			return EIO;
		*matches = missing_matches;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*matches = strcmp(value, match_value) != 0;
	return 0;
}

/*
 * Pin every NVRAM value which contributes to the Samba global header while
 * one transaction lock is held. expected_wins_enabled is -1 for an ordinary
 * header render, or 0/1 when a caller has already made a serialized WINS
 * start decision that the renderer must not silently change.
 */
static inline int
samba_wins_config_snapshot_read(
	struct samba_wins_config_snapshot *snapshot,
	int expected_wins_enabled,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	samba_wins_hostname_validator_fn hostname_validator)
{
	char *value = NULL;
	int api_result, saved_errno, status, end_status;
	int parsed = 0, dhcp_server_enabled = 0, ap_dhcp_enabled = 0;
	int ap_dhcp_proto_not_auto = 0;
	int transaction_started = 0;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if ((expected_wins_enabled != -1 &&
	     expected_wins_enabled != 0 && expected_wins_enabled != 1) ||
	    !begin_transaction || !get_value || !end_transaction ||
	    !hostname_validator)
		return EINVAL;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;
	transaction_started = 1;

	/* The same WINS selector controls both the header and nmbd launch. */
	errno = 0;
	api_result = get_value(context, "wins_enable", &value);
	saved_errno = errno;
	if (api_result == 0 && value)
		status = EIO;
	else
		status = rc_wan_nvram_read_int_status(
			api_result, saved_errno, value, SAMBA_WINS_ENABLE_DEFAULT,
			&parsed);
	if (status == 0)
		status = samba_boolean_value_status(0, parsed,
						    &snapshot->wins_enabled);
	if (status == 0 && expected_wins_enabled != -1 &&
	    snapshot->wins_enabled != expected_wins_enabled)
		status = EAGAIN;

	/* WINS support itself does not depend on WAN/AP DHCP policy. */
	if (status == 0 && !snapshot->wins_enabled) {
		value = NULL;
		errno = 0;
		api_result = get_value(context, "wan_route_x", &value);
		saved_errno = errno;
		status = rc_ap_mode_read_status(
			api_result, saved_errno, value, &snapshot->is_ap_mode);

		if (status == 0 && snapshot->is_ap_mode) {
			status = samba_wins_nvram_boolean_option_status(
				get_value, context, "lan_dhcpd_x", 0,
				&ap_dhcp_enabled);
			if (status == 0 && ap_dhcp_enabled)
				status = samba_wins_nvram_invmatch_option_status(
					get_value, context, "lan_proto_x", "1", 0,
					&ap_dhcp_proto_not_auto);
			dhcp_server_enabled = ap_dhcp_enabled &&
				ap_dhcp_proto_not_auto;
		} else if (status == 0) {
			status = samba_wins_nvram_boolean_option_status(
				get_value, context, "dhcp_enable_x", 0,
				&dhcp_server_enabled);
		}
		if (status == 0)
			snapshot->dhcp_enabled = dhcp_server_enabled;
	}

	/* Copy and validate local-master mode before any cache-backed read moves. */
	if (status == 0) {
		value = NULL;
		errno = 0;
		api_result = get_value(context, "st_samba_lmb", &value);
		saved_errno = errno;
		if (api_result == 0 && value)
			status = EIO;
		else
			status = rc_wan_nvram_read_int_status(
				api_result, saved_errno, value, 0, &parsed);
		if (status == 0)
			status = samba_local_master_value_status(
				0, parsed, &snapshot->local_master);
	}

	if (status == 0)
		status = rc_wan_nvram_copy_value(
			get_value, context, "st_samba_workgroup",
			snapshot->workgroup, sizeof(snapshot->workgroup));

	if (status == 0)
		status = rc_wan_nvram_copy_value(
			get_value, context, "computer_name",
			snapshot->hostname, sizeof(snapshot->hostname));

	/*
	 * Match get_our_hostname(): productid is consulted only when the
	 * configured computer_name is empty or is not a valid hostname.
	 */
	if (status == 0 &&
	    (!snapshot->hostname[0] ||
	     !hostname_validator(snapshot->hostname))) {
		status = rc_wan_nvram_copy_value(
			get_value, context, "productid",
			snapshot->hostname, sizeof(snapshot->hostname));
		if (status == 0 &&
		    (!snapshot->hostname[0] ||
		     !hostname_validator(snapshot->hostname)))
			status = EINVAL;
	}

	if (status == 0 && !snapshot->wins_enabled &&
	    snapshot->dhcp_enabled)
		status = rc_wan_nvram_copy_value(
			get_value, context, "dhcp_wins_x",
			snapshot->dhcp_wins, sizeof(snapshot->dhcp_wins));

	if (transaction_started) {
		errno = 0;
		api_result = end_transaction(context);
		saved_errno = errno;
		end_status = rc_wan_nvram_write_status(api_result, saved_errno);
		if (status == 0)
			status = end_status;
	}

	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		errno = status;
		return status;
	}

	return 0;
}

#endif /* PADAVAN_SAMBA_WINS_CONFIG_SNAPSHOT_POLICY_H */
