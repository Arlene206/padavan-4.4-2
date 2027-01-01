#ifndef PADAVAN_MODEM_QMI_OWNER_FILE_H
#define PADAVAN_MODEM_QMI_OWNER_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "modem_node_file.h"

#ifndef O_NOFOLLOW
#error "QMI session lock requires O_NOFOLLOW support"
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

#define MODEM_QMI_OWNER_FILE_NAME "qmi-owner"
#define MODEM_QMI_SESSION_LOCK_PATH "/tmp/modem/qmi-session.lock"

/*
 * Serialize QMI global CID/PDH state against WDM hotplug and another control
 * node. Keep the lock inode in place; unlinking a flock file would let waiters
 * and new callers lock different inodes.
 */
#define MODEM_QMI_FLOCK_MAX_EINTR_RETRIES 8U

typedef int (*modem_qmi_flock_call_fn)(int, int, void *);

static int
modem_qmi_flock_system_call(int fd, int operation, void *context)
{
	(void)context;
	return flock(fd, operation);
}

/*
 * A signal storm must not pin the global modem lock forever. Permit at most
 * eight consecutive EINTR retries; preserve all non-EINTR failures.
 */
static int
modem_qmi_flock_with_retry(int fd, int operation,
			   modem_qmi_flock_call_fn flock_call, void *context)
{
	unsigned int retries = 0;

	if (!flock_call) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		if (flock_call(fd, operation, context) == 0)
			return 0;
		if (errno != EINTR || retries >= MODEM_QMI_FLOCK_MAX_EINTR_RETRIES)
			return -1;
		++retries;
	}
}

static int
modem_qmi_session_lock_acquire(const char *lock_path)
{
	struct stat lock_stat;
	int fd;

	if (!lock_path || lock_path[0] != '/') {
		errno = EINVAL;
		return -1;
	}
	fd = open(lock_path, O_CREAT | O_RDWR | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &lock_stat) != 0)
		goto fail;
	if (!S_ISREG(lock_stat.st_mode) || lock_stat.st_uid != geteuid() ||
	    lock_stat.st_nlink != 1) {
		errno = EPERM;
		goto fail;
	}
	if (fchmod(fd, 0600) != 0)
		goto fail;
	if (modem_qmi_flock_with_retry(fd, LOCK_EX,
				       modem_qmi_flock_system_call, NULL) != 0)
		goto fail;
	return fd;

fail:
	{
		int saved_errno = errno > 0 ? errno : EIO;
		close(fd);
		errno = saved_errno;
	}
	return -1;
}

static int
modem_qmi_session_lock_release(int fd)
{
	int status = 0, close_status;

	if (fd < 0)
		return EINVAL;
	if (modem_qmi_flock_with_retry(fd, LOCK_UN,
				       modem_qmi_flock_system_call, NULL) != 0)
		status = errno > 0 ? errno : EIO;
	/* close() also drops the flock if explicit unlock retries are exhausted. */
	close_status = close(fd);
	if (close_status != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	return status;
}

/* QMI owner files use the same strict, root-managed USB identity format. */
static int
modem_qmi_owner_file_read(const char *directory, int *devnum,
			  char *port_id, size_t port_id_size)
{
	return modem_node_file_read_identity(directory, MODEM_QMI_OWNER_FILE_NAME,
					     devnum, port_id, port_id_size);
}

static int
modem_qmi_owner_file_write(const char *directory, const char *port_id,
			   int devnum)
{
	char contents[128];
	int length;

	if (!modem_node_usb_identity_is_valid(port_id, devnum)) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(contents, sizeof(contents),
			  "pref=1\ndevnum=%d\nportid=%s\n", devnum, port_id);
	if (length < 0 || length >= (int)sizeof(contents)) {
		errno = EOVERFLOW;
		return -1;
	}
	return modem_node_file_write(directory, MODEM_QMI_OWNER_FILE_NAME,
				     contents);
}

static int
modem_qmi_owner_file_remove(const char *directory)
{
	if (modem_node_file_remove(directory, MODEM_QMI_OWNER_FILE_NAME) == 0)
		return 0;
	return errno == ENOENT ? 0 : -1;
}

#endif /* PADAVAN_MODEM_QMI_OWNER_FILE_H */
