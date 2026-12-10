#ifndef PADAVAN_SHUTILS_FD2STR_POLICY_H
#define PADAVAN_SHUTILS_FD2STR_POLICY_H

#include <errno.h>
#include <sys/types.h>

/* A short positive read is progress, not EOF. Only read(2) == 0 is EOF. */
static inline int
shutils_fd2str_read_finished(ssize_t read_count)
{
	return read_count == 0;
}

/* realloc failure errno must survive the cleanup close(2) call. */
static inline int
shutils_fd2str_allocation_errno(int allocation_errno)
{
	return allocation_errno > 0 ? allocation_errno : ENOMEM;
}

#endif /* PADAVAN_SHUTILS_FD2STR_POLICY_H */
