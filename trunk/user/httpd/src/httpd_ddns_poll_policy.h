#ifndef HTTPD_DDNS_POLL_POLICY_H
#define HTTPD_DDNS_POLL_POLICY_H

#include <errno.h>
#include <string.h>

/* Never mistake a failed checked read for a completed result to clear. */
static inline int
httpd_ddns_poll_response_status(int flush_result, int saved_errno)
{
    if (flush_result == 0)
        return 0;
    return saved_errno > 0 ? saved_errno : EIO;
}

/*
 * Clear a terminal result only if the value observed after the response was
 * flushed is still the exact value sent to the browser.
 */
static inline int
httpd_ddns_poll_clear_matches(int read_result, int saved_errno,
                              const char *current_value,
                              const char *reported_value,
                              int *should_clear)
{
    if (!should_clear || !reported_value)
        return EINVAL;
    *should_clear = 0;
    if (read_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (read_result > 1)
        return EIO;
    if (read_result == 0)
        return 0;
    if (!current_value)
        return EIO;
    *should_clear = strcmp(current_value, reported_value) == 0 &&
                    strcmp(current_value, "ddns_query") != 0;
    return 0;
}

static inline int
httpd_ddns_poll_should_clear(int read_result, int saved_errno,
                             const char *value, int *should_clear)
{
    if (!should_clear)
        return EINVAL;
    *should_clear = 0;

    if (read_result < 0)
        return saved_errno > 0 ? saved_errno : EIO;
    if (read_result > 1)
        return EIO;
    if (read_result == 1 && !value)
        return EIO;

    *should_clear = read_result == 0 || strcmp(value, "ddns_query") != 0;
    return 0;
}

#endif /* HTTPD_DDNS_POLL_POLICY_H */
