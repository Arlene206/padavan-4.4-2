#ifndef PADAVAN_SHUTILS_FD2STR_POLICY_H
#define PADAVAN_SHUTILS_FD2STR_POLICY_H

#include <sys/types.h>

/* A short positive read is progress, not EOF. Only read(2) == 0 is EOF. */
static inline int
shutils_fd2str_read_finished(ssize_t read_count)
{
	return read_count == 0;
}

#endif /* PADAVAN_SHUTILS_FD2STR_POLICY_H */
