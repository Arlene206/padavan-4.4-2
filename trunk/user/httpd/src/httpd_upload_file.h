#ifndef HTTPD_UPLOAD_FILE_H
#define HTTPD_UPLOAD_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef O_NOFOLLOW
#error "O_NOFOLLOW required for safe HTTPD upload file handling"
#endif

/*
 * U-Boot image headers arrive in the multipart receive buffer, whose data
 * pointer is offset by HTTPD_UPLOAD_BOUNDARY_LOOKBEHIND and is not guaranteed
 * to satisfy image_header_t alignment. Decode the wire fields byte-wise so
 * MIPS and other strict-alignment targets never dereference an unaligned
 * image_header_t pointer.
 */
#define HTTPD_UPLOAD_IMAGE_SIZE_OFFSET 12U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET 36U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX 12U
#define HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH (-2)

static inline uint32_t
httpd_upload_read_be32(const unsigned char *bytes)
{
	return ((uint32_t)bytes[0] << 24) |
	       ((uint32_t)bytes[1] << 16) |
	       ((uint32_t)bytes[2] << 8) |
	       (uint32_t)bytes[3];
}

static inline int
httpd_upload_image_header_check(const void *buffer, size_t header_size,
				uint32_t expected_magic, const char *product_id,
				long *file_length)
{
	const unsigned char *bytes = (const unsigned char *)buffer;
	size_t product_id_length;
	uint32_t payload_size;

	if (!bytes || !product_id || !file_length ||
	    header_size < HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET +
			  HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX ||
	    (unsigned long)header_size > (unsigned long)LONG_MAX) {
		errno = EINVAL;
		return -1;
	}
	if (httpd_upload_read_be32(bytes) != expected_magic) {
		errno = EINVAL;
		return -1;
	}

	product_id_length = strlen(product_id);
	if (product_id_length > HTTPD_UPLOAD_IMAGE_PRODUCT_ID_MAX ||
	    memcmp(bytes + HTTPD_UPLOAD_IMAGE_PRODUCT_ID_OFFSET,
		   product_id, product_id_length) != 0) {
		errno = EACCES;
		return HTTPD_UPLOAD_IMAGE_PRODUCT_MISMATCH;
	}

	payload_size = httpd_upload_read_be32(bytes + HTTPD_UPLOAD_IMAGE_SIZE_OFFSET);
	if ((unsigned long)payload_size >
	    (unsigned long)LONG_MAX - (unsigned long)header_size) {
		errno = EOVERFLOW;
		return -1;
	}

	*file_length = (long)payload_size + (long)header_size;
	return 0;
}


/*
 * Retain the complete accepted delimiter, bounded MIME transport padding,
 * and its line terminator across fread() boundaries. The upload handler's
 * 128-byte marker buffer permits a 127-byte marker.
 */
#define HTTPD_UPLOAD_BOUNDARY_MAX_MARKER_LENGTH 127
#define HTTPD_UPLOAD_BOUNDARY_MAX_PADDING 128
/* Closing "--" plus the longest accepted line ending (CRLF). */
#define HTTPD_UPLOAD_BOUNDARY_MAX_SUFFIX_LENGTH 4
#define HTTPD_UPLOAD_BOUNDARY_LOOKBEHIND \
    (HTTPD_UPLOAD_BOUNDARY_MAX_MARKER_LENGTH + \
     HTTPD_UPLOAD_BOUNDARY_MAX_PADDING + \
     HTTPD_UPLOAD_BOUNDARY_MAX_SUFFIX_LENGTH)

static inline char *
httpd_upload_find_multipart_boundary(char *buffer, size_t buffer_length,
                                     const char *marker)
{
    size_t marker_length, offset, suffix, remaining, padding;

    if (!buffer || !marker || !*marker)
        return NULL;

    marker_length = strlen(marker);
    if (marker_length > buffer_length)
        return NULL;

    for (offset = 0; offset <= buffer_length - marker_length; ++offset) {
        if (memcmp(buffer + offset, marker, marker_length) != 0)
            continue;

        suffix = offset + marker_length;
        remaining = buffer_length - suffix;
        if (remaining >= 2U && buffer[suffix] == '-' &&
            buffer[suffix + 1U] == '-') {
            suffix += 2U;
            remaining -= 2U;
        }

        padding = 0;
        while (padding < remaining &&
               (buffer[suffix + padding] == ' ' ||
                buffer[suffix + padding] == '\t'))
            ++padding;
        if (padding > HTTPD_UPLOAD_BOUNDARY_MAX_PADDING)
            continue;

        suffix += padding;
        remaining -= padding;
        if (remaining >= 2U && buffer[suffix] == '\r' &&
            buffer[suffix + 1U] == '\n')
            return buffer + offset;
        if (remaining >= 1U && buffer[suffix] == '\n')
            return buffer + offset;
    }

    return NULL;
}

static inline int
httpd_upload_write_dos2unix(FILE *stream, const char *value)
{
	const char *cursor, *newline;
	size_t line_size, remaining;

	if (!stream || !value) {
		errno = EINVAL;
		return -1;
	}

	cursor = value;
	while ((newline = strstr(cursor, "\r\n")) != NULL) {
		line_size = (size_t)(newline - cursor);
		if (line_size != 0 &&
		    fwrite(cursor, 1, line_size, stream) != line_size)
			return -1;
		if (fputc('\n', stream) == EOF)
			return -1;
		cursor = newline + 2;
	}

	remaining = strlen(cursor);
	if (remaining != 0 &&
	    fwrite(cursor, 1, remaining, stream) != remaining)
		return -1;
	if (remaining != 0 && cursor[remaining - 1] != '\n' &&
	    fputc('\n', stream) == EOF)
		return -1;

	return 0;
}

static FILE *
httpd_upload_open_exclusive(const char *path)
{
	int fd, saved_errno;
	FILE *stream;

	if (!path || !*path) {
		errno = EINVAL;
		return NULL;
	}

	fd = open(path, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW,
		  S_IRUSR | S_IWUSR);
	if (fd < 0)
		return NULL;

	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0) {
		saved_errno = errno;
		close(fd);
		unlink(path);
		errno = saved_errno;
		return NULL;
	}

	stream = fdopen(fd, "w+");
	if (!stream) {
		saved_errno = errno;
		close(fd);
		unlink(path);
		errno = saved_errno;
		return NULL;
	}

	return stream;
}

static int
httpd_upload_target_is_regular_or_missing(const char *path)
{
	struct stat info;

	if (!path || !*path) {
		errno = EINVAL;
		return 0;
	}
	if (lstat(path, &info) == 0)
		return S_ISREG(info.st_mode);
	return errno == ENOENT;
}

/*
 * Read a published upload only after pinning a single-link regular inode.
 * O_NONBLOCK prevents a substituted FIFO/device from hanging the HTTPD worker;
 * O_NOFOLLOW prevents a symlink at the firmware path from being trusted.
 */
static int
httpd_upload_open_regular_readonly(const char *path)
{
	int fd, saved_errno;
	struct stat info;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}

	fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
	if (fd < 0)
		return -1;
	if (fstat(fd, &info) != 0)
		goto fail;
	if (!S_ISREG(info.st_mode) || info.st_nlink != 1) {
		errno = EINVAL;
		goto fail;
	}
	return fd;

fail:
	saved_errno = errno;
	if (close(fd) != 0 && saved_errno == 0)
		saved_errno = errno;
	errno = saved_errno ? saved_errno : EIO;
	return -1;
}

static int
httpd_upload_files_equal(const char *left_path, const char *right_path,
			 int *equal)
{
	int left_fd = -1, right_fd = -1, result = -1, saved_errno = 0;
	struct stat info;
	unsigned char left_buffer[512], right_buffer[512];
	ssize_t left_size, right_size;

	if (!left_path || !*left_path || !right_path || !*right_path || !equal) {
		errno = EINVAL;
		return -1;
	}
	*equal = 0;
	left_fd = open(left_path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
	if (left_fd < 0) {
		if (errno == ENOENT)
			return 0;
		return -1;
	}
	if (fstat(left_fd, &info) != 0)
		goto out;
	if (!S_ISREG(info.st_mode)) {
		errno = EINVAL;
		goto out;
	}
	right_fd = open(right_path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
	if (right_fd < 0)
		goto out;
	if (fstat(right_fd, &info) != 0)
		goto out;
	if (!S_ISREG(info.st_mode)) {
		errno = EINVAL;
		goto out;
	}
	for (;;) {
		do {
			left_size = read(left_fd, left_buffer, sizeof(left_buffer));
		} while (left_size < 0 && errno == EINTR);
		if (left_size < 0)
			goto out;
		do {
			right_size = read(right_fd, right_buffer, sizeof(right_buffer));
		} while (right_size < 0 && errno == EINTR);
		if (right_size < 0)
			goto out;
		if (left_size != right_size ||
		    (left_size > 0 &&
		     memcmp(left_buffer, right_buffer, (size_t)left_size) != 0)) {
			result = 0;
			goto out;
		}
		if (left_size == 0) {
			*equal = 1;
			result = 0;
			goto out;
		}
	}
out:
	saved_errno = errno;
	if (right_fd >= 0 && close(right_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (left_fd >= 0 && close(left_fd) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	if (result != 0)
		errno = (saved_errno != 0) ? saved_errno : EIO;
	return result;
}

typedef struct httpd_upload_file_ops {
	size_t (*write)(FILE *stream, const void *buffer, size_t length);
	int (*flush)(FILE *stream);
	int (*sync)(int fd);
	/* Must release stream even when returning an error, as fclose does. */
	int (*close)(FILE *stream);
	int (*rename)(const char *source, const char *destination);
	int (*unlink)(const char *path);
} httpd_upload_file_ops_t;

static size_t
httpd_upload_default_write(FILE *stream, const void *buffer, size_t length)
{
	return fwrite(buffer, 1, length, stream);
}

static size_t
httpd_upload_write(FILE *stream, const void *buffer, size_t length,
		   const httpd_upload_file_ops_t *ops)
{
	size_t (*write_fn)(FILE *, const void *, size_t);

	if (!stream || (!buffer && length != 0)) {
		errno = EINVAL;
		return 0;
	}

	write_fn = (ops && ops->write) ? ops->write : httpd_upload_default_write;
	return write_fn(stream, buffer, length);
}

static int
httpd_upload_default_flush(FILE *stream)
{
	return fflush(stream);
}

static int
httpd_upload_default_sync(int fd)
{
	return fsync(fd);
}

static int
httpd_upload_default_close(FILE *stream)
{
	return fclose(stream);
}

static int
httpd_upload_default_rename(const char *source, const char *destination)
{
	return rename(source, destination);
}

static int
httpd_upload_default_unlink(const char *path)
{
	return unlink(path);
}

static FILE *
httpd_upload_create_staging(const char *destination, char *path, size_t path_size)
{
	int fd, saved_errno, length;
	FILE *stream;

	if (!destination || !*destination || !path || path_size == 0) {
		errno = EINVAL;
		return NULL;
	}

	length = snprintf(path, path_size, "%s.upload.XXXXXX", destination);
	if (length < 0 || (size_t)length >= path_size) {
		errno = ENAMETOOLONG;
		return NULL;
	}

	fd = mkstemp(path);
	if (fd < 0)
		return NULL;

	if (fchmod(fd, S_IRUSR | S_IWUSR) != 0) {
		saved_errno = errno;
		close(fd);
		unlink(path);
		errno = saved_errno;
		return NULL;
	}

	stream = fdopen(fd, "w+");
	if (!stream) {
		saved_errno = errno;
		close(fd);
		unlink(path);
		errno = saved_errno;
		return NULL;
	}

	return stream;
}

static int
httpd_upload_sync_close(FILE **stream, const httpd_upload_file_ops_t *ops)
{
	FILE *fp;
	int result, saved_errno, fd;
	int (*flush_fn)(FILE *);
	int (*sync_fn)(int);
	int (*close_fn)(FILE *);

	if (!stream || !(fp = *stream)) {
		errno = EINVAL;
		return -1;
	}

	flush_fn = (ops && ops->flush) ? ops->flush : httpd_upload_default_flush;
	sync_fn = (ops && ops->sync) ? ops->sync : httpd_upload_default_sync;
	close_fn = (ops && ops->close) ? ops->close : httpd_upload_default_close;

	result = 0;
	saved_errno = 0;
	fd = fileno(fp);
	if (flush_fn(fp) != 0) {
		result = -1;
		saved_errno = errno;
	} else if (fd < 0 || sync_fn(fd) != 0) {
		result = -1;
		saved_errno = errno;
	}

	if (close_fn(fp) != 0 && result == 0) {
		result = -1;
		saved_errno = errno;
	}
	*stream = NULL;

	if (result != 0)
		errno = (saved_errno != 0) ? saved_errno : EIO;
	return result;
}

static void
httpd_upload_discard_staged(FILE **stream, const char *staging_path,
			    const httpd_upload_file_ops_t *ops)
{
	int saved_errno = errno;
	int (*unlink_fn)(const char *);

	unlink_fn = (ops && ops->unlink) ? ops->unlink : httpd_upload_default_unlink;
	if (stream && *stream)
		httpd_upload_sync_close(stream, ops);
	if (staging_path && *staging_path)
		unlink_fn(staging_path);
	errno = saved_errno;
}

static int
httpd_upload_publish_staged(FILE **stream, const char *staging_path,
			    const char *destination_path,
			    const httpd_upload_file_ops_t *ops)
{
	int saved_errno;
	int (*rename_fn)(const char *, const char *);
	int (*unlink_fn)(const char *);

	rename_fn = (ops && ops->rename) ? ops->rename : httpd_upload_default_rename;
	unlink_fn = (ops && ops->unlink) ? ops->unlink : httpd_upload_default_unlink;

	if (!stream || !*stream || !staging_path || !*staging_path ||
	    !destination_path || !*destination_path) {
		errno = EINVAL;
		if (stream && *stream)
			httpd_upload_sync_close(stream, NULL);
		if (staging_path && *staging_path)
			unlink_fn(staging_path);
		return -1;
	}

	if (httpd_upload_sync_close(stream, ops) != 0) {
		saved_errno = errno;
		unlink_fn(staging_path);
		errno = saved_errno;
		return -1;
	}

	if (rename_fn(staging_path, destination_path) != 0) {
		saved_errno = errno;
		unlink_fn(staging_path);
		errno = saved_errno;
		return -1;
	}

	return 0;
}

#endif
