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
