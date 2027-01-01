#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "shutils_eval_redirect_policy.h"

struct fake_io {
	int open_result, open_error;
	int stdout_result, stdout_error, stderr_result, stderr_error;
	int close_result, close_error;
	int open_calls, duplicate_calls, close_calls;
	int flags;
	mode_t mode;
	char path[128];
};

static int
fake_open(const char *path, int flags, mode_t mode, void *context)
{
	struct fake_io *f = (struct fake_io *)context;
	++f->open_calls; f->flags = flags; f->mode = mode;
	strncpy(f->path, path, sizeof(f->path) - 1U);
	f->path[sizeof(f->path) - 1U] = '\0';
	errno = f->open_error;
	return f->open_result;
}

static int
fake_dup2(int old_fd, int new_fd, void *context)
{
	struct fake_io *f = (struct fake_io *)context;
	int result, error;
	(void)old_fd; ++f->duplicate_calls;
	if (new_fd == STDOUT_FILENO) { result = f->stdout_result; error = f->stdout_error; }
	else { result = f->stderr_result; error = f->stderr_error; }
	errno = error;
	return result;
}

static int
fake_close(int fd, void *context)
{
	struct fake_io *f = (struct fake_io *)context;
	(void)fd; ++f->close_calls; errno = f->close_error;
	return f->close_result;
}

static const struct shutils_eval_redirect_ops fake_ops = {
	fake_open, fake_dup2, fake_close
};

static void
reset_fake(struct fake_io *f)
{
	memset(f, 0, sizeof(*f));
	f->open_result = 9;
	f->stdout_result = STDOUT_FILENO;
	f->stderr_result = STDERR_FILENO;
}

static void
test_modes(void)
{
	struct fake_io f;
	reset_fake(&f);
	assert(shutils_eval_redirect_with_ops(">>append.log", &fake_ops, &f) == 0);
	assert(strcmp(f.path, "append.log") == 0);
	assert((f.flags & (O_APPEND | O_TRUNC)) == O_APPEND);
	assert(f.mode == 0644 && f.duplicate_calls == 2 && f.close_calls == 1);
	reset_fake(&f);
	assert(shutils_eval_redirect_with_ops(">replace.log", &fake_ops, &f) == 0);
	assert(strcmp(f.path, "replace.log") == 0);
	assert((f.flags & (O_APPEND | O_TRUNC)) == O_TRUNC);
	reset_fake(&f);
	assert(shutils_eval_redirect_with_ops("/dev/null", &fake_ops, &f) == 0);
	assert(strcmp(f.path, "/dev/null") == 0);
	assert((f.flags & (O_APPEND | O_TRUNC)) == 0);
}

static void
test_open_failure(void)
{
	struct fake_io f;
	reset_fake(&f); f.open_result = -1; f.open_error = EACCES;
	assert(shutils_eval_redirect_with_ops(">private.log", &fake_ops, &f) == EACCES);
	assert(errno == EACCES && f.duplicate_calls == 0 && f.close_calls == 0);
}

static void
test_stdout_dup_failure(void)
{
	struct fake_io f;
	reset_fake(&f); f.stdout_result = -1; f.stdout_error = EBADF;
	f.close_result = -1; f.close_error = EIO;
	assert(shutils_eval_redirect_with_ops(">out.log", &fake_ops, &f) == EBADF);
	assert(errno == EBADF && f.duplicate_calls == 1 && f.close_calls == 1);
}

static void
test_stderr_dup_failure(void)
{
	struct fake_io f;
	reset_fake(&f); f.stderr_result = -1; f.stderr_error = EBADF;
	assert(shutils_eval_redirect_with_ops(">>out.log", &fake_ops, &f) == EBADF);
	assert(errno == EBADF && f.duplicate_calls == 2 && f.close_calls == 1);
}

static void
test_close_failure(void)
{
	struct fake_io f;
	reset_fake(&f); f.close_result = -1; f.close_error = EIO;
	assert(shutils_eval_redirect_with_ops("out.log", &fake_ops, &f) == EIO);
	assert(errno == EIO);
}

static void
test_standard_fd_reuse(void)
{
	struct fake_io f;
	reset_fake(&f); f.open_result = STDOUT_FILENO;
	assert(shutils_eval_redirect_with_ops(">out.log", &fake_ops, &f) == 0);
	assert(f.duplicate_calls == 2 && f.close_calls == 0);
}

static void
test_invalid_targets(void)
{
	struct fake_io f;
	reset_fake(&f);
	assert(shutils_eval_redirect_with_ops(NULL, &fake_ops, &f) == EINVAL);
	assert(shutils_eval_redirect_with_ops(">", &fake_ops, &f) == EINVAL);
	assert(shutils_eval_redirect_with_ops(">>", &fake_ops, &f) == EINVAL);
	assert(f.open_calls == 0);
}

struct fake_close_range {
	int calls;
	int first;
	int last;
};

static int
record_closed_fd(int fd, void *context)
{
	struct fake_close_range *range = (struct fake_close_range *)context;

	if (range->calls == 0)
		range->first = fd;
	range->last = fd;
	++range->calls;
	return 0;
}

static void
test_fd_limit_fallback_and_bounds(void)
{
	assert(shutils_eval_fd_limit(-1) == 65536L);
	assert(shutils_eval_fd_limit(64) == 256L);
	assert(shutils_eval_fd_limit(1024) == 1024L);
	assert(shutils_eval_fd_limit((long)INT_MAX + 1L) == (long)INT_MAX);
}

static void
test_high_descriptor_close_range(void)
{
	struct fake_close_range range;

	memset(&range, 0, sizeof(range));
	shutils_eval_close_unneeded_fds(300L, record_closed_fd, &range);
	assert(range.calls == 297);
	assert(range.first == 3);
	assert(range.last == 299);
}

static void
test_exec_failure_status_preserves_errno(void)
{
	assert(shutils_eval_exec_exit_status(ENOENT) == ENOENT);
	assert(shutils_eval_exec_exit_status(EACCES) == EACCES);
	assert(shutils_eval_exec_exit_status(0) == EIO);
	assert(shutils_eval_exec_exit_status(256) == EIO);
	assert(shutils_eval_exec_exit_status(INT_MAX) == EIO);
}

int
main(void)
{
	test_modes();
	test_open_failure();
	test_stdout_dup_failure();
	test_stderr_dup_failure();
	test_close_failure();
	test_standard_fd_reuse();
	test_invalid_targets();
	test_fd_limit_fallback_and_bounds();
	test_high_descriptor_close_range();
	test_exec_failure_status_preserves_errno();
	puts("_eval redirection, inherited-fd and exec-failure policy: PASS");
	return 0;
}
