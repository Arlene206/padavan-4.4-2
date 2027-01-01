#ifndef PADAVAN_WIRELESS_AUTH_START_SNAPSHOT_POLICY_H
#define PADAVAN_WIRELESS_AUTH_START_SNAPSHOT_POLICY_H

#include <errno.h>
#include <string.h>

#include "wan_nvram_status_policy.h"
#include "wireless_radio_policy.h"
#include "wireless_auth_mode_policy.h"

#define WIRELESS_AUTH_START_VALUE_SIZE 32

struct wireless_auth_start_config_snapshot {
	int kick_sta_rssi_low;
	int assoc_req_rssi_thres;
	int requires_8021x;
};

/*
 * RSSI thresholds are applied together, and the authenticator selector gates
 * the same startup. Copy every consumed value under one NVRAM transaction so
 * an intervening UI commit cannot mix configuration generations.
 */
static inline int
wireless_auth_start_config_snapshot_read_with(
	const char *kick_key, const char *assoc_key, const char *auth_mode_key,
	int include_auth_mode,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context,
	struct wireless_auth_start_config_snapshot *snapshot)
{
	char kick_text[WIRELESS_AUTH_START_VALUE_SIZE] = {0};
	char assoc_text[WIRELESS_AUTH_START_VALUE_SIZE] = {0};
	char auth_mode[WIRELESS_AUTH_START_VALUE_SIZE] = {0};
	struct rc_wan_nvram_snapshot_field fields[3];
	struct wireless_auth_start_config_snapshot candidate;
	unsigned int field_count = 2;
	int status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (!kick_key || !kick_key[0] || !assoc_key || !assoc_key[0] ||
	    (include_auth_mode != 0 && include_auth_mode != 1) ||
	    (include_auth_mode && (!auth_mode_key || !auth_mode_key[0])) ||
	    !begin_transaction || !get_value || !end_transaction)
		return EINVAL;

	memset(&candidate, 0, sizeof(candidate));
	fields[0].param_name = kick_key;
	fields[0].destination = kick_text;
	fields[0].destination_size = sizeof(kick_text);
	fields[1].param_name = assoc_key;
	fields[1].destination = assoc_text;
	fields[1].destination_size = sizeof(assoc_text);
	if (include_auth_mode) {
		fields[2].param_name = auth_mode_key;
		fields[2].destination = auth_mode;
		fields[2].destination_size = sizeof(auth_mode);
		field_count = 3;
	}

	status = rc_wan_nvram_copy_snapshot(fields, field_count,
					    begin_transaction, get_value,
					    end_transaction, context);
	if (status != 0)
		return status;

	status = wireless_radio_nvram_int_status(
		1, 0, kick_text, 0, &candidate.kick_sta_rssi_low);
	if (status == 0)
		status = wireless_radio_nvram_int_status(
			1, 0, assoc_text, 0, &candidate.assoc_req_rssi_thres);
	if (status == 0 && include_auth_mode)
		status = wireless_auth_mode_resolve_status(
			0, auth_mode, &candidate.requires_8021x);
	if (status != 0)
		return status;

	*snapshot = candidate;
	return 0;
}

#endif /* PADAVAN_WIRELESS_AUTH_START_SNAPSHOT_POLICY_H */
