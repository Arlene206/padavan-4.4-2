#ifndef PADAVAN_DHCP6C_CALLBACK_GENERATION_POLICY_H
#define PADAVAN_DHCP6C_CALLBACK_GENERATION_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

#define DHCP6C_CALLBACK_LOCK_ATTEMPTS 500

#define DHCP6C_CALLBACK_IO_EINTR_RETRIES 8U

/* Require an exclusive, known process state before starting another client. */
static int
dhcp6c_start_presence_status(int is_absent, int is_running, int scan_error)
{
	if (is_absent == 1 && is_running == 0)
		return 0;
	if (is_absent == 0 && is_running == 1)
		return EBUSY;
	if (is_absent == 0 && is_running == 0)
		return scan_error > 0 ? scan_error : EIO;
	return EINVAL;
}

typedef ssize_t (*dhcp6c_callback_read_operation)(int, void *, size_t);
typedef ssize_t (*dhcp6c_callback_write_operation)(int, const void *, size_t);

/* Retry only a bounded run of consecutive EINTR results. A nonnegative result
 * (including EOF/zero progress) ends this attempt; each later operation gets
 * a fresh budget after the caller has processed the returned progress.
 */
static ssize_t
dhcp6c_callback_read_retry_with(dhcp6c_callback_read_operation read_operation,
                                int fd, void *buffer, size_t length)
{
	unsigned int interruptions = 0;
	ssize_t count;

	if (!read_operation || (!buffer && length != 0U)) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		errno = 0;
		count = read_operation(fd, buffer, length);
		if (count >= 0) {
			errno = 0;
			return count;
		}
		if (errno != EINTR) {
			if (errno <= 0)
				errno = EIO;
			return -1;
		}
		if (++interruptions >= DHCP6C_CALLBACK_IO_EINTR_RETRIES) {
			errno = EINTR;
			return -1;
		}
	}
}

static ssize_t
dhcp6c_callback_write_retry_with(dhcp6c_callback_write_operation write_operation,
                                 int fd, const void *buffer, size_t length)
{
	unsigned int interruptions = 0;
	ssize_t count;

	if (!write_operation || (!buffer && length != 0U)) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		errno = 0;
		count = write_operation(fd, buffer, length);
		if (count >= 0) {
			errno = 0;
			return count;
		}
		if (errno != EINTR) {
			if (errno <= 0)
				errno = EIO;
			return -1;
		}
		if (++interruptions >= DHCP6C_CALLBACK_IO_EINTR_RETRIES) {
			errno = EINTR;
			return -1;
		}
	}
}


/* Keep the operation failure primary while still reporting a cleanup failure. */
static int
dhcp6c_callback_primary_errno(int operation_errno, int cleanup_errno)
{
	if (operation_errno != 0)
		return operation_errno;
	if (cleanup_errno != 0)
		return cleanup_errno;
	return EIO;
}

/* Negative legacy statuses report their cause through errno. */
static int
dhcp6c_callback_negative_status_errno(int status, int operation_errno)
{
	if (status >= 0)
		return 0;
	return operation_errno > 0 ? operation_errno : EIO;
}

typedef int (*dhcp6c_callback_unsetenv_fn)(const char *name);
/* A successful daemon launch followed by failed env cleanup is still live. */
static int
dhcp6c_callback_start_requires_stop(int start_status, int cleanup_status)
{
	return start_status == 0 && cleanup_status != 0;
}

/* Does this attempt still own a live process that rollback must stop? */
static int
dhcp6c_callback_start_owns_client(int launch_status, int cleanup_attempted,
					  int cleanup_status)
{
	if (cleanup_attempted == 0)
		return launch_status == 0;
	if (cleanup_attempted == 1)
		return launch_status == 0 && cleanup_status != 0;
	return 0;
}


/* Always attempt both cleanups; preserve the first failure for the caller. */
static int
dhcp6c_callback_environment_clear(const char *first_name,
				   const char *second_name,
				   dhcp6c_callback_unsetenv_fn unset_value)
{
	int first_errno = 0;

	if (!first_name || !first_name[0] || !second_name || !second_name[0] ||
	    !unset_value) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	if (unset_value(first_name) != 0)
		first_errno = errno ? errno : EIO;
	errno = 0;
	if (unset_value(second_name) != 0 && first_errno == 0)
		first_errno = errno ? errno : EIO;

	if (first_errno != 0) {
		errno = first_errno;
		return -1;
	}
	errno = 0;
	return 0;
}

/* Select the errno associated with startup or cleanup failure.
 * A successful eval() does not define errno, so cleanup failure after a
 * successful launch must not inherit an unrelated value from the process.
 */
static int
dhcp6c_callback_start_errno(int start_status, int start_errno,
			    int cleanup_status, int cleanup_errno)
{
	if (start_status == 0)
		return cleanup_status != 0 ? (cleanup_errno ? cleanup_errno : EIO) : 0;
	if (start_errno != 0)
		return start_errno;
	if (cleanup_status != 0 && cleanup_errno != 0)
		return cleanup_errno;
	return EIO;
}

static int
dhcp6c_callback_generation_parse(const char *text, unsigned long *generation_out)
{
	const unsigned char *p;
	unsigned long generation, digit;

	if (generation_out)
		*generation_out = 0;
	if (!text || !text[0] || !generation_out) {
		errno = EINVAL;
		return -1;
	}
	p = (const unsigned char *)text;
	if (*p == '0' && p[1] != '\0') {
		errno = EINVAL;
		return -1;
	}
	generation = 0;
	for (; *p; ++p) {
		if (*p < '0' || *p > '9') {
			errno = EINVAL;
			return -1;
		}
		digit = (unsigned long)(*p - '0');
		if (generation > (ULONG_MAX - digit) / 10UL) {
			errno = ERANGE;
			return -1;
		}
		generation = generation * 10UL + digit;
	}
	if (generation == 0) {
		errno = EINVAL;
		return -1;
	}
	*generation_out = generation;
	return 0;
}

static int
dhcp6c_callback_generation_next(unsigned long current, unsigned long *next_out)
{
	if (!next_out || current == ULONG_MAX) {
		errno = current == ULONG_MAX ? ERANGE : EINVAL;
		return -1;
	}
	*next_out = current + 1UL;
	return 0;
}

static int
dhcp6c_callback_generation_format(unsigned long generation, char *out,
				    size_t out_size)
{
	char reversed[sizeof(unsigned long) * CHAR_BIT + 1];
	size_t used, i;
	unsigned long value;

	if (!out || out_size == 0 || generation == 0) {
		errno = EINVAL;
		return -1;
	}
	used = 0;
	value = generation;
	while (value > 0) {
		reversed[used++] = (char)('0' + (value % 10UL));
		value /= 10UL;
	}
	if (used + 1 > out_size) {
		out[0] = '\0';
		errno = EOVERFLOW;
		return -1;
	}
	for (i = 0; i < used; ++i)
		out[i] = reversed[used - i - 1];
	out[used] = '\0';
	return 0;
}

/*
 * A stable sibling lock file serializes all callbacks and service transitions.
 * The generation record is replaced atomically while that lock remains held;
 * never lock the replaceable data inode itself.
 */
static int
dhcp6c_callback_lock_path(const char *path, char *lock_path,
                          size_t lock_path_size)
{
	int length;

	if (!path || !path[0] || !lock_path || lock_path_size == 0) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(lock_path, lock_path_size, "%s.lock", path);
	if (length < 0) {
		errno = EIO;
		return -1;
	}
	if ((size_t)length >= lock_path_size) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 0;
}

static int
dhcp6c_callback_session_read_with(const char *path,
                                  unsigned long *generation,
                                  int allow_missing,
                                  dhcp6c_callback_read_operation read_operation)
{
	int fd, saved_errno;
	struct stat st;
	char state_text[sizeof(unsigned long) * CHAR_BIT + 2];
	size_t used;
	ssize_t count;

	if (!path || !path[0] || !generation || !read_operation) {
		errno = EINVAL;
		return -1;
	}
	fd = open(path, O_RDWR | O_NOFOLLOW | O_NONBLOCK);
	if (fd < 0) {
		if (errno == ENOENT && allow_missing) {
			*generation = 0;
			errno = 0;
			return 0;
		}
		return -1;
	}
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM : EMLINK);
		goto failed;
	}
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 ||
	    fcntl(fd, F_SETFD, FD_CLOEXEC) != 0)
		goto failed;
	if (lseek(fd, 0, SEEK_SET) < 0)
		goto failed;

	used = 0;
	for (;;) {
		count = dhcp6c_callback_read_retry_with(
			read_operation, fd, state_text + used,
			sizeof(state_text) - 1 - used);
		if (count < 0)
			goto failed;
		if (count == 0)
			break;
		used += (size_t)count;
		if (used >= sizeof(state_text) - 1) {
			errno = EOVERFLOW;
			goto failed;
		}
	}
	state_text[used] = '\0';
	if (used > 0 && state_text[used - 1] == '\n')
		state_text[--used] = '\0';
	if (used == 0) {
		errno = ENOENT;
		goto failed;
	}
	if (dhcp6c_callback_generation_parse(state_text, generation) != 0)
		goto failed;
	if (close(fd) != 0) {
		if (errno <= 0)
			errno = EIO;
		return -1;
	}
	errno = 0;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

/*
 * PPP IPv6-up/down callbacks execute as short-lived rc applets. A retained
 * fcntl descriptor and process-local poison flag therefore cannot protect
 * queued callbacks after the applet exits. Persist poison in the stable
 * sibling lock inode; check it only after acquiring that same lock.
 */
static int
dhcp6c_callback_session_lock_is_poisoned(int fd, int *poisoned)
{
	struct stat st;

	if (fd < 0 || !poisoned) {
		errno = EINVAL;
		return -1;
	}
	if (fstat(fd, &st) != 0)
		return -1;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = EINVAL;
		return -1;
	}
	*poisoned = (st.st_mode & S_ISUID) != 0;
	errno = 0;
	return 0;
}

static int
dhcp6c_callback_session_lock_mark_poisoned(int fd, int poisoned)
{
	struct stat st;
	mode_t lock_mode;

	if (fd < 0 || (poisoned != 0 && poisoned != 1)) {
		errno = EINVAL;
		return -1;
	}
	if (fstat(fd, &st) != 0)
		return -1;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = EINVAL;
		return -1;
	}
	lock_mode = S_IRUSR | S_IWUSR;
	if (poisoned)
		lock_mode |= S_ISUID;
	if (fchmod(fd, lock_mode) != 0)
		return -1;
	if (fsync(fd) != 0)
		return -1;
	if (fstat(fd, &st) != 0)
		return -1;
	if (((st.st_mode & S_ISUID) != 0) != (poisoned != 0)) {
		errno = EIO;
		return -1;
	}
	errno = 0;
	return 0;
}

static int
dhcp6c_callback_session_lock_with(const char *path, unsigned long *generation,
                                  int allow_empty,
                                  dhcp6c_callback_read_operation read_operation)
{
	int fd, attempt, locked, saved_errno;
	mode_t lock_mode;
	struct stat st;
	struct flock file_lock;
	char lock_path[PATH_MAX];

	if (!path || !path[0] || !generation || !read_operation) {
		errno = EINVAL;
		return -1;
	}
	if (dhcp6c_callback_lock_path(path, lock_path, sizeof(lock_path)) != 0)
		return -1;

	fd = open(lock_path, O_RDWR | O_CREAT | O_NOFOLLOW | O_NONBLOCK, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM : EMLINK);
		goto failed;
	}
	if (fcntl(fd, F_SETFD, FD_CLOEXEC) != 0)
		goto failed;

	memset(&file_lock, 0, sizeof(file_lock));
	file_lock.l_type = F_WRLCK;
	file_lock.l_whence = SEEK_SET;
	file_lock.l_start = 0;
	file_lock.l_len = 0;
	locked = 0;
	for (attempt = 0; attempt < DHCP6C_CALLBACK_LOCK_ATTEMPTS; ++attempt) {
		if (fcntl(fd, F_SETLK, &file_lock) == 0) {
			locked = 1;
			break;
		}
		if (errno == EINTR)
			continue;
		if (errno != EACCES && errno != EAGAIN)
			goto failed;
		usleep(10000);
	}
	if (!locked) {
		errno = EBUSY;
		goto failed;
	}

	/* Normalize permissions only while holding the lock; preserve poison. */
	if (fstat(fd, &st) != 0)
		goto failed_locked;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() || st.st_nlink != 1) {
		errno = EINVAL;
		goto failed_locked;
	}
	lock_mode = S_IRUSR | S_IWUSR;
	if (st.st_mode & S_ISUID)
		lock_mode |= S_ISUID;
	if (fchmod(fd, lock_mode) != 0)
		goto failed_locked;

	if (dhcp6c_callback_session_read_with(
		    path, generation, allow_empty, read_operation) != 0)
		goto failed_locked;
	return fd;

failed_locked:
	saved_errno = errno > 0 ? errno : EIO;
	file_lock.l_type = F_UNLCK;
	errno = 0;
	(void)fcntl(fd, F_SETLK, &file_lock);
	errno = saved_errno;
failed:
	saved_errno = errno > 0 ? errno : EIO;
	(void)close(fd);
	errno = saved_errno;
	return -1;
}

static int
dhcp6c_callback_session_lock(const char *path, unsigned long *generation,
                             int allow_empty)
{
	return dhcp6c_callback_session_lock_with(path, generation, allow_empty,
	                                          read);
}

typedef int (*dhcp6c_callback_session_lock_operation)(
	const char *, unsigned long *, int);

/*
 * Reuse the descriptor that owns a poisoned session. Opening a second
 * descriptor for the same inode and then closing it can drop process-owned
 * fcntl locks even though the original descriptor remains open.
 */
static int
dhcp6c_callback_session_owner_lock_with(
	int retained_fd, unsigned long retained_generation, int poisoned,
	const char *path, unsigned long *generation, int allow_empty,
	dhcp6c_callback_session_lock_operation lock_operation)
{
	int fd;

	if (!path || !path[0] || !generation || !lock_operation) {
		errno = EINVAL;
		return -1;
	}
	if (retained_fd >= 0) {
		*generation = retained_generation;
		errno = 0;
		return retained_fd;
	}
	if (poisoned) {
		errno = EBUSY;
		return -1;
	}
	fd = lock_operation(path, generation, allow_empty);
	if (fd >= 0)
		errno = 0;
	return fd;
}

/*
 * Publish the generation through a private sibling temporary file and rename.
 * The stable .lock inode remains locked across this replacement, so waiters
 * cannot slip between generations. A short/error write never damages the
 * previous valid token.
 */
static int
dhcp6c_callback_session_write_with(const char *path, int lock_fd,
                                   unsigned long generation,
                                   dhcp6c_callback_write_operation write_operation)
{
	char state_text[sizeof(unsigned long) * CHAR_BIT + 2];
	char temporary_path[PATH_MAX];
	struct stat st;
	size_t length, written;
	ssize_t count;
	int fd, path_length, saved_errno;

	if (!path || !path[0] || lock_fd < 0 || !write_operation ||
	    fcntl(lock_fd, F_GETFD) < 0) {
		errno = EINVAL;
		return -1;
	}
	if (dhcp6c_callback_generation_format(
		    generation, state_text, sizeof(state_text)) != 0)
		return -1;
	path_length = snprintf(temporary_path, sizeof(temporary_path),
	                       "%s.tmp.XXXXXX", path);
	if (path_length < 0) {
		errno = EIO;
		return -1;
	}
	if ((size_t)path_length >= sizeof(temporary_path)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	length = strlen(state_text);
	state_text[length++] = '\n';
	fd = mkstemp(temporary_path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0 ||
	    fcntl(fd, F_SETFD, FD_CLOEXEC) != 0)
		goto failed;

	written = 0;
	while (written < length) {
		count = dhcp6c_callback_write_retry_with(
			write_operation, fd, state_text + written,
			length - written);
		if (count < 0)
			goto failed;
		if (count == 0 || (size_t)count > length - written) {
			errno = EIO;
			goto failed;
		}
		written += (size_t)count;
	}
	if (fsync(fd) != 0)
		goto failed;
	if (close(fd) != 0) {
		fd = -1;
		goto failed;
	}
	fd = -1;

	/* Reject unsafe replacement targets; rename never follows a symlink. */
	if (lstat(path, &st) == 0) {
		if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
		    st.st_nlink != 1) {
			errno = !S_ISREG(st.st_mode) ? EINVAL :
				(st.st_uid != geteuid() ? EPERM : EMLINK);
			goto failed;
		}
	} else if (errno != ENOENT) {
		goto failed;
	}
	if (rename(temporary_path, path) != 0)
		goto failed;
	errno = 0;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	if (fd >= 0)
		(void)close(fd);
	(void)unlink(temporary_path);
	errno = saved_errno;
	return -1;
}

static int
dhcp6c_callback_session_write(const char *path, int lock_fd,
                              unsigned long generation)
{
	return dhcp6c_callback_session_write_with(path, lock_fd, generation, write);
}

typedef int (*dhcp6c_callback_session_write_operation)(
	const char *, int, unsigned long);
typedef int (*dhcp6c_callback_unlink_operation)(const char *);

/*
 * Removing the active token is the fail-closed fallback when an increment
 * cannot be published after a client has stopped or a startup has failed.
 * A missing token is safe: callbacks require it, while the next start may
 * recreate generation 1 under the same stable sibling lock.
 */
static int
dhcp6c_callback_session_invalidate_with(
	const char *path, dhcp6c_callback_unlink_operation unlink_operation)
{
	unsigned int interruptions = 0;

	if (!path || !path[0] || !unlink_operation) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		errno = 0;
		if (unlink_operation(path) == 0) {
			errno = 0;
			return 0;
		}
		if (errno == ENOENT) {
			errno = 0;
			return 0;
		}
		if (errno != EINTR) {
			if (errno <= 0)
				errno = EIO;
			return -1;
		}
		if (++interruptions >= DHCP6C_CALLBACK_IO_EINTR_RETRIES) {
			errno = EINTR;
			return -1;
		}
	}
}

static int
dhcp6c_callback_session_invalidate(const char *path)
{
	return dhcp6c_callback_session_invalidate_with(path, unlink);
}

/*
 * A failed generation publication must not release queued callbacks against
 * the old token. Remove that token; if removal also fails, tell the owner to
 * retain its interprocess lock so no waiter can validate stale authority.
 */
static int
dhcp6c_callback_session_advance_with(
	const char *path, int lock_fd, unsigned long *generation,
	dhcp6c_callback_session_write_operation write_operation,
	dhcp6c_callback_unlink_operation unlink_operation, int *retain_lock)
{
	unsigned long next;
	int operation_errno;

	if (!retain_lock) {
		errno = EINVAL;
		return -1;
	}
	*retain_lock = 0;
	if (!path || !path[0] || lock_fd < 0 || !generation ||
	    !write_operation || !unlink_operation) {
		errno = EINVAL;
		return -1;
	}
	errno = 0;
	if (dhcp6c_callback_generation_next(*generation, &next) != 0)
		goto failed;
	errno = 0;
	if (write_operation(path, lock_fd, next) != 0)
		goto failed;
	*generation = next;
	errno = 0;
	return 0;

failed:
	operation_errno = errno > 0 ? errno : EIO;
	if (dhcp6c_callback_session_invalidate_with(path, unlink_operation) != 0)
		*retain_lock = 1;
	errno = operation_errno;
	return -1;
}

static int
dhcp6c_callback_generation_matches(const char *text, unsigned long current,
				    const char *expected_ifname,
				    const char *callback_ifname)
{
	unsigned long supplied;

	if (current == 0 || !expected_ifname || !expected_ifname[0] ||
	    !callback_ifname || !callback_ifname[0] ||
	    strcmp(expected_ifname, callback_ifname) != 0 ||
	    dhcp6c_callback_generation_parse(text, &supplied) != 0)
		return 0;
	return supplied == current;
}

static int
dhcp6c_callback_session_unlock(int fd)
{
	struct flock file_lock;
	int result = 0;
	int saved_errno = 0;

	if (fd < 0) {
		errno = EINVAL;
		return -1;
	}
	memset(&file_lock, 0, sizeof(file_lock));
	file_lock.l_type = F_UNLCK;
	file_lock.l_whence = SEEK_SET;
	file_lock.l_start = 0;
	file_lock.l_len = 0;
	errno = 0;
	if (fcntl(fd, F_SETLK, &file_lock) != 0) {
		result = -1;
		saved_errno = errno > 0 ? errno : EIO;
	}
	errno = 0;
	if (close(fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno > 0 ? errno : EIO;
	}
	if (result != 0)
		errno = saved_errno;
	else
		errno = 0;
	return result;
}

#endif /* PADAVAN_DHCP6C_CALLBACK_GENERATION_POLICY_H */
