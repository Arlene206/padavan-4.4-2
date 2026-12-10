#ifndef FIREFLY_CONFIG_FILE_H
#define FIREFLY_CONFIG_FILE_H

#include "config_file_sync.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/*
 * Firefly creates its private config directory before publishing the INI.
 * Reject symlinked, foreign-owned or group/world-writable path components
 * so a mkdir(EEXIST) cannot perform writes through a redirected parent.
 */
static inline int
firefly_config_directory_status(const char *path, uid_t expected_owner)
{
	struct stat st;

	if (!path || !path[0])
		return EINVAL;
	if (lstat(path, &st) != 0)
		return errno ? errno : EIO;
	if (!S_ISDIR(st.st_mode))
		return ENOTDIR;
	if (st.st_uid != expected_owner || (st.st_mode & (S_IWGRP | S_IWOTH)))
		return EPERM;
	return 0;
}

static inline int
firefly_config_directory_prepare(const char *parent, const char *path,
                                 uid_t expected_owner)
{
	int status;

	status = firefly_config_directory_status(parent, expected_owner);
	if (status != 0)
		return status;
	if (mkdir(path, 0755) != 0 && errno != EEXIST)
		return errno ? errno : EIO;
	return firefly_config_directory_status(path, expected_owner);
}


struct firefly_config_values {
	const char *link_path;
	const char *username;
	const char *password;
};

static int
firefly_config_printf(FILE *stream, const char *format, ...)
{
	va_list arguments;
	int result;

	errno = 0;
	va_start(arguments, format);
	result = vfprintf(stream, format, arguments);
	va_end(arguments);
	if (result < 0)
		return errno ? errno : EIO;

	return 0;
}

/*
 * Firefly INI comments begin with '#'. Escape both backslashes and hashes
 * only when a value contains a hash, preserving legacy values otherwise.
 */
static int
firefly_config_write_ini_value(FILE *stream, const char *key,
                               const char *value)
{
    const unsigned char *cursor;
    int escape_special_characters;

    if (!stream || !key || !value) {
        errno = EINVAL;
        return EINVAL;
    }

    errno = 0;
    if (fprintf(stream, "%s = ", key) < 0)
        return errno ? errno : EIO;

    escape_special_characters = strchr(value, '#') != NULL;
    cursor = (const unsigned char *)value;
    while (*cursor) {
        if (escape_special_characters &&
            (*cursor == '\\' || *cursor == '#')) {
            errno = 0;
            if (fputc('\\', stream) == EOF)
                return errno ? errno : EIO;
        }
        errno = 0;
        if (fputc((int)*cursor, stream) == EOF)
            return errno ? errno : EIO;
        ++cursor;
    }

    errno = 0;
    if (fputc('\n', stream) == EOF)
        return errno ? errno : EIO;
    return 0;
}


/* Match an INI key name, not merely a same-prefix custom directive. */
static int
firefly_config_line_has_key(const char *line, const char *key)
{
	size_t key_length;

	if (!line || !key || !key[0])
		return 0;
	while (*line == ' ' || *line == '\t')
		line++;
	key_length = strlen(key);
	if (strncmp(line, key, key_length) != 0)
		return 0;
	line += key_length;
	while (*line == ' ' || *line == '\t')
		line++;
	return *line == '=';
}


static int
firefly_config_read_line(FILE *source, char *line, size_t line_size)
{
	size_t length = 0;
	int character;

	if (!source || !line || line_size < 2) {
		errno = EINVAL;
		return -1;
	}

	errno = 0;
	while ((character = fgetc(source)) != EOF) {
		if (character == '\0') {
			errno = EINVAL;
			return -1;
		}
		if (length + 1 >= line_size) {
			errno = EOVERFLOW;
			return -1;
		}
		line[length++] = (char)character;
		if (character == '\n')
			break;
	}

	if (character == EOF && ferror(source)) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	if (length == 0)
		return 0;

	line[length] = '\0';
	return 1;
}


static int
firefly_config_write_existing(FILE *output, FILE *source,
			      const struct firefly_config_values *values)
{
	char line[4096];
	int status, line_status;

	while ((line_status = firefly_config_read_line(
		       source, line, sizeof(line))) > 0) {
		if (firefly_config_line_has_key(line, "web_root"))
			status = firefly_config_printf(output, "web_root = %s\n",
						       "/usr/share/mt-daapd");
		else if (firefly_config_line_has_key(line, "port"))
			status = firefly_config_printf(output, "port = %d\n", 3689);
		else if (firefly_config_line_has_key(line, "runas"))
			status = firefly_config_write_ini_value(output, "runas",
							values->username);
		else if (firefly_config_line_has_key(line, "db_type"))
			status = firefly_config_printf(output, "db_type = %s\n",
						       "sqlite3");
		else if (firefly_config_line_has_key(line, "db_parms"))
			status = firefly_config_printf(output, "db_parms = %s\n",
						       values->link_path);
		else if (firefly_config_line_has_key(line, "plugin_dir"))
			status = firefly_config_printf(output, "plugin_dir = %s\n",
						       "/usr/lib/mt-daapd");
		else
			status = firefly_config_printf(output, "%s", line);

		if (status != 0)
			return status;
	}
	if (line_status < 0)
		return errno ? errno : EIO;

	return 0;
}

static int
firefly_config_write_defaults(FILE *output,
			      const struct firefly_config_values *values)
{
	int status;

	status = firefly_config_printf(output,
		"[general]\n"
		"web_root = %s\n"
		"port = %d\n",
		"/usr/share/mt-daapd", 3689);
	if (status != 0)
		return status;

	status = firefly_config_write_ini_value(
		output, "runas", values->username);
	if (status != 0)
		return status;
	status = firefly_config_write_ini_value(
		output, "admin_pw", values->password);
	if (status != 0)
		return status;

	return firefly_config_printf(output,
		"db_type = %s\n"
		"db_parms = %s\n"
		"logfile = %s/mt-daapd.log\n"
		"servername = %s\n"
		"mp3_dir = %s\n"
		"extensions = %s\n"
		"rescan_interval = %d\n"
		"always_scan = %d\n"
		"scan_type = %d\n"
		"debuglevel = %d\n\n"
		"[scanning]\n"
		"skip_first = %d\n"
		"process_playlists = %d\n"
		"process_itunes = %d\n"
		"process_m3u = %d\n"
		"mp3_tag_codepage = %s\n\n"
		"[plugins]\n"
		"plugin_dir = %s\n\n",
		"sqlite3", values->link_path, values->link_path,
		"Firefly on %h", "/media", ".mp3,.m4a,.m4p,.flac,.alac",
		300, 0, 0, 0, 1, 1, 1, 1, "WINDOWS-1251", "/usr/lib/mt-daapd");
}

static int
firefly_config_text_is_safe(const char *value)
{
	const unsigned char *cursor = (const unsigned char *)value;

	if (!cursor)
		return 0;
	while (*cursor) {
		if (*cursor < 0x20 || *cursor == 0x7f)
			return 0;
		cursor++;
	}
	return 1;
}


/* Publish atomically through a pinned, no-follow parent directory. */
static int
firefly_config_publish(const char *path, const char *source_path,
		       const char *link_path, const char *username,
		       const char *password)
{
	struct firefly_config_values values;
	struct stat source_info;
	char target_name[PATH_MAX], stage_name[64];
	FILE *source = NULL, *output = NULL;
	int directory_fd = -1, source_fd = -1, fd = -1;
	int stage_created = 0, status = 0;
	if (path == NULL || path[0] == '\0' ||
	    !firefly_config_text_is_safe(link_path) ||
	    !firefly_config_text_is_safe(username) ||
	    !firefly_config_text_is_safe(password))
		return EINVAL;
	values.link_path = link_path;
	values.username = username;
	values.password = password;
	directory_fd = config_file_open_parent_dir(path, target_name,
						    sizeof(target_name));
	if (directory_fd < 0)
		return errno ? errno : EIO;
	if (source_path != NULL && source_path[0] != '\0') {
		/* Nonblocking open plus fstat keeps a corrupt FIFO from hanging startup. */
		errno = 0;
		source_fd = open(source_path, O_RDONLY | O_NONBLOCK | O_NOCTTY);
		if (source_fd < 0) {
			if (errno != ENOENT) {
				status = errno ? errno : EIO;
				goto out;
			}
		} else {
			if (fstat(source_fd, &source_info) != 0) {
				status = errno ? errno : EIO;
				goto out;
			}
			if (!S_ISREG(source_info.st_mode)) {
				status = EINVAL;
				goto out;
			}
			source = fdopen(source_fd, "r");
			if (source == NULL) {
				status = errno ? errno : EIO;
				goto out;
			}
			source_fd = -1;
		}
	}
	fd = config_file_create_staged_at(directory_fd, stage_name,
					  sizeof(stage_name));
	if (fd < 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	stage_created = 1;
	if (fchmod(fd, 0600) != 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	output = fdopen(fd, "w");
	if (output == NULL) {
		status = errno ? errno : EIO;
		goto out;
	}
	fd = -1;
	if (source != NULL)
		status = firefly_config_write_existing(output, source, &values);
	else
		status = firefly_config_write_defaults(output, &values);
	if (source != NULL) {
		if (fclose(source) != 0 && status == 0)
			status = errno ? errno : EIO;
		source = NULL;
	}
	if (status == 0) {
		errno = 0;
		if (fflush(output) != 0)
			status = errno ? errno : EIO;
	}
	if (status == 0 && config_file_sync_fd(fileno(output)) != 0)
		status = errno ? errno : EIO;
	if (fclose(output) != 0 && status == 0)
		status = errno ? errno : EIO;
	output = NULL;
	if (status == 0) {
		errno = 0;
		if (renameat(directory_fd, stage_name,
			     directory_fd, target_name) != 0)
			status = errno ? errno : EIO;
		else {
			stage_created = 0;
			if (config_file_sync_fd(directory_fd) != 0)
				status = errno ? errno : EIO;
		}
	}
out:
	if (source != NULL)
		(void)fclose(source);
	if (source_fd >= 0)
		(void)close(source_fd);
	if (output != NULL)
		(void)fclose(output);
	if (fd >= 0)
		(void)close(fd);
	if (stage_created &&
	    config_file_unlink_staged_at(directory_fd, stage_name) != 0 &&
	    status == 0)
		status = errno ? errno : EIO;
	if (directory_fd >= 0 && close(directory_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	return status;
}


/*
 * Read an existing target in preference to the legacy location. stat()
 * follows the final component to preserve the previous existence semantics:
 * a dangling destination symlink is absent and can be replaced using the
 * legacy source. Parent components are still validated and pinned by the
 * publisher before any source is read or any output is staged.
 */
static int
firefly_config_select_source_path(const char *path, const char *legacy_path,
                                  char *source_path, size_t source_path_size)
{
	struct stat target_info;
	const char *selected_path;
	size_t selected_length;

	if (!path || !path[0] || !legacy_path || !legacy_path[0] ||
	    !source_path || source_path_size == 0)
		return EINVAL;

	if (stat(path, &target_info) == 0)
		selected_path = path;
	else if (errno == ENOENT)
		selected_path = legacy_path;
	else
		return errno ? errno : EIO;

	selected_length = strlen(selected_path);
	if (selected_length >= source_path_size)
		return ENAMETOOLONG;
	memcpy(source_path, selected_path, selected_length + 1);
	return 0;
}

/*
 * Remove the old location only after a successful atomic publication. Pin
 * its parent without following symlinks, unlink the leaf with bounded EINTR
 * handling, and sync the directory so a completed migration survives reboot.
 */
static int
firefly_config_remove_legacy_source(const char *legacy_path)
{
	char legacy_name[PATH_MAX];
	int directory_fd, status = 0;

	directory_fd = config_file_open_parent_dir(
		legacy_path, legacy_name, sizeof(legacy_name));
	if (directory_fd < 0)
		return errno ? errno : EIO;

	if (config_file_unlink_staged_at(directory_fd, legacy_name) != 0)
		status = errno ? errno : EIO;
	if (status == 0 && config_file_sync_fd(directory_fd) != 0)
		status = errno ? errno : EIO;
	if (close(directory_fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	return status;
}

/*
 * Import a legacy config as read-only input. Never rename it into the target
 * pathname: the target parent may be a symlink, which is rejected only when
 * the descriptor-relative publisher pins that parent.
 */
static int
firefly_config_publish_with_legacy(const char *path, const char *legacy_path,
                                   const char *link_path, const char *username,
                                   const char *password)
{
	char source_path[PATH_MAX];
	int status;

	status = firefly_config_select_source_path(
		path, legacy_path, source_path, sizeof(source_path));
	if (status != 0)
		return status;

	status = firefly_config_publish(path, source_path, link_path,
				       username, password);
	if (status != 0)
		return status;

	if (strcmp(source_path, legacy_path) == 0)
		return firefly_config_remove_legacy_source(legacy_path);
	return 0;
}

#endif /* FIREFLY_CONFIG_FILE_H */
