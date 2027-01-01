#ifndef _BRIDGE_MEMBERSHIP_POLICY_H
#define _BRIDGE_MEMBERSHIP_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Linux 4.4 net/bridge/br_private.h defines BR_MAX_PORTS as 1 << 10.
 * Query the entire bridge port list to avoid missing a later entry.
 */
#define BRIDGE_PORT_LIST_CAPACITY 1024

static inline int
bridge_port_list_is_empty(const int *ifindices, unsigned int count)
{
	unsigned int i;

	if (!ifindices)
		return -1;

	for (i = 0; i < count; ++i) {
		if (ifindices[i])
			return 0;
	}
	return 1;
}

static inline int
bridge_batch_membership_detached_safe(int attach_attempted, int membership_added,
				      int detach_succeeded)
{
	if (!attach_attempted)
		return 1;

	return membership_added && detach_succeeded;
}

static inline int
bridge_batch_can_remove_created_bridge(int created_by_call, int empty_snapshot)
{
	return created_by_call && empty_snapshot == 1;
}

/*
 * Restore an existing bridge only after every attempted member attach is
 * known detached. Unknown or failed membership cleanup must keep it down.
 */
static inline int
bridge_batch_can_restore_existing_bridge(int bridge_existed, int bridge_was_up,
						 int wan_port_detached_safe,
						 int bwan_port_detached_safe)
{
	return bridge_existed && bridge_was_up &&
		wan_port_detached_safe && bwan_port_detached_safe;
}

/* Only the BETWEEN mode enables per-port WAN/IPTV isolation. */
static inline int
bridge_port_isolation_mode_value(int configured_mode, int between_mode)
{
	return configured_mode == between_mode ? 1 : 0;
}

/*
 * Roll back a completed batch in reverse construction order. Continue after
 * individual cleanup failures and preserve the first actionable errno.
 */
typedef int (*bridge_batch_rollback_fn)(void *entry, void *context);

static inline int
bridge_batch_rollback_reverse(void *entries, size_t entry_size,
			      size_t entry_count,
			      bridge_batch_rollback_fn rollback,
			      void *context, unsigned int *failure_count)
{
	unsigned char *entry_bytes = (unsigned char *)entries;
	size_t index;
	unsigned int failures = 0;
	int first_failure = 0;

	if (failure_count)
		*failure_count = 0;
	if ((!entries && entry_count != 0) || entry_size == 0 || !rollback)
		return EINVAL;

	for (index = entry_count; index > 0; --index) {
		int status, operation_errno, normalized;

		errno = 0;
		status = rollback(entry_bytes + ((index - 1) * entry_size), context);
		operation_errno = errno;
		if (status == 0)
			continue;

		failures++;
		if (status == -1)
			normalized = operation_errno > 0 ? operation_errno : EIO;
		else if (status < -1)
			normalized = status == (-2147483647 - 1) ? EOVERFLOW : -status;
		else
			normalized = status;
		if (first_failure == 0)
			first_failure = normalized;
	}
	if (failure_count)
		*failure_count = failures;
	if (first_failure != 0)
		errno = first_failure;
	return first_failure;
}

static inline int
bridge_port_list_contains(const int *ifindices, unsigned int count, int ifindex)
{
	unsigned int i;

	if (!ifindices || ifindex <= 0)
		return 0;

	for (i = 0; i < count; ++i) {
		if (ifindices[i] == ifindex)
			return 1;
	}
	return 0;
}

/*
 * SIOCGIFINDEX failure is a missing interface only when the kernel reports
 * ENODEV. Preserve the historical -1 convention for other ioctl failures so
 * callers cannot mistake permission or transient errors for an absent port.
 */
static inline int
bridge_ifindex_lookup_status(int ioctl_status, int saved_errno)
{
	if (ioctl_status >= 0)
		return 0;

	return saved_errno == ENODEV ? -ENODEV : -1;
}

static inline int
bridge_membership_request_satisfied(int is_add, int membership)
{
	if (membership < 0)
		return 0;

	return is_add ? (membership > 0) : (membership == 0);
}

static inline int
bridge_membership_operation_changed(int is_add, int membership_before,
				    int operation_status)
{
	if (operation_status != 0 ||
	    (membership_before != 0 && membership_before != 1))
		return 0;

	return is_add ? (membership_before == 0) : (membership_before == 1);
}

/*
 * Linux 4.4 reports EBUSY for a duplicate add and EINVAL when a delete
 * races with another detach or the port is not owned by this bridge.
 */
static inline int
bridge_membership_race_is_idempotent(int is_add, int error_number)
{
	return is_add ? (error_number == EBUSY) : (error_number == EINVAL);
}

/*
 * A duplicate add/delete ioctl is only idempotent after a membership
 * recheck. If that recheck itself fails, its errno is the actionable failure;
 * otherwise retain the original operation errno when the requested state
 * was not reached. Missing errno is normalized to EIO in either case.
 */
static inline int
bridge_membership_retry_errno(int membership, int operation_errno,
			      int recheck_errno)
{
	int saved_errno = membership < 0 ? recheck_errno : operation_errno;

	return saved_errno > 0 ? saved_errno : EIO;
}

static inline int
bridge_cleanup_should_set_interface_down(int do_if_down, int interface_is_up)
{
	return do_if_down && interface_is_up;
}

/* Only a successful detach ioctl transfers post-detach cleanup to this call. */
static inline int
bridge_cleanup_detach_was_performed(int ioctl_status)
{
	return ioctl_status == 0;
}

static inline int
bridge_cleanup_status_update(int current_status, int operation_status)
{
	return (operation_status < 0) ? -1 : current_status;
}

/*
 * A bridge port can disappear after BRCTL_GET_PORT_LIST or during detach and
 * cleanup. Once an operation proves the netdevice is gone, no further action
 * is required for that port; unrelated permission and I/O failures remain
 * actionable teardown errors.
 */
static inline int
bridge_cleanup_missing_interface_is_success(int operation_status,
					    int saved_errno)
{
	return operation_status < 0 && saved_errno == ENODEV;
}

static inline int
bridge_cleanup_should_remove_vlan(int do_if_rem, const char *ifname,
				   const char *lan_ifname)
{
	if (!do_if_rem || !ifname || !ifname[0] || !lan_ifname)
		return 0;

	return strcmp(ifname, lan_ifname) != 0 && strchr(ifname, '.') != NULL;
}

static inline int
bridge_rollback_can_remove_created_vlan(int created_by_call,
					int membership_known_detached)
{
	return created_by_call && membership_known_detached;
}

static inline int
bridge_rollback_can_restore_interface(int existed_before, int state_is_known)
{
	return existed_before && state_is_known;
}


typedef struct {
	int (*get_param)(const char *, const char *, int *);
	int (*set_param)(const char *, const char *, int);
} bridge_port_m2u_ops_t;

/*
 * multicast_fast_leave and multicast_to_unicast form one logical setting.
 * Snapshot both values before writing either; on a failed write, restore all
 * attempted writes in reverse order while preserving the primary errno.
 */
static inline int
bridge_port_m2u_apply_with_ops(const char *ifname, int enabled,
			       const bridge_port_m2u_ops_t *ops,
			       int *rollback_status, int *rollback_errno)
{
	int old_fast_leave, old_to_unicast;
	int attempted = 0, ret, primary_errno;
	int first_rollback_status = 0, first_rollback_errno = 0;

	if (rollback_status)
		*rollback_status = 0;
	if (rollback_errno)
		*rollback_errno = 0;
	if (!ifname || !ifname[0] || (enabled != 0 && enabled != 1) ||
	    !ops || !ops->get_param || !ops->set_param) {
		errno = EINVAL;
		return -1;
	}

	ret = ops->get_param(ifname, "multicast_fast_leave", &old_fast_leave);
	if (ret != 0)
		return ret;
	ret = ops->get_param(ifname, "multicast_to_unicast", &old_to_unicast);
	if (ret != 0)
		return ret;

	if ((old_fast_leave != 0 && old_fast_leave != 1) ||
	    (old_to_unicast != 0 && old_to_unicast != 1)) {
		errno = EPROTO;
		return -1;
	}

	if (old_fast_leave != enabled) {
		attempted |= 1;
		ret = ops->set_param(ifname, "multicast_fast_leave", enabled);
		if (ret != 0)
			goto rollback;
	}
	if (old_to_unicast != enabled) {
		attempted |= 2;
		ret = ops->set_param(ifname, "multicast_to_unicast", enabled);
		if (ret != 0)
			goto rollback;
	}
	return 0;

rollback:
	primary_errno = errno ? errno : EIO;
	if (attempted & 2) {
		int restore_status = ops->set_param(
			ifname, "multicast_to_unicast", old_to_unicast);
		if (restore_status != 0 && first_rollback_status == 0) {
			first_rollback_status = restore_status;
			first_rollback_errno = errno ? errno : EIO;
		}
	}
	if (attempted & 1) {
		int restore_status = ops->set_param(
			ifname, "multicast_fast_leave", old_fast_leave);
		if (restore_status != 0 && first_rollback_status == 0) {
			first_rollback_status = restore_status;
			first_rollback_errno = errno ? errno : EIO;
		}
	}
	if (rollback_status)
		*rollback_status = first_rollback_status;
	if (rollback_errno)
		*rollback_errno = first_rollback_errno;
	errno = primary_errno;
	return ret;
}

#endif
