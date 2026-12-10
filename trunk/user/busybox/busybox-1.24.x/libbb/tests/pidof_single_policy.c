/* vi: set sw=4 ts=4: */
/*
 * pidof single-result policy regression.
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */
#include <assert.h>
#include <stdio.h>

#include "pidof_single_policy.h"

int main(void)
{
	/* Without -s, matches across all requested names remain visible. */
	assert(pidof_single_should_stop_after_match(0, 0) == 0);
	assert(pidof_single_should_stop_after_match(0, 1) == 0);

	/* With -s, names with no emitted PID must not consume the one-result slot. */
	assert(pidof_single_should_stop_after_match(1, 0) == 0);

	/* Once any PID has been printed, stop the outer NAME loop. */
	assert(pidof_single_should_stop_after_match(1, 1) == 1);

	puts("BusyBox pidof -s stops after the first emitted PID across all names: PASS");
	return 0;
}
