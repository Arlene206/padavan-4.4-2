#ifndef RC_BRIDGE_INIT_POLICY_H
#define RC_BRIDGE_INIT_POLICY_H

#include <errno.h>
#include <limits.h>
#include "wireless_radio_policy.h"

typedef struct {
	int first_status;
	unsigned int failure_count;
	const char *first_operation;
} rc_bridge_init_status_t;

typedef struct {
	int rt_radio_on;
	int rt_mode_x;
	int wl_radio_on;
	int wl_mode_x;
} rc_bridge_wireless_state_t;

typedef int (*rc_bridge_wireless_snapshot_transaction_fn)(void *context);
typedef int (*rc_bridge_wireless_int_reader_fn)(void *context,
						 const char *name,
						 int *value);

typedef struct {
	rc_bridge_wireless_snapshot_transaction_fn begin;
	rc_bridge_wireless_int_reader_fn read_int;
	rc_bridge_wireless_snapshot_transaction_fn end;
} rc_bridge_wireless_state_snapshot_ops_t;

/*
 * Persisted radio-enable and switch on/off selectors are binary. Reject
 * corrupt integers instead of treating every nonzero value as enabled.
 */
static inline int
rc_bridge_init_boolean_selector_status(int selector)
{
	return selector == 0 || selector == 1 ? 0 : EINVAL;
}

/*
 * Resolve every bridge radio selector from one NVRAM generation before
 * changing hardware or interfaces. Always close a successful transaction;
 * the first selector-read error takes precedence over a close error.
 */
static inline int
rc_bridge_wireless_state_read(
	const rc_bridge_wireless_state_snapshot_ops_t *ops, void *context,
	int read_rt_mode, int has_wl, rc_bridge_wireless_state_t *state)
{
	int status, end_status;

	if (!ops || !ops->begin || !ops->read_int || !ops->end || !state ||
	    (read_rt_mode != 0 && read_rt_mode != 1) ||
	    (has_wl != 0 && has_wl != 1))
		return EINVAL;

	state->rt_radio_on = 0;
	state->rt_mode_x = 0;
	state->wl_radio_on = 0;
	state->wl_mode_x = 0;

	status = ops->begin(context);
	if (status != 0)
		goto fail;

	status = ops->read_int(context, "rt_radio_x", &state->rt_radio_on);
	if (status == 0)
		status = rc_bridge_init_boolean_selector_status(state->rt_radio_on);
	if (status == 0 && read_rt_mode) {
		status = ops->read_int(context, "rt_mode_x", &state->rt_mode_x);
		status = wireless_radio_mode_x_resolve(
			status, state->rt_mode_x, &state->rt_mode_x);
	}
	if (status == 0 && has_wl) {
		status = ops->read_int(context, "wl_radio_x", &state->wl_radio_on);
		if (status == 0)
			status = rc_bridge_init_boolean_selector_status(state->wl_radio_on);
		if (status == 0) {
			status = ops->read_int(context, "wl_mode_x", &state->wl_mode_x);
			status = wireless_radio_mode_x_resolve(
				status, state->wl_mode_x, &state->wl_mode_x);
		}
	}

	end_status = ops->end(context);
	if (status == 0)
		status = end_status;
	if (status != 0)
		goto fail;
	return 0;

fail:
	state->rt_radio_on = 0;
	state->rt_mode_x = 0;
	state->wl_radio_on = 0;
	state->wl_mode_x = 0;
	return status;
}

static inline void
rc_bridge_init_status_reset(rc_bridge_init_status_t *status)
{
	if (!status)
		return;
	status->first_status = 0;
	status->failure_count = 0;
	status->first_operation = NULL;
}

static inline int
rc_bridge_init_operation_status(int operation_status, int operation_errno)
{
	if (operation_status >= 0)
		return operation_status;
	/* INT_MIN has no representable positive errno; never negate it. */
	if (operation_status == INT_MIN)
		return EIO;
	if (operation_status < -1)
		return -operation_status;
	return operation_errno > 0 ? operation_errno : EIO;
}

static inline void
rc_bridge_init_record(rc_bridge_init_status_t *status, const char *operation,
		      int operation_status)
{
	if (!status || operation_status == 0)
		return;
	if (status->first_status == 0) {
		status->first_status = operation_status;
		status->first_operation = operation;
	}
	status->failure_count++;
}


/* restart_guest_lan_isolation() returns -EIO with its first concrete errno
 * in errno. Preserve that side channel when adding it to bridge startup. */
static inline int
rc_bridge_init_guest_isolation_status(int operation_status,
				      int operation_errno)
{
	if (operation_status == 0)
		return 0;
	/* A malformed negative status must not trigger signed overflow. */
	if (operation_status == INT_MIN)
		return EIO;
	if (operation_status == -EIO)
		return operation_errno > 0 ? operation_errno : EIO;
	return operation_status > 0 ? operation_status : -operation_status;
}

static inline int
rc_bridge_init_result(const rc_bridge_init_status_t *status)
{
	return status ? status->first_status : EINVAL;
}

/*
 * A recorded bridge-start failure means the directly started guest APs cannot
 * be assumed to have a complete LAN/isolation topology. A missing status is
 * also unsafe; the caller's rollback helper preserves pre-existing APs.
 */
static inline int
rc_bridge_init_guest_ap_rollback_required(const rc_bridge_init_status_t *status)
{
	return !status || status->first_status != 0;
}

/* Never select a physical WAN/LAN bridge member from an error-collapsed mode. */
static inline int
rc_bridge_init_wan_port_uses_vlan(int mode_status, int bridge_mode,
                                  int disabled_mode, int *uses_vlan)
{
	if (!uses_vlan)
		return EINVAL;
	*uses_vlan = 0;
	if (mode_status != 0)
		return mode_status;
	*uses_vlan = (bridge_mode != disabled_mode);
	return 0;
}

/*
 * Carry the validated WAN bridge selector from the initial switch VLAN
 * transaction through the later LAN multicast setup. It is deliberately
 * one-shot: later independent bridge reconfiguration must take a fresh view.
 */
typedef struct {
	int bridge_mode;
	int valid;
} rc_bridge_init_mode_snapshot_t;

static inline void
rc_bridge_init_mode_snapshot_reset(rc_bridge_init_mode_snapshot_t *snapshot,
                                   int disabled_mode)
{
	if (!snapshot)
		return;
	snapshot->bridge_mode = disabled_mode;
	snapshot->valid = 0;
}

static inline int
rc_bridge_init_mode_snapshot_publish(rc_bridge_init_mode_snapshot_t *snapshot,
                                     int snapshot_status, int bridge_mode,
                                     int disabled_mode)
{
	if (!snapshot)
		return EINVAL;
	rc_bridge_init_mode_snapshot_reset(snapshot, disabled_mode);
	if (snapshot_status != 0)
		return snapshot_status > 0 ? snapshot_status : EIO;
	if (bridge_mode < 0 || bridge_mode > 7)
		return EINVAL;
	snapshot->bridge_mode = bridge_mode;
	snapshot->valid = 1;
	return 0;
}

static inline int
rc_bridge_init_mode_snapshot_take(rc_bridge_init_mode_snapshot_t *snapshot,
                                  int is_ap_mode, int disabled_mode,
                                  int *bridge_mode, int *valid)
{
	if (!snapshot || !bridge_mode || !valid)
		return EINVAL;
	*bridge_mode = disabled_mode;
	*valid = 0;
	if (is_ap_mode != 0 && is_ap_mode != 1) {
		rc_bridge_init_mode_snapshot_reset(snapshot, disabled_mode);
		return EINVAL;
	}
	if (!is_ap_mode && snapshot->valid) {
		if (snapshot->bridge_mode < 0 || snapshot->bridge_mode > 7) {
			rc_bridge_init_mode_snapshot_reset(snapshot, disabled_mode);
			return EINVAL;
		}
		*bridge_mode = snapshot->bridge_mode;
		*valid = 1;
	}
	rc_bridge_init_mode_snapshot_reset(snapshot, disabled_mode);
	return 0;
}

/* An existing bridge is success only when a kernel bridge-port query confirms it. */
static inline int
rc_bridge_init_add_bridge_result(int add_status, int add_errno,
				 int bridge_probe_status)
{
	if (add_status == 0)
		return 0;
	if (add_status < 0 && add_errno == EEXIST && bridge_probe_status >= 0)
		return 0;
	return add_status;
}


typedef struct {
	int vid;
	int priority;
	int tagged;
} rc_bridge_vlan_rule_t;

typedef struct {
	int (*power_wan)(int power_on);
	int (*set_vlan_rule)(unsigned int rule_id, int vid, int priority, int tagged);
	int (*set_bridge_mode)(unsigned int bridge_mode, int isolated_mode);
} rc_bridge_vlan_apply_ops_t;

/*
 * Match both switch backends' VLAN rule contract before quiescing WAN or
 * programming any rule: VID 0..4094, PCP 0..7, and tagged exactly 0/1.
 */
static inline int
rc_bridge_init_vlan_rule_status(int vid, int priority, int tagged)
{
	if (vid < 0 || vid > 4094)
		return EINVAL;
	if (priority < 0 || priority > 7)
		return EINVAL;
	if (tagged != 0 && tagged != 1)
		return EINVAL;
	return 0;
}

/*
 * Treat VLAN programming and bridge-mode selection as one forwarding-topology
 * transaction: quiesce WAN first, stop at the first failed rule, and change
 * bridge mode only after every rule has been accepted.
 */
static inline int
rc_bridge_vlan_topology_apply(const rc_bridge_vlan_apply_ops_t *ops,
			      const rc_bridge_vlan_rule_t *rules,
			      unsigned int rule_count,
			      unsigned int bridge_mode, int isolated_mode)
{
	unsigned int rule_id;
	int status, operation_errno;

	if (!ops || !ops->power_wan || !ops->set_vlan_rule ||
	    !ops->set_bridge_mode || !rules || rule_count == 0)
		return EINVAL;

	/*
	 * Validate every rule up front. A malformed later rule must not leave
	 * WAN powered down or a partially programmed VLAN table behind.
	 */
	for (rule_id = 0; rule_id < rule_count; ++rule_id) {
		status = rc_bridge_init_vlan_rule_status(rules[rule_id].vid,
						 rules[rule_id].priority,
						 rules[rule_id].tagged);
		if (status != 0)
			return status;
	}

	errno = 0;
	status = ops->power_wan(0);
	operation_errno = errno;
	status = rc_bridge_init_operation_status(status, operation_errno);
	if (status != 0)
		return status;

	for (rule_id = 0; rule_id < rule_count; ++rule_id) {
		errno = 0;
		status = ops->set_vlan_rule(rule_id, rules[rule_id].vid,
					    rules[rule_id].priority,
					    rules[rule_id].tagged);
		operation_errno = errno;
		status = rc_bridge_init_operation_status(status, operation_errno);
		if (status != 0)
			return status;
	}

	errno = 0;
	status = ops->set_bridge_mode(bridge_mode, isolated_mode);
	operation_errno = errno;
	return rc_bridge_init_operation_status(status, operation_errno);
}

typedef int (*rc_bridge_switch_power_fn)(int power_on);

/* Capture the switch backend's -1/errno and negative-errno return ABIs. */
static inline int
rc_bridge_init_switch_power_status(rc_bridge_switch_power_fn power,
				   int power_on)
{
	int status, operation_errno;

	if (!power)
		return EINVAL;
	errno = 0;
	status = power(power_on);
	operation_errno = errno;
	return rc_bridge_init_operation_status(status, operation_errno);
}

/*
 * Never reopen all switch ports after incomplete topology setup. On failure,
 * keep the external WAN port quiesced; only enable all ports on full success.
 */
static inline int
rc_bridge_init_switch_phy_reconcile(int switch_setup_status,
				    rc_bridge_switch_power_fn power_wan,
				    rc_bridge_switch_power_fn power_all,
				    int *wan_quiesce_status)
{
	int status;
	int quiesce_status;

	if (wan_quiesce_status)
		*wan_quiesce_status = 0;

	if (switch_setup_status != 0) {
		status = rc_bridge_init_switch_power_status(power_wan, 0);
		if (wan_quiesce_status)
			*wan_quiesce_status = status;
		return status;
	}
	if (!power_all)
		return EINVAL;

	status = rc_bridge_init_switch_power_status(power_all, 1);
	if (status != 0) {
		/*
		 * A multi-port power-up may have enabled WAN before reporting an
		 * error. Re-quiesce it and report cleanup separately, preserving
		 * the original power-up failure as the primary return status.
		 */
		quiesce_status = rc_bridge_init_switch_power_status(power_wan, 0);
		if (wan_quiesce_status)
			*wan_quiesce_status = quiesce_status;
	}
	return status;
}


/*
 * Keep the LAN bridge down when WAN PHY shutdown could not be confirmed
 * after a switch-topology or all-PHY power transition failure. A topology
 * failure alone does not block LAN when the WAN PHY was positively quiesced.
 */
static inline int
rc_bridge_init_setup_status_after_wan_quiesce(int bridge_setup_status,
                                               int wan_quiesce_status)
{
	if (bridge_setup_status != 0)
		return bridge_setup_status;
	return wan_quiesce_status;
}

/*
 * WAN is ready only after the complete switch configuration (VLAN, base,
 * storm-control and link setup) and PHY reconciliation both succeed.
 * A non-VLAN switch failure deliberately leaves WAN powered down, so it must
 * block WAN startup even when the quiesce operation itself succeeds.
 */
static inline int
rc_bridge_init_wan_readiness_status(int switch_setup_status, int phy_status)
{
	return switch_setup_status != 0 ? switch_setup_status : phy_status;
}

/*
 * Add later required WAN-interface provisioning to the existing readiness
 * gate without allowing success to erase an earlier switch/PHY failure.
 */
static inline int
rc_bridge_init_wan_readiness_accumulate(int readiness_status,
					int required_setup_status)
{
	return readiness_status != 0 ? readiness_status : required_setup_status;
}

/* Convert shared settle-wait failures into the positive status convention
 * used by bridge initialization; a failed wait without errno is EIO. */
static inline int
rc_bridge_init_wait_status(int wait_status, int wait_errno)
{
	if (wait_status == 0)
		return 0;
	return wait_errno > 0 ? wait_errno : EIO;
}

/*
 * Do not expose the Linux bridge after a failed required Ethernet-topology
 * step, even when the wireless settle wait succeeded. Optional radio/guest
 * failures are deliberately kept out of required_setup_status.
 */
/* Normalize interface bring-up failures into the positive RC status convention. */
static inline int
rc_lan_interface_failure_status(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status > 0)
		return operation_status;
	return operation_errno > 0 ? operation_errno : EIO;
}

/* A failed DHCP-client stop leaves the bridge itself unchanged; only a
 * positively completed client stop begins the LAN interface teardown. */
static inline int
rc_lan_interface_status_after_client_stop(int current_status, int stop_status)
{
	if (stop_status == 0)
		return EIO;
	return rc_lan_interface_failure_status(current_status, 0);
}

/* Do not launch services bound to br0 until start_lan() confirms its setup. */
static inline int
rc_lan_interface_bound_services_start_allowed(int readiness_status)
{
	return readiness_status == 0;
}

/* Return a usable errno for any service whose configuration binds to br0. */
static inline int
rc_lan_interface_bound_service_start_error(int readiness_status)
{
	if (rc_lan_interface_bound_services_start_allowed(readiness_status))
		return 0;
	return readiness_status > 0 ? readiness_status : EIO;
}

static inline int
rc_bridge_init_bridge_up_block_status(int required_setup_status, int wait_status)
{
	if (required_setup_status != 0)
		return required_setup_status > 0 ? required_setup_status : EIO;
	if (wait_status != 0)
		return wait_status > 0 ? wait_status : EIO;
	return 0;
}

static inline int
rc_bridge_init_bridge_up_allowed(int required_setup_status, int wait_status)
{
	return rc_bridge_init_bridge_up_block_status(
		required_setup_status, wait_status) == 0;
}

static inline int
rc_bridge_init_bridge_up_block_status_after_guest_rollback(
	int required_setup_status, int wait_status, int guest_rollback_status)
{
	int status = rc_bridge_init_bridge_up_block_status(
		required_setup_status, wait_status);

	if (status != 0)
		return status;
	if (guest_rollback_status == 0)
		return 0;
	return guest_rollback_status > 0 ? guest_rollback_status : EIO;
}


/*
 * The temporary AP main interface must be shut down after every settle wait,
 * including a bounded EINTR failure. Reconfigure its driver state only after
 * the full interval completed and the interface-down operation succeeded.
 */
static inline int
rc_bridge_init_radio_config_restore_allowed(int settle_status,
					   int main_down_status)
{
	return settle_status == 0 && main_down_status == 0;
}


/*
 * Temporary main AP interfaces are raised only to instantiate driver
 * pseudo-interfaces. If shutdown cannot be confirmed, keep br0 down: the
 * radio's post-cleanup state is unknown and must not be exposed to the LAN.
 */
static inline int
rc_bridge_init_radio_quiesce_status(int first_status, int down_status,
				    int down_errno)
{
	if (first_status != 0)
		return first_status;
	if (down_status == 0)
		return 0;
	if (down_status > 0)
		return down_status;
	return down_errno > 0 ? down_errno : EIO;
}

/*
 * A failed runtime VLAN apply may have failed during its initial WAN quiesce,
 * or a multi-port restore may have enabled some WAN PHYs before reporting an
 * error. Retry power-off before returning to preserve fail-closed behavior.
 * The caller keeps the original topology/restore error as the primary status.
 */
static inline int
rc_bridge_vlan_topology_requiesce_wan(int topology_status,
				      rc_bridge_switch_power_fn power_wan)
{
	if (topology_status == 0)
		return 0;
	return rc_bridge_init_switch_power_status(power_wan, 0);
}

/*
 * Runtime VLAN reconfiguration deliberately leaves WAN quiesced while the
 * table and bridge mode change. Restore WAN only after the complete topology
 * update has succeeded; a failed update stays fail-closed.
 */
static inline int
rc_bridge_vlan_topology_restore_wan(int topology_status,
				    rc_bridge_switch_power_fn power_wan)
{
	if (topology_status != 0)
		return topology_status;
	return rc_bridge_init_switch_power_status(power_wan, 1);
}


/*
 * An absent optional iNIC is a known-down state. A permission, socket or
 * other interface-probe failure is UNKNOWN and must block isolation changes.
 * A failed probe without errno is reported as EIO.
 */
static inline int
rc_bridge_init_inic_interface_probe_status(int probe_result, int probe_errno)
{
	if (probe_result >= 0)
		return 0;
	if (probe_errno == ENODEV || probe_errno == ENXIO)
		return 0;
	return probe_errno > 0 ? probe_errno : EIO;
}

/*
 * During runtime VLAN reconfiguration, clear the iNIC switch isolation only
 * when the main interface is up and the checked MLME state confirms radio-on.
 * An unreadable or non-binary radio state must not be collapsed into radio-off.
 */
static inline int
rc_bridge_init_inic_isolation_reset_required(int interface_up,
					     int radio_read_status,
					     int radio_enabled,
					     int *required)
{
	if (!required || (interface_up != 0 && interface_up != 1))
		return EINVAL;
	*required = 0;
	if (!interface_up)
		return 0;
	if (radio_read_status != 0)
		return radio_read_status;
	if (rc_bridge_init_boolean_selector_status(radio_enabled) != 0)
		return EINVAL;
	*required = radio_enabled;
	return 0;
}

/*
 * The caller requests isolation reset only after checked state says it is
 * required. Keep the switch backend's positive errno (including EOPNOTSUPP)
 * visible to the runtime VLAN restart; convert errno-style negatives to EIO.
 */
static inline int
rc_bridge_init_inic_isolation_reset_status(int reset_required,
					  int reset_status)
{
	if (reset_required != 0 && reset_required != 1)
		return EINVAL;
	if (!reset_required || reset_status == 0)
		return 0;
	return reset_status > 0 ? reset_status : EIO;
}
/*
 * VLAN PCP occupies three bits. Reject invalid persisted selectors instead
 * of silently aliasing them to another priority before backend validation.
 */
static inline int
rc_bridge_init_vlan_priority_status(int priority)
{
	return priority >= 0 && priority <= 7 ? 0 : EINVAL;
}

/*
 * The WAN UI stores vlan_filter as the literal radio values "0" or "1".
 * Empty/missing retains the legacy disabled default; reject every other
 * stored value instead of interpreting corruption as "filter disabled".
 */
static inline int
rc_bridge_init_vlan_filter_value_status(int read_status, const char *value,
					 int *enabled)
{
	if (!enabled)
		return EINVAL;
	*enabled = 0;
	if (read_status != 0)
		return read_status;
	if (!value)
		return EIO;
	if (value[0] == '\0' ||
	    (value[0] == '0' && value[1] == '\0'))
		return 0;
	if (value[0] == '1' && value[1] == '\0') {
		*enabled = 1;
		return 0;
	}
	return EINVAL;
}

#endif /* RC_BRIDGE_INIT_POLICY_H */
