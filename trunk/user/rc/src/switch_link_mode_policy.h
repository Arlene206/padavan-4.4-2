#ifndef SWITCH_LINK_MODE_POLICY_H
#define SWITCH_LINK_MODE_POLICY_H

/*
 * Validate the public link-speed and flow-control selectors before packing
 * them into the shared switch ioctl word. A wide flow selector can wrap
 * during << 8 and alias a valid mode.
 */
static inline int
switch_link_mode_args_are_valid(unsigned int link_mode,
				unsigned int flow_mode)
{
	return (link_mode <= 9U || link_mode == 15U) &&
	       flow_mode <= 2U;
}

#endif /* SWITCH_LINK_MODE_POLICY_H */
