#ifndef SWITCH_RTL8367_CONTROL_POLICY_H
#define SWITCH_RTL8367_CONTROL_POLICY_H

/* These wrappers expose only CLI-documented binary on/off selectors. */
static inline int
switch_rtl8367_boolean_selector_is_valid(unsigned int selector)
{
	return selector <= 1U;
}

/* CLI LED action groups expose modes 0 through 11. */
static inline int
switch_rtl8367_led_action_mode_is_valid(unsigned int mode)
{
	return mode <= 11U;
}

/* The RTL8367 kernel accepts storm limits in the inclusive range 0..1024 Mbps. */
static inline int
switch_rtl8367_storm_rate_is_valid(unsigned int rate_mbps)
{
	return rate_mbps <= 1024U;
}

/* CLI WAN bridge mode accepts [0..8] and isolation mode accepts [0..3]. */
static inline int
switch_rtl8367_bridge_mode_args_are_valid(unsigned int bridge_mode,
                                          int isolated_mode)
{
	return bridge_mode <= 8U && isolated_mode >= 0 && isolated_mode <= 3;
}

#endif /* SWITCH_RTL8367_CONTROL_POLICY_H */
