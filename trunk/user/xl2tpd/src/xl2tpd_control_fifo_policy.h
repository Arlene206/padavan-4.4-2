#ifndef XL2TPD_CONTROL_FIFO_POLICY_H
#define XL2TPD_CONTROL_FIFO_POLICY_H

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

/* This FIFO carries privileged commands and must remain private to xl2tpd. */
static inline int
xl2tpd_control_fifo_stat_status(const struct stat *status, uid_t owner)
{
	if (!status || !S_ISFIFO(status->st_mode)) {
		errno = EINVAL;
		return EINVAL;
	}
	if (status->st_uid != owner ||
	    (status->st_mode & 07777) != 0600 ||
	    status->st_nlink != 1) {
		errno = EPERM;
		return EPERM;
	}
	errno = 0;
	return 0;
}

#endif
