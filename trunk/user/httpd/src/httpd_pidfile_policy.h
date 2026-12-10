#ifndef HTTPD_PIDFILE_POLICY_H
#define HTTPD_PIDFILE_POLICY_H
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#ifndef PATH_MAX
#define PATH_MAX 4096
#endif
#define HTTPD_PIDFILE_MAX_EINTR_RETRIES 8U

typedef struct {
	int (*create)(char *, void *);
	int (*chmod)(int, mode_t, void *);
	ssize_t (*write)(int, const void *, size_t, void *);
	int (*sync)(int, void *);
	int (*close)(int, void *);
	int (*rename)(const char *, const char *, void *);
	int (*unlink)(const char *, void *);
	void *context;
} httpd_pidfile_ops_t;

static inline int httpd_pidfile_default_create(char *p, void *c)
{ (void)c; return mkstemp(p); }
static inline int httpd_pidfile_default_chmod(int f, mode_t m, void *c)
{ (void)c; return fchmod(f, m); }
static inline ssize_t httpd_pidfile_default_write(int f, const void *b, size_t n, void *c)
{ (void)c; return write(f, b, n); }
static inline int httpd_pidfile_default_sync(int f, void *c)
{ (void)c; return fsync(f); }
static inline int httpd_pidfile_default_close(int f, void *c)
{ (void)c; return close(f); }
static inline int httpd_pidfile_default_rename(const char *s, const char *d, void *c)
{ (void)c; return rename(s, d); }
static inline int httpd_pidfile_default_unlink(const char *p, void *c)
{ (void)c; return unlink(p); }

static inline int
httpd_pidfile_write_all(int fd, const char *text, size_t length,
			ssize_t (*write_fn)(int, const void *, size_t, void *),
			void *context)
{
	size_t offset = 0;
	unsigned int interruptions = 0;
	ssize_t written;

	if (fd < 0 || (!text && length != 0) || write_fn == NULL) {
		errno = EINVAL;
		return -1;
	}
	while (offset < length) {
		written = write_fn(fd, text + offset, length - offset, context);
		if (written < 0) {
			if (errno == EINTR &&
			    interruptions < HTTPD_PIDFILE_MAX_EINTR_RETRIES) {
				++interruptions;
				continue;
			}
			return -1;
		}
		if (written == 0 || (size_t)written > length - offset) {
			errno = EIO;
			return -1;
		}
		offset += (size_t)written;
		interruptions = 0;
	}
	return 0;
}

/* Atomically replace the PID path; rename replaces a symlink, never follows it. */
static inline int
httpd_pidfile_publish(const char *path, pid_t pid,
		      const httpd_pidfile_ops_t *ops)
{
	char staging[PATH_MAX], record[32];
	int fd = -1, saved_errno, length, record_length, flags;
	int (*create_fn)(char *, void *);
	int (*chmod_fn)(int, mode_t, void *);
	ssize_t (*write_fn)(int, const void *, size_t, void *);
	int (*sync_fn)(int, void *);
	int (*close_fn)(int, void *);
	int (*rename_fn)(const char *, const char *, void *);
	int (*unlink_fn)(const char *, void *);
	void *context = ops ? ops->context : NULL;

	if (!path || !*path || pid <= 0) {
		errno = EINVAL;
		return -1;
	}
	length = snprintf(staging, sizeof(staging), "%s.tmp.XXXXXX", path);
	if (length < 0 || (size_t)length >= sizeof(staging)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	record_length = snprintf(record, sizeof(record), "%ld\n", (long)pid);
	if (record_length < 0 || (size_t)record_length >= sizeof(record)) {
		errno = EOVERFLOW;
		return -1;
	}

	create_fn = ops && ops->create ? ops->create : httpd_pidfile_default_create;
	chmod_fn = ops && ops->chmod ? ops->chmod : httpd_pidfile_default_chmod;
	write_fn = ops && ops->write ? ops->write : httpd_pidfile_default_write;
	sync_fn = ops && ops->sync ? ops->sync : httpd_pidfile_default_sync;
	close_fn = ops && ops->close ? ops->close : httpd_pidfile_default_close;
	rename_fn = ops && ops->rename ? ops->rename : httpd_pidfile_default_rename;
	unlink_fn = ops && ops->unlink ? ops->unlink : httpd_pidfile_default_unlink;

	fd = create_fn(staging, context);
	if (fd < 0)
		return -1;
	flags = fcntl(fd, F_GETFD);
	if (flags < 0 || fcntl(fd, F_SETFD, flags | FD_CLOEXEC) < 0)
		goto fail;
	if (httpd_pidfile_write_all(fd, record, (size_t)record_length,
				    write_fn, context) != 0)
		goto fail;
	if (chmod_fn(fd, 0644, context) != 0 || sync_fn(fd, context) != 0)
		goto fail;
	if (close_fn(fd, context) != 0) {
		fd = -1;
		goto fail;
	}
	fd = -1;
	if (rename_fn(staging, path, context) != 0)
		goto fail;
	return 0;

fail:
	saved_errno = errno > 0 ? errno : EIO;
	if (fd >= 0) {
		(void)close_fn(fd, context);
		fd = -1;
	}
	(void)unlink_fn(staging, context);
	errno = saved_errno;
	return -1;
}
#endif
