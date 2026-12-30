#ifndef NETWORKMAP_OUTPUT_FILE_POLICY_H
#define NETWORKMAP_OUTPUT_FILE_POLICY_H
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* A failed file lock must never authorize an unlocked snapshot write. */
static inline int
networkmap_output_file_lock_status(int lock_fd, int saved_errno)
{
	if (lock_fd >= 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}

/* Failed publication stays dirty until a later complete publish succeeds. */
static inline int
networkmap_output_file_publication_pending(int publish_status)
{
	return publish_status != 0;
}

/* Restore normal receive cadence after retry publication succeeds. */
static inline unsigned int
networkmap_output_file_receive_timeout_usec(int fullscan, int scan_block)
{
	return (fullscan && !scan_block) ? 60000U : 2000000U;
}

static inline int
networkmap_output_file_open(const char *destination, char *temp_path,
			    size_t temp_path_size, mode_t mode, FILE **stream)
{
	int fd, length, saved_errno;
	if (stream)
		*stream = NULL;
	if (!destination || !destination[0] || !temp_path ||
	    temp_path_size == 0 || !stream) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(temp_path, temp_path_size, "%s.XXXXXX", destination);
	if (length < 0 || (size_t)length >= temp_path_size) {
		temp_path[0] = '\0';
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = mkstemp(temp_path);
	if (fd < 0) {
		saved_errno = errno ? errno : EIO;
		temp_path[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	if (fchmod(fd, mode) != 0) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		unlink(temp_path);
		temp_path[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	*stream = fdopen(fd, "w");
	if (!*stream) {
		saved_errno = errno ? errno : EIO;
		close(fd);
		unlink(temp_path);
		temp_path[0] = '\0';
		errno = saved_errno;
		return -1;
	}
	return 0;
}

static inline void
networkmap_output_file_abort(FILE *stream, const char *temp_path)
{
	int saved_errno = errno;
	if (stream)
		(void)fclose(stream);
	if (temp_path && temp_path[0])
		(void)unlink(temp_path);
	errno = saved_errno;
}

/* A write/close/rename failure retains the old snapshot; rename replaces links. */
static inline int
networkmap_output_file_publish(FILE *stream, const char *temp_path,
			       const char *destination)
{
	int saved_errno = 0;
	if (!stream || !temp_path || !temp_path[0] ||
	    !destination || !destination[0]) {
		if (stream)
			(void)fclose(stream);
		if (temp_path && temp_path[0])
			(void)unlink(temp_path);
		errno = EINVAL;
		return -1;
	}
	errno = 0;
	if (fflush(stream) != 0)
		saved_errno = errno ? errno : EIO;
	else if (ferror(stream))
		saved_errno = errno ? errno : EIO;
	if (fclose(stream) != 0 && saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno == 0 && rename(temp_path, destination) != 0)
		saved_errno = errno ? errno : EIO;
	if (saved_errno != 0) {
		(void)unlink(temp_path);
		errno = saved_errno;
		return -1;
	}
	return 0;
}
#endif
