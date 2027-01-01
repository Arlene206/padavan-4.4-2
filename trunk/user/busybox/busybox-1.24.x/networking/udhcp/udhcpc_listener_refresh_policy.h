#ifndef UDHCPC_LISTENER_REFRESH_POLICY_H
#define UDHCPC_LISTENER_REFRESH_POLICY_H

/*
 * A udhcpc receive socket is bound to the interface identity which existed
 * when it was opened. Re-read of the same interface name can return a new
 * ifindex after bridge/device recreation; an active listener must then be
 * closed and recreated before the next packet wait.
 */
static inline int
udhcpc_listener_refresh_required(int listen_mode, int listen_none_mode,
                                 int previous_ifindex, int current_ifindex)
{
	return listen_mode != listen_none_mode &&
	       previous_ifindex != current_ifindex;
}

#endif /* UDHCPC_LISTENER_REFRESH_POLICY_H */
