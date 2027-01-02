#ifndef WAN6_TEARDOWN_POLICY_H
#define WAN6_TEARDOWN_POLICY_H

#include <errno.h>
#include <string.h>
#include <stdio.h>
#include "ipv6_service_type_policy.h"
#include "wan_nvram_status_policy.h"

#define WAN6_TEARDOWN_SERVICE_VALUE_SIZE 32U
#define WAN6_TEARDOWN_IFNAME_SIZE 16U

struct wan6_teardown_config_snapshot {
	int ipv6_type;
	char previous_ifname[WAN6_TEARDOWN_IFNAME_SIZE];
};

/*
 * Service type and the saved runtime interface jointly determine which
 * device wan6_down() is allowed to flush. Read both while one NVRAM
 * transaction is held; independent reads can combine a newly selected
 * service with the previous generation's interface identity.
 */
static inline int
wan6_teardown_config_snapshot_read_with(
	int unit, int disabled_type, int first_enabled_type,
	struct wan6_teardown_config_snapshot *snapshot,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	struct wan6_teardown_config_snapshot candidate;
	struct rc_wan_nvram_snapshot_field fields[2];
	char service_value[WAN6_TEARDOWN_SERVICE_VALUE_SIZE];
	char ifname_key[32];
	int length, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (unit < 0 || !begin_transaction || !get_value ||
	    !end_transaction)
		return EINVAL;
	memset(&candidate, 0, sizeof(candidate));

	length = snprintf(ifname_key, sizeof(ifname_key),
			  "wan%d_ifname6", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(ifname_key))
		return ENAMETOOLONG;

	fields[0].param_name = "ip6_service";
	fields[0].destination = service_value;
	fields[0].destination_size = sizeof(service_value);
	fields[1].param_name = ifname_key;
	fields[1].destination = candidate.previous_ifname;
	fields[1].destination_size = sizeof(candidate.previous_ifname);
	status = rc_wan_nvram_copy_snapshot(
		fields, 2U, begin_transaction, get_value,
		end_transaction, context);
	if (status == 0)
		status = ipv6_service_type_parse_value_status(
			service_value, disabled_type, first_enabled_type,
			&candidate.ipv6_type);
	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		return status;
	}

	*snapshot = candidate;
	return 0;
}

/*
 * Select the interface that actually owns the IPv6 state being torn down.
 * The saved runtime interface is authoritative while it still exists because
 * NVRAM may already describe the next configuration. A disabled configuration
 * with no surviving saved interface has no interface state to flush; a live
 * SIT device is still cleaned as a defensive fallback.
 */
static inline char *
wan6_teardown_select_ifname(char *previous_ifname,
			    int previous_if_exists,
			    int ipv6_disabled,
			    int ipv6_sit,
			    int sit_if_exists,
			    char *wan_ifname,
			    char *sit_ifname)
{
	if (previous_ifname && previous_ifname[0] && previous_if_exists)
		return previous_ifname;

	if (ipv6_disabled)
		return sit_if_exists ? sit_ifname : (char *)0;

	if (ipv6_sit)
		return sit_ifname;

	/* stop_wan_locked() may pass an empty optional MAN interface name. */
	if (wan_ifname && wan_ifname[0])
		return wan_ifname;

	return (char *)0;
}


/*
 * The saved live interface may still need cleanup when the caller has no
 * current request interface (NULL or empty). Keep SIT teardown separate.
 */
static inline int
wan6_teardown_needs_previous_interface_cleanup(const char *selected_ifname,
                                               const char *requested_ifname,
                                               const char *sit_ifname)
{
	if (!selected_ifname || !selected_ifname[0] ||
	    !sit_ifname || !sit_ifname[0] ||
	    strcmp(selected_ifname, sit_ifname) == 0)
		return 0;

	return !requested_ifname ||
		strcmp(selected_ifname, requested_ifname) != 0;
}

/*
 * Native WAN startup may enable temporary IPv6 addresses with use_tempaddr.
 * Teardown must clear that per-interface kernel setting as well as addresses
 * and autoconfiguration; do not apply the native privacy reset to SIT.
 */
static inline int
wan6_teardown_needs_native_privacy_cleanup(const char *ifname,
                                           const char *sit_ifname)
{
	if (!ifname || !ifname[0] || !sit_ifname || !sit_ifname[0])
		return 0;
	return strcmp(ifname, sit_ifname) != 0;
}

/*
 * Resolve an interface-index probe without treating permission or ioctl
 * failures as proof that the interface disappeared. Only ENODEV/ENXIO
 * are accepted as an absent-interface result.
 */
static inline int
wan6_interface_presence_status(int ifindex, int probe_errno, int *present)
{
	if (!present)
		return EINVAL;
	*present = 0;
	if (ifindex > 0) {
		*present = 1;
		return 0;
	}
	if (ifindex == 0)
		return EIO;
	if (probe_errno == ENODEV || probe_errno == ENXIO)
		return 0;
	return probe_errno > 0 ? probe_errno : EIO;
}


/* Preserve the service's pre-stop restore intent when IPv6 is toggled. */
static inline int
wan6_lltd_restart_config_status(int read_status, int configured_enabled,
                                int *restart_enabled)
{
	if (!restart_enabled)
		return EINVAL;
	*restart_enabled = 0;
	if (read_status != 0)
		return read_status;
	if (configured_enabled != 0 && configured_enabled != 1)
		return EINVAL;
	*restart_enabled = configured_enabled;
	return 0;
}

static inline int
wan6_lltd_restart_after_stop(int restart_enabled, int stop_status)
{
	return restart_enabled == 1 && stop_status == 0;
}

/*
 * PPPoE-MWAN uses several per-link PPP interfaces but one logical WAN and
 * one global DHCPv6 client. A PPP IPv6-down callback may belong to a link
 * that no longer owns that client; only the saved live owner may tear it down.
 */
static inline int
wan6_teardown_callback_owner_matches(const char *saved_ifname,
                                     const char *callback_ifname)
{
	if (!saved_ifname || !saved_ifname[0] ||
	    !callback_ifname || !callback_ifname[0])
		return 0;
	return strcmp(saved_ifname, callback_ifname) == 0;
}

#endif /* WAN6_TEARDOWN_POLICY_H */
