#ifndef PADAVAN_STORAGE_FILE_OPS_H
#define PADAVAN_STORAGE_FILE_OPS_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "config_file_sync.h"

#ifdef STORAGE_FILE_OPS_TEST
extern void storage_file_ops_test_before_open(int parent_fd, const char *name);
extern void storage_file_ops_test_before_publish(int parent_fd, const char *name);
#define STORAGE_FILE_OPS_BEFORE_OPEN(fd, name) storage_file_ops_test_before_open((fd), (name))
#define STORAGE_FILE_OPS_BEFORE_PUBLISH(fd, name) storage_file_ops_test_before_publish((fd), (name))
#else
#define STORAGE_FILE_OPS_BEFORE_OPEN(fd, name) ((void)0)
#define STORAGE_FILE_OPS_BEFORE_PUBLISH(fd, name) ((void)0)
#endif

/* Only the fault-injection host-test translation unit overrides these calls. */
#ifdef STORAGE_FILE_OPS_TEST_IO
extern ssize_t storage_file_ops_test_read(int fd, void *buffer, size_t count);
extern ssize_t storage_file_ops_test_write(int fd, const void *buffer, size_t count);
extern int storage_file_ops_test_unlinkat(int parent_fd, const char *name, int flags);
extern int storage_file_ops_test_fsync(int fd);
extern int storage_file_ops_test_execvp(const char *file, char *const argv[]);
#define STORAGE_FILE_OPS_READ(fd, buffer, count) storage_file_ops_test_read((fd), (buffer), (count))
#define STORAGE_FILE_OPS_WRITE(fd, buffer, count) storage_file_ops_test_write((fd), (buffer), (count))
#define STORAGE_FILE_OPS_UNLINKAT(fd, name, flags) storage_file_ops_test_unlinkat((fd), (name), (flags))
#define STORAGE_FILE_OPS_FSYNC(fd) storage_file_ops_test_fsync((fd))
#define STORAGE_FILE_OPS_EXECVP(file, argv) storage_file_ops_test_execvp((file), (argv))
#else
#define STORAGE_FILE_OPS_READ read
#define STORAGE_FILE_OPS_WRITE write
#define STORAGE_FILE_OPS_UNLINKAT unlinkat
#define STORAGE_FILE_OPS_FSYNC fsync
#define STORAGE_FILE_OPS_EXECVP execvp
#endif

#define STORAGE_FILE_OPS_TEMP_NAME_MAX 96
#define STORAGE_FILE_OPS_IO_RETRY_LIMIT 8U

static inline int
storage_file_ops_valid_leaf(const char *name)
{
	size_t length;
	if (!name || !name[0] || strcmp(name, ".") == 0 ||
	    strcmp(name, "..") == 0 || strchr(name, '/') != NULL) {
		errno = EINVAL;
		return 0;
	}
	length = strlen(name);
	if (length >= NAME_MAX) {
		errno = ENAMETOOLONG;
		return 0;
	}
	return 1;
}

static inline int
storage_file_ops_parent_status(int parent_fd, struct stat *status)
{
	if (parent_fd < 0 || !status) {
		errno = EINVAL;
		return -1;
	}
	if (fstat(parent_fd, status) != 0)
		return -1;
	if (!S_ISDIR(status->st_mode)) {
		errno = ENOTDIR;
		return -1;
	}
	return 0;
}

static inline int
storage_file_ops_check_opened(int fd, dev_t device)
{
	struct stat status;
	if (fstat(fd, &status) != 0)
		return -1;
	if (!S_ISREG(status.st_mode) || status.st_dev != device ||
	    status.st_nlink != 1) {
		errno = status.st_dev != device ? EXDEV : EMLINK;
		return -1;
	}
	return 0;
}

static inline int
storage_file_ops_open_checked(int parent_fd, const char *name, int flags,
			      mode_t mode)
{
	struct stat parent_status;
	int fd;
	if (!storage_file_ops_valid_leaf(name) ||
	    storage_file_ops_parent_status(parent_fd, &parent_status) != 0)
		return -1;
	STORAGE_FILE_OPS_BEFORE_OPEN(parent_fd, name);
	fd = openat(parent_fd, name, flags | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
		    mode);
	if (fd < 0)
		return -1;
	if (storage_file_ops_check_opened(fd, parent_status.st_dev) != 0) {
		int saved_errno = errno;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	return fd;
}

/* Retry transient unlink interruptions on private staging and rollback paths. */
static inline int
storage_file_ops_unlink_if_present(int parent_fd, const char *name)
{
	unsigned int interruptions = 0;

	for (;;) {
		if (STORAGE_FILE_OPS_UNLINKAT(parent_fd, name, 0) == 0)
			return 0;
		if (errno == ENOENT)
			return 0;
		if (errno != EINTR || interruptions >= STORAGE_FILE_OPS_IO_RETRY_LIMIT)
			return -1;
		++interruptions;
	}
}

/* Bound interrupted file and directory syncs; successful fsync means durable
 * completion was reported by the mounted filesystem. */
static inline int
storage_file_ops_fsync(int fd)
{
	unsigned int interruptions = 0;

	for (;;) {
		if (STORAGE_FILE_OPS_FSYNC(fd) == 0)
			return 0;
		if (errno != EINTR ||
		    interruptions >= STORAGE_FILE_OPS_IO_RETRY_LIMIT)
			return -1;
		++interruptions;
	}
}

/*
 * Some filesystems (notably CIFS) do not implement directory fsync, and FUSE
 * servers may report ENOSYS/EOPNOTSUPP. Keep file-data fsync mandatory, but
 * treat only explicit lack of directory-sync support as best effort.
 */
static inline int
storage_file_ops_fsync_directory(int directory_fd)
{
	if (storage_file_ops_fsync(directory_fd) == 0)
		return 0;
	if (errno == EINVAL || errno == EOPNOTSUPP || errno == ENOSYS)
		return 0;
	return -1;
}

/* Return 0 for a safe regular file, 1 only when the leaf is absent. */
static inline int
storage_file_ops_exists(int parent_fd, const char *name)
{
	int fd = storage_file_ops_open_checked(parent_fd, name, O_RDONLY, 0);
	if (fd < 0) {
		if (errno == ENOENT)
			return 1;
		return -1;
	}
	if (close(fd) != 0)
		return -1;
	return 0;
}

static inline int
storage_file_ops_ensure(int parent_fd, const char *name, mode_t mode)
{
	struct stat parent_status;
	int fd;
	int attempt;

	if (!storage_file_ops_valid_leaf(name) ||
	    storage_file_ops_parent_status(parent_fd, &parent_status) != 0)
		return -1;
	for (attempt = 0; attempt < 2; ++attempt) {
		fd = storage_file_ops_open_checked(parent_fd, name, O_RDWR, 0);
		if (fd >= 0) {
			if (storage_file_ops_fsync(fd) != 0) {
				int saved_errno = errno;
				(void)close(fd);
				errno = saved_errno;
				return -1;
			}
			if (close(fd) != 0)
				return -1;
			return storage_file_ops_fsync_directory(parent_fd);
		}
		if (errno != ENOENT)
			return -1;
		STORAGE_FILE_OPS_BEFORE_OPEN(parent_fd, name);
		fd = openat(parent_fd, name,
			    O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
			    mode);
		if (fd >= 0) {
			if (storage_file_ops_check_opened(fd, parent_status.st_dev) != 0) {
				int saved_errno = errno;
				(void)close(fd);
				(void)storage_file_ops_unlink_if_present(parent_fd, name);
				errno = saved_errno;
				return -1;
			}
			if (storage_file_ops_fsync(fd) != 0) {
				int saved_errno = errno;
				(void)close(fd);
				errno = saved_errno;
				return -1;
			}
			if (close(fd) != 0)
				return -1;
			return storage_file_ops_fsync_directory(parent_fd);
		}
		if (errno != EEXIST)
			return -1;
	}
	errno = EAGAIN;
	return -1;
}

/* Ensure a private direct child directory under a pinned parent.
 * O_NOFOLLOW|O_DIRECTORY rejects symlink leaves; the device check prevents
 * a mount point from escaping the managed storage volume. */
static inline int
storage_file_ops_ensure_dir(int parent_fd, const char *name, mode_t mode)
{
	struct stat parent_status;
	struct stat child_status;
	int fd;
	int attempt;

	if (!storage_file_ops_valid_leaf(name) ||
	    storage_file_ops_parent_status(parent_fd, &parent_status) != 0)
		return -1;
	if ((mode & 0077) != 0) {
		errno = EINVAL;
		return -1;
	}

	for (attempt = 0; attempt < 2; ++attempt) {
		fd = openat(parent_fd, name,
			    O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (fd >= 0) {
			if (fstat(fd, &child_status) != 0)
				goto fail;
			if (!S_ISDIR(child_status.st_mode) ||
			    child_status.st_dev != parent_status.st_dev) {
				errno = child_status.st_dev != parent_status.st_dev ?
					EXDEV : ENOTDIR;
				goto fail;
			}
			if (fchmod(fd, mode) != 0 || fstat(fd, &child_status) != 0)
				goto fail;
			if ((child_status.st_mode & 07777) != (mode & 07777)) {
				errno = EPERM;
				goto fail;
			}
			if (storage_file_ops_fsync_directory(fd) != 0 ||
			    storage_file_ops_fsync_directory(parent_fd) != 0)
				goto fail;
			if (close(fd) != 0)
				return -1;
			return 0;
fail:
			{
				int saved_errno = errno;
				(void)close(fd);
				errno = saved_errno;
			}
			return -1;
		}
		if (errno != ENOENT)
			return -1;
		if (mkdirat(parent_fd, name, mode) == 0 || errno == EEXIST)
			continue;
		return -1;
	}
	errno = EAGAIN;
	return -1;
}

static inline int
storage_file_ops_copy_fd(int input_fd, int output_fd)
{
	char buffer[8192];
	unsigned int read_interruptions = 0;

	for (;;) {
		ssize_t count = STORAGE_FILE_OPS_READ(input_fd, buffer, sizeof(buffer));
		if (count == 0)
			return 0;
		if (count < 0) {
			if (errno == EINTR &&
			    read_interruptions < STORAGE_FILE_OPS_IO_RETRY_LIMIT) {
				++read_interruptions;
				continue;
			}
			return -1;
		}
		read_interruptions = 0;
		{
			ssize_t offset = 0;
			unsigned int write_interruptions = 0;

			while (offset < count) {
				ssize_t written = STORAGE_FILE_OPS_WRITE(
					output_fd, buffer + offset, (size_t)(count - offset));
				if (written < 0) {
					if (errno == EINTR &&
					    write_interruptions < STORAGE_FILE_OPS_IO_RETRY_LIMIT) {
						++write_interruptions;
						continue;
					}
					return -1;
				}
				if (written == 0) {
					errno = EIO;
					return -1;
				}
				write_interruptions = 0;
				offset += written;
			}
		}
	}
}

static inline int
storage_file_ops_read(int parent_fd, const char *name, int output_fd,
		      int set_mode, mode_t mode)
{
	int fd = storage_file_ops_open_checked(parent_fd, name, O_RDONLY, 0);
	int result;
	int saved_errno;
	if (fd < 0)
		return -1;
	if (set_mode && fchmod(fd, mode) != 0) {
		saved_errno = errno;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	result = storage_file_ops_copy_fd(fd, output_fd);
	saved_errno = errno;
	if (close(fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno;
	return result;
}

static inline int
storage_file_ops_destination_safe(int parent_fd, const char *name,
				  dev_t device, int allow_existing)
{
	struct stat status;
	if (fstatat(parent_fd, name, &status, AT_SYMLINK_NOFOLLOW) == 0) {
		if (!allow_existing) {
			errno = EEXIST;
			return -1;
		}
		if (!S_ISREG(status.st_mode) || status.st_dev != device ||
		    status.st_nlink != 1) {
			errno = status.st_dev != device ? EXDEV : EMLINK;
			return -1;
		}
		return 0;
	}
	if (errno == ENOENT)
		return 0;
	return -1;
}

/* Delete only a single-link regular leaf, then persist its directory entry. */
static inline int
storage_file_ops_delete(int parent_fd, const char *name)
{
	struct stat parent_status;

	if (!storage_file_ops_valid_leaf(name) ||
	    storage_file_ops_parent_status(parent_fd, &parent_status) != 0)
		return -1;
	if (storage_file_ops_destination_safe(parent_fd, name,
					      parent_status.st_dev, 1) != 0)
		return -1;
	if (storage_file_ops_unlink_if_present(parent_fd, name) != 0)
		return -1;
	return storage_file_ops_fsync_directory(parent_fd);
}

/* create uses linkat for atomic no-replace publication; publish uses renameat. */
static inline int
storage_file_ops_stage(int parent_fd, const char *name, mode_t mode,
		       int publish)
{
	struct stat parent_status;
	char temporary[STORAGE_FILE_OPS_TEMP_NAME_MAX];
	unsigned int attempt;
	int fd = -1;
	int result = -1;
	int saved_errno = 0;
	if (!storage_file_ops_valid_leaf(name) ||
	    storage_file_ops_parent_status(parent_fd, &parent_status) != 0)
		return -1;
	if (storage_file_ops_destination_safe(parent_fd, name,
					      parent_status.st_dev, publish) != 0)
		return -1;
	for (attempt = 0; attempt < 32; ++attempt) {
		int length = snprintf(temporary, sizeof(temporary),
				      ".storage-file-%ld-%u.tmp",
				      (long)getpid(), attempt);
		if (length < 0 || (size_t)length >= sizeof(temporary)) {
			errno = ENAMETOOLONG;
			return -1;
		}
		fd = openat(parent_fd, temporary,
			    O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC,
			    0600);
		if (fd >= 0)
			break;
		if (errno != EEXIST)
			return -1;
	}
	if (fd < 0) {
		errno = EEXIST;
		return -1;
	}
	if (storage_file_ops_copy_fd(STDIN_FILENO, fd) != 0 ||
	    fchmod(fd, mode) != 0 || storage_file_ops_fsync(fd) != 0) {
		saved_errno = errno ? errno : EIO;
		goto out;
	}
	if (close(fd) != 0) {
		fd = -1;
		saved_errno = errno;
		goto out;
	}
	fd = -1;
	if (publish) {
		if (storage_file_ops_destination_safe(parent_fd, name,
						      parent_status.st_dev, 1) != 0) {
			saved_errno = errno;
			goto out;
		}
		STORAGE_FILE_OPS_BEFORE_PUBLISH(parent_fd, name);
		if (renameat(parent_fd, temporary, parent_fd, name) != 0) {
			saved_errno = errno;
			goto out;
		}
	} else {
		/* Keep the same post-staging test hook around no-replace publication. */
		STORAGE_FILE_OPS_BEFORE_PUBLISH(parent_fd, name);
		if (linkat(parent_fd, temporary, parent_fd, name, 0) != 0) {
			saved_errno = errno;
			goto out;
		}
		/*
		 * linkat makes the destination visible before the private staging
		 * name is removed. If that unlink still fails after bounded EINTR
		 * retries, the helper returns the error; cleanup below retries once.
		 * A persistent error can leave both hardlinks visible (st_nlink=2),
		 * which checked readers reject rather than treating as a safe file.
		 */
		if (storage_file_ops_unlink_if_present(parent_fd, temporary) != 0) {
			saved_errno = errno;
			goto out;
		}
	}
	/*
	 * The file contents are synced before publication. Sync the parent too so
	 * the rename/link and temporary-name removal reach stable storage. If this
	 * fails, the published name is already visible; return an error because
	 * crash durability could not be confirmed, but do not try to roll it back.
	 */
	if (storage_file_ops_fsync_directory(parent_fd) != 0) {
		saved_errno = errno;
		goto out;
	}
	result = 0;
out:
	if (fd >= 0 && close(fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0 &&
	    storage_file_ops_unlink_if_present(parent_fd, temporary) != 0 &&
	    saved_errno == EEXIST) {
		/*
		 * Callers may interpret EEXIST as a concurrent creator that won.
		 * Do not report that status if our private stage could not be
		 * removed: the publication attempt did not finish cleanly.
		 */
		saved_errno = errno;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}

/*
 * Path-based entry points resolve the parent without following symlinks and
 * keep its descriptor pinned through publication or deletion.
 */
static inline int
storage_file_ops_stage_path(const char *target_path, mode_t mode, int publish)
{
	char target_name[PATH_MAX];
	int parent_fd;
	int result;
	int saved_errno;

	parent_fd = config_file_open_parent_dir(
		target_path, target_name, sizeof(target_name));
	if (parent_fd < 0)
		return -1;
	result = storage_file_ops_stage(parent_fd, target_name, mode, publish);
	saved_errno = errno;
	if (close(parent_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}

static inline int
storage_file_ops_delete_path(const char *target_path)
{
	char target_name[PATH_MAX];
	int parent_fd;
	int result;
	int saved_errno;

	parent_fd = config_file_open_parent_dir(
		target_path, target_name, sizeof(target_name));
	if (parent_fd < 0)
		return -1;
	result = storage_file_ops_delete(parent_fd, target_name);
	saved_errno = errno;
	if (close(parent_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (result != 0)
		errno = saved_errno ? saved_errno : EIO;
	return result;
}

static inline int
storage_file_ops_open_for_exec(int parent_fd, const char *name, int flags,
			       mode_t mode)
{
	int fd = storage_file_ops_open_checked(parent_fd, name, flags, mode);
	if (fd >= 0)
		return fd;
	if (errno != ENOENT || !(flags & O_CREAT))
		return -1;
	return storage_file_ops_open_checked(parent_fd, name,
					     flags | O_CREAT, mode);
}

/* Open one writable leaf under pinned parent_fd and pass it as fd 3.
 * fd 3 is reserved by this operation; other inherited service descriptors
 * remain untouched. */
static inline int
storage_file_ops_exec_leaf(int parent_fd, const char *name,
			   int chown_to_nobody, char **command)
{
	int opened = -1;
	int stable_fd = -1;
	int fd3_backup = -1;
	int fd3_flags = -1;
	int fd3_changed = 0;

	if (!name || !command || !command[0]) {
		errno = EINVAL;
		return -1;
	}
	/* fd 3 is replaced only for the child. Keep an exact rollback copy in
	 * case setup or execvp fails and this process continues running. */
	fd3_flags = fcntl(3, F_GETFD);
	if (fd3_flags >= 0) {
		fd3_backup = fcntl(3, F_DUPFD_CLOEXEC, 32);
		if (fd3_backup < 0)
			goto fail;
	} else if (errno != EBADF) {
		goto fail;
	}
	opened = storage_file_ops_open_for_exec(parent_fd, name,
						O_WRONLY | O_APPEND | O_CREAT, 0600);
	if (opened < 0)
		goto fail;
	/* Make the inode private before an ownership transition that can fail. */
	if (fchmod(opened, 0600) != 0)
		goto fail;
	if (chown_to_nobody && geteuid() == 0) {
		struct passwd *account = getpwnam("nobody");
		if (!account) {
			errno = ENOENT;
			goto fail;
		}
		if (fchown(opened, account->pw_uid, account->pw_gid) != 0)
			goto fail;
	}
	stable_fd = fcntl(opened, F_DUPFD_CLOEXEC, 32);
	if (stable_fd < 0)
		goto fail;
	(void)close(opened);
	opened = -1;
	if (dup2(stable_fd, 3) < 0)
		goto fail;
	fd3_changed = 1;
	if (fcntl(3, F_SETFD, 0) != 0)
		goto fail;
	(void)close(stable_fd);
	stable_fd = -1;

	STORAGE_FILE_OPS_EXECVP(command[0], command);

fail:
	{
		int saved_errno = errno;
		int restore_errno = 0;

		if (fd3_changed) {
			if (fd3_backup >= 0) {
				if (dup2(fd3_backup, 3) < 0)
					restore_errno = errno;
				else if (fcntl(3, F_SETFD, fd3_flags) != 0)
					restore_errno = errno;
			} else if (close(3) != 0 && errno != EBADF) {
				restore_errno = errno;
			}
		}
		if (opened >= 0)
			(void)close(opened);
		if (stable_fd >= 0)
			(void)close(stable_fd);
		if (fd3_backup >= 0)
			(void)close(fd3_backup);
		errno = restore_errno ? restore_errno : saved_errno;
	}
	return -1;
}

/* Open all writable/readable leaves under pinned parent_fd, then pass only
 * those already-open objects into the launcher. The /proc/self/fd paths used
 * by the child never resolve attacker-controlled directory entries.
 *
 * Do not pass BusyBox start-stop-daemon -b/--background to this function:
 * that path uses DAEMON_CLOSE_EXTRA_FDS before execvp(), which silently closes
 * the pinned descriptors. Managed daemons detach themselves and inherit fds
 * 3, 4 and 5 directly; caller-pinned directory descriptors outside those
 * slots (Aria2 uses fd 7 for config/session state and fd 9 for downloads)
 * must remain open for /proc/self/fd paths and atomic session-file renames. */
static inline int
storage_file_ops_exec(int parent_fd, const char *config_name,
		      const char *session_name, const char *log_name,
		      int chown_to_nobody, int preserve_tls_fds,
		      char **command)
{
	int opened[3] = { -1, -1, -1 };
	int inherited[3] = { 3, 4, 5 };
	int inherited_backup[3] = { -1, -1, -1 };
	int inherited_flags[3] = { -1, -1, -1 };
	int inherited_changed[3] = { 0, 0, 0 };
	int inherited_count = 2;
	int file_count = 2;
	int index;
	int tls_fd_flags[2] = { -1, -1 };
	int tls_flags_cleared = 0;

	if (!config_name || !session_name || !log_name || !command ||
	    !command[0] || (preserve_tls_fds && strcmp(log_name, "-") != 0)) {
		errno = EINVAL;
		return -1;
	}
	/* fd3/fd4 always become child inputs. fd5 is either the child log or is
	 * deliberately closed when no log is requested and TLS fds are not kept.
	 * Snapshot every affected slot before opening files can reuse closed slots. */
	inherited_count = (strcmp(log_name, "-") != 0 || !preserve_tls_fds) ? 3 : 2;
	for (index = 0; index < inherited_count; ++index) {
		inherited_flags[index] = fcntl(inherited[index], F_GETFD);
		if (inherited_flags[index] >= 0) {
			inherited_backup[index] = fcntl(
				inherited[index], F_DUPFD_CLOEXEC, 32);
			if (inherited_backup[index] < 0)
				goto fail;
		} else if (errno != EBADF) {
			goto fail;
		}
	}
	if (preserve_tls_fds) {
		for (index = 0; index < 2; ++index) {
			tls_fd_flags[index] = fcntl(5 + index, F_GETFD);
			if (tls_fd_flags[index] < 0)
				goto fail;
		}
		for (index = 0; index < 2; ++index) {
			if (fcntl(5 + index, F_SETFD,
				  tls_fd_flags[index] & ~FD_CLOEXEC) != 0)
				goto fail;
			++tls_flags_cleared;
		}
	}
	opened[0] = storage_file_ops_open_for_exec(parent_fd, config_name,
						   O_RDONLY, 0);
	if (opened[0] < 0)
		goto fail;
	opened[1] = storage_file_ops_open_for_exec(parent_fd, session_name,
						   O_RDWR | O_CREAT, 0600);
	if (opened[1] < 0)
		goto fail;
	if (strcmp(log_name, "-") != 0) {
		opened[2] = storage_file_ops_open_for_exec(parent_fd, log_name,
							   O_WRONLY | O_APPEND | O_CREAT, 0600);
		if (opened[2] < 0)
			goto fail;
		file_count = 3;
	}
	/* Keep new files private from creation and harden existing leaves before
	 * attempting ownership changes, so a failed fchown cannot expose data. */
	if (fchmod(opened[1], 0600) != 0 ||
	    (file_count == 3 && fchmod(opened[2], 0600) != 0))
		goto fail;
	if (chown_to_nobody && geteuid() == 0) {
		struct passwd *account = getpwnam("nobody");
		if (!account) {
			errno = ENOENT;
			goto fail;
		}
		if (fchown(opened[1], account->pw_uid, account->pw_gid) != 0 ||
		    (file_count == 3 &&
		     fchown(opened[2], account->pw_uid, account->pw_gid) != 0))
			goto fail;
	}

	/* Duplicate above the fixed inherited slots before installing them. */
	for (index = 0; index < file_count; ++index) {
		int stable_fd = fcntl(opened[index], F_DUPFD_CLOEXEC, 32);
		if (stable_fd < 0)
			goto fail;
		close(opened[index]);
		opened[index] = stable_fd;
	}
	for (index = 0; index < file_count; ++index) {
		if (dup2(opened[index], inherited[index]) < 0)
			goto fail;
		inherited_changed[index] = 1;
		if (fcntl(inherited[index], F_SETFD, 0) != 0)
			goto fail;
	}
	if (file_count == 2 && !preserve_tls_fds) {
		inherited_changed[2] = 1;
		if (close(inherited[2]) != 0 && errno != EBADF)
			goto fail;
	}
	for (index = 0; index < file_count; ++index) {
		/* Clear the slot after closing: execvp failure returns here, and the
		 * descriptor number may already have been reused by libc or a hook. */
		(void)close(opened[index]);
		opened[index] = -1;
	}

	STORAGE_FILE_OPS_EXECVP(command[0], command);

fail:
	{
		int saved_errno = errno;
		int restore_errno = 0;

		while (tls_flags_cleared > 0) {
			--tls_flags_cleared;
			if (fcntl(5 + tls_flags_cleared, F_SETFD,
				  tls_fd_flags[tls_flags_cleared]) != 0 &&
			    restore_errno == 0)
				restore_errno = errno;
		}
		/* Restore fixed child slots in reverse order after any partial dup2
		 * sequence or failed execvp. The backup duplicates are CLOEXEC, so
		 * successful execs never leak an extra reference to the child. */
		for (index = inherited_count - 1; index >= 0; --index) {
			if (!inherited_changed[index])
				continue;
			if (inherited_backup[index] >= 0) {
				if (dup2(inherited_backup[index], inherited[index]) < 0) {
					if (restore_errno == 0)
						restore_errno = errno;
				} else if (fcntl(inherited[index], F_SETFD,
						 inherited_flags[index]) != 0 &&
					   restore_errno == 0) {
					restore_errno = errno;
				}
			} else if (close(inherited[index]) != 0 && errno != EBADF &&
				   restore_errno == 0) {
				restore_errno = errno;
			}
		}
		for (index = 0; index < inherited_count; ++index) {
			if (inherited_backup[index] >= 0)
				(void)close(inherited_backup[index]);
		}
		for (index = 0; index < 3; ++index) {
			if (opened[index] >= 0)
				(void)close(opened[index]);
		}
		errno = restore_errno ? restore_errno : saved_errno;
	}
	return -1;
}

#endif
