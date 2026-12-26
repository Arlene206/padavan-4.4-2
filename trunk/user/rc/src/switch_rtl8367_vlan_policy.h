#ifndef SWITCH_RTL8367_VLAN_POLICY_H
#define SWITCH_RTL8367_VLAN_POLICY_H

/*
 * The RTL8367 userland backend accepts logical port selectors 0..13 (the
 * same bound used by its IGMP static-port API), and packs VLAN member/untag
 * sets into 16-bit fields. Keep all 14 API port bits while rejecting the
 * two unused high bits. FID is 4-bit, priority 3-bit, and VID 12-bit.
 */
#define SWITCH_RTL8367_VALID_PORT_MASK 0x3FFFU
#define SWITCH_RTL8367_MAX_VID 4094
#define SWITCH_RTL8367_MAX_FID 0x0F
#define SWITCH_RTL8367_MAX_PRIORITY 7

/* WAN_INET, WAN_IPTV, and four per-LAN rules are defined by the UAPI. */
#define SWITCH_RTL8367_VLAN_RULE_COUNT 6U

static inline int
switch_rtl8367_vlan_rule_id_is_valid(unsigned int rule_id)
{
	return rule_id < SWITCH_RTL8367_VLAN_RULE_COUNT;
}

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

/* RTL8367 CLI mode 0..2 matches ACCEPT_FRAME_TYPE_* enumeration. */
static inline int
switch_rtl8367_vlan_accept_args_are_valid(int accept_mode,
                                          unsigned int port_mask)
{
	return accept_mode >= 0 && accept_mode <= 2 &&
	       (port_mask & ~SWITCH_RTL8367_VALID_PORT_MASK) == 0U;
}

#endif /* SWITCH_RTL8367_VLAN_POLICY_H */
