#ifndef LPD_QUEUE_NAME_POLICY_H
#define LPD_QUEUE_NAME_POLICY_H

#include <errno.h>
#include <string.h>

/*
 * The LPR command handlers receive a writable, bounded request-line buffer.
 * Keep the historical trailing-field trim without copying an untrusted
 * queue token into a fixed-size stack array.
 */
static inline int
lpd_queue_name_prepare(char *input)
{
    char *last_space;

    if (input == NULL) {
        errno = EINVAL;
        return -1;
    }

    while ((last_space = strrchr(input, ' ')) != NULL)
        *last_space = '\0';

    return 0;
}

#endif /* LPD_QUEUE_NAME_POLICY_H */
