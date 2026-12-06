#ifndef PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H
#define PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H

#include <errno.h>
#include <fcntl.h>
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

#endif /* PADAVAN_SHUTILS_EVAL_REDIRECT_POLICY_H */
