#ifndef PADAVAN_MODEM_NODE_FILE_H
#define PADAVAN_MODEM_NODE_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "modem_node_identity_policy.h"
#include "config_file_sync.h"
#include "rc_io_retry_policy.h"

/*
 * USB hotplug handlers run as root. Their metadata directory must never be
 * a symlink or a directory owned/writable by an untrusted local account.
 */
static int
modem_node_dir_prepare(const char *directory)
{
	struct stat st;

	if (!directory || directory[0] != '/')
		return -1;

	if (mkdir(directory, 0755) != 0 && errno != EEXIST)
		return -1;

	if (lstat(directory, &st) != 0 ||
	    !S_ISDIR(st.st_mode) || st.st_uid != geteuid())
		return -1;

	if ((st.st_mode & 0777) != 0755 && chmod(directory, 0755) != 0)
		return -1;

	if (lstat(directory, &st) != 0 ||
	    !S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
	    (st.st_mode & 0777) != 0755)
		return -1;

	/* Persist the directory entry before publishing per-device identity. */
	return config_file_sync_parent(directory);
}

/* Kernel device names become leaf filenames, never relative paths. */
static int
modem_node_name_is_safe(const char *name)
{
	const unsigned char *p;
	size_t length = 0;

	if (!name || !*name ||
	    !((*name >= 'a' && *name <= 'z') ||
	      (*name >= 'A' && *name <= 'Z')))
		return 0;

	for (p = (const unsigned char *)name; *p; ++p) {
		if (++length > 63)
			return 0;
		if (!((*p >= 'a' && *p <= 'z') ||
		      (*p >= 'A' && *p <= 'Z') ||
		      (*p >= '0' && *p <= '9') ||
		      *p == '_' || *p == '-' || *p == '.'))
			return 0;
	}

	return 1;
}

/*
 * Stage in the verified directory and rename atomically. A pre-existing
 * destination symlink is replaced as a directory entry; its target is never
 * opened or truncated.
 */
static int
modem_node_file_write(const char *directory, const char *name,
		      const char *contents)
{
	char path[PATH_MAX], staging[PATH_MAX];
	size_t length, offset;
	ssize_t written;
	int path_len, staging_len, fd;

	if (!modem_node_name_is_safe(name) || !contents ||
	    modem_node_dir_prepare(directory) != 0)
		return -1;

	path_len = snprintf(path, sizeof(path), "%s/%s", directory, name);
	staging_len = snprintf(staging, sizeof(staging),
			       "%s/.node.XXXXXX", directory);
	if (path_len < 0 || path_len >= (int)sizeof(path) ||
	    staging_len < 0 || staging_len >= (int)sizeof(staging))
		return -1;

	fd = mkstemp(staging);
	if (fd < 0)
		return -1;

	length = strlen(contents);
	offset = 0;
	{
		unsigned int write_retries = 0;

		while (offset < length) {
			written = MODEM_NODE_FILE_WRITE(
				fd, contents + offset, length - offset);
			if (written < 0) {
				if (rc_io_retry_on_eintr(errno, &write_retries))
					continue;
				goto fail;
			}
			if (written == 0) {
				errno = EIO;
				goto fail;
			}
			rc_io_retry_progress(&write_retries);
			offset += (size_t)written;
		}
	}

	if (fchmod(fd, 0644) != 0 || config_file_sync_fd(fd) != 0)
		goto fail;
	if (close(fd) != 0) {
		fd = -1;
		goto fail;
	}
	fd = -1;

	if (rename(staging, path) != 0)
		goto fail;
	if (config_file_sync_parent(path) != 0)
		goto fail;

	return 0;

fail:
	if (fd >= 0)
		close(fd);
	unlink(staging);
	return -1;
}


#ifndef MODEM_NODE_FILE_READ
#define MODEM_NODE_FILE_READ read
#endif

#ifndef MODEM_NODE_FILE_WRITE
#define MODEM_NODE_FILE_WRITE write
#endif

#ifndef O_NOFOLLOW
#error "USB modem node metadata reads require O_NOFOLLOW support"
#endif
#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif

static int
modem_node_file_parse_identity_ex(char *contents, size_t length, int *devnum,
			  char *port_id_out, size_t port_id_size,
			  int *preferred_out)
{
	char port_id[64];
	char *line, *newline, *value, *cursor, *end;
	size_t offset = 0, port_length;
	long parsed_devnum;
	int have_pref = 0, have_devnum = 0, have_port_id = 0;
	int result_devnum = 0, result_preferred = 0;

	if (preferred_out)
		*preferred_out = 0;
	if (!devnum || !port_id_out || port_id_size == 0)
		return EINVAL;
	*devnum = 0;
	port_id_out[0] = '\0';
	if (!contents || length == 0 || length >= 128 ||
	    memchr(contents, '\0', length) != NULL ||
	    contents[length - 1] != '\n')
		return EINVAL;
	contents[length] = '\0';
	while (offset < length) {
		line = contents + offset;
		newline = memchr(line, '\n', length - offset);
		if (!newline)
			return EINVAL;
		*newline = '\0';
		if (!line[0])
			return EINVAL;
		if (strncmp(line, "pref=", 5) == 0) {
			if (have_pref || (strcmp(line + 5, "0") != 0 &&
					  strcmp(line + 5, "1") != 0))
				return EINVAL;
			result_preferred = line[5] == '1';
			have_pref = 1;
		} else if (strncmp(line, "devnum=", 7) == 0) {
			if (have_devnum)
				return EINVAL;
			value = line + 7;
			if (!value[0])
				return EINVAL;
			for (cursor = value; *cursor; ++cursor)
				if (*cursor < '0' || *cursor > '9')
					return EINVAL;
			errno = 0;
			parsed_devnum = strtol(value, &end, 10);
			if (errno == ERANGE || *end != '\0' ||
			    parsed_devnum < 1 || parsed_devnum > 127)
				return EINVAL;
			result_devnum = (int)parsed_devnum;
			have_devnum = 1;
		} else if (strncmp(line, "portid=", 7) == 0) {
			if (have_port_id)
				return EINVAL;
			value = line + 7;
			port_length = strlen(value);
			if (port_length == 0 || port_length >= sizeof(port_id))
				return EINVAL;
			for (cursor = value; *cursor; ++cursor)
				if (!((*cursor >= 'a' && *cursor <= 'z') ||
				      (*cursor >= 'A' && *cursor <= 'Z') ||
				      (*cursor >= '0' && *cursor <= '9') ||
				      *cursor == '-' || *cursor == '.' ||
				      *cursor == '_'))
					return EINVAL;
			memcpy(port_id, value, port_length + 1);
			have_port_id = 1;
		} else {
			return EINVAL;
		}
		offset = (size_t)(newline - contents) + 1;
	}
	if (!have_pref || !have_devnum || !have_port_id ||
	    !modem_node_usb_identity_is_valid(port_id, result_devnum))
		return EINVAL;
	if (port_length >= port_id_size)
		return ENAMETOOLONG;

	*devnum = result_devnum;
	memcpy(port_id_out, port_id, port_length + 1);
	if (preferred_out)
		*preferred_out = result_preferred;
	return 0;
}static int
modem_node_file_parse_identity(char *contents, size_t length, int *devnum,
			       char *port_id_out, size_t port_id_size)
{
	return modem_node_file_parse_identity_ex(contents, length, devnum,
						 port_id_out, port_id_size, NULL);
}

/* Pin the root-managed metadata directory and return both identity components. */
/*
 * Bound consecutive interruptions across the metadata read and its
 * trailing-byte probe. Successful data progress starts a fresh retry window.
 */
static ssize_t
modem_node_file_read_with_retry(int fd, void *buffer, size_t length,
				 unsigned int *retry_count)
{
	ssize_t count;

	if (!retry_count) {
		errno = EINVAL;
		return -1;
	}
	for (;;) {
		count = MODEM_NODE_FILE_READ(fd, buffer, length);
		if (count < 0) {
			if (rc_io_retry_on_eintr(errno, retry_count))
				continue;
			return -1;
		}
		if (count > 0)
			rc_io_retry_progress(retry_count);
		return count;
	}
}

static int
modem_node_file_read_identity_ex(const char *directory, const char *name,
			 int *devnum, char *port_id, size_t port_id_size,
			 int *preferred_out)
{
	char path[PATH_MAX], leaf[PATH_MAX], buffer[128], extra;
	struct stat directory_stat, file_stat;
	int path_length, directory_fd = -1, fd = -1, status = 0;
	size_t used = 0;
	unsigned int read_retries = 0;
	ssize_t count;

	if (preferred_out)
		*preferred_out = 0;
	if (devnum)
		*devnum = 0;
	if (port_id && port_id_size > 0)
		port_id[0] = '\0';
	if (!devnum || !port_id || port_id_size == 0 ||
	    !directory || directory[0] != '/' ||
	    !modem_node_name_is_safe(name))
		return EINVAL;
	path_length = snprintf(path, sizeof(path), "%s/%s", directory, name);
	if (path_length < 0 || path_length >= (int)sizeof(path))
		return ENAMETOOLONG;
	directory_fd = config_file_open_parent_dir(path, leaf, sizeof(leaf));
	if (directory_fd < 0)
		return errno > 0 ? errno : EIO;
	if (fstat(directory_fd, &directory_stat) != 0) {
		status = errno > 0 ? errno : EIO;
		goto done;
	}
	if (!S_ISDIR(directory_stat.st_mode) ||
	    directory_stat.st_uid != geteuid() ||
	    (directory_stat.st_mode & 0777) != 0755) {
		status = EPERM;
		goto done;
	}
	fd = openat(directory_fd, leaf,
		    O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0) {
		status = errno > 0 ? errno : EIO;
		goto done;
	}
	if (fstat(fd, &file_stat) != 0) {
		status = errno > 0 ? errno : EIO;
		goto done;
	}
	if (!S_ISREG(file_stat.st_mode) || file_stat.st_uid != geteuid() ||
	    (file_stat.st_mode & 07777) != 0644 || file_stat.st_nlink != 1) {
		status = EPERM;
		goto done;
	}
	if (file_stat.st_size <= 0) {
		status = EINVAL;
		goto done;
	}
	if (file_stat.st_size > (off_t)(sizeof(buffer) - 1)) {
		status = EOVERFLOW;
		goto done;
	}
	for (;;) {
		if (used == sizeof(buffer) - 1) {
			count = modem_node_file_read_with_retry(
				fd, &extra, sizeof(extra), &read_retries);
			if (count > 0)
				status = EOVERFLOW;
			else if (count < 0)
				status = errno > 0 ? errno : EIO;
			break;
		}
		count = modem_node_file_read_with_retry(
			fd, buffer + used, sizeof(buffer) - 1 - used, &read_retries);
		if (count < 0) {
			status = errno > 0 ? errno : EIO;
			break;
		}
		if (count == 0)
			break;
		used += (size_t)count;
	}
	if (status == 0) {
		if (preferred_out)
			status = modem_node_file_parse_identity_ex(
				buffer, used, devnum, port_id, port_id_size,
				preferred_out);
		else
			status = modem_node_file_parse_identity(
				buffer, used, devnum, port_id, port_id_size);
	}
done:
	if (fd >= 0 && close(fd) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	if (directory_fd >= 0 && close(directory_fd) != 0 && status == 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0) {
		*devnum = 0;
		port_id[0] = '\0';
		if (preferred_out)
			*preferred_out = 0;
	}
	return status;
}static int
modem_node_file_read_identity(const char *directory, const char *name,
			      int *devnum, char *port_id, size_t port_id_size)
{
	return modem_node_file_read_identity_ex(directory, name, devnum,
						port_id, port_id_size, NULL);
}

/* Return the complete validated identity and preference for legacy selectors. */
static int
modem_node_file_read_node_info(const char *directory, const char *name,
			       int *devnum, int *preferred_out)
{
	char port_id[64];

	if (!preferred_out) {
		if (devnum)
			*devnum = 0;
		return EINVAL;
	}
	*preferred_out = 0;
	return modem_node_file_read_identity_ex(directory, name, devnum,
						port_id, sizeof(port_id),
						preferred_out);
}


static int
modem_node_file_read_devnum(const char *directory, const char *name, int *devnum)
{
	char port_id[64];

	return modem_node_file_read_identity(directory, name, devnum,
					     port_id, sizeof(port_id));
}

static int
modem_node_file_remove(const char *directory, const char *name)
{
	char path[PATH_MAX];
	int path_len;

	if (!modem_node_name_is_safe(name) ||
	    modem_node_dir_prepare(directory) != 0)
		return -1;

	path_len = snprintf(path, sizeof(path), "%s/%s", directory, name);
	if (path_len < 0 || path_len >= (int)sizeof(path))
		return -1;

	if (unlink(path) == 0)
		return config_file_sync_parent(path);
	if (errno == ENOENT)
		return 0;

	return -1;
}


typedef int (*modem_node_file_writer_fn)(const char *, const char *, const char *);
typedef int (*modem_node_file_remover_fn)(const char *, const char *);

/*
 * A failed NDIS metadata replacement must not leave the previous interface
 * identity behind: Linux may reuse wwanX/wethX for another USB device.
 * Return -2 when cleanup also fails so the caller can flag residual stale state.
 */
static int
modem_node_file_publish_with_cleanup(const char *directory, const char *name,
				     const char *contents, int contents_valid,
				     modem_node_file_writer_fn write_fn,
				     modem_node_file_remover_fn remove_fn)
{
	if (!modem_node_name_is_safe(name) || !remove_fn)
		return -1;

	if (contents_valid && contents && write_fn &&
	    write_fn(directory, name, contents) == 0)
		return 0;

	return remove_fn(directory, name) == 0 ? -1 : -2;
}

static int
modem_node_file_publish_identity(const char *directory, const char *name,
				 const char *contents, int contents_valid)
{
	return modem_node_file_publish_with_cleanup(directory, name, contents,
					    contents_valid,
					    modem_node_file_write,
					    modem_node_file_remove);
}

#endif /* PADAVAN_MODEM_NODE_FILE_H */
