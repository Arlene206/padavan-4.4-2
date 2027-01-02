#ifndef MINIDLNA_CONFIG_FILE_H
#define MINIDLNA_CONFIG_FILE_H

#include "config_file_sync.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

struct minidlna_config_values {
	const char *interface_name;
	int notify_interval;
	const char *media_source1;
	const char *media_source2;
	const char *media_source3;
	int root_container;
	int force_sort;
	const char *friendly_name;
	const char *database_dir;
};

static int
minidlna_config_printf(FILE *stream, const char *format, ...)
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

static int
minidlna_config_write(FILE *stream,
		      const struct minidlna_config_values *values)
{
	const char *root_container = NULL;
	int status;

	if (stream == NULL || values == NULL ||
	    values->interface_name == NULL ||
	    values->media_source1 == NULL ||
	    values->media_source2 == NULL ||
	    values->media_source3 == NULL ||
	    values->friendly_name == NULL ||
	    values->database_dir == NULL)
		return EINVAL;

	status = minidlna_config_printf(stream, "port=%d\n", 8200);
	if (status == 0)
		status = minidlna_config_printf(stream, "network_interface=%s\n",
						values->interface_name);
	if (status == 0)
		status = minidlna_config_printf(stream, "notify_interval=%d\n",
						values->notify_interval);
	if (status != 0)
		return status;

	if (*values->media_source1) {
		status = minidlna_config_printf(stream, "media_dir=%s\n",
						values->media_source1);
		if (status != 0)
			return status;
	}
	if (*values->media_source2) {
		status = minidlna_config_printf(stream, "media_dir=%s\n",
						values->media_source2);
		if (status != 0)
			return status;
	}
	if (*values->media_source3) {
		status = minidlna_config_printf(stream, "media_dir=%s\n",
						values->media_source3);
		if (status != 0)
			return status;
	}

	status = minidlna_config_printf(stream, "merge_media_dirs=%s\n", "no");
	if (status != 0)
		return status;

	/* Removable media is untrusted: serve it without retaining root privileges. */
	status = minidlna_config_printf(stream, "user=%s\n", "nobody");
	if (status != 0)
		return status;

	switch (values->root_container) {
	case 1:
		root_container = "B";
		break;
	case 2:
		root_container = "M";
		break;
	case 3:
		root_container = "V";
		break;
	case 4:
		root_container = "P";
		break;
	default:
		break;
	}
	if (root_container != NULL) {
		status = minidlna_config_printf(stream, "root_container=%s\n",
						root_container);
		if (status != 0)
			return status;
	}
	if (values->force_sort > 0) {
		status = minidlna_config_printf(stream,
			"force_sort_criteria=%s\n",
			"+upnp:class,+upnp:originalTrackNumber,+dc:title");
		if (status != 0)
			return status;
	}

	status = minidlna_config_printf(stream, "friendly_name=%s\n",
					values->friendly_name);
	if (status == 0)
		status = minidlna_config_printf(stream, "db_dir=%s\n",
						values->database_dir);
	if (status == 0)
		status = minidlna_config_printf(stream, "log_dir=%s\n",
						values->database_dir);
	if (status == 0)
		status = minidlna_config_printf(stream,
			"album_art_names=%s\n",
			"Cover.jpg/cover.jpg/AlbumArtSmall.jpg/albumartsmall.jpg/AlbumArt.jpg/albumart.jpg/Album.jpg/album.jpg/Folder.jpg/folder.jpg/Thumb.jpg/thumb.jpg");
	if (status == 0)
		status = minidlna_config_printf(stream, "wide_links=%s\n", "no");
	if (status == 0)
		status = minidlna_config_printf(stream, "inotify=%s\n", "yes");
	if (status == 0)
		status = minidlna_config_printf(stream, "enable_tivo=%s\n", "no");
	if (status == 0)
		status = minidlna_config_printf(stream, "strict_dlna=%s\n", "no");
	if (status == 0)
		status = minidlna_config_printf(stream, "model_number=%d\n", 1);

	return status;
}

static int
minidlna_config_text_is_safe(const char *value)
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


static int
minidlna_config_values_are_safe(const struct minidlna_config_values *values)
{
	return values != NULL &&
		minidlna_config_text_is_safe(values->interface_name) &&
		minidlna_config_text_is_safe(values->media_source1) &&
		minidlna_config_text_is_safe(values->media_source2) &&
		minidlna_config_text_is_safe(values->media_source3) &&
		minidlna_config_text_is_safe(values->friendly_name) &&
		minidlna_config_text_is_safe(values->database_dir);
}


/* Publish through a pinned parent directory so path replacement cannot
 * redirect the staged write or final rename through a symlink.
 */
static int
minidlna_config_publish(const char *path,
			const struct minidlna_config_values *values)
{
	char target_name[PATH_MAX], stage_name[64];
	FILE *output = NULL;
	int directory_fd = -1, fd = -1, stage_created = 0, status = 0;
	if (path == NULL || path[0] == '\0' ||
	    !minidlna_config_values_are_safe(values))
		return EINVAL;
	directory_fd = config_file_open_parent_dir(path, target_name,
						    sizeof(target_name));
	if (directory_fd < 0)
		return errno ? errno : EIO;
	fd = config_file_create_staged_at(directory_fd, stage_name,
					  sizeof(stage_name));
	if (fd < 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	stage_created = 1;
	/* start-stop-daemon already dropped to nobody before minidlnad opens this file. */
	if (fchmod(fd, 0644) != 0) {
		status = errno ? errno : EIO;
		goto out;
	}
	output = fdopen(fd, "w");
	if (output == NULL) {
		status = errno ? errno : EIO;
		goto out;
	}
	fd = -1;
	status = minidlna_config_write(output, values);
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

#endif /* MINIDLNA_CONFIG_FILE_H */
