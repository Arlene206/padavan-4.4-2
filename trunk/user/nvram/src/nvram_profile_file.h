#ifndef NVRAM_PROFILE_FILE_H
#define NVRAM_PROFILE_FILE_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define NVRAM_PROFILE_FILE_IO_RETRY_LIMIT 8U

struct nvram_profile_file_ops {
    int (*mkstemp_fn)(char *template_path);
    int (*fchmod_fn)(int fd, mode_t mode);
    ssize_t (*write_fn)(int fd, const void *buffer, size_t length);
    int (*fsync_fn)(int fd);
    int (*close_fn)(int fd);
    int (*rename_fn)(const char *old_path, const char *new_path);
    int (*unlink_fn)(const char *path);
};

static const struct nvram_profile_file_ops nvram_profile_file_system_ops = {
    mkstemp, fchmod, write, fsync, close, rename, unlink
};

static inline int
nvram_profile_file_write_segment(int fd, const void *buffer, size_t length,
                                 const struct nvram_profile_file_ops *ops)
{
    const unsigned char *cursor = (const unsigned char *)buffer;
    size_t written = 0;
    unsigned int interruptions = 0;

    if (!buffer && length != 0) {
        errno = EINVAL;
        return -1;
    }

    while (written < length) {
        ssize_t result = ops->write_fn(fd, cursor + written, length - written);
        if (result < 0) {
            if (errno == EINTR) {
                if (interruptions >= NVRAM_PROFILE_FILE_IO_RETRY_LIMIT)
                    return -1;
                ++interruptions;
                continue;
            }
            return -1;
        }
        if (result == 0) {
            errno = EIO;
            return -1;
        }
        written += (size_t)result;
        interruptions = 0;
    }

    return 0;
}


/* Bound transient fsync interruption while preserving real durability errors. */
static inline int
nvram_profile_file_sync_fd(int fd,
                           const struct nvram_profile_file_ops *ops)
{
    unsigned int interruptions = 0;
    int status;

    for (;;) {
        errno = 0;
        status = ops->fsync_fn(fd);
        if (status == 0 || errno != EINTR)
            return status;
        if (interruptions >= NVRAM_PROFILE_FILE_IO_RETRY_LIMIT)
            return status;
        ++interruptions;
    }
}

/*
 * Persist the directory entry installed by rename(). File fsync alone does
 * not make the new profile name durable across sudden power loss.
 */
static inline int
nvram_profile_file_sync_parent(const char *target_path,
                               const struct nvram_profile_file_ops *ops)
{
    char parent_path[PATH_MAX];
    const char *slash;
    size_t parent_length;
    int directory_fd;
    int status;
    int saved_errno;

    if (!target_path || !*target_path || !ops || !ops->fsync_fn ||
        !ops->close_fn) {
        errno = EINVAL;
        return -1;
    }

    slash = strrchr(target_path, '/');
    if (!slash) {
        parent_path[0] = '.';
        parent_path[1] = '\0';
    } else if (slash == target_path) {
        parent_path[0] = '/';
        parent_path[1] = '\0';
    } else {
        parent_length = (size_t)(slash - target_path);
        if (parent_length >= sizeof(parent_path)) {
            errno = ENAMETOOLONG;
            return -1;
        }
        memcpy(parent_path, target_path, parent_length);
        parent_path[parent_length] = '\0';
    }

#if !defined(O_DIRECTORY)
    errno = ENOTSUP;
    return -1;
#else
    /* Follow a caller-supplied parent symlink just as rename() does. */
    directory_fd = open(parent_path, O_RDONLY | O_DIRECTORY);
#endif
    if (directory_fd < 0)
        return -1;

    status = nvram_profile_file_sync_fd(directory_fd, ops);
    saved_errno = status != 0 ? (errno ? errno : EIO) : 0;
    if (ops->close_fn(directory_fd) != 0 && status == 0) {
        status = -1;
        saved_errno = errno ? errno : EIO;
    }
    if (status != 0) {
        errno = saved_errno;
        return -1;
    }

    errno = 0;
    return 0;
}

/*
 * Publish a complete NVRAM profile via a private same-directory staging file.
 * Existing non-regular objects are rejected; profile files contain credentials
 * and are therefore always published with owner-only permissions.
 */
static inline int
nvram_profile_write_atomic_with_ops(const char *path,
                                    const void *header, size_t header_length,
                                    const void *payload, size_t payload_length,
                                    const void *padding, size_t padding_length,
                                    const struct nvram_profile_file_ops *ops)
{
    static const char suffix[] = ".tmp.XXXXXX";
    struct stat existing;
    char *temporary;
    size_t path_length;
    int fd = -1;
    int created = 0;
    int saved_errno;
    int count;
    int result;

    if (!path || !*path || (!header && header_length != 0) ||
        (!payload && payload_length != 0) || (!padding && padding_length != 0)) {
        errno = EINVAL;
        return -1;
    }

    if (!ops)
        ops = &nvram_profile_file_system_ops;
    if (!ops->mkstemp_fn || !ops->fchmod_fn || !ops->write_fn ||
        !ops->fsync_fn || !ops->close_fn || !ops->rename_fn ||
        !ops->unlink_fn) {
        errno = EINVAL;
        return -1;
    }

    if (lstat(path, &existing) == 0) {
        if (!S_ISREG(existing.st_mode)) {
            errno = EINVAL;
            return -1;
        }
    } else if (errno != ENOENT) {
        return -1;
    }

    path_length = strlen(path);
    if (path_length > (size_t)-1 - sizeof(suffix)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    temporary = (char *)malloc(path_length + sizeof(suffix));
    if (!temporary)
        return -1;

    count = snprintf(temporary, path_length + sizeof(suffix), "%s%s",
                     path, suffix);
    if (count < 0 || (size_t)count >= path_length + sizeof(suffix)) {
        free(temporary);
        errno = ENAMETOOLONG;
        return -1;
    }

    fd = ops->mkstemp_fn(temporary);
    if (fd < 0) {
        saved_errno = errno ? errno : EIO;
        free(temporary);
        errno = saved_errno;
        return -1;
    }
    created = 1;

    if (ops->fchmod_fn(fd, 0600) != 0)
        goto fail;
    if (nvram_profile_file_write_segment(fd, header, header_length, ops) != 0 ||
        nvram_profile_file_write_segment(fd, payload, payload_length, ops) != 0 ||
        nvram_profile_file_write_segment(fd, padding, padding_length, ops) != 0)
        goto fail;

    result = nvram_profile_file_sync_fd(fd, ops);
    if (result != 0)
        goto fail;

    if (ops->close_fn(fd) != 0) {
        fd = -1; /* Linux releases the descriptor even when close reports EINTR. */
        goto fail;
    }
    fd = -1;

    if (ops->rename_fn(temporary, path) != 0)
        goto fail;

    /*
     * The rename is already visible. If the parent cannot be synchronized,
     * report uncertain durability instead of claiming a successful save.
     */
    if (nvram_profile_file_sync_parent(path, ops) != 0) {
        saved_errno = errno ? errno : EIO;
        free(temporary);
        errno = saved_errno;
        return -1;
    }

    free(temporary);
    return 0;

fail:
    saved_errno = errno ? errno : EIO;
    if (fd >= 0)
        (void)ops->close_fn(fd);
    if (created)
        (void)ops->unlink_fn(temporary);
    free(temporary);
    errno = saved_errno;
    return -1;
}

static inline int
nvram_profile_write_atomic(const char *path,
                           const void *header, size_t header_length,
                           const void *payload, size_t payload_length,
                           const void *padding, size_t padding_length)
{
    return nvram_profile_write_atomic_with_ops(
        path, header, header_length, payload, payload_length,
        padding, padding_length, &nvram_profile_file_system_ops);
}

#endif /* NVRAM_PROFILE_FILE_H */
