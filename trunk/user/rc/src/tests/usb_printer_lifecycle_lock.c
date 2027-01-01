#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "usb_printer_lifecycle_lock.h"

static int
test_lock_serializes_forked_printer_lifecycle_operations(void)
{
	char directory[] = "/tmp/usb-printer-lock-test-XXXXXX";
	char path[256], alias[256];
	pid_t child;
	int fd, status;

	assert(mkdtemp(directory) != NULL);
	assert(snprintf(path, sizeof(path), "%s/lock", directory) > 0);
	assert(snprintf(alias, sizeof(alias), "%s/alias", directory) > 0);

	fd = usb_printer_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int child_fd = usb_printer_lifecycle_lock_acquire_path(path, 0);
		_exit(child_fd < 0 && errno == EBUSY ? 0 : 1);
	}
	assert(waitpid(child, &status, 0) == child);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(usb_printer_lifecycle_lock_release(fd) == 0);

	fd = usb_printer_lifecycle_lock_acquire_path(path, 0);
	assert(fd >= 0);
	assert(usb_printer_lifecycle_lock_release(fd) == 0);
	assert(usb_printer_lifecycle_lock_release(-1) == -1 && errno == EBADF);

	assert(link(path, alias) == 0);
	errno = 0;
	assert(usb_printer_lifecycle_lock_acquire_path(path, 0) == -1);
	assert(errno == EPERM);
	assert(unlink(alias) == 0);

	assert(symlink(path, alias) == 0);
	errno = 0;
	assert(usb_printer_lifecycle_lock_acquire_path(alias, 0) == -1);
	assert(errno == ELOOP);
	assert(unlink(alias) == 0);

	assert(chmod(path, 0644) == 0);
	errno = 0;
	assert(usb_printer_lifecycle_lock_acquire_path(path, 0) == -1);
	assert(errno == EPERM);

	assert(unlink(path) == 0);
	assert(rmdir(directory) == 0);
	return 0;
}

static int
test_lock_interrupt_retries_are_bounded(void)
{
	unsigned int interruptions = 0;
	unsigned int i;

	for (i = 0; i < RC_LIFECYCLE_LOCK_MAX_INTERRUPTS; ++i)
		assert(rc_lifecycle_lock_retry_interrupted(&interruptions) == 0);
	assert(interruptions == RC_LIFECYCLE_LOCK_MAX_INTERRUPTS);
	errno = 0;
	assert(rc_lifecycle_lock_retry_interrupted(&interruptions) == -1);
	assert(errno == EINTR);

	errno = 0;
	assert(rc_lifecycle_lock_retry_interrupted(NULL) == -1);
	assert(errno == EINVAL);
	return 0;
}

static int
test_invalid_paths_are_rejected(void)
{
	errno = 0;
	assert(usb_printer_lifecycle_lock_acquire_path(NULL, 0) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(usb_printer_lifecycle_lock_acquire_path("", 0) == -1);
	assert(errno == EINVAL);
	return 0;
}

int
main(void)
{
	assert(test_lock_serializes_forked_printer_lifecycle_operations() == 0);
	assert(test_lock_interrupt_retries_are_bounded() == 0);
	assert(test_invalid_paths_are_rejected() == 0);
	puts("USB printer lifecycle lock contention, path validation and bounded EINTR retries: PASS");
	return 0;
}
