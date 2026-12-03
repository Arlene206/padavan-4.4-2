#ifndef SWITCH_MTK_ESW_LINK_MODE_POLICY_H
#define SWITCH_MTK_ESW_LINK_MODE_POLICY_H

#include "switch_link_mode_policy.h"

/* Backward-compatible MTK wrapper around the shared switch UAPI policy. */
static inline int
switch_mtk_esw_link_mode_args_are_valid(unsigned int link_mode,
					unsigned int flow_mode)
{
	return switch_link_mode_args_are_valid(link_mode, flow_mode);
}

#endif /* SWITCH_MTK_ESW_LINK_MODE_POLICY_H */
