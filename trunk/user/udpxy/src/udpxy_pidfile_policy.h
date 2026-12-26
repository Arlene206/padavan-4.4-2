/* PID-file descriptor and path policy for UDPXY. */
#ifndef UDPXY_PIDFILE_POLICY_H
#define UDPXY_PIDFILE_POLICY_H
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
static inline int udpxy_pidfile_open_flags(void)
{
    return O_WRONLY | O_NOCTTY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC;
}
static inline int udpxy_pidfile_stat_is_safe(const struct stat *st, uid_t owner)
{
    if (!st) { errno = EINVAL; return -1; }
    if (!S_ISREG(st->st_mode)) { errno = EINVAL; return -1; }
    if (st->st_uid != owner || st->st_nlink != 1 ||
        (st->st_mode & (S_IWGRP | S_IWOTH))) {
        errno = EPERM; return -1;
    }
    return 0;
}
static inline int udpxy_pidfile_fd_is_safe(int fd, uid_t owner, struct stat *st)
{
    if (fd < 0 || !st) { errno = EINVAL; return -1; }
    if (fstat(fd, st) != 0) return -1;
    return udpxy_pidfile_stat_is_safe(st, owner);
}
static inline int udpxy_pidfile_path_is_same(const char *path, dev_t dev, ino_t ino)
{
    struct stat st;
    if (!path || !path[0]) { errno = EINVAL; return -1; }
    if (lstat(path, &st) != 0) return -1;
    if (!S_ISREG(st.st_mode) || st.st_dev != dev || st.st_ino != ino) {
        errno = ESTALE; return -1;
    }
    return 0;
}
/* Unlink only a pathname that still names the descriptor's regular-file inode. */
static inline int udpxy_pidfile_unlink_if_same(const char *path, dev_t dev, ino_t ino)
{
    struct stat st;
    if (!path || !path[0]) { errno = EINVAL; return -1; }
    if (lstat(path, &st) != 0) {
        if (errno == ENOENT) return 0;
        return -1;
    }
    if (!S_ISREG(st.st_mode) || st.st_dev != dev || st.st_ino != ino) {
        errno = ESTALE; return -1;
    }
    return unlink(path);
}
static inline int udpxy_pidfile_close_on_error(int status, int fd)
{
    return status != 0 && fd >= 0;
}
static inline int udpxy_pidfile_path_fits(int formatted_length, size_t capacity)
{
    return formatted_length >= 0 && (size_t)formatted_length < capacity;
}
#endif /* UDPXY_PIDFILE_POLICY_H */
