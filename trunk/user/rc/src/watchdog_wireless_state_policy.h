#ifndef WATCHDOG_WIRELESS_STATE_POLICY_H
#define WATCHDOG_WIRELESS_STATE_POLICY_H
#include <errno.h>
/* Apply an observation only after its source read completed. */
static inline int
watchdog_wireless_state_snapshot(int read_status, int observed_state,
                                 int *resolved_state)
{
	if (!resolved_state)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	if (observed_state != 0 && observed_state != 1)
		return EINVAL;
	*resolved_state = observed_state;
	return 0;
}
/* Prepare a notification only for a verified binary state transition. */
static inline int
watchdog_wireless_state_change(int read_status, int current_state,
                               int observed_state, int *requested_state,
                               int *changed)
{
	if (!requested_state || !changed)
		return EINVAL;
	*requested_state = current_state;
	*changed = 0;
	if (read_status != 0)
		return read_status;
	if (observed_state != 0 && observed_state != 1)
		return EINVAL;
	*requested_state = observed_state;
	*changed = (current_state != observed_state);
	return 0;
}
#endif /* WATCHDOG_WIRELESS_STATE_POLICY_H */
