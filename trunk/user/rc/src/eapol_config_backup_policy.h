#ifndef PADAVAN_EAPOL_CONFIG_BACKUP_POLICY_H
#define PADAVAN_EAPOL_CONFIG_BACKUP_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Copy the current WPA configuration to a same-directory, mode-0600 backup.
 * A missing configuration is valid. Other errors leave the original intact. */
static inline int
wpa_eapol_config_backup_create(const char *config_path, char *backup_path,
                               size_t backup_path_size, int *had_previous)
{
    char buffer[4096];
    ssize_t count, written;
    size_t offset;
    struct stat st;
    int source_fd = -1, backup_fd = -1;
    int length, saved_errno, backup_created = 0;

    if (!config_path || !config_path[0] || !backup_path ||
        backup_path_size == 0 || !had_previous) {
        errno = EINVAL;
        return EINVAL;
    }

    backup_path[0] = '\0';
    *had_previous = 0;
    source_fd = open(config_path, O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
    if (source_fd < 0) {
        if (errno == ENOENT) {
            errno = 0;
            return 0;
        }
        return errno ? errno : EIO;
    }

    if (fstat(source_fd, &st) != 0)
        goto failed;
    if (!S_ISREG(st.st_mode)) {
        errno = EINVAL;
        goto failed;
    }

    length = snprintf(backup_path, backup_path_size, "%s.backup.XXXXXX",
                      config_path);
    if (length < 0)
        goto failed;
    if ((size_t)length >= backup_path_size) {
        errno = ENAMETOOLONG;
        goto failed;
    }

    backup_fd = mkstemp(backup_path);
    if (backup_fd < 0)
        goto failed;
    backup_created = 1;
    if (fchmod(backup_fd, S_IRUSR | S_IWUSR) != 0)
        goto failed;

    for (;;) {
        count = read(source_fd, buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            goto failed;
        if (count == 0)
            break;

        offset = 0;
        while (offset < (size_t)count) {
            written = write(backup_fd, buffer + offset,
                            (size_t)count - offset);
            if (written < 0 && errno == EINTR)
                continue;
            if (written <= 0) {
                if (written == 0)
                    errno = EIO;
                goto failed;
            }
            offset += (size_t)written;
        }
    }

    if (fsync(backup_fd) != 0)
        goto failed;
    if (close(backup_fd) != 0) {
        backup_fd = -1;
        goto failed;
    }
    backup_fd = -1;
    if (close(source_fd) != 0) {
        source_fd = -1;
        goto failed;
    }
    source_fd = -1;

    *had_previous = 1;
    errno = 0;
    return 0;

failed:
    saved_errno = errno ? errno : EIO;
    if (backup_fd >= 0)
        (void)close(backup_fd);
    if (source_fd >= 0)
        (void)close(source_fd);
    if (backup_created)
        (void)unlink(backup_path);
    backup_path[0] = '\0';
    *had_previous = 0;
    errno = saved_errno;
    return saved_errno;
}


/* Restore the prior file, or remove the newly published file if none existed. */
static inline int
wpa_eapol_config_backup_restore(const char *config_path,
                                const char *backup_path, int had_previous)
{
    if (!config_path || !config_path[0] ||
        (had_previous != 0 && had_previous != 1) ||
        (had_previous && (!backup_path || !backup_path[0])) ||
        (!had_previous && backup_path && backup_path[0])) {
        errno = EINVAL;
        return EINVAL;
    }

    if (had_previous) {
        if (rename(backup_path, config_path) != 0)
            return errno ? errno : EIO;
        errno = 0;
        return 0;
    }

    if (unlink(config_path) != 0 && errno != ENOENT)
        return errno ? errno : EIO;
    errno = 0;
    return 0;
}


static inline int
wpa_eapol_config_backup_discard(const char *backup_path, int had_previous)
{
    if (had_previous != 0 && had_previous != 1) {
        errno = EINVAL;
        return EINVAL;
    }
    if (!had_previous) {
        if (backup_path && backup_path[0]) {
            errno = EINVAL;
            return EINVAL;
        }
        return 0;
    }
    if (!backup_path || !backup_path[0]) {
        errno = EINVAL;
        return EINVAL;
    }
    if (unlink(backup_path) != 0 && errno != ENOENT)
        return errno ? errno : EIO;
    errno = 0;
    return 0;
}

#endif /* PADAVAN_EAPOL_CONFIG_BACKUP_POLICY_H */
