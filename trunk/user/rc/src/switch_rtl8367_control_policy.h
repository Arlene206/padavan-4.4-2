#ifndef SWITCH_RTL8367_CONTROL_POLICY_H
#define SWITCH_RTL8367_CONTROL_POLICY_H

/* These wrappers expose only CLI-documented binary on/off selectors. */
static inline int
switch_rtl8367_boolean_selector_is_valid(unsigned int selector)
{
	return selector <= 1U;
}

#endif /* SWITCH_RTL8367_CONTROL_POLICY_H */
