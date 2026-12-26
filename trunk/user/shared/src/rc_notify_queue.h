#ifndef RC_NOTIFY_QUEUE_H
#define RC_NOTIFY_QUEUE_H
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/file.h>
#include <unistd.h>

#define RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES 8U
#define RC_NOTIFY_QUEUE_LOCK_NAME ".rc-notify.lock"

#ifndef RC_NOTIFY_QUEUE_OPEN
#define RC_NOTIFY_QUEUE_OPEN open
#endif
#ifndef RC_NOTIFY_QUEUE_OPENAT
#define RC_NOTIFY_QUEUE_OPENAT openat
#endif
#ifndef RC_NOTIFY_QUEUE_FSTAT
#define RC_NOTIFY_QUEUE_FSTAT fstat
#endif
#ifndef RC_NOTIFY_QUEUE_FCHMOD
#define RC_NOTIFY_QUEUE_FCHMOD fchmod
#endif
#ifndef RC_NOTIFY_QUEUE_UNLINKAT
#define RC_NOTIFY_QUEUE_UNLINKAT unlinkat
#endif
#ifndef RC_NOTIFY_QUEUE_FLOCK
#define RC_NOTIFY_QUEUE_FLOCK flock
#endif

static inline int
rc_notify_queue_retry_eintr(unsigned int *retry_count)
{
	if (!retry_count) {
		errno = EINVAL;
		return 0;
	}
	if (errno != EINTR || *retry_count >= RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES)
		return 0;
	++*retry_count;
	return 1;
}

static inline int
rc_notify_queue_open_retry(const char *path, int flags)
{
	unsigned int retries = 0;

	for (;;) {
		int fd = RC_NOTIFY_QUEUE_OPEN(path, flags);

		if (fd >= 0 || !rc_notify_queue_retry_eintr(&retries))
			return fd;
	}
}

static inline int
rc_notify_queue_openat_retry(int dir_fd, const char *name, int flags,
			     mode_t mode)
{
	unsigned int retries = 0;

	for (;;) {
		int fd = RC_NOTIFY_QUEUE_OPENAT(dir_fd, name, flags, mode);

		if (fd >= 0 || !rc_notify_queue_retry_eintr(&retries))
			return fd;
	}
}

static inline int
rc_notify_queue_fstat_retry(int fd, struct stat *st)
{
	unsigned int retries = 0;

	for (;;) {
		int status = RC_NOTIFY_QUEUE_FSTAT(fd, st);

		if (status == 0 || !rc_notify_queue_retry_eintr(&retries))
			return status;
	}
}

static inline int
rc_notify_queue_fchmod_retry(int fd, mode_t mode)
{
	unsigned int retries = 0;

	for (;;) {
		int status = RC_NOTIFY_QUEUE_FCHMOD(fd, mode);

		if (status == 0 || !rc_notify_queue_retry_eintr(&retries))
			return status;
	}
}

static inline int
rc_notify_queue_unlinkat_retry(int dir_fd, const char *name, int flags)
{
	unsigned int retries = 0;

	for (;;) {
		int status = RC_NOTIFY_QUEUE_UNLINKAT(dir_fd, name, flags);

		if (status == 0 || !rc_notify_queue_retry_eintr(&retries))
			return status;
	}
}

static inline int
rc_notify_queue_flock_retry(int fd, int operation)
{
	unsigned int retries = 0;

	for (;;) {
		int status = RC_NOTIFY_QUEUE_FLOCK(fd, operation);

		if (status == 0 || !rc_notify_queue_retry_eintr(&retries))
			return status;
	}
}

/* The PID 1 notification queue is a privileged command queue. */
static inline int
rc_notify_event_name_is_safe(const char *name)
{
	const unsigned char *p;
	size_t len = 0;
	if (!name || !*name || !strcmp(name, ".") || !strcmp(name, "..") ||
	    !strcmp(name, RC_NOTIFY_QUEUE_LOCK_NAME))
		return 0;
	for (p = (const unsigned char *)name; *p; ++p) {
		if (++len > 128)
			return 0;
		if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
		      (*p >= '0' && *p <= '9') || *p == '_' || *p == '-' || *p == '.'))
			return 0;
	}
	return 1;
}

static inline int
rc_notify_queue_open_dir(const char *path, uid_t owner)
{
	struct stat st;
	int fd;
	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
	fd = rc_notify_queue_open_retry(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (fd < 0)
		return -1;
	if (rc_notify_queue_fstat_retry(fd, &st) != 0) {
		int saved_errno = errno;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISDIR(st.st_mode) || st.st_uid != owner ||
	    (st.st_mode & 0777) != 0700) {
		close(fd);
		errno = EPERM;
		return -1;
	}
	return fd;
}

/*
 * Report unsafe identity separately from I/O errors. In particular, EPERM
 * returned by openat/fstat is not proof that the directory entry is unsafe.
 * A leaf ELOOP from O_NOFOLLOW and a failed metadata policy check are known
 * unsafe; every other failure leaves identity UNKNOWN.
 */
/*
 * Serialize queue producers with PID 1's completion-marker cleanup. The
 * lock inode lives inside the protected incomplete directory and is never
 * treated as an event marker. Validate the inode after taking its lock.
 */
static inline int
rc_notify_queue_lock_acquire(int incomplete_dir_fd, uid_t owner)
{
	struct stat st;
	int fd;
	int created = 0;
	int saved_errno;

	fd = rc_notify_queue_openat_retry(
		incomplete_dir_fd, RC_NOTIFY_QUEUE_LOCK_NAME,
		O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
		0600);
	if (fd >= 0) {
		created = 1;
	} else if (errno == EEXIST) {
		fd = rc_notify_queue_openat_retry(
			incomplete_dir_fd, RC_NOTIFY_QUEUE_LOCK_NAME,
			O_RDWR | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0);
	}
	if (fd < 0)
		return -1;

	if (rc_notify_queue_flock_retry(fd, LOCK_EX) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (created && rc_notify_queue_fchmod_retry(fd, 0600) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)rc_notify_queue_flock_retry(fd, LOCK_UN);
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (rc_notify_queue_fstat_retry(fd, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		(void)rc_notify_queue_flock_retry(fd, LOCK_UN);
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != owner || st.st_nlink != 1 ||
	    (st.st_mode & 0777) != 0600) {
		(void)rc_notify_queue_flock_retry(fd, LOCK_UN);
		close(fd);
		errno = EPERM;
		return -1;
	}
	return fd;
}

static inline int
rc_notify_queue_lock_release(int fd)
{
	return rc_notify_queue_flock_retry(fd, LOCK_UN);
}

static inline int
rc_notify_queue_marker_is_safe_at_ex(int dir_fd, const char *name, uid_t owner,
				     int *known_unsafe)
{
	struct stat st;
	int fd;

	if (known_unsafe)
		*known_unsafe = 0;
	if (!rc_notify_event_name_is_safe(name)) {
		errno = EINVAL;
		return -1;
	}
	fd = rc_notify_queue_openat_retry(dir_fd, name,
					  O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0);
	if (fd < 0) {
		if (known_unsafe && errno == ELOOP)
			*known_unsafe = 1;
		return -1;
	}
	if (rc_notify_queue_fstat_retry(fd, &st) != 0) {
		int saved_errno = errno;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != owner || st.st_nlink != 1 ||
	    (st.st_mode & 0777) != 0600) {
		close(fd);
		if (known_unsafe)
			*known_unsafe = 1;
		errno = EPERM;
		return -1;
	}
	if (close(fd) != 0)
		return -1;
	return 0;
}

static inline int
rc_notify_queue_marker_is_safe_at(int dir_fd, const char *name, uid_t owner)
{
	return rc_notify_queue_marker_is_safe_at_ex(dir_fd, name, owner, NULL);
}

/* Return 1 when created, 0 for an existing safe marker, or -1 on failure. */
static inline int
rc_notify_queue_touch_at(int dir_fd, const char *name, uid_t owner)
{
	struct stat st;
	int fd, saved_errno;
	if (!rc_notify_event_name_is_safe(name)) {
		errno = EINVAL;
		return -1;
	}
	fd = rc_notify_queue_openat_retry(dir_fd, name,
					  O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
					  0600);
	if (fd < 0) {
		if (errno == EEXIST &&
		    rc_notify_queue_marker_is_safe_at(dir_fd, name, owner) == 0)
			return 0;
		return -1;
	}
	if (rc_notify_queue_fchmod_retry(fd, 0600) != 0) {
		saved_errno = errno;
		close(fd);
		rc_notify_queue_unlinkat_retry(dir_fd, name, 0);
		errno = saved_errno;
		return -1;
	}
	if (rc_notify_queue_fstat_retry(fd, &st) != 0) {
		saved_errno = errno;
		close(fd);
		rc_notify_queue_unlinkat_retry(dir_fd, name, 0);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != owner || st.st_nlink != 1 ||
	    (st.st_mode & 0777) != 0600) {
		close(fd);
		rc_notify_queue_unlinkat_retry(dir_fd, name, 0);
		errno = EPERM;
		return -1;
	}
	if (close(fd) != 0) {
		saved_errno = errno;
		rc_notify_queue_unlinkat_retry(dir_fd, name, 0);
		errno = saved_errno;
		return -1;
	}
	return 1;
}
#endif /* RC_NOTIFY_QUEUE_H */
