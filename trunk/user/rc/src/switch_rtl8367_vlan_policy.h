#ifndef SWITCH_RTL8367_VLAN_POLICY_H
#define SWITCH_RTL8367_VLAN_POLICY_H

/*
 * The bundled RTL8367C SDK reports eight logical ports, a 4-bit FID, a
 * 3-bit 802.1p priority and 12-bit VLAN IDs (with 4095 reserved).
 * Validate full-width public API arguments before composing the ioctl word.
 */
#define SWITCH_RTL8367_VALID_PORT_MASK 0xFFU
#define SWITCH_RTL8367_MAX_VID 4094
#define SWITCH_RTL8367_MAX_FID 0x0F
#define SWITCH_RTL8367_MAX_PRIORITY 7

static inline int
switch_rtl8367_vlan_port_masks_are_valid(unsigned int member,
                                         unsigned int untag)
{
	return (member & ~SWITCH_RTL8367_VALID_PORT_MASK) == 0U &&
	       (untag & ~SWITCH_RTL8367_VALID_PORT_MASK) == 0U &&
	       (untag & ~member) == 0U;
}

static inline int
switch_rtl8367_vlan_entry_args_are_valid(int vid, unsigned int member,
                                         unsigned int untag, int fid)
{
	return vid >= 0 && vid <= SWITCH_RTL8367_MAX_VID &&
	       fid >= 0 && fid <= SWITCH_RTL8367_MAX_FID &&
	       switch_rtl8367_vlan_port_masks_are_valid(member, untag);
}

static inline int
switch_rtl8367_vlan_port_vid_args_are_valid(int pvid, int priority,
                                            unsigned int member,
                                            unsigned int untag, int fid)
{
	return switch_rtl8367_vlan_entry_args_are_valid(
		       pvid, member, untag, fid) &&
	       priority >= 0 && priority <= SWITCH_RTL8367_MAX_PRIORITY;
}

static inline int
switch_rtl8367_vlan_rule_args_are_valid(int vid, int priority, int tagged)
{
	return vid >= 0 && vid <= SWITCH_RTL8367_MAX_VID &&
	       priority >= 0 && priority <= SWITCH_RTL8367_MAX_PRIORITY &&
	       (tagged == 0 || tagged == 1);
}

#endif /* SWITCH_RTL8367_VLAN_POLICY_H */
