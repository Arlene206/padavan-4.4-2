/* vi: set sw=4 ts=4: */
/*
 * pidof single-result policy.
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
#ifndef BB_PIDOF_SINGLE_POLICY_H
#define BB_PIDOF_SINGLE_POLICY_H

static inline int
pidof_single_should_stop_after_match(int single, int found)
{
	return single != 0 && found != 0;
}

#endif
