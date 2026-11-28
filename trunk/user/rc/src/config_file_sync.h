#ifndef PADAVAN_CONFIG_FILE_SYNC_H
#define PADAVAN_CONFIG_FILE_SYNC_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <string.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#include <unistd.h>

/* Permit deterministic syscall fault injection in host tests without wrapping. */
#ifndef CONFIG_FILE_SYNC_FSYNC
#define CONFIG_FILE_SYNC_FSYNC(fd) fsync(fd)
#endif
#ifndef CONFIG_FILE_SYNC_UNLINK
#define CONFIG_FILE_SYNC_UNLINK(path) unlink(path)
#endif

/* Retry transient interruption without treating it as a durability success. */
#define CONFIG_FILE_SYNC_MAX_EINTR_RETRIES 8U
#define CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES 8U

static inline int
config_file_unlink_staged(const char *path)
{
	unsigned int interruptions = 0;

	if (!path || !path[0]) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		if (CONFIG_FILE_SYNC_UNLINK(path) == 0 || errno == ENOENT)
			return 0;
		if (errno != EINTR ||
		    interruptions >= CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES)
			return -1;
		++interruptions;
	}
}

static inline int
config_file_sync_fd(int fd)
{
	unsigned int interruptions = 0;
	int status;

	for (;;) {
		errno = 0;
		status = CONFIG_FILE_SYNC_FSYNC(fd);
		if (status == 0 || errno != EINTR)
			return status;
		if (interruptions >= CONFIG_FILE_SYNC_MAX_EINTR_RETRIES)
			return status;
		++interruptions;
	}
}

/*
 * Resolve every parent component without following symlinks. Keep the returned
 * directory descriptor open while staging and publishing so later path changes
 * cannot redirect a privileged write to another directory.
 */
static inline int
config_file_open_parent_dir(const char *target_path, char *target_name,
                            size_t target_name_size)
{
	char path_copy[PATH_MAX];
	char *cursor, *component;
	size_t path_length, name_length;
	int directory_fd = -1;
	int next_fd;
	int saved_errno;

	if (!target_path || !target_path[0] || !target_name ||
	    target_name_size == 0) {
		errno = EINVAL;
		return -1;
	}
	path_length = strlen(target_path);
	if (path_length >= sizeof(path_copy)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	memcpy(path_copy, target_path, path_length + 1);

#if !defined(O_DIRECTORY) || !defined(O_NOFOLLOW)
	errno = ENOTSUP;
	return -1;
#else
	directory_fd = open(path_copy[0] == '/' ? "/" : ".",
			    O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
#endif
	if (directory_fd < 0)
		return -1;

	cursor = path_copy;
	if (*cursor == '/') {
		while (*cursor == '/')
			++cursor;
	}
	for (;;) {
		while (*cursor == '/')
			++cursor;
		if (*cursor == '\0') {
			errno = EINVAL;
			goto failed;
		}
		component = cursor;
		while (*cursor != '\0' && *cursor != '/')
			++cursor;
		if (*cursor == '\0') {
			if (strcmp(component, ".") == 0 ||
			    strcmp(component, "..") == 0) {
				errno = EINVAL;
				goto failed;
			}
			name_length = strlen(component);
			if (name_length >= target_name_size) {
				errno = ENAMETOOLONG;
				goto failed;
			}
			memcpy(target_name, component, name_length + 1);
			return directory_fd;
		}

		*cursor++ = '\0';
		while (*cursor == '/')
			++cursor;
		if (*cursor == '\0') {
			errno = EINVAL;
			goto failed;
		}
		if (strcmp(component, ".") == 0)
			continue;

		next_fd = openat(directory_fd, component,
				 O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (next_fd < 0)
			goto failed;
		if (close(directory_fd) != 0) {
			saved_errno = errno ? errno : EIO;
			(void)close(next_fd);
			errno = saved_errno;
			return -1;
		}
		directory_fd = next_fd;
	}

failed:
	saved_errno = errno ? errno : EIO;
	(void)close(directory_fd);
	errno = saved_errno;
	return -1;
}

/*
 * fsync(file) does not persist the directory entry installed by rename().
 * Sync the pinned containing directory after publishing a generated file.
 */
static inline int
config_file_sync_parent(const char *target_path)
{
	char target_name[PATH_MAX];
	int directory_fd;
	int status;
	int saved_errno;

	directory_fd = config_file_open_parent_dir(
		target_path, target_name, sizeof(target_name));
	if (directory_fd < 0)
		return -1;

	status = config_file_sync_fd(directory_fd);
	saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
	if (close(directory_fd) != 0 && status == 0) {
		status = -1;
		saved_errno = errno ? errno : EIO;
	}
	if (status != 0) {
		errno = saved_errno;
		return -1;
	}
	return 0;
}

#endif /* PADAVAN_CONFIG_FILE_SYNC_H */
