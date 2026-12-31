#ifndef WAN_VIPTV_STATIC_POLICY_H
#define WAN_VIPTV_STATIC_POLICY_H

#include <errno.h>
#include <string.h>

#include "dhcp_lease_policy.h"
#include "wan_ipv4_endpoint_policy.h"
#include "route_status_policy.h"
#include "wan_vlan_vid_policy.h"

/* Static IPTV endpoints must be canonical unicast literals, never inet_aton
 * shorthand/octal/hex aliases. A zero/empty gateway is the no-route sentinel. */
static inline int
wan_viptv_static_address_is_valid(const char *address, const char *netmask)
{
	return wan_ipv4_literal_is_usable_unicast(address) &&
	       dhcp_lease_netmask_is_valid(netmask);
}

static inline int
wan_viptv_static_gateway_is_valid_or_empty(const char *gateway)
{
	return !gateway || !gateway[0] || strcmp(gateway, "0.0.0.0") == 0 ||
	       wan_ipv4_literal_is_usable_unicast(gateway);
}

static inline int
wan_viptv_static_gateway_is_present(const char *gateway)
{
	return wan_ipv4_literal_is_usable_unicast(gateway);
}


/*
 * Static IPTV mode and its address tuple must be observed together. Copy
 * transaction-backed strings before another lookup invalidates the cache;
 * dynamic mode deliberately skips unused static-address keys.
 */
struct wan_viptv_config_snapshot {
	int mode;
	char address[16];
	char netmask[16];
	char gateway[16];
	char hardware_address[24];
};

static inline int
wan_viptv_config_snapshot_read_text(wan_vlan_nvram_get_fn get_value,
				    void *context, const char *name,
				    char *destination, size_t size)
{
	int present = 0;
	int status;

	if (!get_value || !name || !name[0] || !destination || size == 0)
		return EINVAL;
	destination[0] = '\0';
	status = get_value(context, name, destination, size, &present);
	if (status != 0)
		return status;
	if (present != 0 && present != 1)
		return EIO;
	if (!present) {
		destination[0] = '\0';
		return 0;
	}
	if (!memchr(destination, '\0', size))
		return ENAMETOOLONG;
	return 0;
}

static inline int
wan_viptv_config_snapshot_read(wan_vlan_nvram_begin_fn begin_transaction,
			       wan_vlan_nvram_get_fn get_value,
			       wan_vlan_nvram_end_fn end_transaction,
			       void *context,
			       struct wan_viptv_config_snapshot *snapshot)
{
	struct wan_viptv_config_snapshot current;
	int status, end_status;

	if (!begin_transaction || !get_value || !end_transaction || !snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	memset(&current, 0, sizeof(current));

	status = begin_transaction(context);
	if (status != 0)
		return status;
	status = wan_vlan_nvram_snapshot_read_integer(
		get_value, context, "viptv_mode", &current.mode);
	if (status == 0 && (current.mode < 0 || current.mode > 2))
		status = EINVAL;
	if (status == 0 && current.mode == 2)
		status = wan_viptv_config_snapshot_read_text(
			get_value, context, "viptv_ipaddr", current.address,
			sizeof(current.address));
	if (status == 0 && current.mode == 2)
		status = wan_viptv_config_snapshot_read_text(
			get_value, context, "viptv_netmask", current.netmask,
			sizeof(current.netmask));
	if (status == 0 && current.mode == 2)
		status = wan_viptv_config_snapshot_read_text(
			get_value, context, "viptv_gateway", current.gateway,
			sizeof(current.gateway));
	if (status == 0)
		status = wan_viptv_config_snapshot_read_text(
			get_value, context, "wan_hwaddr", current.hardware_address,
			sizeof(current.hardware_address));

	end_status = end_transaction(context);
	if (status == 0)
		status = end_status;
	if (status == 0)
		*snapshot = current;
	return status;
}

/*
 * Preserve the first POSIX -1/errno cause across best-effort cleanup.
 * Status APIs that return positive errno values remain unchanged.
 */
static inline int
wan_viptv_start_merge_failure_errno(int first_status, int first_errno,
				    int operation_status, int operation_errno)
{
	if (first_errno > 0 || first_status != 0 || operation_status != -1)
		return first_errno;
	return operation_errno > 0 ? operation_errno : EIO;
}

static inline int
wan_viptv_start_restore_failure_errno(int result_status, int first_errno)
{
	if (result_status == -1)
		errno = first_errno > 0 ? first_errno : EIO;
	return result_status;
}

struct wan_viptv_static_ops {
	int (*configure_address)(void *context);
	int (*publish_snapshot)(void *context);
	int (*clear_address)(void *context);
	int (*add_default_route)(void *context);
	int (*start_multicast)(void *context);
};

/*
 * Do not publish IPTV interface state until the address ioctl succeeds.
 * The address, mask and gateway are one compensatable NVRAM tuple. If that
 * publication fails, clear the configured address and do not install routes
 * or start multicast against state that recovery cannot identify. A later
 * route failure is reported, but multicast startup remains best-effort.
 */
static inline int
wan_viptv_static_start(int has_gateway,
		       const struct wan_viptv_static_ops *ops, void *context)
{
	int status, rollback_status, multicast_status, result;
	int first_failure_errno = 0;

	if ((has_gateway != 0 && has_gateway != 1) ||
	    !ops || !ops->configure_address ||
	    !ops->publish_snapshot || !ops->clear_address ||
	    !ops->start_multicast ||
	    (has_gateway && !ops->add_default_route))
		return EINVAL;

	status = ops->configure_address(context);
	if (status != 0) {
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			0, first_failure_errno, status, errno);
		return wan_viptv_start_restore_failure_errno(
			status, first_failure_errno);
	}

	status = ops->publish_snapshot(context);
	if (status != 0) {
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			0, first_failure_errno, status, errno);
		rollback_status = ops->clear_address(context);
		result = route_status_accumulate(status, rollback_status);
		return wan_viptv_start_restore_failure_errno(
			result, first_failure_errno);
	}

	status = 0;
	if (has_gateway) {
		status = ops->add_default_route(context);
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			0, first_failure_errno, status, errno);
	}

	/* A route failure must not skip multicast setup; keep its status and errno. */
	multicast_status = ops->start_multicast(context);
	first_failure_errno = wan_viptv_start_merge_failure_errno(
		status, first_failure_errno, multicast_status, errno);
	result = route_status_accumulate(status, multicast_status);
	return wan_viptv_start_restore_failure_errno(
		result, first_failure_errno);
}

/*
 * The VLAN interface name is the recovery handle used by later WAN teardown.
 * Never leave a newly created VLAN active when its recovery identity cannot
 * be published; run the existing ownership-aware rollback and retain the
 * original publication error.
 */
struct wan_viptv_ifname_ops {
	int (*publish)(void *context);
	int (*rollback_vlan)(void *context);
};

static inline int
wan_viptv_ifname_publish_or_rollback(
	const struct wan_viptv_ifname_ops *ops, void *context)
{
	int status, rollback_status, result;
	int first_failure_errno = 0;

	if (!ops || !ops->publish || !ops->rollback_vlan)
		return EINVAL;

	status = ops->publish(context);
	if (status == 0)
		return 0;
	first_failure_errno = wan_viptv_start_merge_failure_errno(
		0, first_failure_errno, status, errno);

	rollback_status = ops->rollback_vlan(context);
	result = route_status_accumulate(status, rollback_status);
	return wan_viptv_start_restore_failure_errno(
		result, first_failure_errno);
}

/*
 * Retiring an old IPTV VLAN must not destroy its only recovery handle before
 * the interface is actually removed. Clear the identity first; if VLAN
 * removal fails, restore the original identity so a later teardown can retry.
 */
struct wan_viptv_old_vlan_ops {
	int (*clear_identity)(void *context);
	int (*remove_vlan)(void *context);
	int (*restore_identity)(void *context);
};

static inline int
wan_viptv_ifname_remove_old_vlan(
	const struct wan_viptv_old_vlan_ops *ops, void *context)
{
	int status, restore_status, result;
	int first_failure_errno = 0;

	if (!ops || !ops->clear_identity || !ops->remove_vlan ||
	    !ops->restore_identity)
		return EINVAL;

	status = ops->clear_identity(context);
	if (status != 0) {
		first_failure_errno = wan_viptv_start_merge_failure_errno(
			0, first_failure_errno, status, errno);
		return wan_viptv_start_restore_failure_errno(
			status, first_failure_errno);
	}

	status = ops->remove_vlan(context);
	if (status == 0)
		return 0;
	first_failure_errno = wan_viptv_start_merge_failure_errno(
		0, first_failure_errno, status, errno);

	restore_status = ops->restore_identity(context);
	result = route_status_accumulate(status, restore_status);
	return wan_viptv_start_restore_failure_errno(
		result, first_failure_errno);
}



struct wan_viptv_dynamic_start_ops {
	int (*start)(void *context);
	int (*stop_client)(void *context);
	int (*rollback_vlan)(void *context);
};

struct wan_viptv_dynamic_start_result {
	int stop_status;
	int stop_errno;
	int rollback_status;
	int rollback_errno;
};

/* Stop a possibly detached DHCP/ZeroConf child before removing its VLAN.
 * If stop is uncertain, retain the published interface recovery identity. */
static inline int
wan_viptv_dynamic_start_with_rollback(
	const struct wan_viptv_dynamic_start_ops *ops, void *context,
	struct wan_viptv_dynamic_start_result *result)
{
	int start_status, start_errno;

	if (!ops || !ops->start || !ops->stop_client ||
	    !ops->rollback_vlan || !result)
		return EINVAL;
	result->stop_status = 0;
	result->stop_errno = 0;
	result->rollback_status = 0;
	result->rollback_errno = 0;

	errno = 0;
	start_status = ops->start(context);
	start_errno = errno;
	if (start_status == 0)
		return 0;
	if (start_status < 0 && start_errno == 0)
		start_errno = EIO;

	errno = 0;
	result->stop_status = ops->stop_client(context);
	result->stop_errno = errno;
	if (result->stop_status == 0) {
		errno = 0;
		result->rollback_status = ops->rollback_vlan(context);
		result->rollback_errno = errno;
	}
	errno = start_errno;
	return start_status;
}

#endif /* WAN_VIPTV_STATIC_POLICY_H */
