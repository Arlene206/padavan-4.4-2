#ifndef PADAVAN_SAMBA_CONFIG_TRANSACTION_H
#define PADAVAN_SAMBA_CONFIG_TRANSACTION_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "config_file_sync.h"
#include "rc_io_retry_policy.h"

#define SAMBA_CONFIG_BASE_DIRECTORY "/etc/samba"
#define SAMBA_CONFIG_TRANSACTION_DIRECTORY SAMBA_CONFIG_BASE_DIRECTORY "/.config-transaction"
#define SAMBA_CONFIG_TRANSACTION_LOCK_FILE "/tmp/samba-config.lock"
#define SAMBA_CONFIG_TRANSACTION_PASSDB SAMBA_CONFIG_BASE_DIRECTORY "/smbpasswd"
#define SAMBA_CONFIG_TRANSACTION_CONFIG "/etc/smb.conf"
#define SAMBA_CONFIG_TRANSACTION_PATH_MAX 512

#ifndef SAMBA_CONFIG_TRANSACTION_READ
#define SAMBA_CONFIG_TRANSACTION_READ(fd, buffer, size) read((fd), (buffer), (size))
#endif
#ifndef SAMBA_CONFIG_TRANSACTION_WRITE
#define SAMBA_CONFIG_TRANSACTION_WRITE(fd, buffer, size) write((fd), (buffer), (size))
#endif
#ifndef SAMBA_CONFIG_TRANSACTION_FCNTL
#define SAMBA_CONFIG_TRANSACTION_FCNTL(fd, command, argument) fcntl((fd), (command), (argument))
#endif

/*
 * The journal is useful only when its contents and directory entries are
 * durable. Keep these primitives local to the transaction helper so the
 * standalone host regression exercises the firmware ordering.
 */
static inline int
samba_config_transaction_sync_directory(const char *directory)
{
	int fd, flags = O_RDONLY, saved_errno;

	if (!directory || !*directory) {
		errno = EINVAL;
		return -1;
	}
#if !defined(O_DIRECTORY) || !defined(O_NOFOLLOW)
	errno = ENOTSUP;
	return -1;
#else
	flags |= O_DIRECTORY | O_NOFOLLOW;
#endif
	fd = open(directory, flags);
	if (fd < 0)
		return -1;
	if (config_file_sync_fd(fd) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) != 0)
		return -1;
	errno = 0;
	return 0;
}

/* Sync the directory entry that contains a file or directory path. */
static inline int
samba_config_transaction_sync_parent(const char *path)
{
	char parent[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char *slash;
	size_t path_length;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
	path_length = strlen(path);
	if (path_length >= sizeof(parent)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(parent, path, path_length + 1);
	slash = strrchr(parent, '/');
	if (!slash) {
		parent[0] = '.';
		parent[1] = '\0';
	} else if (slash == parent) {
		slash[1] = '\0';
	} else {
		*slash = '\0';
	}
	return samba_config_transaction_sync_directory(parent);
}

/*
 * Flush the newly generated passdb before its pathname is atomically
 * published. The file is private credential state: no symlinks, non-regular
 * files, foreign owners or group/other permissions are accepted.
 */
static inline int
samba_config_transaction_sync_file(const char *path)
{
	struct stat st;
	int fd, saved_errno;
	int flags = O_RDWR;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
#if !defined(O_NOFOLLOW)
	errno = ENOTSUP;
	return -1;
#else
	flags |= O_NOFOLLOW;
#endif
	fd = open(path, flags);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 07777) != 0600) {
		errno = EACCES;
		goto failed;
	}
	if (config_file_sync_fd(fd) != 0)
		goto failed;
	if (close(fd) != 0)
		return -1;
	errno = 0;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	close(fd);
	errno = saved_errno;
	return -1;
}

/*
 * The parent also contains the Samba passdb and the crash-recovery journal.
 * It must be owned by this effective user and have exact private mode 0700.
 * Open the directory itself (not a symlink) and harden it through the fd.
 */
static inline int
samba_config_transaction_prepare_parent_directory(const char *directory)
{
	struct stat st;
	int fd, flags = O_RDONLY;
	int saved_errno, created = 0;

	if (!directory || !*directory) {
		errno = EINVAL;
		return -1;
	}
#if !defined(O_DIRECTORY) || !defined(O_NOFOLLOW)
	errno = ENOTSUP;
	return -1;
#else
	flags |= O_DIRECTORY | O_NOFOLLOW;
#endif
	if (mkdir(directory, 0700) == 0)
		created = 1;
	else if (errno != EEXIST)
		return -1;

	fd = open(directory, flags);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0)
		goto failed;
	if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid()) {
		errno = EACCES;
		goto failed;
	}

	/* The directory contains private passdb and recovery state: 0700 only. */
	if ((st.st_mode & 07777) != 0700) {
		if (fchmod(fd, 0700) != 0)
			goto failed;
		if (fstat(fd, &st) != 0)
			goto failed;
		if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
		    (st.st_mode & 07777) != 0700) {
			errno = EACCES;
			goto failed;
		}
	}
	if (config_file_sync_fd(fd) != 0)
		goto failed;
	if (close(fd) != 0)
		return -1;
	if (created && samba_config_transaction_sync_parent(directory) != 0)
		return -1;
	errno = 0;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	close(fd);
	errno = saved_errno;
	return -1;
}

/* The kernel releases this process-scoped lock if the writer exits. */
static inline int
samba_config_transaction_lock_acquire(const char *lock_path)
{
	struct flock lock;
	struct stat st;
	unsigned int interruptions = 0;
	int fd, result, flags = O_RDWR | O_CREAT;

	if (!lock_path || !*lock_path) {
		errno = EINVAL;
		return -1;
	}
#ifdef O_NOFOLLOW
	flags |= O_NOFOLLOW;
#endif
	fd = open(lock_path, flags, 0600);
	if (fd < 0)
		return -1;
	if (fstat(fd, &st) != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    st.st_nlink != 1) {
		close(fd);
		errno = EINVAL;
		return -1;
	}
	if (fchmod(fd, 0600) != 0 ||
	    fcntl(fd, F_SETFD, FD_CLOEXEC) != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}

	memset(&lock, 0, sizeof(lock));
	lock.l_type = F_WRLCK;
	lock.l_whence = SEEK_SET;
	do {
		result = SAMBA_CONFIG_TRANSACTION_FCNTL(fd, F_SETLKW, &lock);
	} while (result != 0 && rc_io_retry_on_eintr(errno, &interruptions));
	if (result != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	return fd;
}

/*
 * Merge a final lock-release error without replacing an earlier operation
 * failure. A successful operation still reports a failed cleanup as failure.
 */
static inline int
samba_config_transaction_merge_cleanup_status(int operation_status,
                                              int operation_errno,
                                              int cleanup_status,
                                              int cleanup_errno,
                                              int *result_errno)
{
	if (!result_errno) {
		errno = EINVAL;
		return -1;
	}
	if (operation_status != 0) {
		*result_errno = operation_errno > 0 ? operation_errno : EIO;
		return operation_status;
	}
	if (cleanup_status != 0) {
		*result_errno = cleanup_errno > 0 ? cleanup_errno : EIO;
		return -1;
	}
	*result_errno = 0;
	return 0;
}

/* Closing the sole descriptor releases the process-scoped advisory lock. */
static inline int
samba_config_transaction_lock_release(int lock_fd)
{
	if (lock_fd < 0)
		return 0;
	return close(lock_fd);
}

static inline int
samba_config_transaction_make_path(char *path, size_t path_size,
                                   const char *directory, const char *leaf)
{
	int length;

	if (!path || path_size == 0 || !directory || !*directory ||
	    !leaf || !*leaf) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(path, path_size, "%s/%s", directory, leaf);
	if (length < 0 || (size_t)length >= path_size) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 0;
}

static inline int
samba_config_transaction_snapshot(const char *target_path,
                                  const char *snapshot_path,
                                  int *had_original)
{
	struct stat st;

	if (!target_path || !*target_path || !snapshot_path ||
	    !*snapshot_path || !had_original) {
		errno = EINVAL;
		return -1;
	}
	*had_original = 0;
	if (lstat(target_path, &st) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid()) {
		errno = EINVAL;
		return -1;
	}
	if (link(target_path, snapshot_path) != 0)
		return -1;
	*had_original = 1;
	return 0;
}

static inline int
samba_config_transaction_write_state(const char *directory,
                                     int passdb_had_original,
                                     int config_had_original,
                                     const char *phase)
{
	char state_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char next_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char content[128];
	size_t offset;
	unsigned int interruptions = 0;
	int fd, length, saved_errno;
	ssize_t written;

	if (!phase || (strcmp(phase, "PREPARED") != 0 &&
		       strcmp(phase, "COMMITTED") != 0) ||
	    samba_config_transaction_make_path(state_path, sizeof(state_path),
						directory, "state") != 0 ||
	    samba_config_transaction_make_path(next_path, sizeof(next_path),
						directory, "state.new") != 0)
		return -1;

	length = snprintf(content, sizeof(content),
			  "PADAVAN_SAMBA_CONFIG_TXN_V1\nPASSDB=%d\nCONFIG=%d\n%s\n",
			  passdb_had_original ? 1 : 0,
			  config_had_original ? 1 : 0, phase);
	if (length < 0 || (size_t)length >= sizeof(content)) {
		errno = EOVERFLOW;
		return -1;
	}
	if (config_file_unlink_staged(next_path) != 0 && errno != ENOENT)
		return -1;
	fd = open(next_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0600) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}

	offset = 0;
	while (offset < (size_t)length) {
		written = SAMBA_CONFIG_TRANSACTION_WRITE(fd, content + offset,
						 (size_t)length - offset);
		if (written < 0 && rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (written <= 0) {
			if (written == 0)
				errno = EIO;
			saved_errno = errno ? errno : EIO;
			close(fd);
			config_file_unlink_staged(next_path);
			errno = saved_errno;
			return -1;
		}
		offset += (size_t)written;
		rc_io_retry_progress(&interruptions);
	}
	if (config_file_sync_fd(fd) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}
	if (close(fd) != 0) {
		saved_errno = errno ? errno : EIO;
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}
	if (rename(next_path, state_path) != 0) {
		saved_errno = errno ? errno : EIO;
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}
	/*
	 * PREPARED follows both snapshot links; COMMITTED follows the durable
	 * publication of both live files.
	 */
	if (samba_config_transaction_sync_directory(directory) != 0)
		return -1;
	return 0;
}

/* Return 1 for a valid state, 0 when no state was published, -1 on error. */
static inline int
samba_config_transaction_read_state(const char *directory,
                                    int *passdb_had_original,
                                    int *config_had_original,
                                    int *is_committed)
{
	char state_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char content[128], expected[128];
	struct stat st;
	size_t offset;
	unsigned int interruptions = 0;
	int fd, passdb, config, phase, length, flags = O_RDONLY;
	ssize_t count;

	if (!passdb_had_original || !config_had_original || !is_committed ||
	    samba_config_transaction_make_path(state_path, sizeof(state_path),
						directory, "state") != 0)
		return -1;
#ifdef O_NOFOLLOW
	flags |= O_NOFOLLOW;
#endif
	fd = open(state_path, flags);
	if (fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (fstat(fd, &st) != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 0077) != 0) {
		close(fd);
		errno = EINVAL;
		return -1;
	}

	offset = 0;
	while (offset < sizeof(content) - 1) {
		count = SAMBA_CONFIG_TRANSACTION_READ(fd, content + offset,
					      sizeof(content) - 1 - offset);
		if (count < 0 && rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (count < 0) {
			int saved_errno = errno ? errno : EIO;
			close(fd);
			errno = saved_errno;
			return -1;
		}
		if (count == 0)
			break;
		offset += (size_t)count;
		rc_io_retry_progress(&interruptions);
	}
	if (offset == sizeof(content) - 1) {
		char extra;
		interruptions = 0;
		do {
			count = SAMBA_CONFIG_TRANSACTION_READ(fd, &extra, 1);
		} while (count < 0 && rc_io_retry_on_eintr(errno, &interruptions));
		if (count != 0) {
			int saved_errno = count < 0 ? (errno ? errno : EIO) : EINVAL;
			close(fd);
			errno = saved_errno;
			return -1;
		}
	}
	if (close(fd) != 0)
		return -1;
	content[offset] = '\0';

	for (passdb = 0; passdb <= 1; ++passdb) {
		for (config = 0; config <= 1; ++config) {
			for (phase = 0; phase <= 1; ++phase) {
				length = snprintf(expected, sizeof(expected),
						  "PADAVAN_SAMBA_CONFIG_TXN_V1\nPASSDB=%d\nCONFIG=%d\n%s\n",
						  passdb, config,
						  phase ? "COMMITTED" : "PREPARED");
				if (length < 0 || (size_t)length >= sizeof(expected))
					continue;
				if (strcmp(content, expected) == 0) {
					*passdb_had_original = passdb;
					*config_had_original = config;
					*is_committed = phase;
					return 1;
				}
			}
		}
	}
	errno = EINVAL;
	return -1;
}

static inline int
samba_config_transaction_restore_file(const char *target_path,
                                      const char *snapshot_path,
                                      const char *restore_path,
                                      int had_original)
{
	struct stat st;
	int saved_errno;

	if (!target_path || !*target_path || !snapshot_path ||
	    !*snapshot_path || !restore_path || !*restore_path) {
		errno = EINVAL;
		return -1;
	}
	if (!had_original) {
		if (config_file_unlink_staged(target_path) != 0 && errno != ENOENT)
			return -1;
		return samba_config_transaction_sync_parent(target_path);
	}
	if (lstat(snapshot_path, &st) != 0)
		return -1;
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid()) {
		errno = EINVAL;
		return -1;
	}
	if (config_file_unlink_staged(restore_path) != 0 && errno != ENOENT)
		return -1;
	if (link(snapshot_path, restore_path) != 0)
		return -1;
	if (rename(restore_path, target_path) != 0) {
		saved_errno = errno ? errno : EIO;
		config_file_unlink_staged(restore_path);
		errno = saved_errno;
		return -1;
	}
	return samba_config_transaction_sync_parent(target_path);
}

static inline int
samba_config_transaction_cleanup(const char *directory)
{
	static const char *const markers[] = { "state.new", "state", NULL };
	static const char *const snapshots[] = {
		"passdb.old", "config.old", "passdb.restore", "config.restore",
		"passwd.old", "group.old", "passwd.restore", "group.restore", NULL
	};
	char path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	int i, result = 0;

	/*
	 * Remove the decision marker before any rollback snapshot. If the process
	 * exits after this point, recovery sees no state and treats remaining
	 * snapshots as cleanup debris. Never delete a snapshot while its marker
	 * still says PREPARED or COMMITTED.
	 */
	for (i = 0; markers[i] != NULL; ++i) {
		if (samba_config_transaction_make_path(path, sizeof(path),
						       directory, markers[i]) != 0)
			return -1;
		if (config_file_unlink_staged(path) != 0 && errno != ENOENT)
			return -1;
	}
	/* Never retire rollback snapshots until marker removal is durable. */
	if (samba_config_transaction_sync_directory(directory) != 0)
		return -1;

	for (i = 0; snapshots[i] != NULL; ++i) {
		if (samba_config_transaction_make_path(path, sizeof(path),
						       directory, snapshots[i]) != 0)
			return -1;
		if (config_file_unlink_staged(path) != 0 && errno != ENOENT)
			result = -1;
	}
	if (result != 0)
		return -1;
	if (samba_config_transaction_sync_directory(directory) != 0)
		return -1;
	if (rmdir(directory) != 0 && errno != ENOENT)
		return -1;
	return samba_config_transaction_sync_parent(directory);
}

/*
 * PREPARED is published after both snapshots and before either live rename.
 * Recovery is idempotent: snapshots remain until both original files return.
 */
static inline int
samba_config_transaction_recover(const char *directory,
                                 const char *passdb_path,
                                 const char *config_path)
{
	struct stat st;
	char passdb_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char passdb_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	int passdb_had_original, config_had_original, is_committed;
	int state_result;

	if (!directory || !*directory || !passdb_path || !*passdb_path ||
	    !config_path || !*config_path) {
		errno = EINVAL;
		return -1;
	}
	if (lstat(directory, &st) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 0777) != 0700) {
		errno = EINVAL;
		return -1;
	}
	state_result = samba_config_transaction_read_state(directory,
			&passdb_had_original, &config_had_original, &is_committed);
	if (state_result < 0)
		return -1;
	if (state_result == 0)
		return samba_config_transaction_cleanup(directory);

	if (!is_committed) {
		if (samba_config_transaction_make_path(passdb_snapshot,
				sizeof(passdb_snapshot), directory, "passdb.old") != 0 ||
		    samba_config_transaction_make_path(config_snapshot,
				sizeof(config_snapshot), directory, "config.old") != 0 ||
		    samba_config_transaction_make_path(passdb_restore,
				sizeof(passdb_restore), directory, "passdb.restore") != 0 ||
		    samba_config_transaction_make_path(config_restore,
				sizeof(config_restore), directory, "config.restore") != 0)
			return -1;
		if (samba_config_transaction_restore_file(passdb_path,
				passdb_snapshot, passdb_restore,
				passdb_had_original) != 0)
			return -1;
		if (samba_config_transaction_restore_file(config_path,
				config_snapshot, config_restore,
				config_had_original) != 0)
			return -1;
	}
	return samba_config_transaction_cleanup(directory);
}

static inline int
samba_config_transaction_begin(const char *directory,
                               const char *passdb_path,
                               const char *config_path)
{
	char passdb_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	int passdb_had_original = 0, config_had_original = 0;
	int saved_errno;

	if (samba_config_transaction_recover(directory, passdb_path,
					     config_path) != 0)
		return -1;
	if (mkdir(directory, 0700) != 0)
		return -1;
	if (samba_config_transaction_sync_parent(directory) != 0) {
		saved_errno = errno ? errno : EIO;
		rmdir(directory);
		errno = saved_errno;
		return -1;
	}
	if (samba_config_transaction_make_path(passdb_snapshot,
			sizeof(passdb_snapshot), directory, "passdb.old") != 0 ||
	    samba_config_transaction_make_path(config_snapshot,
			sizeof(config_snapshot), directory, "config.old") != 0 ||
	    samba_config_transaction_snapshot(passdb_path, passdb_snapshot,
					      &passdb_had_original) != 0 ||
	    samba_config_transaction_snapshot(config_path, config_snapshot,
					      &config_had_original) != 0 ||
	    samba_config_transaction_write_state(directory, passdb_had_original,
						 config_had_original, "PREPARED") != 0) {
		saved_errno = errno ? errno : EIO;
		samba_config_transaction_cleanup(directory);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

/* Return 1 when COMMITTED cleanup remains, 0 when completely cleaned. */
static inline int
samba_config_transaction_commit(const char *directory,
                                const char *passdb_path,
                                const char *config_path)
{
	int passdb_had_original, config_had_original, is_committed;
	int state_result;

	if (samba_config_transaction_sync_parent(passdb_path) != 0 ||
	    samba_config_transaction_sync_parent(config_path) != 0)
		return -1;
	state_result = samba_config_transaction_read_state(directory,
			&passdb_had_original, &config_had_original, &is_committed);
	if (state_result != 1 || is_committed) {
		if (state_result == 0)
			errno = EINVAL;
		return -1;
	}
	if (samba_config_transaction_write_state(directory,
			passdb_had_original, config_had_original,
			"COMMITTED") != 0)
		return -1;
	return samba_config_transaction_cleanup(directory) == 0 ? 0 : 1;
}

static inline int
samba_config_transaction_abort(const char *directory,
                               const char *passdb_path,
                               const char *config_path)
{
	return samba_config_transaction_recover(directory, passdb_path,
						 config_path);
}


/*
 * V2 journals include the Unix account database. A Samba refresh must never
 * leave /etc/passwd or /etc/group from a different credential generation
 * when passdb creation or smb.conf publication fails.
 */
static inline int
samba_config_transaction_write_state_with_accounts(
	const char *directory, int passdb_had_original,
	int config_had_original, int passwd_had_original,
	int group_had_original, const char *phase)
{
	char state_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char next_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char content[160];
	size_t offset;
	unsigned int interruptions = 0;
	int fd, length, saved_errno;
	ssize_t written;

	if (!phase || (strcmp(phase, "PREPARED") != 0 &&
		       strcmp(phase, "COMMITTED") != 0) ||
	    samba_config_transaction_make_path(state_path, sizeof(state_path),
						directory, "state") != 0 ||
	    samba_config_transaction_make_path(next_path, sizeof(next_path),
						directory, "state.new") != 0)
		return -1;

	length = snprintf(content, sizeof(content),
			  "PADAVAN_SAMBA_CONFIG_TXN_V2\nPASSDB=%d\nCONFIG=%d\nPASSWD=%d\nGROUP=%d\n%s\n",
			  passdb_had_original ? 1 : 0,
			  config_had_original ? 1 : 0,
			  passwd_had_original ? 1 : 0,
			  group_had_original ? 1 : 0, phase);
	if (length < 0 || (size_t)length >= sizeof(content)) {
		errno = EOVERFLOW;
		return -1;
	}
	if (config_file_unlink_staged(next_path) != 0 && errno != ENOENT)
		return -1;
	fd = open(next_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0600) != 0)
		goto failed;
	offset = 0;
	while (offset < (size_t)length) {
		written = SAMBA_CONFIG_TRANSACTION_WRITE(fd, content + offset,
						 (size_t)length - offset);
		if (written < 0 && rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (written <= 0) {
			if (written == 0)
				errno = EIO;
			goto failed;
		}
		offset += (size_t)written;
		rc_io_retry_progress(&interruptions);
	}
	if (config_file_sync_fd(fd) != 0)
		goto failed;
	if (close(fd) != 0) {
		saved_errno = errno ? errno : EIO;
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}
	if (rename(next_path, state_path) != 0) {
		saved_errno = errno ? errno : EIO;
		config_file_unlink_staged(next_path);
		errno = saved_errno;
		return -1;
	}
	return samba_config_transaction_sync_directory(directory);

failed:
	saved_errno = errno ? errno : EIO;
	close(fd);
	config_file_unlink_staged(next_path);
	errno = saved_errno;
	return -1;
}

/*
 * Read both journal generations. V1 is deliberately reported as not tracking
 * account files; callers may hand it to the legacy two-file recovery path.
 */
static inline int
samba_config_transaction_read_state_with_accounts(
	const char *directory, int *passdb_had_original,
	int *config_had_original, int *passwd_had_original,
	int *group_had_original, int *tracks_accounts, int *is_committed)
{
	char state_path[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char content[160], expected[160];
	struct stat st;
	size_t offset;
	unsigned int interruptions = 0;
	int fd, flags = O_RDONLY;
	int passdb, config, passwd, group, phase, length;
	ssize_t count;

	if (!passdb_had_original || !config_had_original ||
	    !passwd_had_original || !group_had_original ||
	    !tracks_accounts || !is_committed ||
	    samba_config_transaction_make_path(state_path, sizeof(state_path),
						directory, "state") != 0) {
		errno = EINVAL;
		return -1;
	}
#ifndef O_NOFOLLOW
	errno = ENOTSUP;
	return -1;
#else
	flags |= O_NOFOLLOW;
#endif
	fd = open(state_path, flags);
	if (fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (fstat(fd, &st) != 0) {
		int saved_errno = errno ? errno : EIO;
		close(fd);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 0077) != 0) {
		close(fd);
		errno = EINVAL;
		return -1;
	}
	offset = 0;
	while (offset < sizeof(content) - 1) {
		count = SAMBA_CONFIG_TRANSACTION_READ(fd, content + offset,
					      sizeof(content) - 1 - offset);
		if (count < 0 && rc_io_retry_on_eintr(errno, &interruptions))
			continue;
		if (count < 0) {
			int saved_errno = errno ? errno : EIO;
			close(fd);
			errno = saved_errno;
			return -1;
		}
		if (count == 0)
			break;
		offset += (size_t)count;
		rc_io_retry_progress(&interruptions);
	}
	if (offset == sizeof(content) - 1) {
		char extra;
		interruptions = 0;
		do {
			count = SAMBA_CONFIG_TRANSACTION_READ(fd, &extra, 1);
		} while (count < 0 && rc_io_retry_on_eintr(errno, &interruptions));
		if (count != 0) {
			int saved_errno = count < 0 ? (errno ? errno : EIO) : EINVAL;
			close(fd);
			errno = saved_errno;
			return -1;
		}
	}
	if (close(fd) != 0)
		return -1;
	content[offset] = '\0';

	for (passdb = 0; passdb <= 1; ++passdb) {
		for (config = 0; config <= 1; ++config) {
			for (passwd = 0; passwd <= 1; ++passwd) {
				for (group = 0; group <= 1; ++group) {
					for (phase = 0; phase <= 1; ++phase) {
						length = snprintf(expected, sizeof(expected),
								  "PADAVAN_SAMBA_CONFIG_TXN_V2\nPASSDB=%d\nCONFIG=%d\nPASSWD=%d\nGROUP=%d\n%s\n",
								  passdb, config, passwd, group,
								  phase ? "COMMITTED" : "PREPARED");
						if (length > 0 && (size_t)length < sizeof(expected) &&
						    strcmp(content, expected) == 0) {
							*passdb_had_original = passdb;
							*config_had_original = config;
							*passwd_had_original = passwd;
							*group_had_original = group;
							*tracks_accounts = 1;
							*is_committed = phase;
							return 1;
						}
					}
				}
			}
		}
	}

	/* Accept the exact V1 layout for crash recovery across upgrades. */
	for (passdb = 0; passdb <= 1; ++passdb) {
		for (config = 0; config <= 1; ++config) {
			for (phase = 0; phase <= 1; ++phase) {
				length = snprintf(expected, sizeof(expected),
						  "PADAVAN_SAMBA_CONFIG_TXN_V1\nPASSDB=%d\nCONFIG=%d\n%s\n",
						  passdb, config,
						  phase ? "COMMITTED" : "PREPARED");
				if (length > 0 && (size_t)length < sizeof(expected) &&
				    strcmp(content, expected) == 0) {
					*passdb_had_original = passdb;
					*config_had_original = config;
					*passwd_had_original = 0;
					*group_had_original = 0;
					*tracks_accounts = 0;
					*is_committed = phase;
					return 1;
				}
			}
		}
	}
	errno = EINVAL;
	return -1;
}

/* fsync an optional root-owned account/configuration file without following
 * symlinks. The file may be absent on a first-boot/minimal-account image. */
static inline int
samba_config_transaction_sync_regular_file(const char *path)
{
	struct stat before, after;
	int fd, flags = O_RDWR, saved_errno;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}
	if (lstat(path, &before) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (!S_ISREG(before.st_mode) || before.st_uid != geteuid() ||
	    (before.st_mode & 0022) != 0) {
		errno = EACCES;
		return -1;
	}
#ifndef O_NOFOLLOW
	errno = ENOTSUP;
	return -1;
#else
	flags |= O_NOFOLLOW;
#endif
	fd = open(path, flags);
	if (fd < 0)
		return -1;
	if (fstat(fd, &after) != 0)
		goto failed;
	if (!S_ISREG(after.st_mode) || after.st_uid != geteuid() ||
	    (after.st_mode & 0022) != 0 ||
	    before.st_dev != after.st_dev || before.st_ino != after.st_ino) {
		errno = EACCES;
		goto failed;
	}
	if (config_file_sync_fd(fd) != 0)
		goto failed;
	if (close(fd) != 0)
		return -1;
	return 0;

failed:
	saved_errno = errno ? errno : EIO;
	close(fd);
	errno = saved_errno;
	return -1;
}

static inline int
samba_config_transaction_recover_with_accounts(
	const char *directory, const char *passdb_path, const char *config_path,
	const char *passwd_path, const char *group_path)
{
	struct stat st;
	char passdb_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char passwd_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char group_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char passdb_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char passwd_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char group_restore[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	int passdb_had_original, config_had_original;
	int passwd_had_original, group_had_original;
	int tracks_accounts, is_committed, state_result;

	if (!directory || !*directory || !passdb_path || !*passdb_path ||
	    !config_path || !*config_path || !passwd_path || !*passwd_path ||
	    !group_path || !*group_path) {
		errno = EINVAL;
		return -1;
	}
	if (lstat(directory, &st) != 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (!S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 0777) != 0700) {
		errno = EINVAL;
		return -1;
	}
	state_result = samba_config_transaction_read_state_with_accounts(
		directory, &passdb_had_original, &config_had_original,
		&passwd_had_original, &group_had_original,
		&tracks_accounts, &is_committed);
	if (state_result < 0)
		return -1;
	if (state_result == 0)
		return samba_config_transaction_cleanup(directory);
	if (!tracks_accounts)
		return samba_config_transaction_recover(
			directory, passdb_path, config_path);

	if (!is_committed) {
		if (samba_config_transaction_make_path(passdb_snapshot,
				sizeof(passdb_snapshot), directory, "passdb.old") != 0 ||
		    samba_config_transaction_make_path(config_snapshot,
				sizeof(config_snapshot), directory, "config.old") != 0 ||
		    samba_config_transaction_make_path(passwd_snapshot,
				sizeof(passwd_snapshot), directory, "passwd.old") != 0 ||
		    samba_config_transaction_make_path(group_snapshot,
				sizeof(group_snapshot), directory, "group.old") != 0 ||
		    samba_config_transaction_make_path(passdb_restore,
				sizeof(passdb_restore), directory, "passdb.restore") != 0 ||
		    samba_config_transaction_make_path(config_restore,
				sizeof(config_restore), directory, "config.restore") != 0 ||
		    samba_config_transaction_make_path(passwd_restore,
				sizeof(passwd_restore), directory, "passwd.restore") != 0 ||
		    samba_config_transaction_make_path(group_restore,
				sizeof(group_restore), directory, "group.restore") != 0)
			return -1;

		/* Reverse publication order: configuration, passdb, group, passwd. */
		if (samba_config_transaction_restore_file(
				config_path, config_snapshot, config_restore,
				config_had_original) != 0 ||
		    samba_config_transaction_restore_file(
				passdb_path, passdb_snapshot, passdb_restore,
				passdb_had_original) != 0 ||
		    samba_config_transaction_restore_file(
				group_path, group_snapshot, group_restore,
				group_had_original) != 0 ||
		    samba_config_transaction_restore_file(
				passwd_path, passwd_snapshot, passwd_restore,
				passwd_had_original) != 0)
			return -1;
	}
	return samba_config_transaction_cleanup(directory);
}

static inline int
samba_config_transaction_begin_with_accounts(
	const char *directory, const char *passdb_path, const char *config_path,
	const char *passwd_path, const char *group_path)
{
	char passdb_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char config_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char passwd_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	char group_snapshot[SAMBA_CONFIG_TRANSACTION_PATH_MAX];
	int passdb_had_original = 0, config_had_original = 0;
	int passwd_had_original = 0, group_had_original = 0, saved_errno;

	if (!directory || !*directory || !passdb_path || !*passdb_path ||
	    !config_path || !*config_path || !passwd_path || !*passwd_path ||
	    !group_path || !*group_path) {
		errno = EINVAL;
		return -1;
	}
	if (samba_config_transaction_recover_with_accounts(
		directory, passdb_path, config_path, passwd_path, group_path) != 0)
		return -1;
	if (mkdir(directory, 0700) != 0)
		return -1;
	if (samba_config_transaction_sync_parent(directory) != 0) {
		saved_errno = errno ? errno : EIO;
		rmdir(directory);
		errno = saved_errno;
		return -1;
	}
	if (samba_config_transaction_make_path(passdb_snapshot,
			sizeof(passdb_snapshot), directory, "passdb.old") != 0 ||
	    samba_config_transaction_make_path(config_snapshot,
			sizeof(config_snapshot), directory, "config.old") != 0 ||
	    samba_config_transaction_make_path(passwd_snapshot,
			sizeof(passwd_snapshot), directory, "passwd.old") != 0 ||
	    samba_config_transaction_make_path(group_snapshot,
			sizeof(group_snapshot), directory, "group.old") != 0 ||
	    samba_config_transaction_snapshot(passdb_path, passdb_snapshot,
					      &passdb_had_original) != 0 ||
	    samba_config_transaction_snapshot(config_path, config_snapshot,
					      &config_had_original) != 0 ||
	    samba_config_transaction_snapshot(passwd_path, passwd_snapshot,
					      &passwd_had_original) != 0 ||
	    samba_config_transaction_snapshot(group_path, group_snapshot,
					      &group_had_original) != 0 ||
	    samba_config_transaction_write_state_with_accounts(
		directory, passdb_had_original, config_had_original,
		passwd_had_original, group_had_original, "PREPARED") != 0) {
		saved_errno = errno ? errno : EIO;
		(void)samba_config_transaction_cleanup(directory);
		errno = saved_errno;
		return -1;
	}
	return 0;
}

static inline int
samba_config_transaction_commit_with_accounts(
	const char *directory, const char *passdb_path, const char *config_path,
	const char *passwd_path, const char *group_path)
{
	int passdb_had_original, config_had_original;
	int passwd_had_original, group_had_original;
	int tracks_accounts, is_committed, state_result;

	state_result = samba_config_transaction_read_state_with_accounts(
		directory, &passdb_had_original, &config_had_original,
		&passwd_had_original, &group_had_original,
		&tracks_accounts, &is_committed);
	if (state_result != 1 || !tracks_accounts || is_committed) {
		if (state_result == 0)
			errno = EINVAL;
		return -1;
	}
	if (samba_config_transaction_sync_file(passdb_path) != 0 &&
	    errno != ENOENT)
		return -1;
	if (samba_config_transaction_sync_regular_file(config_path) != 0 ||
	    samba_config_transaction_sync_regular_file(passwd_path) != 0 ||
	    samba_config_transaction_sync_regular_file(group_path) != 0)
		return -1;
	if (samba_config_transaction_sync_parent(passdb_path) != 0 ||
	    samba_config_transaction_sync_parent(config_path) != 0 ||
	    samba_config_transaction_sync_parent(passwd_path) != 0 ||
	    samba_config_transaction_sync_parent(group_path) != 0)
		return -1;
	if (samba_config_transaction_write_state_with_accounts(
		directory, passdb_had_original, config_had_original,
		passwd_had_original, group_had_original, "COMMITTED") != 0)
		return -1;
	return samba_config_transaction_cleanup(directory) == 0 ? 0 : 1;
}

static inline int
samba_config_transaction_abort_with_accounts(
	const char *directory, const char *passdb_path, const char *config_path,
	const char *passwd_path, const char *group_path)
{
	return samba_config_transaction_recover_with_accounts(
		directory, passdb_path, config_path, passwd_path, group_path);
}

#endif /* PADAVAN_SAMBA_CONFIG_TRANSACTION_H */
