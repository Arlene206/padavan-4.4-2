#ifndef PADAVAN_USB_HOTPLUG_EVENT_POLICY_H
#define PADAVAN_USB_HOTPLUG_EVENT_POLICY_H

#include <errno.h>

/*
 * Evaluate an unplug/plug marker pair only when both reads succeeded. On
 * error, leave both outputs clear so callers cannot acknowledge one side
 * while the ordering of the other side is unknown.
 */
static inline int
usb_hotplug_event_pair_status(int unplug_read_status, int unplug_value,
			      int plug_read_status, int plug_value,
			      int *unplug_pending, int *plug_pending)
{
	if (!unplug_pending || !plug_pending)
		return EINVAL;
	*unplug_pending = 0;
	*plug_pending = 0;
	if (unplug_read_status != 0)
		return unplug_read_status > 0 ? unplug_read_status : EIO;
	if (plug_read_status != 0)
		return plug_read_status > 0 ? plug_read_status : EIO;
	*unplug_pending = unplug_value == 1;
	*plug_pending = plug_value == 1;
	return 0;
}

/* A queued event is acknowledged only after its action has succeeded. */
static inline int
usb_hotplug_event_ack_allowed(int event_pending, int action_status)
{
	return event_pending && action_status == 0;
}

/*
 * A successful replug start is a full stop/re-enumerate/start transaction.
 * It subsumes a coalesced earlier unplug only when that unplug action failed;
 * a marker-clear failure after an already-successful unplug is not superseded.
 */
static inline int
usb_hotplug_event_restart_supersedes_unplug(int unplug_pending, int plug_pending,
					    int unplug_action_failed,
					    int restart_completed)
{
	return unplug_pending && plug_pending && unplug_action_failed &&
		restart_completed;
}

/*
 * Latch a successful side effect until its NVRAM marker clear is confirmed.
 * This prevents replaying WAN reconnects and spooler starts on ack failures.
 */
static inline int
usb_hotplug_event_action_should_run(int event_pending, int action_ack_pending)
{
	return event_pending && !action_ack_pending;
}

/* A newly accepted event must not inherit an older marker-clear-only latch. */
static inline int
usb_hotplug_event_reset_action_ack(int *action_ack_pending)
{
	if (!action_ack_pending)
		return EINVAL;
	*action_ack_pending = 0;
	return 0;
}

static inline int
usb_hotplug_event_ack_status(int event_pending, int action_status,
			     int marker_status, int *action_ack_pending)
{
	if (!action_ack_pending)
		return EINVAL;
	if (!event_pending) {
		*action_ack_pending = 0;
		return 0;
	}
	if (action_status != 0) {
		*action_ack_pending = 0;
		return action_status > 0 ? action_status : EIO;
	}
	if (marker_status == 0) {
		*action_ack_pending = 0;
		return 0;
	}
	*action_ack_pending = 1;
	return marker_status > 0 ? marker_status : EIO;
}

#endif /* PADAVAN_USB_HOTPLUG_EVENT_POLICY_H */
