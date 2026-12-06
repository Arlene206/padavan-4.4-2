#ifndef PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H
#define PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/types.h>
#include <unistd.h>

struct shutils_eval_redirect_ops {
	int (*open_file)(const char *path, int flags, mode_t mode, void *context);
	int (*duplicate_fd)(int old_fd, int new_fd, void *context);
	int (*close_fd)(int fd, void *context);
};

static inline int
shutils_eval_redirect_with_ops(const char *path,
			       const struct shutils_eval_redirect_ops *ops,
			       void *context)
{
	const char *target;
	int flags, fd, saved_errno;

	if (!path || !*path || !ops || !ops->open_file ||
	    !ops->duplicate_fd || !ops->close_fd) {
		errno = EINVAL;
		return EINVAL;
	}

	target = path;
	flags = O_WRONLY | O_CREAT;
	if (target[0] == '>' && target[1] == '>') {
		flags |= O_APPEND;
		target += 2;
	} else if (target[0] == '>') {
		flags |= O_TRUNC;
		++target;
	}
	if (!*target) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	fd = ops->open_file(target, flags, 0644, context);
	if (fd < 0) {
		errno = errno > 0 ? errno : EIO;
		return errno;
	}

	errno = 0;
	if (ops->duplicate_fd(fd, STDOUT_FILENO, context) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		(void)ops->close_fd(fd, context);
		errno = saved_errno;
		return saved_errno;
	}

	errno = 0;
	if (ops->duplicate_fd(fd, STDERR_FILENO, context) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		(void)ops->close_fd(fd, context);
		errno = saved_errno;
		return saved_errno;
	}

	/* open() can reuse a closed standard descriptor; do not close it. */
	if (fd != STDOUT_FILENO && fd != STDERR_FILENO) {
		errno = 0;
		if (ops->close_fd(fd, context) < 0) {
			errno = errno > 0 ? errno : EIO;
			return errno;
		}
	}
	return 0;
}

typedef int (*shutils_eval_close_fd_fn)(int fd, void *context);

/* _SC_OPEN_MAX is the exclusive upper bound for this process's descriptor set. */
static inline long
shutils_eval_fd_limit(long configured_limit)
{
	if (configured_limit < 0)
		return 65536L;
	if (configured_limit < 256L)
		return 256L;
	if (configured_limit > (long)INT_MAX)
		return (long)INT_MAX;
	return configured_limit;
}

/* Close all inherited non-standard descriptors, including descriptors >=256. */
static inline void
shutils_eval_close_unneeded_fds(long configured_limit,
				shutils_eval_close_fd_fn close_fd,
				void *context)
{
	long fd, limit = shutils_eval_fd_limit(configured_limit);

	if (!close_fd)
		return;
	for (fd = 3; fd < limit; ++fd)
		(void)close_fd((int)fd, context);
}

/* Preserve execvp's errno while avoiding stdio flushing in the forked child. */
static inline int
shutils_eval_exec_exit_status(int exec_errno)
{
	return exec_errno > 0 && exec_errno <= 255 ? exec_errno : EIO;
}

#endif /* PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H */
