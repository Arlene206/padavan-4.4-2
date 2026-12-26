/*
 * Shared safe-open policy for the DHCPv6 client DUID file.
 *
 * The file lives in /tmp, which is shared-writable. Never follow a symlink,
 * accept a non-regular or multiply-linked file, or overwrite an existing path.
 */
#ifndef DHCP6C_DUID_FILE_POLICY_H
#define DHCP6C_DUID_FILE_POLICY_H

/* RFC 9915 section 11.1: a 2-octet type plus a 1..128-octet identifier. */
#define DHCP6C_DUID_MIN_LENGTH 3U
#define DHCP6C_DUID_MAX_LENGTH 130U

static inline int
dhcp6c_duid_length_valid(unsigned int duid_length)
{
	return duid_length >= DHCP6C_DUID_MIN_LENGTH &&
	       duid_length <= DHCP6C_DUID_MAX_LENGTH;
}

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/types.h>
#include <unistd.h>

static inline int
dhcp6c_duid_open_existing(const char *path)
{
	struct stat st;
	int fd;
	int saved_errno;

	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}

	/* O_NONBLOCK prevents a hostile FIFO from hanging the DHCPv6 client. */
	fd = open(path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
	if (fd < 0)
		return -1;

	if (fstat(fd, &st) != 0) {
		saved_errno = errno;
		close(fd);
		errno = saved_errno;
		return -1;
	}

	if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
	    st.st_nlink != 1 || (st.st_mode & (S_IWGRP | S_IWOTH)) != 0 ||
	    st.st_size < (off_t)(sizeof(uint16_t) + DHCP6C_DUID_MIN_LENGTH) ||
	    st.st_size > (off_t)(sizeof(uint16_t) + DHCP6C_DUID_MAX_LENGTH)) {
		close(fd);
		errno = EPERM;
		return -1;
	}

	return fd;
}

static inline int
dhcp6c_duid_open_create(const char *path)
{
	if (!path || !*path) {
		errno = EINVAL;
		return -1;
	}

	/* O_EXCL makes a raced-in path fail rather than truncate its target. */
	return open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW,
		    S_IRUSR | S_IWUSR);
}

static inline int
dhcp6c_duid_file_write_status(int write_status, int write_errno,
			      int close_status, int close_errno)
{
	if (write_status != 0)
		return write_errno > 0 ? write_errno : EIO;
	if (close_status != 0)
		return close_errno > 0 ? close_errno : EIO;
	return 0;
}

/*
 * Cleanup after a failed DUID read/write must not replace the original error.
 * When the operation itself supplied no errno, report the first cleanup error
 * and otherwise normalize the failure to EIO.
 */
static inline int
dhcp6c_duid_failure_errno(int primary_errno,
			  int close_status, int close_errno,
			  int unlink_status, int unlink_errno)
{
	if (primary_errno > 0)
		return primary_errno;
	if (close_status != 0)
		return close_errno > 0 ? close_errno : EIO;
	if (unlink_status != 0)
		return unlink_errno > 0 ? unlink_errno : EIO;
	return EIO;
}

static inline int
dhcp6c_duid_create_failure_errno(int create_errno)
{
	return create_errno > 0 ? create_errno : EIO;
}

#define DHCP6C_DUID_WRITEV_MAX_IOV 2
#define DHCP6C_DUID_WRITEV_MAX_EINTR_RETRIES 8U

typedef ssize_t (*dhcp6c_duid_writev_fn)(int fd, const struct iovec *iov,
					 int iovcnt);

static inline int
dhcp6c_duid_writev_all(int fd, const struct iovec *iov, int iovcnt,
		       dhcp6c_duid_writev_fn writev_fn)
{
	struct iovec pending[DHCP6C_DUID_WRITEV_MAX_IOV];
	size_t remaining, consumed;
	unsigned int interruptions = 0;
	int index, i;
	ssize_t written;

	if (!iov || !writev_fn || iovcnt <= 0 ||
	    iovcnt > DHCP6C_DUID_WRITEV_MAX_IOV) {
		errno = EINVAL;
		return -1;
	}

	for (i = 0; i < iovcnt; ++i)
		pending[i] = iov[i];

	index = 0;
	while (index < iovcnt) {
		while (index < iovcnt && pending[index].iov_len == 0)
			++index;
		if (index >= iovcnt)
			break;

		remaining = 0;
		for (i = index; i < iovcnt; ++i) {
			if (pending[i].iov_len > (size_t)-1 - remaining) {
				errno = EOVERFLOW;
				return -1;
			}
			remaining += pending[i].iov_len;
		}

		written = writev_fn(fd, &pending[index], iovcnt - index);
		if (written < 0) {
			if (errno == EINTR &&
			    interruptions < DHCP6C_DUID_WRITEV_MAX_EINTR_RETRIES) {
				++interruptions;
				continue;
			}
			return -1;
		}
		if (written == 0 || (size_t)written > remaining) {
			errno = EIO;
			return -1;
		}

		interruptions = 0;
		consumed = (size_t)written;
		while (consumed > 0 && index < iovcnt) {
			if (consumed >= pending[index].iov_len) {
				consumed -= pending[index].iov_len;
				++index;
			} else {
				pending[index].iov_base =
					(char *)pending[index].iov_base + consumed;
				pending[index].iov_len -= consumed;
				consumed = 0;
			}
			while (index < iovcnt && pending[index].iov_len == 0)
				++index;
		}
	}

	return 0;
}

#endif
