#ifndef LPD_CHILD_IDENTITY_POLICY_H
#define LPD_CHILD_IDENTITY_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define LPD_CHILD_STAT_BUFFER_SIZE 4096U

struct lpd_child_record {
    pid_t pid;
    unsigned long long start_time;
};

/* Parse /proc/PID/stat, using the final ')' because comm may contain ')'. */
static inline int
lpd_child_parse_proc_stat(const char *record, size_t length,
                          pid_t expected_pid, unsigned long long *start_time)
{
    char buffer[LPD_CHILD_STAT_BUFFER_SIZE];
    char *left, *right, *cursor, *token_end, *p;
    unsigned long pid_value = 0;
    unsigned long long start_value = 0;
    unsigned int field;

    if (!record || !start_time || expected_pid <= 1 || length == 0 ||
        length >= sizeof(buffer) || memchr(record, '\0', length) != NULL) {
        errno = EINVAL;
        return -1;
    }
    memcpy(buffer, record, length);
    buffer[length] = '\0';

    left = strchr(buffer, '(');
    right = strrchr(buffer, ')');
    if (!left || !right || right <= left || left == buffer ||
        left[-1] != ' ' || right[1] != ' ') {
        errno = EPROTO;
        return -1;
    }

    for (p = buffer; p < left - 1; ++p) {
        unsigned int digit;
        if (*p < '0' || *p > '9') {
            errno = EPROTO;
            return -1;
        }
        digit = (unsigned int)(*p - '0');
        if (pid_value > ((unsigned long)INT_MAX - digit) / 10UL) {
            errno = ERANGE;
            return -1;
        }
        pid_value = pid_value * 10UL + digit;
    }
    if (pid_value != (unsigned long)expected_pid) {
        errno = EPROTO;
        return -1;
    }

    cursor = right + 2;
    for (field = 3; field <= 22; ++field) {
        while (*cursor == ' ' || *cursor == '\t')
            ++cursor;
        token_end = cursor;
        while (*token_end && *token_end != ' ' && *token_end != '\t' &&
               *token_end != '\n')
            ++token_end;
        if (token_end == cursor) {
            errno = EPROTO;
            return -1;
        }
        if (field == 3 &&
            (token_end - cursor != 1 || !strchr("RSDZTtXxKWPI", *cursor))) {
            errno = EPROTO;
            return -1;
        }
        if (field == 22) {
            for (p = cursor; p < token_end; ++p) {
                unsigned int digit;
                if (*p < '0' || *p > '9') {
                    errno = EPROTO;
                    return -1;
                }
                digit = (unsigned int)(*p - '0');
                if (start_value > ULLONG_MAX / 10ULL ||
                    (start_value == ULLONG_MAX / 10ULL &&
                     digit > (unsigned int)(ULLONG_MAX % 10ULL))) {
                    errno = ERANGE;
                    return -1;
                }
                start_value = start_value * 10ULL + digit;
            }
            if (start_value == 0ULL) {
                errno = EPROTO;
                return -1;
            }
        }
        cursor = token_end;
    }

    *start_time = start_value;
    errno = 0;
    return 0;
}

/* 1 = exact generation; 0 = confirmed gone/replaced; -1 = unknown/error. */
static inline int
lpd_child_identity_classify(int read_status, int read_error,
                            unsigned long long expected_start_time,
                            unsigned long long actual_start_time)
{
    if (read_status != 0) {
        if (read_error == ENOENT || read_error == ESRCH) {
            errno = 0;
            return 0;
        }
        errno = read_error > 0 ? read_error : EIO;
        return -1;
    }
    if (expected_start_time == 0ULL || actual_start_time == 0ULL) {
        errno = EINVAL;
        return -1;
    }
    if (actual_start_time != expected_start_time) {
        errno = ESRCH;
        return 0;
    }
    errno = 0;
    return 1;
}


/*
 * waitpid() releases a child's numeric PID before returning. Retire every
 * matching registry entry here, before the caller can run a completion
 * callback that forks and registers a new child with a reused PID. The
 * /proc start_time field is clock-tick granular, so immediate PID reuse can
 * otherwise make an old record appear to describe the new child.
 */
static inline int
lpd_child_registry_retire_reaped_pid(pid_t reaped_pid, char **records,
                                     int *record_count)
{
    int read_index, write_index = 0;
    int original_count, retired = 0;

    if (reaped_pid <= 0 || !record_count || *record_count < 0 ||
        (*record_count > 0 && !records)) {
        errno = EINVAL;
        return -1;
    }

    original_count = *record_count;
    for (read_index = 0; read_index < original_count; ++read_index) {
        struct lpd_child_record *record;

        if (!records[read_index])
            continue;
        record = (struct lpd_child_record *)records[read_index];
        if (record->pid == reaped_pid) {
            free(record);
            ++retired;
            continue;
        }
        records[write_index++] = records[read_index];
    }

    *record_count = write_index;
    while (write_index < original_count)
        records[write_index++] = NULL;
    return retired;
}

#endif /* LPD_CHILD_IDENTITY_POLICY_H */
