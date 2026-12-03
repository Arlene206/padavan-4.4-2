#ifndef SWITCH_MTK_ESW_LINK_MODE_POLICY_H
#define SWITCH_MTK_ESW_LINK_MODE_POLICY_H

/*
 * Validate public MTK switch selectors before packing them into the kernel
 * UAPI word. A wide flow selector can wrap during << 8 and alias a valid mode.
 */
static inline int
switch_mtk_esw_link_mode_args_are_valid(unsigned int link_mode,
					unsigned int flow_mode)
{
	return (link_mode <= 9U || link_mode == 15U) &&
	       flow_mode <= 2U;
}

#endif /* SWITCH_MTK_ESW_LINK_MODE_POLICY_H */
