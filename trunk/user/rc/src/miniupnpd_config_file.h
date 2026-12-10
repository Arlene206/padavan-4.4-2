#ifndef MINIUPNPD_CONFIG_FILE_H
#define MINIUPNPD_CONFIG_FILE_H

#include "config_file_sync.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef MINIUPNPD_CONFIG_UNLINK
#define MINIUPNPD_CONFIG_UNLINK unlink
#endif

typedef int (*miniupnpd_config_unlink_fn)(const char *);

/* A failed unlink must not erase the only reference to a staged config. */
static int
miniupnpd_config_file_remove_with_unlink(char *path,
                                         miniupnpd_config_unlink_fn unlink_fn)
{
	unsigned int interruptions = 0;
	int saved_errno;

	if (!path || !unlink_fn) {
		errno = EINVAL;
		return -1;
	}
	if (!path[0])
		return 0;

	for (;;) {
		errno = 0;
		if (unlink_fn(path) == 0) {
			path[0] = '\0';
			return 0;
		}
		saved_errno = errno;
		if (saved_errno == ENOENT) {
			path[0] = '\0';
			return 0;
		}
		if (saved_errno != EINTR ||
		    interruptions >= CONFIG_FILE_SYNC_MAX_UNLINK_EINTR_RETRIES) {
			errno = saved_errno ? saved_errno : EIO;
			return -1;
		}
		++interruptions;
	}
}

static int
miniupnpd_config_file_remove(char *path)
{
	return miniupnpd_config_file_remove_with_unlink(path,
		MINIUPNPD_CONFIG_UNLINK);
}

/* Parse checked NVRAM integers without turning backend failures into defaults. */
static int
miniupnpd_config_file_read_integer_status(int api_result, int saved_errno,
                                          const char *value, int default_value,
                                          int minimum, int maximum, int *result)
{
	const unsigned char *cursor;
	char *end;
	long parsed;

	if (!result || minimum > maximum ||
	    default_value < minimum || default_value > maximum)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		*result = default_value;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	cursor = (const unsigned char *)value;
	while (*cursor && isspace(*cursor))
		++cursor;
	if (!*cursor) {
		*result = default_value;
		return 0;
	}
	if (!isdigit(*cursor))
		return EINVAL;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (errno == ERANGE)
		return ERANGE;
	if (end == value)
		return EINVAL;
	cursor = (const unsigned char *)end;
	while (*cursor && isspace(*cursor))
		++cursor;
	if (*cursor || parsed < minimum || parsed > maximum)
		return EINVAL;

	*result = (int)parsed;
	return 0;
}

/* A writer returns zero or an errno value. The target is replaced only after
 * the complete temporary file has been flushed, synced and closed. */
typedef int (*miniupnpd_config_writer_t)(FILE *stream, void *context);

static int
miniupnpd_config_publish(const char *path,
                         miniupnpd_config_writer_t writer,
                         void *context, char **retained_stage_path)
{
	static const char suffix[] = ".tmp.XXXXXX";
	char *temporary_path;
	size_t path_length;
	int fd, status;
	FILE *stream;

	if (!retained_stage_path)
		return EINVAL;
	*retained_stage_path = NULL;
	if (path == NULL || path[0] == '\0' || writer == NULL)
		return EINVAL;

	path_length = strlen(path);
	if (path_length > (size_t)-1 - sizeof(suffix))
		return ENAMETOOLONG;
	temporary_path = (char *)malloc(path_length + sizeof(suffix));
	if (temporary_path == NULL)
		return ENOMEM;
	memcpy(temporary_path, path, path_length);
	memcpy(temporary_path + path_length, suffix, sizeof(suffix));

	fd = mkstemp(temporary_path);
	if (fd < 0) {
		status = errno ? errno : EIO;
		free(temporary_path);
		return status;
	}

	stream = fdopen(fd, "w");
	if (stream == NULL) {
		status = errno ? errno : EIO;
		close(fd);
		goto cleanup;
	}

	status = writer(stream, context);
	if (status < 0)
		status = errno ? errno : EIO;
	if (status == 0 && fflush(stream) != 0)
		status = errno ? errno : EIO;
	if (status == 0 && config_file_sync_fd(fileno(stream)) != 0)
		status = errno ? errno : EIO;
	if (fclose(stream) != 0 && status == 0)
		status = errno ? errno : EIO;

	if (status == 0) {
		if (rename(temporary_path, path) != 0)
			status = errno ? errno : EIO;
		else if (config_file_sync_parent(path) != 0)
			status = errno ? errno : EIO;
	}

cleanup:
	if (status != 0 &&
	    miniupnpd_config_file_remove(temporary_path) != 0) {
		/* Transfer allocation to the caller so it can retry and log it. */
		*retained_stage_path = temporary_path;
		temporary_path = NULL;
	}
	free(temporary_path);
	return status;
}

#endif /* MINIUPNPD_CONFIG_FILE_H */
