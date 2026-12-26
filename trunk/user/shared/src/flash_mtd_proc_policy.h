#ifndef FLASH_MTD_PROC_POLICY_H
#define FLASH_MTD_PROC_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

#include "process_io_retry_policy.h"

#define FLASH_MTD_PROC_LINE_SIZE 128U

static inline int
flash_mtd_proc_parse_line(const char *line, const char *partition)
{
    char name[64];
    char *quote;
    int index;

    if (!line || !partition || !*partition) {
        errno = EINVAL;
        return -1;
    }
    if (sscanf(line, "mtd%d: %*s %*s \"%63s\"", &index, name) != 2)
        return -1;

    quote = strchr(name, '"');
    if (quote)
        *quote = '\0';

    return strcmp(partition, name) == 0 ? index : -1;
}

/*
 * Read /proc/mtd incrementally. Retrying a failed read preserves partial
 * lines and avoids treating a transient signal as a missing partition.
 */
static inline int
flash_mtd_proc_mtd_index_with_reader(int fd, const char *partition,
                                     process_io_read_callback reader,
                                     void *context)
{
    char input[128];
    char line[FLASH_MTD_PROC_LINE_SIZE];
    size_t line_length = 0;
    int discard_line = 0;
    int skip_header = 1;

    if (fd < 0 || !partition || !*partition || !reader) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        ssize_t count = process_io_read_with_retry(
            fd, input, sizeof(input), reader, context);
        size_t i;

        if (count < 0) {
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (count == 0) {
            if (!skip_header && !discard_line && line_length > 0) {
                int index;

                line[line_length] = '\0';
                index = flash_mtd_proc_parse_line(line, partition);
                if (index >= 0) {
                    errno = 0;
                    return index;
                }
            }
            errno = ENOENT;
            return -1;
        }

        for (i = 0; i < (size_t)count; ++i) {
            if (input[i] == '\n') {
                if (skip_header) {
                    skip_header = 0;
                } else if (!discard_line && line_length > 0) {
                    int index;

                    line[line_length] = '\0';
                    index = flash_mtd_proc_parse_line(line, partition);
                    if (index >= 0) {
                        errno = 0;
                        return index;
                    }
                }
                line_length = 0;
                discard_line = 0;
            } else if (!discard_line) {
                if (line_length + 1U < sizeof(line)) {
                    line[line_length++] = input[i];
                } else {
                    line_length = 0;
                    discard_line = 1;
                }
            }
        }
    }
}

#endif /* FLASH_MTD_PROC_POLICY_H */
