#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#include "nvram_open_policy.h"

static void
test_device_open_flags_preserve_read_write(void)
{
	int flags = nvram_device_open_flags();

	assert((flags & O_ACCMODE) == O_RDWR);
	assert((flags & O_CLOEXEC) != 0);
}

struct fake_open_context {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int flags_seen;
	int error;
};

static int
fake_nvram_open(const char *path, int flags, void *opaque)
{
	struct fake_open_context *context =
		(struct fake_open_context *)opaque;

	context->calls++;
	context->flags_seen = flags;
	if (context->interruptions_remaining > 0) {
		context->interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (context->error != 0) {
		errno = context->error;
		return -1;
	}
	return open(path, flags);
}

static void
test_open_retries_transient_eintr(void)
{
	struct fake_open_context context = { 2, 0, 0, 0 };
	int fd, descriptor_flags;

	fd = nvram_device_open_with_ops("/dev/null", fake_nvram_open,
					&context);
	assert(fd >= 0);
	assert(context.calls == 3);
	assert((context.flags_seen & O_ACCMODE) == O_RDWR);
	assert((context.flags_seen & O_CLOEXEC) != 0);
	descriptor_flags = fcntl(fd, F_GETFD);
	assert(descriptor_flags >= 0);
	assert((descriptor_flags & FD_CLOEXEC) != 0);
	assert(close(fd) == 0);
}

static void
test_open_persistent_eintr_is_bounded(void)
{
	struct fake_open_context context = {
		PROCESS_IO_MAX_INTERRUPTS + 1U, 0, 0, 0
	};

	errno = 0;
	assert(nvram_device_open_with_ops("/dev/null", fake_nvram_open,
					  &context) == -1);
	assert(errno == EINTR);
	assert(context.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
	assert((context.flags_seen & O_ACCMODE) == O_RDWR);
	assert((context.flags_seen & O_CLOEXEC) != 0);
}

static void
test_open_non_eintr_error_is_not_retried(void)
{
	struct fake_open_context context = { 0, 0, 0, EACCES };

	errno = 0;
	assert(nvram_device_open_with_ops("/dev/null", fake_nvram_open,
					  &context) == -1);
	assert(errno == EACCES);
	assert(context.calls == 1);
}

static void
test_open_descriptor_is_close_on_exec(void)
{
	int fd, descriptor_flags;

	fd = nvram_device_open("/dev/null");
	assert(fd >= 0);
	descriptor_flags = fcntl(fd, F_GETFD);
	assert(descriptor_flags >= 0);
	assert((descriptor_flags & FD_CLOEXEC) != 0);
	assert(close(fd) == 0);
}

int
main(void)
{
	test_device_open_flags_preserve_read_write();
	test_open_retries_transient_eintr();
	test_open_persistent_eintr_is_bounded();
	test_open_non_eintr_error_is_not_retried();
	test_open_descriptor_is_close_on_exec();
	puts("NVRAM device descriptor close-on-exec and bounded EINTR retry policy: PASS");
	return 0;
}
