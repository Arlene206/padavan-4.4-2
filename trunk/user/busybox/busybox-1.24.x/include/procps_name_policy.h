#ifndef BB_PROCPS_NAME_POLICY_H
#define BB_PROCPS_NAME_POLICY_H

#include <errno.h>

/*
 * Classify a current-name snapshot. read_status is 1 for a complete set of
 * procfs reads, 0 for a vanished process and -1 for an incomplete/error read.
 * The identity and stability arguments are boolean predicates established by
 * the caller from repeated stat/cmdline snapshots.
 */
static inline int
procps_name_match_decide(int read_status, int same_generation,
                         int stable_comm, int stable_cmdline,
                         int matches_name, int error)
{
	if (read_status == 0) {
		errno = 0;
		return 0;
	}
	if (read_status < 0) {
		errno = error ? error : EIO;
		return -1;
	}
	if (read_status != 1 ||
	    (same_generation != 0 && same_generation != 1) ||
	    (stable_comm != 0 && stable_comm != 1) ||
	    (stable_cmdline != 0 && stable_cmdline != 1) ||
	    (matches_name != 0 && matches_name != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (!same_generation || !stable_comm || !stable_cmdline || !matches_name) {
		errno = 0;
		return 0;
	}
	errno = 0;
	return 1;
}

#endif /* BB_PROCPS_NAME_POLICY_H */
