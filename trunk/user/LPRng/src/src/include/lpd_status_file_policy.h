#ifndef LPD_STATUS_FILE_POLICY_H
#define LPD_STATUS_FILE_POLICY_H
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* Validate the status directory and opened inode before truncating it. */
static inline int
lpd_status_file_open(const char *directory, const char *leaf, mode_t create_mode)
{
	int dirfd = -1, fd = -1, saved_errno;
	struct stat dir_stat, file_stat;

	if (!directory || !*directory || !leaf || !*leaf ||
	    strchr(leaf, '/') || strcmp(leaf, ".") == 0 ||
	    strcmp(leaf, "..") == 0 || (create_mode & 022) != 0) {
		errno = EINVAL;
		return -1;
	}
	dirfd = open(directory, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (dirfd < 0)
		return -1;
	if (fstat(dirfd, &dir_stat) < 0)
		goto failed;
	if (!S_ISDIR(dir_stat.st_mode) || dir_stat.st_uid != geteuid() ||
	    (dir_stat.st_mode & 022) != 0) {
		errno = EPERM;
		goto failed;
	}
	/* A FIFO must never block the privileged daemon while being inspected. */
	fd = openat(dirfd, leaf,
		    O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC,
		    create_mode);
	if (fd < 0)
		goto failed;
	if (fstat(fd, &file_stat) < 0)
		goto failed;
	if (!S_ISREG(file_stat.st_mode) || file_stat.st_uid != geteuid() ||
	    file_stat.st_nlink != 1 || (file_stat.st_mode & 022) != 0) {
		errno = EPERM;
		goto failed;
	}
	/* Preserve hard-link targets: all validation precedes truncation. */
	if (ftruncate(fd, 0) < 0 || lseek(fd, 0, SEEK_SET) < 0)
		goto failed;
	if (close(dirfd) < 0) {
		saved_errno = errno;
		(void)close(fd);
		errno = saved_errno;
		return -1;
	}
	return fd;

failed:
	saved_errno = errno ? errno : EIO;
	if (fd >= 0)
		(void)close(fd);
	if (dirfd >= 0)
		(void)close(dirfd);
	errno = saved_errno;
	return -1;
}
#endif
