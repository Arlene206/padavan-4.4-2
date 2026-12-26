#ifndef NETWORKMAP_PID_FILE_POLICY_H
#define NETWORKMAP_PID_FILE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define NETWORKMAP_PID_FILE_MAX_INTERRUPTS 8U
#define NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS 8U

#ifndef NETWORKMAP_PID_FILE_WRITE
#define NETWORKMAP_PID_FILE_WRITE write
#endif

#ifndef NETWORKMAP_PID_FILE_FLOCK
#define NETWORKMAP_PID_FILE_FLOCK flock
#endif

typedef int (*networkmap_pid_file_flock_fn)(int fd, int operation);

/*
 * flock(LOCK_EX) can be interrupted while another networkmap instance is
 * publishing or removing the PID file. Bound consecutive EINTR retries so a
 * signal storm cannot turn a transient interruption into startup failure.
 */
static inline int
networkmap_pid_file_flock_with_retry(int fd, int operation,
                                     networkmap_pid_file_flock_fn flock_fn)
{
	unsigned int interruptions = 0;
	int result;

	if (fd < 0 || !flock_fn) {
		errno = EINVAL;
		return -1;
	}

	for (;;) {
		errno = 0;
		result = flock_fn(fd, operation);
		if (result == 0)
			return 0;
		if (errno != EINTR ||
		    interruptions >= NETWORKMAP_PID_FILE_LOCK_MAX_INTERRUPTS) {
			if (errno <= 0)
				errno = EIO;
			return -1;
		}
		++interruptions;
	}
}

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

struct networkmap_pid_file_identity {
	dev_t device;
	ino_t inode;
	int valid;
};

/* Bound consecutive write interruptions; positive progress resets the budget. */
static inline int
networkmap_pid_file_retry_interrupted(unsigned int *interruptions)
{
	if (!interruptions) {
		errno = EINVAL;
		return 0;
	}
	if (*interruptions >= NETWORKMAP_PID_FILE_MAX_INTERRUPTS)
		return 0;
	++*interruptions;
	return 1;
}

/*
 * A daemon without its owned PID file cannot be managed safely by service
 * stop/restart callers. Preserve the publication error, using EIO if a
 * failing lower layer returned without setting errno.
 */
static inline int
networkmap_pid_file_publish_error(int saved_errno)
{
	return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Publication and cleanup share a stable lock so an exiting daemon cannot
 * unlink a replacement daemon's PID file after checking inode identity.
 * O_NOFOLLOW prevents a substituted lock-file symlink from being followed.
 */
static inline int
networkmap_pid_file_lock(const char *path)
{
	char lock_path[PATH_MAX];
	struct stat st;
	int fd, length, saved_errno;

	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(lock_path, sizeof(lock_path), "%s.lock", path);
	if (length < 0 || (size_t)length >= sizeof(lock_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	fd = open(lock_path, O_CREAT | O_RDWR | O_NOFOLLOW, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_nlink != 1) {
		(void)close(fd);
		errno = EINVAL;
		return -1;
	}
	if (fchmod(fd, 0600) != 0 ||
	    networkmap_pid_file_flock_with_retry(
		    fd, LOCK_EX, NETWORKMAP_PID_FILE_FLOCK) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	return fd;
}

static inline void
networkmap_pid_file_unlock(int lock_fd)
{
	int saved_errno = errno;

	(void)flock(lock_fd, LOCK_UN);
	(void)close(lock_fd);
	errno = saved_errno;
}

static inline int
networkmap_pid_file_publish(const char *path, pid_t pid,
			    struct networkmap_pid_file_identity *identity)
{
	char temp_path[PATH_MAX];
	char content[32];
	struct stat st;
	int fd = -1, lock_fd = -1, length, saved_errno;
	int temp_created = 0;
	size_t written = 0;
	unsigned int interruptions = 0;

	if (!path || !path[0] || pid <= 0 || !identity) {
		errno = EINVAL;
		return -1;
	}

	length = snprintf(temp_path, sizeof(temp_path), "%s.XXXXXX", path);
	if (length < 0 || (size_t)length >= sizeof(temp_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = mkstemp(temp_path);
	if (fd < 0)
		return -1;
	temp_created = 1;

	if (fchmod(fd, 0644) != 0)
		goto fail;
	length = snprintf(content, sizeof(content), "%ld\n", (long)pid);
	if (length < 0 || (size_t)length >= sizeof(content)) {
		errno = EOVERFLOW;
		goto fail;
	}
	while (written < (size_t)length) {
		ssize_t count = NETWORKMAP_PID_FILE_WRITE(
			fd, content + written, (size_t)length - written);

		if (count < 0 && errno == EINTR) {
			if (networkmap_pid_file_retry_interrupted(&interruptions))
				continue;
			goto fail;
		}
		if (count <= 0) {
			if (count == 0)
				errno = EIO;
			goto fail;
		}
		written += (size_t)count;
		interruptions = 0;
	}
	if (fstat(fd, &st) != 0)
		goto fail;
	if (!S_ISREG(st.st_mode) || st.st_nlink != 1) {
		errno = EINVAL;
		goto fail;
	}
	if (close(fd) != 0) {
		fd = -1;
		goto fail;
	}
	fd = -1;

	lock_fd = networkmap_pid_file_lock(path);
	if (lock_fd < 0)
		goto fail;
	if (rename(temp_path, path) != 0) {
		saved_errno = errno ? errno : EIO;
		networkmap_pid_file_unlock(lock_fd);
		lock_fd = -1;
		errno = saved_errno;
		goto fail;
	}

	identity->device = st.st_dev;
	identity->inode = st.st_ino;
	identity->valid = 1;
	networkmap_pid_file_unlock(lock_fd);
	return 0;

fail:
	saved_errno = errno ? errno : EIO;
	if (lock_fd >= 0)
		networkmap_pid_file_unlock(lock_fd);
	if (fd >= 0)
		(void)close(fd);
	if (temp_created)
		(void)unlink(temp_path);
	errno = saved_errno;
	return -1;
}

static inline int
networkmap_pid_file_remove(const char *path,
			   struct networkmap_pid_file_identity *identity)
{
	struct stat st;
	int lock_fd, status = 0, saved_errno = 0, caller_errno = errno;

	if (!identity) {
		errno = EINVAL;
		return -1;
	}
	if (!identity->valid) {
		errno = caller_errno;
		return 0;
	}
	lock_fd = networkmap_pid_file_lock(path);
	if (lock_fd < 0)
		return -1;

	if (lstat(path, &st) == 0) {
		if (S_ISREG(st.st_mode) && st.st_dev == identity->device &&
		    st.st_ino == identity->inode) {
			if (unlink(path) != 0 && errno != ENOENT) {
				status = -1;
				saved_errno = errno ? errno : EIO;
			}
		}
	} else if (errno != ENOENT) {
		status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (status == 0)
		identity->valid = 0;
	networkmap_pid_file_unlock(lock_fd);
	if (status != 0) {
		errno = saved_errno;
		return -1;
	}
	errno = caller_errno;
	return 0;
}

#endif /* NETWORKMAP_PID_FILE_POLICY_H */
