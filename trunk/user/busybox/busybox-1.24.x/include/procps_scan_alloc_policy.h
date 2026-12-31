#ifndef PROCPS_SCAN_ALLOC_POLICY_H
#define PROCPS_SCAN_ALLOC_POLICY_H

#include <dirent.h>
#include <errno.h>
#include <stddef.h>

typedef void *(*procps_scan_calloc_fn)(size_t count, size_t size);
typedef DIR *(*procps_scan_opendir_fn)(const char *path);
typedef void (*procps_scan_free_fn)(void *state);

/*
 * Initialize the procfs iterator without fatal xzalloc()/xopendir() calls.
 * Some callers (notably killall5) may already have stopped peer processes
 * before starting enumeration, so allocation/open failures must be returned.
 */
static inline int
procps_scan_allocate_with(size_t state_size,
                          procps_scan_calloc_fn calloc_fn,
                          procps_scan_opendir_fn opendir_fn,
                          procps_scan_free_fn free_fn,
                          void **state_out, DIR **directory_out)
{
    int saved_errno;
    int open_error;

    if (state_out)
        *state_out = NULL;
    if (directory_out)
        *directory_out = NULL;
    if (state_size == 0 || calloc_fn == NULL || opendir_fn == NULL ||
        free_fn == NULL || state_out == NULL || directory_out == NULL) {
        errno = EINVAL;
        return -1;
    }

    saved_errno = errno;
    *state_out = calloc_fn(1, state_size);
    if (*state_out == NULL) {
        errno = ENOMEM;
        return -1;
    }

    errno = 0;
    *directory_out = opendir_fn("/proc");
    if (*directory_out == NULL) {
        open_error = errno > 0 ? errno : EIO;
        free_fn(*state_out);
        *state_out = NULL;
        errno = open_error;
        return -1;
    }

    errno = saved_errno;
    return 0;
}

#endif
