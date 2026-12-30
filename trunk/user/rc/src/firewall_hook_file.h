#ifndef PADAVAN_FIREWALL_HOOK_FILE_H
#define PADAVAN_FIREWALL_HOOK_FILE_H
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "rc_io_retry_policy.h"

#ifndef FIREWALL_HOOK_FILE_OPEN
#define FIREWALL_HOOK_FILE_OPEN rc_io_system_open
#endif
#ifndef FIREWALL_HOOK_FILE_UNLINK
#define FIREWALL_HOOK_FILE_UNLINK unlink
#endif
#ifndef FIREWALL_HOOK_FILE_MKSTEMP
#define FIREWALL_HOOK_FILE_MKSTEMP mkstemp
#endif
#ifndef FIREWALL_HOOK_FILE_FCHMOD
#define FIREWALL_HOOK_FILE_FCHMOD fchmod
#endif
typedef int (*firewall_hook_file_mkstemp_fn)(char *path);
typedef int (*firewall_hook_file_fchmod_fn)(int fd, mode_t mode);
typedef int (*firewall_hook_file_unlink_fn)(const char *path);
static int firewall_hook_file_remove_with(
    char *staged_path, firewall_hook_file_unlink_fn unlink_fn);
#ifndef FIREWALL_HOOK_FILE_READ
#define FIREWALL_HOOK_FILE_READ read
#endif
#ifndef FIREWALL_HOOK_FILE_WRITE
#define FIREWALL_HOOK_FILE_WRITE write
#endif
#define FIREWALL_HOOK_FILE_MAX_BYTES (1024U * 1024U)

static int
firewall_hook_file_prefix_is_safe(const char *prefix)
{
    const unsigned char *p;
    if (!prefix || !*prefix || strlen(prefix) > 48)
        return 0;
    for (p = (const unsigned char *)prefix; *p; ++p) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '.' || *p == '_' || *p == '-'))
            return 0;
    }
    return 1;
}

static int
firewall_hook_file_fchmod_with_retry(int fd, mode_t mode,
                                     firewall_hook_file_fchmod_fn fchmod_fn)
{
    unsigned int interruptions = 0;

    if (fd < 0 || !fchmod_fn) {
        errno = EINVAL;
        return -1;
    }
    for (;;) {
        int status, saved_errno;

        errno = 0;
        status = fchmod_fn(fd, mode);
        if (status == 0)
            return 0;
        saved_errno = errno ? errno : EIO;
        if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
            errno = saved_errno;
            return -1;
        }
    }
}

/*
 * mkstemp mutates its template on success. Restore the original XXXXXX string
 * before each bounded EINTR retry so an interrupted attempt cannot corrupt
 * the next attempt's template or escape the intended private directory.
 */
static int
firewall_hook_file_create_fd_with_retry(
    char *path, size_t path_size, firewall_hook_file_mkstemp_fn create_fn)
{
    char original[512];
    size_t path_length = 0;
    unsigned int interruptions = 0;

    if (!path || path_size == 0 || !create_fn) {
        errno = EINVAL;
        return -1;
    }
    if (path_size > sizeof(original)) {
        errno = ENAMETOOLONG;
        return -1;
    }
    while (path_length < path_size && path[path_length] != '\0')
        ++path_length;
    if (path_length == 0) {
        errno = EINVAL;
        return -1;
    }
    if (path_length == path_size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    memcpy(original, path, path_length + 1);

    for (;;) {
        int fd, saved_errno;

        memcpy(path, original, path_length + 1);
        errno = 0;
        fd = create_fn(path);
        if (fd >= 0)
            return fd;

        saved_errno = errno ? errno : EIO;
        if (!rc_io_retry_on_eintr(saved_errno, &interruptions)) {
            memcpy(path, original, path_length + 1);
            errno = saved_errno;
            return -1;
        }
    }
}

/* Validate the opened inode, then copy it into a private directory before
 * execution. Never execute a pathname that was only checked with stat(). */
static int
firewall_hook_file_stage(const char *source_path, const char *private_dir,
                         const char *prefix, char *staged_path,
                         size_t staged_path_size)
{
    char template_path[512], buffer[4096];
    struct stat dir_stat, source_stat;
    int source_fd = -1, staged_fd = -1, created = 0;
    int saved_errno = EINVAL;
    size_t needed, total = 0;
    ssize_t amount;
    unsigned int read_interruptions = 0, write_interruptions = 0;

    if (staged_path && staged_path_size)
        staged_path[0] = '\0';
    if (!source_path || !*source_path || !private_dir || !*private_dir ||
        !staged_path || staged_path_size == 0 ||
        !firewall_hook_file_prefix_is_safe(prefix)) {
        errno = EINVAL;
        return -1;
    }
    if (lstat(private_dir, &dir_stat) != 0 || !S_ISDIR(dir_stat.st_mode) ||
        dir_stat.st_uid != geteuid() || (dir_stat.st_mode & 077) != 0 ||
        (dir_stat.st_mode & (S_IWUSR | S_IXUSR)) != (S_IWUSR | S_IXUSR)) {
        errno = EPERM;
        return -1;
    }
    needed = strlen(private_dir) + 1 + strlen(prefix) + 6 + 1;
    if (needed > sizeof(template_path) || needed > staged_path_size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    /* Storage-backed hook opens can be interrupted too; bound retries like read/write. */
    source_fd = rc_io_open_with_retry(source_path,
                                      O_RDONLY | O_NOFOLLOW | O_NONBLOCK,
                                      FIREWALL_HOOK_FILE_OPEN, NULL);
    if (source_fd < 0)
        goto fail;
    if (fstat(source_fd, &source_stat) != 0)
        goto fail;
    if (!S_ISREG(source_stat.st_mode) || source_stat.st_uid != geteuid() ||
        source_stat.st_nlink != 1 ||
        (source_stat.st_mode & (S_IWGRP | S_IWOTH)) != 0 ||
        source_stat.st_size < 0 ||
        (unsigned long long)source_stat.st_size > FIREWALL_HOOK_FILE_MAX_BYTES) {
        errno = EPERM;
        goto fail;
    }
    if (snprintf(template_path, sizeof(template_path), "%s/%sXXXXXX",
                 private_dir, prefix) < 0) {
        errno = EINVAL;
        goto fail;
    }
    staged_fd = firewall_hook_file_create_fd_with_retry(
        template_path, sizeof(template_path), FIREWALL_HOOK_FILE_MKSTEMP);
    if (staged_fd < 0)
        goto fail;
    created = 1;
    /* Keep the owner's execute intent for scripts while never copying group/other bits. */
    if (firewall_hook_file_fchmod_with_retry(
            staged_fd, S_IRUSR | S_IWUSR |
            ((source_stat.st_mode & S_IXUSR) ? S_IXUSR : 0),
            FIREWALL_HOOK_FILE_FCHMOD) != 0)
        goto fail;
    for (;;) {
        amount = FIREWALL_HOOK_FILE_READ(source_fd, buffer, sizeof(buffer));
        if (amount < 0) {
            if (rc_io_retry_on_eintr(errno, &read_interruptions))
                continue;
            goto fail;
        }
        rc_io_retry_progress(&read_interruptions);
        if (amount == 0)
            break;
        total += (size_t)amount;
        if (total > FIREWALL_HOOK_FILE_MAX_BYTES) {
            errno = EFBIG;
            goto fail;
        }
        {
            ssize_t offset = 0;
            while (offset < amount) {
                ssize_t written = FIREWALL_HOOK_FILE_WRITE(
                    staged_fd, buffer + offset, (size_t)(amount - offset));
                if (written < 0) {
                    if (rc_io_retry_on_eintr(errno, &write_interruptions))
                        continue;
                    goto fail;
                }
                rc_io_retry_progress(&write_interruptions);
                if (written == 0) {
                    errno = EIO;
                    goto fail;
                }
                offset += written;
            }
        }
    }
    if (close(source_fd) != 0) {
        source_fd = -1;
        goto fail;
    }
    source_fd = -1;
    if (close(staged_fd) != 0) {
        staged_fd = -1;
        goto fail;
    }
    staged_fd = -1;
    if (snprintf(staged_path, staged_path_size, "%s", template_path) < 0 ||
        strlen(template_path) >= staged_path_size) {
        errno = ENAMETOOLONG;
        goto fail;
    }
    return 0;

fail:
    if (errno)
        saved_errno = errno;
    if (source_fd >= 0)
        close(source_fd);
    if (staged_fd >= 0)
        close(staged_fd);
    if (created &&
        firewall_hook_file_remove_with(
            template_path, FIREWALL_HOOK_FILE_UNLINK) != 0) {
        /* Keep ownership visible so the caller can make a second cleanup attempt. */
        memcpy(staged_path, template_path, strlen(template_path) + 1);
    } else {
        staged_path[0] = '\0';
    }
    errno = saved_errno;
    return -1;
}

static int
firewall_hook_file_remove_with(char *staged_path,
                               firewall_hook_file_unlink_fn unlink_fn)
{
    unsigned int interruptions = 0;

    if (!staged_path || !unlink_fn) {
        errno = EINVAL;
        return -1;
    }
    if (!staged_path[0])
        return 0;
    for (;;) {
        int status, saved_errno;

        errno = 0;
        status = unlink_fn(staged_path);
        if (status == 0 || (status != 0 && errno == ENOENT)) {
            staged_path[0] = '\0';
            return 0;
        }
        saved_errno = errno ? errno : EIO;
        if (rc_io_retry_on_eintr(saved_errno, &interruptions))
            continue;
        errno = saved_errno;
        return -1;
    }
}

static int
firewall_hook_file_remove(char *staged_path)
{
    return firewall_hook_file_remove_with(staged_path, FIREWALL_HOOK_FILE_UNLINK);
}
#define FIREWALL_HOOK_CLEANUP_MAX_PENDING 8U
#define FIREWALL_HOOK_CLEANUP_PATH_SIZE 256U

typedef struct {
    unsigned int count;
    int untracked;
    char paths[FIREWALL_HOOK_CLEANUP_MAX_PENDING]
              [FIREWALL_HOOK_CLEANUP_PATH_SIZE];
} firewall_hook_cleanup_registry_t;

typedef int (*firewall_hook_cleanup_remove_fn)(char *path, void *context);

static int
firewall_hook_cleanup_path_is_safe(const char *path)
{
    const unsigned char *p;

    if (!path || strncmp(path, "/home/root/", 11) != 0 ||
        !path[11] || strlen(path) >= FIREWALL_HOOK_CLEANUP_PATH_SIZE ||
        strchr(path + 11, '/') != NULL || strcmp(path + 11, ".") == 0 ||
        strcmp(path + 11, "..") == 0)
        return 0;

    for (p = (const unsigned char *)path + 11; *p; ++p) {
        if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') || *p == '.' || *p == '_' || *p == '-'))
            return 0;
        if (*p == '.' && p[1] == '.')
            return 0;
    }
    return 1;
}

/* Track a failed unlink before the caller's stack-owned path goes out of scope. */
static int
firewall_hook_cleanup_registry_track(firewall_hook_cleanup_registry_t *registry,
                                     const char *path)
{
    unsigned int i;

    if (!registry || !firewall_hook_cleanup_path_is_safe(path)) {
        if (registry)
            registry->untracked = 1;
        errno = EINVAL;
        return -1;
    }
    for (i = 0; i < registry->count; ++i)
        if (strcmp(registry->paths[i], path) == 0)
            return 0;
    if (registry->untracked ||
        registry->count >= FIREWALL_HOOK_CLEANUP_MAX_PENDING) {
        registry->untracked = 1;
        errno = ENOSPC;
        return -1;
    }
    memcpy(registry->paths[registry->count], path, strlen(path) + 1);
    ++registry->count;
    return 0;
}

/* Retry every retained path; failed entries remain owned by the registry. */
static int
firewall_hook_cleanup_registry_retry(firewall_hook_cleanup_registry_t *registry,
                                     firewall_hook_cleanup_remove_fn remove_fn,
                                     void *context)
{
    unsigned int i, j;
    int failed, saved_errno;

    if (!registry || !remove_fn) {
        errno = EINVAL;
        return -1;
    }
    if (registry->untracked) {
        errno = EBUSY;
        return -1;
    }

    failed = 0;
    saved_errno = 0;
    i = 0;
    while (i < registry->count) {
        char candidate[FIREWALL_HOOK_CLEANUP_PATH_SIZE];

        memcpy(candidate, registry->paths[i], sizeof(candidate));
        errno = 0;
        if (remove_fn(candidate, context) == 0) {
            for (j = i + 1; j < registry->count; ++j)
                memcpy(registry->paths[j - 1], registry->paths[j],
                       sizeof(registry->paths[j - 1]));
            --registry->count;
            registry->paths[registry->count][0] = '\0';
        } else {
            if (!saved_errno)
                saved_errno = errno ? errno : EIO;
            failed = 1;
            ++i;
        }
    }
    if (failed) {
        errno = saved_errno;
        return -1;
    }
    return 0;
}

#endif
