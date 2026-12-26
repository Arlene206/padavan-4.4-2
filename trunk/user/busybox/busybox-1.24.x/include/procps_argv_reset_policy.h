#ifndef PROCPS_ARGV_RESET_POLICY_H
#define PROCPS_ARGV_RESET_POLICY_H

#include <stdint.h>
#include <stdlib.h>

/* Release the previous process command line before scanning another PID. */
static inline void
procps_scan_reset_argv(char **argv0, uint16_t *argv_len)
{
	if (argv0 != NULL) {
		free(*argv0);
		*argv0 = NULL;
	}
	if (argv_len != NULL)
		*argv_len = 0;
}

#endif
