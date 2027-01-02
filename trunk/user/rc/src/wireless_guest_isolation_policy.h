#ifndef WIRELESS_GUEST_ISOLATION_POLICY_H
#define WIRELESS_GUEST_ISOLATION_POLICY_H

#include <errno.h>
#include <limits.h>

typedef struct {
	int first_status;
	int first_errno;
	unsigned int failure_count;
	const char *first_operation;
} wireless_guest_isolation_status_t;

static inline int
wireless_guest_isolation_status_operation_errno(int operation_status,
						int operation_errno)
{
	if (operation_status == 0)
		return 0;
	/* system()/wait statuses are not errno values. */
	if (operation_status > 255)
		return EIO;
	/* Aggregate helpers return -EIO but retain the original errno separately. */
	if (operation_status == -1 || operation_status == -EIO)
		return operation_errno > 0 ? operation_errno : EIO;
	if (operation_status < 0)
		return -operation_status;
	return operation_status;
}

static inline void
wireless_guest_isolation_status_reset(wireless_guest_isolation_status_t *status)
{
	if (!status)
		return;
	status->first_status = 0;
	status->first_errno = 0;
	status->failure_count = 0;
	status->first_operation = 0;
}

static inline void
wireless_guest_isolation_status_record(wireless_guest_isolation_status_t *status,
				       const char *operation, int operation_status)
{
	int operation_errno = errno;

	if (!status || operation_status == 0)
		return;
	if (status->first_status == 0) {
		status->first_status = operation_status;
		status->first_errno = wireless_guest_isolation_status_operation_errno(
			operation_status, operation_errno);
		status->first_operation = operation;
	}
	status->failure_count++;
}

static inline int
wireless_guest_isolation_status_result(const wireless_guest_isolation_status_t *status)
{
	if (!status || status->first_status != 0) {
		errno = status && status->first_errno > 0 ?
			status->first_errno : EIO;
		return -EIO;
	}
	return 0;
}

/*
 * Keep legacy truthiness (any non-zero value enables the setting), while
 * refusing to interpret a failed NVRAM read as a disabled isolation policy.
 */
static inline int
wireless_guest_isolation_nvram_flag_status(int read_status, int configured_value,
					   int *enabled)
{
	if (!enabled)
		return EINVAL;
	*enabled = 0;
	if (read_status != 0)
		return read_status;
	*enabled = configured_value != 0;
	return 0;
}

enum {
	WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP = 0x01U,
	WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER = 0x02U
};

/*
 * RT3352 MII moves the guest VIF between different bridge ports in AP and
 * router mode. During rollback, wan_route_x describes the requested/current
 * mode, not necessarily the mode that attached the VIF before a failed
 * transition. Always detach both possible ports; br_add_del_if() treats a
 * confirmed non-membership or absent port as an idempotent success.
 */
static inline int
wireless_guest_rt_bridge_cleanup_mask(int mode_status, int is_ap_mode,
				      unsigned int *cleanup_mask)
{
	if (!cleanup_mask)
		return -EINVAL;
	*cleanup_mask = 0;
	if (mode_status == 0 && is_ap_mode != 0 && is_ap_mode != 1)
		return -EINVAL;
	*cleanup_mask = WIRELESS_GUEST_RT_BRIDGE_CLEANUP_AP |
		WIRELESS_GUEST_RT_BRIDGE_CLEANUP_ROUTER;
	return 0;
}

/*
 * is_module_loaded_status() uses 1/0/-errno for loaded/absent/unknown.
 * A module requested by an enabled isolation policy must be confirmed loaded.
 */
static inline int
wireless_guest_isolation_module_presence_error(int module_status)
{
	if (module_status > 0)
		return 0;
	if (module_status == 0)
		return ENODEV;
	return -module_status;
}

/*
 * module_smart_unload() has a boolean ABI: 1 means the request succeeded or
 * the module was already in use; 0 means the unload could not be completed.
 * Convert it before feeding the result to the zero-success status recorder.
 */
static inline int
wireless_guest_isolation_module_unload_status(int unload_result)
{
	return unload_result == 1 ? 0 : -EIO;
}

enum {
	WIRELESS_GUEST_EBTABLES_DISABLE_NONE = 0,
	WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY = 1,
	WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_AND_UNLOAD = 2
};

/*
 * Unknown module state still permits a best-effort rules cleanup, but never
 * permits unloading modules whose presence and ownership are unverified.
 */
static inline int
wireless_guest_isolation_ebtables_disable_action(int module_status)
{
	if (module_status > 0)
		return WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_AND_UNLOAD;
	if (module_status == 0)
		return WIRELESS_GUEST_EBTABLES_DISABLE_NONE;
	return WIRELESS_GUEST_EBTABLES_DISABLE_CLEANUP_ONLY;
}

/*
 * get_interface_flags() returns -1 when the kernel cannot report link flags.
 * Do not silently interpret that state as "interface down".
 */
static inline int
wireless_guest_isolation_link_state(int interface_flags, int interface_error,
				    int absent_error, int up_mask, int *is_up)
{
	if (!is_up)
		return -EINVAL;
	if (interface_flags < 0) {
		if (interface_error != absent_error)
			return -EIO;
		*is_up = 0;
		return 0;
	}
	*is_up = (interface_flags & up_mask) != 0;
	return 0;
}

/* Guest-control APIs retain 0/1 as unchanged/changed on success. */
static inline int
wireless_guest_isolation_control_result(int changed,
					const wireless_guest_isolation_status_t *status)
{
	return wireless_guest_isolation_status_result(status) != 0 ? -EIO : changed;
}

 
/*
 * UNKNOWN link state must not suppress the fail-closed down request. A later
 * independent interface-state probe verifies whether the request took effect.
 */
static inline int
wireless_guest_rollback_should_request_down(int state_status, int is_up)
{
	return state_status != 0 || is_up;
}

/*
 * If an enable request cannot establish the main or guest VIF's link state,
 * do not leave a possibly active guest AP outside verified isolation. The
 * caller must run the full down/detach/verify rollback sequence.
 */
static inline int
wireless_guest_activation_unknown_requires_rollback(int guest_on, int state_status)
{
	return guest_on != 0 && state_status != 0;
}

/* Read radio, mode and optional iNIC bridge mode from one NVRAM generation. */
typedef struct wireless_guest_activation_snapshot_ops {
	int (*begin)(void *context);
	int (*read_int)(void *context, const char *name, int *value);
	int (*read_ap_mode)(void *context, int *is_ap_mode);
	int (*end)(void *context);
} wireless_guest_activation_snapshot_ops_t;

static inline int
wireless_guest_activation_snapshot_operation_status(int status)
{
	if (status == 0)
		return 0;
	if (status == INT_MIN)
		return EIO;
	return status < 0 ? -status : status;
}

/*
 * RT3352 iNIC guest activation also chooses one of two bridge ports from
 * wan_route_x. Read that selector before releasing the same NVRAM generation
 * as rt_radio_x/rt_mode_x; a separate read could attach the guest to a stale
 * bridge when AP/router mode changes concurrently.
 */
static inline int
wireless_guest_activation_snapshot_read_extended_with(
	const wireless_guest_activation_snapshot_ops_t *ops, void *context,
	int is_5g, int include_ap_mode, int *radio_on, int *mode_x,
	int *is_ap_mode)
{
	const char *radio_key, *mode_key;
	int radio = 0, mode = 0, ap_mode = 0, status, end_status;

	if (radio_on)
		*radio_on = 0;
	if (mode_x)
		*mode_x = 0;
	if (is_ap_mode)
		*is_ap_mode = 0;
	if (!ops || !ops->begin || !ops->read_int || !ops->end ||
	    !radio_on || !mode_x || (is_5g != 0 && is_5g != 1) ||
	    (include_ap_mode != 0 && include_ap_mode != 1) ||
	    (include_ap_mode && (!ops->read_ap_mode || !is_ap_mode)))
		return EINVAL;

	radio_key = is_5g ? "wl_radio_x" : "rt_radio_x";
	mode_key = is_5g ? "wl_mode_x" : "rt_mode_x";
	status = wireless_guest_activation_snapshot_operation_status(
		ops->begin(context));
	if (status != 0)
		return status;
	status = wireless_guest_activation_snapshot_operation_status(
		ops->read_int(context, radio_key, &radio));
	if (status == 0)
		status = wireless_guest_activation_snapshot_operation_status(
			ops->read_int(context, mode_key, &mode));
	if (status == 0 && (mode < 0 || mode > 4))
		status = EINVAL;
	if (status == 0 && include_ap_mode)
		status = wireless_guest_activation_snapshot_operation_status(
			ops->read_ap_mode(context, &ap_mode));
	if (status == 0 && include_ap_mode &&
	    ap_mode != 0 && ap_mode != 1)
		status = EINVAL;
	end_status = wireless_guest_activation_snapshot_operation_status(
		ops->end(context));
	if (status == 0)
		status = end_status;
	if (status == 0) {
		*radio_on = radio;
		*mode_x = mode;
		if (include_ap_mode)
			*is_ap_mode = ap_mode;
	}
	return status;
}

static inline int
wireless_guest_activation_snapshot_read_with(
	const wireless_guest_activation_snapshot_ops_t *ops, void *context,
	int is_5g, int *radio_on, int *mode_x)
{
	return wireless_guest_activation_snapshot_read_extended_with(
		ops, context, is_5g, 0, radio_on, mode_x, NULL);
}

/*
 * Unknown radio/mode configuration must fail closed. When activation is
 * blocked, a confirmed-down guest stays a no-op; a live or unknown guest VIF
 * must enter the normal down/detach/verify rollback sequence.
 */
static inline int
wireless_guest_activation_policy_rollback_required(int policy_status,
						   int radio_on, int mode_x,
						   int guest_state_status,
						   int guest_is_up)
{
	if (policy_status != 0 || mode_x < 0 || mode_x > 4)
		return 1;
	if (radio_on != 0 && mode_x != 1 && mode_x != 3)
		return 0;
	return guest_state_status != 0 || guest_is_up != 0;
}

/*
 * A main AP can be down during an incomplete radio transition. Do not treat
 * that as a harmless guest-enable no-op if the guest VIF is still live or
 * its link state cannot be read: both cases require fail-closed cleanup.
 */
static inline int
wireless_guest_main_ap_down_requires_rollback(int main_ap_is_up,
					      int guest_state_status,
					      int guest_ap_is_up)
{
	return main_ap_is_up == 0 &&
		(guest_state_status != 0 || guest_ap_is_up != 0);
}

/*
 * restart_guest_lan_isolation() configures shared policy for every guest band.
 * Failure is global even when the current band is being disabled: the peer
 * guest AP may remain online without a verified isolation boundary.
 */
static inline int
wireless_guest_shared_isolation_failure_requires_global_rollback(int isolation_status)
{
	return isolation_status != 0;
}

/*
 * Router-mode bridge isolation is per guest interface. Unknown interface
 * state or a failed isolate_mode update must take that configured AP down;
 * disabling isolation and AP-mode ebtables handling keep their own policy.
 */
static inline int
wireless_guest_router_isolation_failure_requires_rollback(int is_ap_mode,
								 int isolation_requested,
								 int operation_status)
{
	return is_ap_mode == 0 && isolation_requested != 0 && operation_status != 0;
}

/*
 * A confirmed-down optional guest VIF may not have a bridge port yet. The
 * isolate_mode sysfs write then returns ENOENT, which is safe only while the
 * guest AP state is known DOWN. A missing brport on an UP/unknown AP remains
 * an isolation failure and must be handled by the fail-closed rollback.
 */
static inline int
wireless_guest_isolation_bridge_port_status(int operation_status,
                                             int operation_errno,
                                             int guest_state_status,
                                             int guest_is_up)
{
	if (operation_status == 0)
		return 0;
	if (guest_state_status == 0 && !guest_is_up && operation_errno == ENOENT)
		return 0;
	return operation_status;
}

/*
 * Ebtables publication is all-or-nothing for an enabled guest isolation
 * policy. Any new setup failure requires taking the affected guest APs down.
 */
static inline int
wireless_guest_isolation_ebtables_rollback_required(unsigned int isolation_mask,
						     unsigned int failures_before,
						     unsigned int failures_after)
{
	return isolation_mask != 0U && failures_after > failures_before;
}

/* Do not tear down a guest AP that was already active before startup. */
static inline int
wireless_guest_startup_rollback_candidate(int was_up_before, int startup_attempted)
{
	return !was_up_before && startup_attempted;
}

/*
 * A failed guest-isolation setup makes even a pre-existing guest AP unsafe.
 * Other bridge-start failures retain the narrower startup-only rollback rule.
 */
static inline int
wireless_guest_bridge_startup_rollback_candidate(int was_up_before,
						 int startup_attempted,
						 int isolation_failed)
{
	return isolation_failed != 0 ||
		wireless_guest_startup_rollback_candidate(was_up_before,
							  startup_attempted);
}

enum {
	WIRELESS_GUEST_RESTART_ROLLBACK_2G = 0x01U,
	WIRELESS_GUEST_RESTART_ROLLBACK_5G = 0x02U
};

/*
 * restart_guest_lan_isolation() rebuilds the shared ebtables policy for all
 * guest bands. If that rebuild fails, a single-band restart must not leave
 * the peer-band guest AP running with an isolation rule that may be missing.
 */
static inline unsigned int
wireless_guest_restart_isolation_rollback_mask(int has_2g_guest,
					       int has_5g_guest,
					       int isolation_status)
{
	unsigned int mask = 0;

	if (isolation_status == 0)
		return 0;

	if (has_2g_guest)
		mask |= WIRELESS_GUEST_RESTART_ROLLBACK_2G;
	if (has_5g_guest)
		mask |= WIRELESS_GUEST_RESTART_ROLLBACK_5G;

	return mask;
}

/*
 * Callback-driven rollback lets host tests verify that every safety action is
 * attempted even when an earlier cleanup operation fails.
 */
typedef struct {
	int (*bring_down)(void *context);
	int (*detach_bridge)(void *context);
	int (*verify_down)(void *context);
} wireless_guest_isolation_rollback_ops_t;

static inline int
wireless_guest_isolation_status_rollback(
	wireless_guest_isolation_status_t *status,
	const wireless_guest_isolation_rollback_ops_t *ops, void *context)
{
	if (!status)
		return -EIO;
	if (!ops || !ops->bring_down || !ops->detach_bridge || !ops->verify_down) {
		wireless_guest_isolation_status_record(status,
			"validate guest AP rollback operations", -EINVAL);
		return -EIO;
	}

	wireless_guest_isolation_status_record(status,
		"request guest AP down during rollback", ops->bring_down(context));
	wireless_guest_isolation_status_record(status,
		"detach guest AP bridge membership during rollback",
		ops->detach_bridge(context));
	wireless_guest_isolation_status_record(status,
		"verify guest AP is down after rollback", ops->verify_down(context));

	return wireless_guest_isolation_status_result(status);
}


/*
 * A local guest AP rollback is sufficient only when all down/detach/verify
 * operations complete. A newly recorded cleanup error requires the shared
 * rollback because the peer guest band may otherwise remain exposed.
 */
static inline int
wireless_guest_rollback_failure_requires_global_rollback(
	unsigned int failures_before, unsigned int failures_after)
{
	return failures_after > failures_before;
}

/*
 * br_add_del_if() returns -ENODEV when a candidate guest bridge port does
 * not exist. A nonexistent netdev cannot be a bridge member, so that cleanup
 * request is already satisfied; preserve all other cleanup errors.
 */
static inline int
wireless_guest_bridge_detach_status(int status)
{
	return status == -ENODEV ? 0 : status;
}

enum {
	WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION = 133,
	WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_SOLICITATION = 135,
	WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_ADVERTISEMENT = 136
};

/*
 * Guest INPUT filtering must preserve the ICMPv6 messages required for
 * router discovery and neighbor resolution, but must not expose local router
 * services or accept guest-originated router advertisements.
 */
static inline int
wireless_guest_isolation_ipv6_control_type_allowed(int icmp_type)
{
	return icmp_type == WIRELESS_GUEST_IPV6_ICMP_ROUTER_SOLICITATION ||
		icmp_type == WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_SOLICITATION ||
		icmp_type == WIRELESS_GUEST_IPV6_ICMP_NEIGHBOR_ADVERTISEMENT;
}


/*
 * Router/AP mode and both guest-isolation selectors form one policy tuple.
 * Read them under the NVRAM transaction lock so a concurrent UI commit
 * cannot combine values from different configuration generations.
 */
typedef int (*wireless_guest_snapshot_transaction_fn)(void *context);
typedef int (*wireless_guest_snapshot_get_fn)(void *context,
					      const char *name, char **value);
typedef int (*wireless_guest_snapshot_mode_parse_fn)(
	int api_result, int saved_errno, const char *value, int *is_ap_mode);
typedef int (*wireless_guest_snapshot_flag_parse_fn)(
	int api_result, int saved_errno, const char *value, int *enabled);

static inline int
wireless_guest_isolation_snapshot_read_status(int api_result, int saved_errno,
					      const char *value)
{
	if (api_result == 0)
		return value ? EIO : 0;
	if (api_result == 1)
		return value ? 0 : EIO;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return EIO;
}

static inline int
wireless_guest_isolation_config_snapshot_status(
	wireless_guest_snapshot_transaction_fn begin_transaction,
	wireless_guest_snapshot_get_fn get_value,
	wireless_guest_snapshot_transaction_fn end_transaction,
	wireless_guest_snapshot_mode_parse_fn parse_mode,
	wireless_guest_snapshot_flag_parse_fn parse_flag,
	void *context, int *is_ap_mode, int *wl_isolation, int *rt_isolation)
{
	int api_result, saved_errno, status = 0, end_status, end_errno;
	int mode_value = 0, wl_value = 0, rt_value = 0;
	char *value = 0;

	if (!begin_transaction || !get_value || !end_transaction ||
	    !parse_mode || !parse_flag || !is_ap_mode ||
	    !wl_isolation || !rt_isolation)
		return EINVAL;

	*is_ap_mode = 0;
	*wl_isolation = 0;
	*rt_isolation = 0;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	if (api_result != 0) {
		status = api_result > 0 ? api_result :
			(saved_errno > 0 ? saved_errno : EIO);
		goto done;
	}

	errno = 0;
	value = 0;
	api_result = get_value(context, "wan_route_x", &value);
	saved_errno = errno;
	status = wireless_guest_isolation_snapshot_read_status(
		api_result, saved_errno, value);
	if (status == 0)
		status = parse_mode(api_result, saved_errno, value, &mode_value);
	if (status != 0)
		goto finish;

	errno = 0;
	value = 0;
	api_result = get_value(context, "wl_guest_lan_isolate", &value);
	saved_errno = errno;
	status = wireless_guest_isolation_snapshot_read_status(
		api_result, saved_errno, value);
	if (status == 0)
		status = parse_flag(api_result, saved_errno, value, &wl_value);
	if (status != 0)
		goto finish;

	errno = 0;
	value = 0;
	api_result = get_value(context, "rt_guest_lan_isolate", &value);
	saved_errno = errno;
	status = wireless_guest_isolation_snapshot_read_status(
		api_result, saved_errno, value);
	if (status == 0)
		status = parse_flag(api_result, saved_errno, value, &rt_value);

finish:
	errno = 0;
	end_status = end_transaction(context);
	end_errno = errno;
	if (end_status != 0 && status == 0)
		status = end_status > 0 ? end_status :
			(end_errno > 0 ? end_errno : EIO);

done:
	if (status == 0) {
		*is_ap_mode = mode_value;
		*wl_isolation = wl_value;
		*rt_isolation = rt_value;
		errno = 0;
	} else {
		*is_ap_mode = 0;
		*wl_isolation = 0;
		*rt_isolation = 0;
		errno = status;
	}
	return status;
}


#endif /* WIRELESS_GUEST_ISOLATION_POLICY_H */
