#ifndef INIT_MDEV_CONFIG_FILE_H
#define INIT_MDEV_CONFIG_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config_file_sync.h"

#ifndef INIT_MDEV_CONFIG_FCHMOD
#define INIT_MDEV_CONFIG_FCHMOD fchmod
#endif

typedef struct {
    int directory_fd;
    char target_name[PATH_MAX];
    char stage_name[PATH_MAX];
} init_mdev_config_stage_t;

static inline void
init_mdev_config_stage_reset(init_mdev_config_stage_t *stage)
{
    if (!stage)
        return;
    stage->directory_fd = -1;
    stage->target_name[0] = '\0';
    stage->stage_name[0] = '\0';
}

static inline int
init_mdev_config_close_parent(init_mdev_config_stage_t *stage)
{
    int directory_fd;
    int saved_errno = 0;

    if (!stage)
        return -EINVAL;
    if (stage->directory_fd < 0)
        return 0;

    directory_fd = stage->directory_fd;
    stage->directory_fd = -1;
    if (close(directory_fd) != 0)
        saved_errno = errno ? errno : EIO;

    stage->target_name[0] = '\0';
    stage->stage_name[0] = '\0';
    if (saved_errno) {
        errno = saved_errno;
        return -saved_errno;
    }
    return 0;
}

/*
 * Remove only the staged leaf relative to the verified parent descriptor.
 * Preserve descriptor and name when unlink fails so the caller can retry.
 */
static inline int
init_mdev_config_remove_staged(init_mdev_config_stage_t *stage)
{
    int saved_errno;

    if (!stage)
        return -EINVAL;
    if (stage->directory_fd < 0) {
        if (stage->stage_name[0])
            return -EBADF;
        return 0;
    }

    if (stage->stage_name[0]) {
        if (config_file_unlink_staged_at(stage->directory_fd,
                                         stage->stage_name) != 0) {
            saved_errno = errno ? errno : EIO;
            errno = saved_errno;
            return -saved_errno;
        }
        stage->stage_name[0] = '\0';
    }

    return init_mdev_config_close_parent(stage);
}

/*
 * Last-resort owner release after the caller's cleanup retry still cannot
 * unlink the leaf. Keep its name for diagnostics, but do not leak one parent
 * descriptor on every failed PID 1 retry. The unpublished stage remains an
 * inert orphan until a later cleanup can remove it.
 */
static inline int
init_mdev_config_release_parent(init_mdev_config_stage_t *stage)
{
    int directory_fd;
    int saved_errno = 0;

    if (!stage)
        return -EINVAL;
    if (stage->directory_fd < 0)
        return 0;

    directory_fd = stage->directory_fd;
    stage->directory_fd = -1;
    if (close(directory_fd) != 0)
        saved_errno = errno ? errno : EIO;

    stage->target_name[0] = '\0';
    /* Deliberately retain stage_name so the caller can log the orphan. */
    if (saved_errno) {
        errno = saved_errno;
        return -saved_errno;
    }
    return 0;
}

/* Open an exclusive stage beneath a no-follow parent directory descriptor. */
static inline int
init_mdev_config_open(const char *path, init_mdev_config_stage_t *stage,
                      FILE **stream)
{
    int fd;
    int saved_errno;
    FILE *fp;

    if (!stage)
        return -EINVAL;
    init_mdev_config_stage_reset(stage);
    if (!stream)
        return -EINVAL;
    *stream = NULL;
    if (!path || !path[0])
        return -EINVAL;

    stage->directory_fd = config_file_open_parent_dir(
        path, stage->target_name, sizeof(stage->target_name));
    if (stage->directory_fd < 0) {
        saved_errno = errno ? errno : EIO;
        errno = saved_errno;
        return -saved_errno;
    }

    fd = config_file_create_staged_at(stage->directory_fd,
                                      stage->stage_name,
                                      sizeof(stage->stage_name));
    if (fd < 0) {
        saved_errno = errno ? errno : EIO;
        /* A failed O_EXCL sequence does not transfer ownership of its last name. */
        stage->stage_name[0] = '\0';
        (void)init_mdev_config_remove_staged(stage);
        errno = saved_errno;
        return -saved_errno;
    }

    /* PID 1 uses umask(0000); explicitly keep the policy non-writable. */
    if (INIT_MDEV_CONFIG_FCHMOD(fd, 0644) < 0) {
        saved_errno = errno ? errno : EIO;
        (void)close(fd);
        (void)init_mdev_config_remove_staged(stage);
        errno = saved_errno;
        return -saved_errno;
    }

    fp = fdopen(fd, "w");
    if (!fp) {
        saved_errno = errno ? errno : EIO;
        (void)close(fd);
        (void)init_mdev_config_remove_staged(stage);
        errno = saved_errno;
        return -saved_errno;
    }

    *stream = fp;
    return 0;
}

/*
 * Flush and sync the staged file, rename within the pinned parent, then sync
 * that same directory descriptor before releasing it.
 */
static inline int
init_mdev_config_publish(FILE **stream, init_mdev_config_stage_t *stage)
{
    FILE *fp;
    int saved_errno = 0;

    if (!stream || !*stream || !stage || stage->directory_fd < 0 ||
        !stage->stage_name[0] || !stage->target_name[0])
        return -EINVAL;

    fp = *stream;
    *stream = NULL;

    if (ferror(fp))
        saved_errno = errno ? errno : EIO;
    if (!saved_errno && fflush(fp) != 0)
        saved_errno = errno ? errno : EIO;
    if (!saved_errno && config_file_sync_fd(fileno(fp)) != 0)
        saved_errno = errno ? errno : EIO;
    if (fclose(fp) != 0 && !saved_errno)
        saved_errno = errno ? errno : EIO;

    if (!saved_errno &&
        renameat(stage->directory_fd, stage->stage_name,
                 stage->directory_fd, stage->target_name) < 0)
        saved_errno = errno ? errno : EIO;
    else if (!saved_errno)
        stage->stage_name[0] = '\0';

    if (!saved_errno && config_file_sync_fd(stage->directory_fd) != 0)
        saved_errno = errno ? errno : EIO;

    if (saved_errno) {
        (void)init_mdev_config_remove_staged(stage);
        errno = saved_errno;
        return -saved_errno;
    }

    return init_mdev_config_close_parent(stage);
}

#endif /* INIT_MDEV_CONFIG_FILE_H */
