#ifndef WPA_DAEMONIZE_PIDFILE_H
#define WPA_DAEMONIZE_PIDFILE_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define WPA_DAEMON_PIDFILE_PATH_MAX 4096U

struct wpa_daemon_pidfile_identity {
    dev_t device;
    ino_t inode;
    int valid;
};

static inline int
wpa_daemon_pidfile_validate_parent(const char *path)
{
    char *directory;
    char *slash;
    struct stat st;
    size_t length;
    int result = -1;
    int saved_errno;

    length = strlen(path);
    directory = (char *)malloc(length + 2U);
    if (!directory) {
        errno = ENOMEM;
        return -1;
    }
    memcpy(directory, path, length + 1U);
    slash = strrchr(directory, '/');
    if (!slash) {
        strcpy(directory, ".");
    } else if (slash == directory) {
        slash[1] = '\0';
    } else {
        *slash = '\0';
    }

    if (stat(directory, &st) != 0)
        goto out;
    if (!S_ISDIR(st.st_mode) ||
        (st.st_uid != (uid_t)0 && st.st_uid != geteuid()) ||
        ((st.st_mode & 0022) != 0 && (st.st_mode & S_ISVTX) == 0)) {
        errno = EPERM;
        goto out;
    }
    result = 0;
out:
    saved_errno = result == 0 ? 0 : (errno > 0 ? errno : EIO);
    free(directory);
    errno = saved_errno;
    return result;
}

static inline int
wpa_daemon_pidfile_snapshot_target(const char *path, struct stat *st,
                                   int *exists)
{
    if (lstat(path, st) == 0) {
        if (!S_ISREG(st->st_mode) || st->st_uid != geteuid() ||
            st->st_nlink != 1) {
            errno = EPERM;
            return -1;
        }
        *exists = 1;
        return 0;
    }
    if (errno != ENOENT)
        return -1;
    memset(st, 0, sizeof(*st));
    *exists = 0;
    return 0;
}

typedef ssize_t (*wpa_daemon_pidfile_write_fn)(
    void *context, int fd, const void *data, size_t length);

#define WPA_DAEMON_PIDFILE_MAX_EINTR 8U

static inline ssize_t
wpa_daemon_pidfile_system_write(void *context, int fd, const void *data,
                                size_t length)
{
    (void)context;
    return write(fd, data, length);
}

/*
 * Bound consecutive interruptions so signal storms cannot stall daemon
 * startup indefinitely. Successful progress resets the retry budget.
 */
static inline int
wpa_daemon_pidfile_write_all_with(int fd, const char *record, size_t length,
                                  wpa_daemon_pidfile_write_fn write_fn,
                                  void *context)
{
    size_t offset = 0;
    unsigned int consecutive_eintr = 0;

    if (fd < 0 || (length != 0 && record == NULL) || write_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    while (offset < length) {
        ssize_t count = write_fn(context, fd, record + offset,
                                 length - offset);

        if (count < 0) {
            if (errno == EINTR &&
                ++consecutive_eintr <= WPA_DAEMON_PIDFILE_MAX_EINTR)
                continue;
            if (errno == EINTR)
                errno = EINTR;
            else if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (count == 0 || (size_t)count > length - offset) {
            errno = EIO;
            return -1;
        }
        offset += (size_t)count;
        consecutive_eintr = 0;
    }
    return 0;
}

static inline int
wpa_daemon_pidfile_write_all(int fd, const char *record, size_t length)
{
    return wpa_daemon_pidfile_write_all_with(
        fd, record, length, wpa_daemon_pidfile_system_write, NULL);
}

/* Publish a compatible PID-only record using a private sibling and rename. */
static inline int
wpa_daemon_pidfile_publish(const char *path, pid_t pid,
                           struct wpa_daemon_pidfile_identity *identity)
{
    char *temporary = NULL;
    char record[32];
    struct stat before, after, staged, opened;
    size_t path_length;
    int before_exists, after_exists;
    int fd = -1;
    int record_length, temporary_length;
    int result = -1;
    int saved_errno;

    if (!path || !path[0] || !identity || pid <= 0 ||
        path[strlen(path) - 1U] == '/') {
        errno = EINVAL;
        return -1;
    }
    path_length = strlen(path);
    if (path_length > WPA_DAEMON_PIDFILE_PATH_MAX - sizeof(".tmp.XXXXXX")) {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (wpa_daemon_pidfile_validate_parent(path) != 0 ||
        wpa_daemon_pidfile_snapshot_target(path, &before,
                                           &before_exists) != 0)
        return -1;

    temporary = (char *)malloc(path_length + sizeof(".tmp.XXXXXX"));
    if (!temporary) {
        errno = ENOMEM;
        return -1;
    }
    temporary_length = snprintf(temporary,
                                path_length + sizeof(".tmp.XXXXXX"),
                                "%s.tmp.XXXXXX", path);
    if (temporary_length < 0 ||
        (size_t)temporary_length >= path_length + sizeof(".tmp.XXXXXX")) {
        errno = ENAMETOOLONG;
        goto out;
    }

    fd = mkstemp(temporary);
    if (fd < 0)
        goto out;
    if (fchmod(fd, 0644) != 0)
        goto out;
    record_length = snprintf(record, sizeof(record), "%ld\n", (long)pid);
    if (record_length <= 0 || (size_t)record_length >= sizeof(record)) {
        errno = EOVERFLOW;
        goto out;
    }
    if (wpa_daemon_pidfile_write_all(fd, record,
                                     (size_t)record_length) != 0)
        goto out;
    if (fstat(fd, &opened) != 0)
        goto out;
    if (!S_ISREG(opened.st_mode) || opened.st_uid != geteuid() ||
        opened.st_nlink != 1) {
        errno = EPERM;
        goto out;
    }
    if (close(fd) != 0) {
        fd = -1;
        goto out;
    }
    fd = -1;

    /* Refuse a replaced staging name and a concurrent destination change. */
    if (lstat(temporary, &staged) != 0)
        goto out;
    if (!S_ISREG(staged.st_mode) || staged.st_dev != opened.st_dev ||
        staged.st_ino != opened.st_ino || staged.st_nlink != 1 ||
        staged.st_uid != geteuid()) {
        errno = ESTALE;
        goto out;
    }
    if (wpa_daemon_pidfile_snapshot_target(path, &after,
                                           &after_exists) != 0)
        goto out;
    if (before_exists != after_exists ||
        (before_exists && (before.st_dev != after.st_dev ||
                           before.st_ino != after.st_ino))) {
        errno = EAGAIN;
        goto out;
    }
    if (rename(temporary, path) != 0)
        goto out;

    identity->device = opened.st_dev;
    identity->inode = opened.st_ino;
    identity->valid = 1;
    result = 0;
out:
    saved_errno = result == 0 ? 0 : (errno > 0 ? errno : EIO);
    if (fd >= 0)
        (void)close(fd);
    if (result != 0 && temporary)
        (void)unlink(temporary);
    free(temporary);
    errno = saved_errno;
    return result;
}

/* Never remove a PID file that has been replaced since this daemon published it. */
static inline int
wpa_daemon_pidfile_remove_if_same(
    const char *path, struct wpa_daemon_pidfile_identity *identity)
{
    struct stat st;

    if (!identity || !identity->valid)
        return 0;
    identity->valid = 0;
    if (!path || !path[0]) {
        errno = EINVAL;
        return -1;
    }
    if (lstat(path, &st) != 0)
        return errno == ENOENT ? 0 : -1;
    if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
        st.st_nlink != 1 || st.st_dev != identity->device ||
        st.st_ino != identity->inode)
        return 0;
    return unlink(path);
}

#endif /* WPA_DAEMONIZE_PIDFILE_H */
