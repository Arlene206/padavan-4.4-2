#ifndef WIRELESS_RADIO_POLICY_H
#define WIRELESS_RADIO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <limits.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/*
 * Normalize externally supplied errors without negating INT_MIN.
 * RC status helpers use negative errno; NVRAM reads use positive errno.
 */
static inline int
wireless_radio_error_status(int status)
{
	if (status == INT_MIN)
		return -EIO;
	return status > 0 ? -status : status;
}

static inline int
wireless_radio_error_errno(int status)
{
	if (status == INT_MIN)
		return EIO;
	return status < 0 ? -status : status;
}

/* Ralink mode_x is a five-value selector shared by both radio bands. */
static inline int
wireless_radio_mode_x_status(int mode)
{
	return (mode >= 0 && mode <= 4) ? 0 : EINVAL;
}

/*
 * Resolve a checked mode_x read without leaving an invalid selector in the
 * caller's output slot. The slot is always reset before propagating errors.
 */
static inline int
wireless_radio_mode_x_resolve(int read_status, int mode, int *resolved_mode)
{
	if (!resolved_mode)
		return EINVAL;
	*resolved_mode = 0;
	if (read_status != 0)
		return read_status;
	if (wireless_radio_mode_x_status(mode) != 0)
		return EINVAL;
	*resolved_mode = mode;
	return 0;
}

/*
 * Resolve AP/router mode before selecting the RT3352 guest bridge. Invalid
 * values and read failures must not leave an earlier mode in the output slot.
 */
static inline int
wireless_ap_startup_ap_mode_resolve(int read_status, int mode_value,
                                    int *is_ap_mode)
{
	if (!is_ap_mode)
		return EINVAL;
	*is_ap_mode = 0;
	if (read_status != 0)
		return read_status;
	if (mode_value != 0 && mode_value != 1)
		return EINVAL;
	*is_ap_mode = mode_value;
	return 0;
}

/*
 * The iNIC is enabled unless its disable flag is exactly 1. A checked-read
 * failure must never be coerced to zero, which would silently power it up.
 * Initialize the output to disabled so every error is fail-closed.
 */
static inline int
wireless_inic_start_enabled(int read_status, int disabled_value,
			    int *inic_enabled)
{
	if (!inic_enabled)
		return EINVAL;
	*inic_enabled = 0;
	if (read_status != 0)
		return read_status;
	*inic_enabled = (disabled_value != 1);
	return 0;
}

/*
 * Parse the checked radio-enable NVRAM value. Missing and empty values keep
 * the historical disabled default; backend and malformed-value failures
 * must not become a false "already off" result.
 */
static inline int
wireless_radio_nvram_flag_status_impl(int api_result, int saved_errno,
				      const char *value, int *enabled,
				      int require_binary)
{
	char *end;
	long parsed;

	if (!enabled || (require_binary != 0 && require_binary != 1))
		return EINVAL;
	*enabled = 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !value)
		return EIO;
	if (!value[0])
		return 0;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (end == value) {
		while (*end && isspace((unsigned char)*end))
			++end;
		return *end ? EINVAL : 0;
	}
	if (errno == ERANGE)
		return EINVAL;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end)
		return EINVAL;
	if (require_binary && parsed != 0 && parsed != 1)
		return EINVAL;

	*enabled = (parsed != 0);
	return 0;
}

/* Preserve compatibility for schedule and guest flags with legacy truthiness. */
static inline int
wireless_radio_nvram_flag_status(int api_result, int saved_errno,
				 const char *value, int *enabled)
{
	return wireless_radio_nvram_flag_status_impl(
		api_result, saved_errno, value, enabled, 0);
}

/* Radio enable and MLME state flags are persisted strictly as 0 or 1. */
static inline int
wireless_radio_nvram_binary_flag_status(int api_result, int saved_errno,
					const char *value, int *enabled)
{
	return wireless_radio_nvram_flag_status_impl(
		api_result, saved_errno, value, enabled, 1);
}

/*
 * Read a numeric NVRAM setting without collapsing backend errors into zero.
 * Missing, empty and whitespace-only values preserve the caller's legacy
 * default. Non-numeric, partially numeric and out-of-range values fail closed.
 */
/*
 * Resolve whether a scheduled radio target can be applied. A disabled radio
 * needs no schedule read; enabled radios require a known schedule result.
 */
/*
 * Preserve the first read error from a multi-key NVRAM snapshot. A close
 * error invalidates an otherwise successful snapshot but never hides an
 * earlier key-read failure.
 */
static inline int
wireless_radio_snapshot_finish_status(int read_status, int end_status)
{
	return read_status != 0 ? read_status : end_status;
}

typedef struct wireless_watchdog_schedule_snapshot {
	int radio_enabled;
	int radio_on;
	int guest_on;
	int radio_status;
	int guest_status;
} wireless_watchdog_schedule_snapshot_t;

/*
 * Resolve radio and guest schedule results captured under one NVRAM
 * transaction. A guest read is meaningful only after the radio's enabled
 * schedule resolved ON. Transaction close errors invalidate every requested
 * component, while an earlier component read error retains precedence.
 */
static inline int
wireless_watchdog_schedule_snapshot_resolve(
	int radio_read_status, int radio_enabled,
	int radio_schedule_status, int radio_schedule_allowed,
	int guest_read_attempted, int guest_read_status,
	int guest_enabled, int guest_schedule_status,
	int guest_schedule_allowed, int transaction_end_status,
	wireless_watchdog_schedule_snapshot_t *snapshot)
{
	int radio_status, guest_status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));

	radio_status = radio_read_status;
	if (radio_status == 0 && radio_enabled)
		radio_status = radio_schedule_status;
	if (radio_status == 0 && transaction_end_status != 0)
		radio_status = transaction_end_status;
	snapshot->radio_status = radio_status;
	if (radio_status == 0) {
		snapshot->radio_enabled = !!radio_enabled;
		snapshot->radio_on = !!(radio_enabled && radio_schedule_allowed);
	}

	if (!guest_read_attempted)
		return 0;
	if (radio_read_status != 0) {
		snapshot->guest_status = radio_read_status;
		return 0;
	}
	if (radio_enabled && radio_schedule_status != 0) {
		snapshot->guest_status = radio_schedule_status;
		return 0;
	}
	if (!radio_enabled || !radio_schedule_allowed)
		return 0;

	guest_status = guest_read_status;
	if (guest_status == 0 && guest_enabled)
		guest_status = guest_schedule_status;
	if (guest_status == 0 && transaction_end_status != 0)
		guest_status = transaction_end_status;
	snapshot->guest_status = guest_status;
	if (guest_status == 0)
		snapshot->guest_on = !!(guest_enabled && guest_schedule_allowed);
	return 0;
}

static inline int
wireless_radio_restart_target_resolve(int enable_status, int enabled,
				      int schedule_status, int schedule_allowed,
				      int *radio_on)
{
	if (!radio_on)
		return EINVAL;
	*radio_on = 0;
	if (enable_status != 0)
		return enable_status;
	if (!enabled)
		return 0;
	if (schedule_status != 0)
		return schedule_status;
	*radio_on = !!schedule_allowed;
	return 0;
}

static inline int
wireless_radio_nvram_int_status(int api_result, int saved_errno,
                                const char *value, int default_value,
                                int *configured_value)
{
	const char *cursor;
	char *end;
	long parsed;

	if (!configured_value)
		return EINVAL;
	*configured_value = default_value;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !value)
		return EIO;

	cursor = value;
	while (*cursor && isspace((unsigned char)*cursor))
		++cursor;
	if (!*cursor)
		return 0;

	errno = 0;
	parsed = strtol(cursor, &end, 10);
	if (end == cursor || errno == ERANGE)
		return EINVAL;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end || parsed < INT_MIN || parsed > INT_MAX)
		return EINVAL;

	*configured_value = (int)parsed;
	return 0;
}

/*
 * A radio operation is considered successful only when the driver command or
 * the enclosing restart transaction returns the conventional zero status.
 */
/*
 * The Ralink config generator has historically clamped invalid TxPower
 * settings to 100. Keep the live iNIC radio-toggle path on the same bounded
 * value so a stale/corrupt NVRAM value cannot send an out-of-range iwpriv
 * command or prevent radio recovery.
 */
static inline int
wireless_txpower_config_value(int configured_value)
{
	return (configured_value < 0 || configured_value > 100) ? 100 : configured_value;
}

/*
 * Resolve the shared TxPower contract: 100 is the default, 0 is a valid
 * minimum-power setting, out-of-range integers retain the legacy 100 clamp,
 * and NVRAM backend or malformed-value errors remain visible to callers.
 */
static inline int
wireless_txpower_nvram_resolve(int api_result, int saved_errno,
			       const char *value, int *configured_value)
{
	int status;

	if (!configured_value)
		return EINVAL;
	*configured_value = 100;
	status = wireless_radio_nvram_int_status(
		api_result, saved_errno, value, 100, configured_value);
	if (status != 0)
		return status;

	*configured_value = wireless_txpower_config_value(*configured_value);
	return 0;
}

/*
 * Resolve a checked interface-flags probe for radio state decisions.
 * ENODEV means the optional radio interface is absent (therefore off);
 * permission, socket and ioctl failures remain visible to control callers.
 */
static inline int
wireless_radio_interface_state(int interface_flags, int interface_error,
			       int absent_error, int up_mask, int *is_up)
{
	if (!is_up)
		return -EINVAL;
	*is_up = 0;
	if (interface_flags < 0) {
		if (interface_error == absent_error)
			return 0;
		return -(interface_error > 0 ? interface_error : EIO);
	}
	*is_up = (interface_flags & up_mask) != 0;
	return 0;
}

/*
 * Once the main AP was observed UP, losing it during the subsequent VIF
 * scan is a startup race, not an optional-interface absence. Abort so the
 * caller can roll back the incomplete wireless start instead of reporting
 * success with a guest VIF running but no authenticator bound to the main AP.
 */
static inline int
wireless_radio_main_ap_recheck_status(int was_ready, int is_ready)
{
	return (was_ready && !is_ready) ? -ENETDOWN : 0;
}

/*
 * 802.1X daemons are explicitly bound to the band's main AP VIF. Do not infer
 * that VIF's readiness from an active guest, AP-client or WDS interface.
 * Absence is a normal "not ready" state; other probe failures stay visible.
 */
static inline int
wireless_radio_main_ap_vif_ready(int interface_flags, int interface_error,
				 int absent_error, int up_mask, int *is_ready)
{
	return wireless_radio_interface_state(interface_flags, interface_error,
				      absent_error, up_mask, is_ready);
}

/*
 * A band is on when any one of its virtual interfaces is administratively
 * up. A known-up sample makes that OR result conclusive even if another VIF
 * could not be inspected. When no VIF is known up, preserve the first probe
 * error instead of publishing a false successful "radio off" snapshot.
 */
typedef struct wireless_radio_interface_snapshot {
	int status;
	int is_up;
} wireless_radio_interface_snapshot_t;

static inline int
wireless_radio_interfaces_any_up_status(
	const wireless_radio_interface_snapshot_t *snapshots, size_t count,
	int *is_up)
{
	size_t i;
	int first_error = 0;

	if (!is_up || (!snapshots && count != 0))
		return -EINVAL;
	*is_up = 0;

	for (i = 0; i < count; ++i) {
		if (snapshots[i].status == 0 && snapshots[i].is_up) {
			*is_up = 1;
			return 0;
		}
		if (snapshots[i].status != 0 && first_error == 0)
			first_error = wireless_radio_error_status(snapshots[i].status);
	}
	return first_error;
}

/*
 * Legacy display APIs cannot return probe errors. Project a checked status
 * onto the display boolean without ever converting an unknown snapshot to ON.
 */
static inline int
wireless_radio_display_power_value(int query_status, int is_on)
{
	return query_status == 0 && !!is_on;
}

/*
 * Decide whether a manual guest-radio target needs a persistent write.
 * A failed checked read must never be mistaken for the requested OFF state.
 * Status values follow the positive-errno convention of checked NVRAM reads.
 */
/*
 * Resolve an explicit manual flag target, or invert the checked current value
 * when requested_value is negative. Never calculate a toggle from a failed
 * NVRAM snapshot.
 */
static inline int
wireless_radio_nvram_flag_target_status(int read_status, int current_value,
					int requested_value, int *target_value,
					int *should_write)
{
	if (!target_value || !should_write)
		return EINVAL;
	*target_value = !!current_value;
	*should_write = 0;
	if (read_status != 0)
		return wireless_radio_error_errno(read_status);
	*target_value = requested_value < 0 ? !*target_value :
		!!requested_value;
	*should_write = (*target_value != !!current_value);
	return 0;
}

/*
 * An enable/disable command must reconcile runtime state even when its
 * persisted flag already equals the requested target. Keep the NVRAM write
 * decision separate from whether the hardware control is applied.
 */
static inline int
wireless_radio_manual_change_plan_status(int read_status, int current_value,
					 int requested_value, int *target_value,
					 int *should_write, int *should_apply)
{
	int status;

	if (!target_value || !should_write || !should_apply)
		return EINVAL;
	*should_apply = 0;
	status = wireless_radio_nvram_flag_target_status(
		read_status, current_value, requested_value, target_value,
		should_write);
	if (status != 0) {
		/*
		 * An explicit disable is safe to attempt even when the old flag
		 * cannot be read. Persist OFF first; callers still require a
		 * successful write or a readback-confirmed OFF before touching
		 * runtime state. ON and toggle requests remain fail-closed.
		 */
		if (requested_value != 0)
			return status;
		*target_value = 0;
		*should_write = 1;
	}
	*should_apply = 1;
	return 0;
}

/*
 * A failed NVRAM setter may have committed its ioctl before close or lock
 * release reported an error. Continue runtime reconciliation only when a
 * fresh checked read confirms the requested flag; otherwise fail closed.
 */
static inline int
wireless_radio_nvram_write_allows_runtime_apply(int write_status,
                                                int readback_status,
                                                int persisted_value,
                                                int requested_value)
{
	if (write_status == 0)
		return 1;
	if (readback_status != 0)
		return 0;
	return !!persisted_value == !!requested_value;
}

static inline int
wireless_radio_nvram_flag_change_status(int read_status, int current_value,
					int requested_value, int *should_write)
{
	if (!should_write)
		return EINVAL;
	*should_write = 0;
	if (read_status != 0)
		return wireless_radio_error_errno(read_status);
	*should_write = (!!current_value != !!requested_value);
	return 0;
}

/*
 * Policy backends may return positive errno values, while RC callers use
 * negative errors alongside the legacy 0/1 success result. Normalize only
 * the sign so the originating failure remains diagnosable end to end.
 */
static inline int
wireless_radio_normalize_error(int operation_status)
{
	return wireless_radio_error_status(operation_status);
}

static inline int
wireless_radio_status_success(int operation_status)
{
	return operation_status == 0;
}

/*
 * doSystem() returns system(3)'s wait status, not an errno. Normalize command
 * failures to EIO, except for a failed system() call whose errno is available.
 */
static inline int
wireless_radio_command_error_status(int operation_status, int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status == -1 && operation_errno > 0)
		return -operation_errno;
	return -EIO;
}
/* Merge the first AP-client shell-command failure without losing system() errno. */
static inline int
wireless_radio_command_status_merge(int previous_status,
				    int operation_status,
				    int operation_errno)
{
	if (previous_status != 0)
		return previous_status == INT_MIN ? -EIO : previous_status;
	return wireless_radio_command_error_status(operation_status, operation_errno);
}

/* Preserve the first readiness-wait errno in the negative RC status contract. */
static inline int
wireless_radio_wait_status_merge(int previous_status, int wait_status,
				 int wait_errno)
{
	if (previous_status != 0 || wait_status == 0)
		return previous_status == INT_MIN ? -EIO : previous_status;
	return -(wait_errno > 0 ? wait_errno : EIO);
}

/*
 * A missing optional WLAN VIF cannot remain a bridge member. Treat its
 * detach as already complete, but never hide ENODEV on an attach request or
 * any other bridge error.
 */
static inline int
wireless_radio_bridge_membership_status(int is_add, int operation_status)
{
	if (!is_add && operation_status == -ENODEV)
		return 0;
	return operation_status == INT_MIN ? -EIO : operation_status;
}

/*
 * A VIF that has already disappeared is down for shutdown purposes. Keep
 * every other ioctl/socket error visible so incomplete teardown stays fatal.
 */
/*
 * Bridge helpers return -1 with errno for ioctl/socket failures. Convert that
 * pair to the RC negative-errno convention before startup rollback merges it.
 */
static inline int
wireless_radio_bridge_membership_operation_status(int is_add,
						  int operation_status,
						  int operation_errno)
{
	int status = wireless_radio_normalize_error(operation_status);

	/*
	 * br_add_del_if() reports syscall failures as -1 plus errno. Normalize
	 * that pair first, then apply the optional-port ENODEV policy so a port
	 * removed between its down probe and detach remains an idempotent stop.
	 */
	if (operation_status == -1)
		status = operation_errno > 0 ? -operation_errno : -EIO;
	return wireless_radio_bridge_membership_status(is_add, status);
}

static inline int
wireless_radio_interface_stop_succeeded(int operation_status)
{
	return operation_status == 0 || operation_status == ENODEV;
}

/*
 * Guest AP rollback must report an interface-down failure without losing
 * either the original state-probe error or the down request's errno. An
 * absent optional VIF is already down; the postcondition probe still runs.
 */
static inline int
wireless_radio_interface_rollback_down_status(int state_status,
                                              int operation_status,
                                              int operation_errno)
{
	if (wireless_radio_interface_stop_succeeded(operation_status))
		return 0;
	if (state_status != 0)
		return wireless_radio_normalize_error(state_status);
	if (operation_status == -1)
		return operation_errno > 0 ? -operation_errno : -EIO;
	return wireless_radio_normalize_error(operation_status);
}

typedef struct wireless_radio_state_ops {
	int (*get_power)(void *context, int *is_on);
	int (*set_power)(void *context, int is_on);
	int (*publish_state)(void *context, int is_on);
} wireless_radio_state_ops_t;

/*
 * Couple a runtime radio power change to publishing its MLME state. Snapshot
 * the prior state before touching hardware. On a power or publication error,
 * restore that exact state (not simply the inverse of the requested state)
 * and preserve the original error; rollback_status reports compensation
 * failure separately. A failed state publication can occur after the NVRAM
 * ioctl has already changed the value (for example, if descriptor close or
 * transaction-lock release then fails). After hardware rollback succeeds,
 * republish the prior state to compensate for that uncertain partial commit.
 */
static inline int
wireless_radio_state_transition(int is_on, const wireless_radio_state_ops_t *ops,
				void *context, int *rollback_status)
{
	int target_on = !!is_on;
	int previous_on = 0;
	int status;

	if (rollback_status)
		*rollback_status = 0;
	if (!ops || !ops->get_power || !ops->set_power || !ops->publish_state)
		return EINVAL;

	status = ops->get_power(context, &previous_on);
	if (status != 0)
		return status;
	previous_on = !!previous_on;

	status = ops->set_power(context, target_on);
	if (status != 0) {
		int cleanup_status = ops->set_power(context, previous_on);

		if (rollback_status)
			*rollback_status = cleanup_status;
		return status;
	}

	status = ops->publish_state(context, target_on);
	if (status != 0) {
		int cleanup_status = ops->set_power(context, previous_on);

		/*
		 * The state callback may have committed before reporting a later
		 * close/lock error. Only advertise the previous state once hardware
		 * has also been restored successfully.
		 */
		if (cleanup_status == 0)
			cleanup_status = ops->publish_state(context, previous_on);
		if (rollback_status)
			*rollback_status = cleanup_status;
	}
	return status;
}

/*
 * Preserve the first failed wireless operation when interface setup has more
 * than one required step (for example, ifconfig followed by HW NAT
 * registration). A later success must never hide an earlier failure.
 */

/*
 * The sysfs module probe is tri-state: absent, present, or unknown. Never
 * collapse a negative inspection result into "module absent", because that
 * would skip required hardware-NAT interface registration.
 */
static inline int
wireless_radio_module_presence_resolve(int probe_status, int *module_loaded)
{
	if (!module_loaded)
		return -EINVAL;
	*module_loaded = 0;
	if (probe_status < 0)
		return wireless_radio_error_status(probe_status);
	if (probe_status > 1)
		return -EIO;
	*module_loaded = probe_status;
	return 0;
}

/*
 * An interface may be successfully raised before a required hardware-NAT
 * registration fails. Roll it back immediately so callers cannot leave an
 * unbridged, half-initialized VIF up while reporting startup failure.
 * Preserve the registration error; report compensation separately.
 */
typedef int (*wireless_radio_interface_down_fn)(void *context,
						 const char *ifname);

static inline int
wireless_radio_registration_failure_rollback(
	const char *ifname, int registration_status,
	wireless_radio_interface_down_fn bring_down, void *context,
	int *rollback_status)
{
	if (rollback_status)
		*rollback_status = 0;
	if (registration_status == 0)
		return 0;
	if (!ifname || !ifname[0] || !bring_down) {
		if (rollback_status)
			*rollback_status = EINVAL;
		return registration_status;
	}
	if (rollback_status)
		*rollback_status = bring_down(context, ifname);
	else
		(void)bring_down(context, ifname);
	return registration_status;
}

/* Keep a normal AP VIF down when its bridge-port attach fails. */
static inline int
wireless_radio_bridge_attach_failure_rollback(
	const char *ifname, int attach_status,
	wireless_radio_interface_down_fn bring_down, void *context,
	int *rollback_status)
{
	if (rollback_status)
		*rollback_status = 0;
	if (attach_status == 0)
		return 0;
	if (!ifname || !ifname[0] || !bring_down) {
		if (rollback_status)
			*rollback_status = EINVAL;
		return attach_status;
	}
	if (rollback_status)
		*rollback_status = bring_down(context, ifname);
	else
		(void)bring_down(context, ifname);
	return attach_status;
}

static inline int
wireless_radio_rollback_error_status(int rollback_status)
{
	return wireless_radio_error_status(rollback_status);
}

static inline int
wireless_radio_status_merge(int first_status, int next_status)
{
	if (first_status != 0)
		return first_status == INT_MIN ? -EIO : first_status;
	return next_status == INT_MIN ? -EIO : next_status;
}

/*
 * Keep iNIC interface, switch-isolation and RGMII rollback failures separate
 * from the original startup error. Normalize positive errno-style hardware
 * results and retain the first incomplete-cleanup status for br0 gating.
 */
static inline int
wireless_inic_start_cleanup_failure_status(int interface_status,
					    int isolation_status,
					    int rgmii_disable_status)
{
	int status = wireless_radio_rollback_error_status(interface_status);

	status = wireless_radio_status_merge(
		status, wireless_radio_rollback_error_status(isolation_status));
	return wireless_radio_status_merge(
		status, wireless_radio_rollback_error_status(rgmii_disable_status));
}

/*
 * Preserve a failed interface-down result while still attempting every
 * remaining interface during radio shutdown.
 */
static inline int
wireless_radio_shutdown_status(int all_stopped, int stop_succeeded)
{
	return all_stopped && stop_succeeded;
}

/*
 * Convert a backend result to the negative-errno convention. A raw -1
 * carries its concrete cause in errno; missing errno must fail as EIO.
 */
static inline int
wireless_radio_shutdown_operation_status(int operation_status,
					 int operation_errno)
{
	if (operation_status == 0)
		return 0;
	if (operation_status == -1)
		return operation_errno > 0 ? -operation_errno : -EIO;
	return wireless_radio_normalize_error(operation_status);
}

/* Keep the first shutdown failure; later successful/failed stops cannot mask it. */
static inline int
wireless_radio_shutdown_error_status(int first_error, int operation_status,
				     int operation_errno)
{
	return wireless_radio_status_merge(
		wireless_radio_normalize_error(first_error),
		wireless_radio_shutdown_operation_status(
			operation_status, operation_errno));
}

/* Convert the aggregate stop result to the RC restart convention. */
static inline int
wireless_radio_shutdown_result(int all_stopped)
{
	return all_stopped ? 0 : -EIO;
}

/* Return the first concrete cause when available, retaining -EIO as fallback. */
static inline int
wireless_radio_shutdown_result_with_status(int all_stopped, int first_error)
{
	if (first_error != 0)
		return wireless_radio_normalize_error(first_error);
	return wireless_radio_shutdown_result(all_stopped);
}

typedef int (*wireless_radio_disable_interface_step)(void *context,
                                                       const char *ifname);

static inline int
wireless_radio_disable_interfaces(
    const char *const *ifnames, size_t count,
    wireless_radio_disable_interface_step disable_interface,
    void *context, int all_stopped)
{
    size_t i;

    if ((!ifnames && count != 0) || !disable_interface)
        return 0;

    for (i = 0; i < count; ++i) {
        int stop_succeeded = ifnames[i] && ifnames[i][0] ?
            disable_interface(context, ifnames[i]) : 0;

        all_stopped = wireless_radio_shutdown_status(
            all_stopped, stop_succeeded);
    }

    return all_stopped;
}

/*
 * Preserve an incomplete interface-up result while WDS startup continues
 * attempting the remaining configured interfaces.
 */
/*
 * A partially started AP-client must be confirmed DOWN before its bridge port
 * is detached. If interface shutdown fails, keep the port attached rather than
 * exposing an active, unbridged VIF. Preserve the startup error and report
 * incomplete cleanup separately.
 */
/*
 * AP-client rollback is idempotent when the interface or its optional bridge
 * port was never created. Genuine stop/detach errors remain visible.
 */
static inline int
wireless_apcli_cleanup_interface_status(int operation_status)
{
	return wireless_radio_interface_stop_succeeded(operation_status) ?
		0 : operation_status;
}

/*
 * Normalize the interface-down operation before applying the optional-VIF
 * policy. ifconfig may report a syscall failure as -1 plus errno; both that
 * form and a direct ENODEV result mean the optional interface is already gone.
 */
static inline int
wireless_apcli_cleanup_interface_operation_status(int operation_status,
						  int operation_errno)
{
	int status;

	if (wireless_radio_interface_stop_succeeded(operation_status))
		return 0;
	status = wireless_radio_shutdown_operation_status(
		operation_status, operation_errno);
	return status == -ENODEV ? 0 : status;
}

static inline int
wireless_apcli_cleanup_bridge_status(int bridge_managed, int operation_status)
{
	if (!bridge_managed)
		return 0;
	return wireless_radio_bridge_membership_status(0, operation_status);
}

/*
 * Report rollback completeness independently of the AP-client startup error.
 * Optional APCLI startup may fail without blocking wired LAN, but br0 must
 * remain down when the failed APCLI could not be brought DOWN.
 */
static inline int
wireless_apcli_start_cleanup_failure_status(int interface_status,
					    int bridge_status)
{
	return wireless_radio_status_merge(interface_status, bridge_status);
}

/*
 * Preserve the initiating AP-client startup failure across rollback and
 * diagnostic logging. When startup itself succeeded but cleanup failed,
 * report the cleanup errno; use captured errno only for raw -1 results.
 */
static inline int
wireless_apcli_start_failure_errno(int primary_status, int cleanup_status,
				   int fallback_errno)
{
	if (primary_status > 0)
		return primary_status;
	if (primary_status < 0 && primary_status != -1)
		return wireless_radio_error_errno(primary_status);
	if (primary_status == -1)
		return fallback_errno > 0 ? fallback_errno : EIO;

	if (cleanup_status > 0)
		return cleanup_status;
	if (cleanup_status < 0 && cleanup_status != -1)
		return wireless_radio_error_errno(cleanup_status);
	if (cleanup_status == -1)
		return fallback_errno > 0 ? fallback_errno : EIO;

	return fallback_errno > 0 ? fallback_errno : EIO;
}

typedef int (*wireless_apcli_cleanup_step)(void *context);

typedef struct wireless_apcli_cleanup_ops {
	wireless_apcli_cleanup_step bring_interface_down;
	wireless_apcli_cleanup_step detach_bridge;
} wireless_apcli_cleanup_ops_t;

static inline int
wireless_apcli_start_cleanup_run(int primary_status,
				 const wireless_apcli_cleanup_ops_t *ops,
				 void *context, int *interface_status,
				 int *bridge_status)
{
	int status;

	if (!ops || !ops->bring_interface_down || !ops->detach_bridge ||
	    !interface_status || !bridge_status)
		return EINVAL;

	*interface_status = ops->bring_interface_down(context);
	*bridge_status = 0;
	if (wireless_radio_interface_stop_succeeded(*interface_status)) {
		*interface_status = 0;
		*bridge_status = ops->detach_bridge(context);
	}
	status = wireless_radio_status_merge(primary_status, *interface_status);
	return wireless_radio_status_merge(status, *bridge_status);
}

static inline int
wireless_radio_startup_status(int all_started, int start_succeeded)
{
	return all_started && start_succeeded;
}

/* Convert the aggregate startup result to the RC restart convention. */
static inline int
wireless_radio_startup_result(int all_started)
{
	return all_started ? 0 : -EIO;
}

/* Prefer a concrete bridge/interface startup failure over aggregate -EIO. */
static inline int
wireless_radio_startup_result_with_status(int all_started, int first_error)
{
	if (first_error != 0)
		return wireless_radio_normalize_error(first_error);
	return wireless_radio_startup_result(all_started);
}

/* Cleanup may overwrite errno after the WDS return status is selected. */
static inline int
wireless_radio_startup_failure_errno(int snapshot_status, int result_status)
{
	if (snapshot_status == INT_MIN)
		return EIO;
	if (snapshot_status > 0)
		return snapshot_status;
	if (result_status > 0)
		return result_status;
	if (result_status < 0 && result_status != -1)
		return wireless_radio_error_errno(result_status);
	return EIO;
}

/*
 * Resolve the primary iNIC startup error before rollback can change errno.
 * Cleanup completeness is reported independently to the bridge-start gate.
 */
static inline int
wireless_inic_start_failure_result(int operation_status, int operation_errno)
{
	if (operation_status == INT_MIN)
		return -EIO;
	if (operation_status < 0 && operation_status != -1)
		return operation_status;
	if (operation_status > 0)
		return -operation_status;
	if (operation_errno > 0)
		return -operation_errno;
	return -EIO;
}

/*
 * Merge the IAPP helper's wait status into a wireless restart result.
 * system() reports both fork errors (-1) and encoded child failures (>0);
 * normalize either to a negative RC error while preserving an earlier
 * guest-isolation failure.
 */
static inline int
wireless_radio_restart_status(int previous_status, int operation_status)
{
	if (previous_status != 0)
		return previous_status == INT_MIN ? -EIO : previous_status;
	return operation_status == 0 ? 0 : -EIO;
}

/*
 * control_radio_* retains its legacy boolean "state changed" result. A no-op
 * is successful only when the radio was already at the requested state.
 */
static inline int
wireless_radio_notification_result(int was_on, int requested_on,
				   int change_reported)
{
	if (!!was_on == !!requested_on)
		return 0;
	return change_reported == 1 ? 0 : -EIO;
}

/*
 * control_radio_* takes its own checked runtime-state snapshot and retains
 * the legacy result: zero means the hardware was already at the target, one
 * means it changed, and a negative value reports a failed operation.
 * Comparing that result with a caller's earlier snapshot is unsafe because
 * the radio can change between the two reads.
 */
static inline int
wireless_radio_control_result(int control_status)
{
	if (control_status < 0)
		return wireless_radio_error_status(control_status);
	return control_status <= 1 ? 0 : -EIO;
}

/*
 * radio_x is a one-way enable gate. A disabled radio cannot transition from
 * OFF to ON, but an already-powered radio remains switch-off capable. The
 * control path owns a fresh checked snapshot and returns 0/1 for successful
 * no-op/change; negative errors and invalid positive results stay failures.
 */
static inline int
wireless_radio_manual_toggle_result(int radio_enabled, int operation_status,
				    int was_on, int requested_on)
{
	if (operation_status < 0)
		return wireless_radio_error_status(operation_status);
	if (!radio_enabled && requested_on && !was_on)
		return -EIO;
	return wireless_radio_control_result(operation_status);
}

/*
 * radio_x is required to authorize powering a radio on, but it is not needed
 * for a one-way OFF transition. Resolve the requested direction from the
 * checked runtime power snapshot first so an NVRAM read failure cannot prevent
 * the operator from shutting down a radio that is already active.
 */
static inline int
wireless_radio_manual_toggle_enable_gate(int read_status, int enabled,
                                         int requested_on, int *radio_enabled)
{
	if (!radio_enabled)
		return -EINVAL;
	*radio_enabled = 0;
	if (read_status != 0) {
		if (requested_on)
			return wireless_radio_error_status(read_status);
		errno = 0;
		return 0;
	}
	*radio_enabled = !!enabled;
	return 0;
}

/*
 * A notification may report success only after its state snapshot succeeded
 * and its requested control operation did not fail. The legacy helper takes
 * a boolean change result, so it cannot distinguish "no change" from an
 * unchecked NVRAM read that was collapsed to OFF.
 */
static inline int
wireless_radio_notification_status_result(int state_status,
					  int operation_status,
					  int was_on, int requested_on)
{
	if (state_status != 0)
		return wireless_radio_error_status(state_status);
	if (operation_status < 0)
		return wireless_radio_error_status(operation_status);
	return wireless_radio_notification_result(
		was_on, requested_on, operation_status);
}

/*
 * RT3352 MII radio state crosses a switch-isolation boundary. Do not publish
 * state until the driver and switch both complete the requested transition.
 */
typedef struct wireless_inic_radio_ops {
	int (*set_power)(void *context, int is_on);
	int (*set_isolation)(void *context, int isolated);
	int (*prepare_on)(void *context);
	int (*publish)(void *context, int is_on);
} wireless_inic_radio_ops_t;

/*
 * Disable an RT3352 iNIC without exposing its switch port. Always attempt
 * MLME power-off after isolation, but preserve isolation failure as primary.
 */
static inline int
wireless_inic_radio_disable_hardware_report_cleanup(
	const wireless_inic_radio_ops_t *ops, void *context,
	int *cleanup_status_out)
{
	int isolation_status;
	int power_status;

	if (cleanup_status_out)
		*cleanup_status_out = 0;
	if (!ops || !ops->set_power || !ops->set_isolation)
		return -EINVAL;
	isolation_status = ops->set_isolation(context, 1);
	power_status = ops->set_power(context, 0);
	/*
	 * Isolation is the first shutdown operation. Keep its error primary, but
	 * never discard a failed power-off attempt made to compensate for it.
	 */
	if (isolation_status != 0) {
		if (cleanup_status_out)
			*cleanup_status_out = power_status;
		return isolation_status;
	}
	return power_status;
}

static inline int
wireless_inic_radio_disable_hardware(const wireless_inic_radio_ops_t *ops,
                                     void *context)
{
	return wireless_inic_radio_disable_hardware_report_cleanup(
		ops, context, NULL);
}

/*
 * Report compensation failures separately from the initiating operation.
 * A switch/driver ioctl can fail after partially changing hardware; callers
 * must be able to distinguish the original failure from an unconfirmed
 * isolate/power-off rollback instead of silently losing the latter.
 */
static inline int
wireless_inic_radio_transition_report_cleanup(
	int is_on, const wireless_inic_radio_ops_t *ops, void *context,
	int *cleanup_status_out)
{
	int isolation_status;
	int power_status;
	int prepare_status;
	int publish_status;
	int cleanup_status;
	int retry_publish_status;

	if (cleanup_status_out)
		*cleanup_status_out = 0;
	if (!ops || !ops->set_power || !ops->set_isolation || !ops->publish)
		return -EINVAL;

	if (is_on) {
		/*
		 * Do not assume the switch retained its previous state across boot or
		 * an out-of-band change. Establish isolation before enabling the radio.
		 */
		isolation_status = ops->set_isolation(context, 1);
		if (isolation_status != 0) {
			/* Power-off is still required when isolation cannot be confirmed. */
			power_status = ops->set_power(context, 0);
			if (cleanup_status_out)
				*cleanup_status_out = power_status;
			return isolation_status;
		}
		power_status = ops->set_power(context, 1);
		if (power_status != 0) {
			/* The failed command may have changed radio hardware partially. */
			cleanup_status = ops->set_power(context, 0);
			if (cleanup_status_out)
				*cleanup_status_out = cleanup_status;
			return power_status;
		}
		if (ops->prepare_on) {
			prepare_status = ops->prepare_on(context);
			if (prepare_status != 0) {
				/* Do not expose the radio when its configured power was rejected. */
				isolation_status = ops->set_isolation(context, 1);
				power_status = ops->set_power(context, 0);
				cleanup_status = wireless_radio_status_merge(
					isolation_status, power_status);
				if (cleanup_status_out)
					*cleanup_status_out = cleanup_status;
				return prepare_status;
			}
		}
		isolation_status = ops->set_isolation(context, 0);
		if (isolation_status != 0) {
			/* Best-effort fail-closed rollback; preserve its first failed step. */
			cleanup_status = ops->set_isolation(context, 1);
			power_status = ops->set_power(context, 0);
			cleanup_status = wireless_radio_status_merge(
				cleanup_status, power_status);
			if (cleanup_status_out)
				*cleanup_status_out = cleanup_status;
			return isolation_status;
		}
	} else {
		power_status = wireless_inic_radio_disable_hardware_report_cleanup(
			ops, context, &cleanup_status);
		if (cleanup_status_out)
			*cleanup_status_out = cleanup_status;
		if (power_status != 0)
			return power_status;
	}

	publish_status = ops->publish(context, !!is_on);
	if (publish_status != 0) {
		if (is_on) {
			/*
			 * The failed publish may already have changed NVRAM before a
			 * later close/lock error. Keep the radio isolated and powered
			 * off; republish OFF only after power rollback succeeds.
			 */
			isolation_status = ops->set_isolation(context, 1);
			power_status = ops->set_power(context, 0);
			cleanup_status = wireless_radio_status_merge(
				isolation_status, power_status);
			if (power_status == 0) {
				retry_publish_status = ops->publish(context, 0);
				cleanup_status = wireless_radio_status_merge(
					cleanup_status, retry_publish_status);
			}
		} else {
			/*
			 * Hardware is already isolated and off; retain a failed retry
			 * separately so the caller can report incomplete state repair.
			 */
			cleanup_status = ops->publish(context, 0);
		}
		if (cleanup_status_out)
			*cleanup_status_out = cleanup_status;
		return publish_status;
	}
	return 0;
}

/* Preserve the existing policy helper interface for current callers/tests. */
static inline int
wireless_inic_radio_transition(int is_on, const wireless_inic_radio_ops_t *ops,
			       void *context)
{
	return wireless_inic_radio_transition_report_cleanup(
		is_on, ops, context, NULL);
}

/*
 * Preserve the legacy four-interface default unless WDS is explicitly
 * enabled. Once enabled, an unreadable or invalid count must not be
 * interpreted as a valid partial WDS configuration.
 */
static inline int
wireless_radio_wds_config_resolve(int apply_status, int apply_value,
                                  int count_status, int count_value,
                                  int *wds_count)
{
	if (!wds_count)
		return EINVAL;
	*wds_count = 0;
	if (apply_status != 0)
		return apply_status;
	if (apply_value != 0 && apply_value != 1)
		return EINVAL;
	if (apply_value == 0) {
		*wds_count = 4;
		return 0;
	}
	if (count_status != 0)
		return count_status;
	if (count_value < 0 || count_value > 4)
		return EINVAL;
	*wds_count = count_value;
	return 0;
}

/*
 * WDS indices are numbered from the base interface: count 1 selects WDS0,
 * count 2 selects WDS1 and WDS0, and count 0 selects no WDS VIF.
 */
/*
 * Resolve WDS mode, apply selector and interface count captured from one
 * NVRAM transaction. Radio-off and non-WDS modes retain the legacy four-VIF
 * default but do not consume WDS-only selectors.
 */
static inline int
wireless_radio_wds_start_snapshot_resolve(
	int mode_status, int mode_value, int radio_on,
	int apply_status, int apply_value,
	int count_status, int count_value,
	int *mode_x, int *wds_count)
{
	int status;

	if (!mode_x || !wds_count)
		return EINVAL;
	*mode_x = 0;
	*wds_count = 0;
	if (radio_on != 0 && radio_on != 1)
		return EINVAL;
	if (mode_status != 0)
		return mode_status;

	status = wireless_radio_mode_x_resolve(0, mode_value, mode_x);
	if (status != 0)
		goto failed;

	/* The WDS selectors are relevant only for an enabled WDS radio. */
	*wds_count = 4;
	if (!radio_on || (*mode_x != 1 && *mode_x != 2))
		return 0;

	*wds_count = 0;
	status = wireless_radio_wds_config_resolve(
		apply_status, apply_value, count_status, count_value, wds_count);
	if (status != 0)
		goto failed;
	return 0;

failed:
	*mode_x = 0;
	*wds_count = 0;
	return status;
}

static inline int
wireless_radio_wds_interface_selected(int wds_count, int interface_index)
{
	if (wds_count < 0 || wds_count > 4 ||
	    interface_index < 0 || interface_index > 3)
		return 0;

	return interface_index < wds_count;
}

/*
 * AP-client startup requires a verified SSID and WISP flag. An unreadable
 * value must not be interpreted as an absent SSID or a non-WISP LAN port.
 */
static inline int
wireless_apcli_start_config_status(int ssid_status, int ssid_present,
				   int wisp_status, int wisp_enabled,
				   int *ssid_configured, int *is_wisp)
{
	if (!ssid_configured || !is_wisp)
		return EINVAL;
	*ssid_configured = 0;
	*is_wisp = 0;
	if (ssid_status != 0)
		return ssid_status;
	if (ssid_present != 0 && ssid_present != 1)
		return EINVAL;
	if (!ssid_present)
		return 0;
	if (wisp_status != 0)
		return wisp_status;
	*ssid_configured = 1;
	*is_wisp = !!wisp_enabled;
	return 0;
}

/*
 * Resolve the staged AP-client reads. Later fields are relevant only after
 * the preceding mode/radio/WISP gates are positively enabled, matching the
 * historical short-circuit behavior while preserving every read failure.
 */
/*
 * Resolve the mode, SSID and WISP values captured in one NVRAM transaction.
 * Non-APCLI modes and a disabled radio do not depend on AP-client-only keys.
 */
static inline int
wireless_apcli_start_snapshot_resolve(int mode_status, int mode_value,
				      int radio_on, int ssid_status,
				      int ssid_present, int wisp_status,
				      int wisp_enabled, int sta_auto_status,
				      int sta_auto_value, int ap_mode_status,
				      const char *route_mode, int check_ap_mode,
				      int *mode_x, int *ssid_configured,
				      int *is_wisp, int *is_ap_mode,
				      int *sta_auto)
{
	int status;

	if (!mode_x || !ssid_configured || !is_wisp || !is_ap_mode ||
	    !sta_auto || (check_ap_mode != 0 && check_ap_mode != 1))
		return EINVAL;
	*mode_x = 0;
	*ssid_configured = 0;
	*is_wisp = 0;
	*is_ap_mode = 0;
	*sta_auto = 0;
	if (radio_on != 0 && radio_on != 1) {
		status = EINVAL;
		goto failed;
	}
	if (mode_status != 0) {
		status = mode_status;
		goto failed;
	}
	status = wireless_radio_mode_x_status(mode_value);
	if (status != 0)
		goto failed;
	if (!radio_on || (mode_value != 3 && mode_value != 4)) {
		*mode_x = mode_value;
		return 0;
	}

	status = wireless_apcli_start_config_status(
		ssid_status, ssid_present, wisp_status, wisp_enabled,
		ssid_configured, is_wisp);
	if (status != 0)
		goto failed;
	if (!*ssid_configured) {
		*mode_x = mode_value;
		return 0;
	}
	if (check_ap_mode && sta_auto_status != 0) {
		status = sta_auto_status;
		goto failed;
	}
	if (*is_wisp && check_ap_mode) {
		if (ap_mode_status != 0) {
			status = ap_mode_status;
			goto failed;
		}
		if (!route_mode) {
			status = EIO;
			goto failed;
		}
		*is_ap_mode = strcmp(route_mode, "IP_Bridged") == 0;
	}
	*mode_x = mode_value;
	*sta_auto = check_ap_mode ? sta_auto_value : 0;
	return 0;

failed:
	/* Never expose a partial selector tuple to startup/bridge callers. */
	*mode_x = 0;
	*ssid_configured = 0;
	*is_wisp = 0;
	*is_ap_mode = 0;
	*sta_auto = 0;
	return status;
}

/*
 * Resolve the reconnect selectors captured by one NVRAM transaction.
 * Non-AP-client modes and RT3352 MII never consume the AutoConnect field.
 */
static inline int
wireless_apcli_reconnect_snapshot_resolve(int mode_status, int mode_value,
					  int sta_auto_status,
					  int sta_auto_value,
					  int check_sta_auto,
					  int *mode_x, int *sta_auto)
{
	if (!mode_x || !sta_auto ||
	    (check_sta_auto != 0 && check_sta_auto != 1))
		return EINVAL;
	*mode_x = 0;
	*sta_auto = 0;
	if (mode_status != 0)
		return mode_status;
	if (wireless_radio_mode_x_status(mode_value) != 0)
		return EINVAL;
	if (mode_value != 3 && mode_value != 4) {
		*mode_x = mode_value;
		return 0;
	}
	if (check_sta_auto && sta_auto_status != 0)
		return sta_auto_status;

	*mode_x = mode_value;
	*sta_auto = check_sta_auto ? !!sta_auto_value : 0;
	return 0;
}

/*
 * Resolve configured WISP identity independently of current radio power.
 * Callers that reconcile a radio transition need the selected AP-client
 * even after its new radio_x target has been persisted.
 */
static inline int
wireless_apcli_wisp_config_resolve(int mode_status, int mode_x,
				   int wisp_status, int wisp_enabled,
				   int ssid_status, int ssid_present,
				   int *is_wisp)
{
	if (!is_wisp)
		return EINVAL;
	*is_wisp = 0;
	if (mode_status != 0)
		return mode_status;
	if (wireless_radio_mode_x_status(mode_x) != 0)
		return EINVAL;
	if (mode_x != 3 && mode_x != 4)
		return 0;
	if (wisp_status != 0)
		return wisp_status;
	if (!wisp_enabled)
		return 0;
	if (ssid_status != 0)
		return ssid_status;
	if (ssid_present != 0 && ssid_present != 1)
		return EINVAL;
	*is_wisp = ssid_present;
	return 0;
}

/*
 * Resolve whether the configured WISP AP-client is currently active.
 * Unlike wireless_apcli_wisp_config_resolve(), this legacy-facing policy
 * includes the radio_x target and skips selector/SSID reads when disabled.
 */
static inline int
wireless_apcli_wisp_active_resolve(int mode_status, int mode_x,
                                   int radio_status, int radio_enabled,
                                   int wisp_status, int wisp_enabled,
                                   int ssid_status, int ssid_present,
                                   int *is_wisp)
{
	if (!is_wisp)
		return EINVAL;
	*is_wisp = 0;
	if (mode_status != 0)
		return mode_status;
	if (wireless_radio_mode_x_status(mode_x) != 0)
		return EINVAL;
	if (mode_x != 3 && mode_x != 4)
		return 0;
	if (radio_status != 0)
		return radio_status;
	if (!radio_enabled)
		return 0;
	if (wisp_status != 0)
		return wisp_status;
	if (!wisp_enabled)
		return 0;
	if (ssid_status != 0)
		return ssid_status;
	if (ssid_present != 0 && ssid_present != 1)
		return EINVAL;
	*is_wisp = ssid_present;
	return 0;
}


/*
 * A WISP AP-client is a WAN uplink in router mode. Do not add it to the LAN
 * bridge unless a successful AP/router-mode read explicitly permits it.
 * Non-WISP AP-clients retain their normal LAN bridge membership and do not
 * need an AP/router-mode read.
 */
static inline int
wireless_apcli_bridge_attach_status(int is_wisp, int ap_mode_status,
				    int is_ap_mode, int *attach_to_lan)
{
	if (!attach_to_lan)
		return EINVAL;
	*attach_to_lan = 0;
	if (!is_wisp) {
		*attach_to_lan = 1;
		return 0;
	}
	if (ap_mode_status != 0)
		return ap_mode_status;
	*attach_to_lan = !!is_ap_mode;
	return 0;
}


/*
 * A failed radio startup is normally rolled back by stopping every interface.
 * If that cleanup is incomplete, one or more newly attached guest VIFs may
 * remain up after their bridge-port isolation state was reset by reattachment.
 * Only that combination requires the global guest fail-closed rollback.
 */
static inline int
wireless_restart_start_failure_requires_guest_fail_closed(
    int startup_status, int interface_cleanup_status)
{
    return startup_status != 0 && interface_cleanup_status < 0;
}

#endif /* WIRELESS_RADIO_POLICY_H */
