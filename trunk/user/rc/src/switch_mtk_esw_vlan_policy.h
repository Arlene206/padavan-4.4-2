#ifndef SWITCH_MTK_ESW_VLAN_POLICY_H
#define SWITCH_MTK_ESW_VLAN_POLICY_H

/*
 * Validate arguments before packing them into the fixed-width MTK ESW ioctl
 * UAPI. Packing with bit masks first would silently turn invalid values into
 * valid but different VLAN settings.
 */

static inline int
switch_mtk_esw_vlan_port_masks_are_valid(unsigned int member,
					 unsigned int untag,
					 unsigned int valid_port_mask)
{
	return (member & ~valid_port_mask) == 0U &&
	       (untag & ~valid_port_mask) == 0U &&
	       (untag & ~member) == 0U;
}

static inline int
switch_mtk_esw_vlan_entry_args_are_valid(int vid,
					 unsigned int member,
					 unsigned int untag,
					 int fid,
					 unsigned int valid_port_mask)
{
	return vid >= 0 && vid <= 4094 &&
	       fid >= 0 && fid <= 7 &&
	       switch_mtk_esw_vlan_port_masks_are_valid(
		       member, untag, valid_port_mask);
}

static inline int
switch_mtk_esw_vlan_port_vid_args_are_valid(int pvid, int priority,
					    unsigned int member,
					    unsigned int untag, int fid,
					    unsigned int valid_port_mask)
{
	return switch_mtk_esw_vlan_entry_args_are_valid(
		       pvid, member, untag, fid, valid_port_mask) &&
	       priority >= 0 && priority <= 7;
}

static inline int
switch_mtk_esw_vlan_rule_args_are_valid(unsigned int rule_id, int vid,
					int priority, int tagged,
					unsigned int rule_count)
{
	return rule_id < rule_count &&
	       vid >= 0 && vid <= 4094 &&
	       priority >= 0 && priority <= 7 &&
	       (tagged == 0 || tagged == 1);
}

#endif /* SWITCH_MTK_ESW_VLAN_POLICY_H */
