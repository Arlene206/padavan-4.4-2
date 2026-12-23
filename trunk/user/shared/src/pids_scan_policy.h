#ifndef PADAVAN_PIDS_SCAN_POLICY_H
#define PADAVAN_PIDS_SCAN_POLICY_H

#include <dirent.h>
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>

/* ctype accepts EOF or an unsigned-char value only. Keep the cast in
 * one helper so legacy numeric conversion never passes negative signed char. */
static inline int
pids_scan_numeric_char_is_alnum(int character)
{
    return isalnum((unsigned char)character) != 0;
}

enum pids_scan_read_result {
    PIDS_SCAN_READ_ERROR = -1,
    PIDS_SCAN_READ_VANISHED = 0,
    PIDS_SCAN_READ_EMPTY = 1,
    PIDS_SCAN_READ_DATA = 2
};

/* Only a process that vanished during the procfs walk is a normal race. */
static inline enum pids_scan_read_result
pids_scan_classify_read(ssize_t count, int error, int empty_is_valid)
{
    if (count < 0)
        return (error == ENOENT || error == ESRCH) ?
            PIDS_SCAN_READ_VANISHED : PIDS_SCAN_READ_ERROR;
    if (count == 0)
        return empty_is_valid ? PIDS_SCAN_READ_EMPTY : PIDS_SCAN_READ_ERROR;
    return PIDS_SCAN_READ_DATA;
}

/*
 * Close a procfs iterator without losing an earlier scan error. Detach the
 * pointer before close so common cleanup can never close it twice.
 */
static inline int
pids_scan_close_directory(DIR **directory, int (*close_fn)(DIR *),
                          int first_error)
{
    DIR *dir;
    int close_status;
    int close_error;

    if (first_error < 0)
        first_error = EIO;
    if (!directory)
        return first_error > 0 ? first_error : EINVAL;
    dir = *directory;
    if (!dir)
        return first_error;
    if (!close_fn)
        return first_error > 0 ? first_error : EINVAL;

    *directory = NULL;
    errno = 0;
    close_status = close_fn(dir);
    close_error = errno;

    if (first_error > 0)
        return first_error;
    if (close_status == 0)
        return 0;
    return close_error > 0 ? close_error : EIO;
}

/*
 * argv0 and argv_len describe only the current procfs entry. procps_scan()
 * reuses its status object for the next PID, including paths that fail before
 * /cmdline is read, so discard the previous command line before any such exit.
 */
static inline void
pids_scan_reset_argv(char **argv0, unsigned int *argv_len)
{
    if (argv0 && *argv0) {
        free(*argv0);
        *argv0 = NULL;
    }

    if (argv_len)
        *argv_len = 0;
}

#endif /* PADAVAN_PIDS_SCAN_POLICY_H */
