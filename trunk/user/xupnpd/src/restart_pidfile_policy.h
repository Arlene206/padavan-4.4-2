/*
 * Strict xupnpd process-generation PID-file and Linux proc-stat parsers.
 * PID files bind the numeric PID to /proc/<pid>/stat field 22 (starttime).
 */
#ifndef XUPNPD_RESTART_PIDFILE_POLICY_H
#define XUPNPD_RESTART_PIDFILE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <sys/types.h>

static inline int
xupnpd_parse_pidfile_identity(const char *contents, size_t length,
                              pid_t *pid_out,
                              unsigned long long *start_time_out)
{
    size_t position = 0;
    unsigned long pid_value = 0;
    unsigned long long start_time = 0;

    if (!contents || !pid_out || !start_time_out || length == 0) {
        errno = EINVAL;
        return -1;
    }

    while (position < length &&
           contents[position] >= '0' && contents[position] <= '9') {
        unsigned long digit = (unsigned long)(contents[position] - '0');

        if (pid_value > ((unsigned long)INT_MAX - digit) / 10UL) {
            errno = ERANGE;
            return -1;
        }
        pid_value = pid_value * 10UL + digit;
        position++;
    }
    if (position == 0 || pid_value == 0 || position >= length ||
        contents[position] != ' ') {
        errno = EINVAL;
        return -1;
    }

    position++;
    {
        size_t start_position = position;

        while (position < length &&
               contents[position] >= '0' && contents[position] <= '9') {
            unsigned int digit =
                (unsigned int)(contents[position] - '0');

            if (start_time > (~0ULL - digit) / 10ULL) {
                errno = ERANGE;
                return -1;
            }
            start_time = start_time * 10ULL + digit;
            position++;
        }
        if (position == start_position || start_time == 0ULL) {
            errno = EINVAL;
            return -1;
        }
    }

    if (position < length) {
        if (contents[position] == '\n' && position + 1U == length) {
            position++;
        } else if (contents[position] == '\r' &&
                   position + 2U == length &&
                   contents[position + 1U] == '\n') {
            position += 2U;
        }
    }
    if (position != length) {
        errno = EINVAL;
        return -1;
    }

    *pid_out = (pid_t)pid_value;
    *start_time_out = start_time;
    errno = 0;
    return 0;
}

/*
 * Parse field 22 (starttime) from /proc/<pid>/stat. The command name is
 * enclosed in parentheses and may itself contain spaces or ')' characters;
 * the final ')' before the state field is the only safe delimiter.
 */
static inline int
xupnpd_parse_proc_stat_start_time(const char *contents, size_t length,
                                  pid_t expected_pid,
                                  unsigned long long *start_time_out)
{
    size_t position = 0;
    size_t close_paren = 0;
    unsigned long pid_value = 0;
    unsigned long long start_time = 0;
    unsigned int field;
    int found_close = 0;

    if (!contents || !start_time_out || expected_pid <= 0 || length == 0) {
        errno = EINVAL;
        return -1;
    }
    while (position < length &&
           contents[position] >= '0' && contents[position] <= '9') {
        unsigned long digit = (unsigned long)(contents[position] - '0');

        if (pid_value > ((unsigned long)INT_MAX - digit) / 10UL) {
            errno = ERANGE;
            return -1;
        }
        pid_value = pid_value * 10UL + digit;
        position++;
    }
    if (position == 0 || pid_value != (unsigned long)expected_pid ||
        position + 1U >= length || contents[position] != ' ' ||
        contents[position + 1U] != '(') {
        errno = EINVAL;
        return -1;
    }

    for (; position < length; position++) {
        if (contents[position] == ')') {
            close_paren = position;
            found_close = 1;
        }
    }
    if (!found_close || close_paren + 2U >= length ||
        contents[close_paren + 1U] != ' ') {
        errno = EINVAL;
        return -1;
    }
    position = close_paren + 2U;

    for (field = 3; field <= 22; field++) {
        size_t token_start;

        while (position < length && contents[position] == ' ')
            position++;
        token_start = position;
        while (position < length && contents[position] != ' ' &&
               contents[position] != '\n' && contents[position] != '\r')
            position++;
        if (position == token_start) {
            errno = EINVAL;
            return -1;
        }
        if (field == 3 && position - token_start != 1U) {
            errno = EINVAL;
            return -1;
        }
        if (field == 22) {
            size_t digit_position;

            for (digit_position = token_start;
                 digit_position < position; digit_position++) {
                unsigned int digit;

                if (contents[digit_position] < '0' ||
                    contents[digit_position] > '9') {
                    errno = EINVAL;
                    return -1;
                }
                digit = (unsigned int)(contents[digit_position] - '0');
                if (start_time > (~0ULL - digit) / 10ULL) {
                    errno = ERANGE;
                    return -1;
                }
                start_time = start_time * 10ULL + digit;
            }
            if (start_time == 0ULL) {
                errno = EINVAL;
                return -1;
            }
            *start_time_out = start_time;
            errno = 0;
            return 0;
        }
    }
    errno = EINVAL;
    return -1;
}


/*
 * The daemon calls the restart API directly, while its HTTP UI calls it from
 * process_http()'s direct child. Never treat an unrelated process as the
 * daemon merely because it can read the same pidfile.
 */
static inline int
xupnpd_restart_caller_matches_pidfile(pid_t caller_pid, pid_t parent_pid,
                                      pid_t pidfile_pid)
{
    if (caller_pid <= 1 || pidfile_pid <= 1)
        return 0;
    return pidfile_pid == caller_pid ||
           (parent_pid > 1 && pidfile_pid == parent_pid);
}

/* Actions allowed after the original process generation has disappeared. */
typedef enum {
    XUPNPD_STALE_RESTART_NONE = 0,
    XUPNPD_STALE_RESTART_UNLINK_PIDFILE = 1,
    XUPNPD_STALE_RESTART_WITH_MISSING_PIDFILE = 2
} xupnpd_stale_restart_action_t;

static inline xupnpd_stale_restart_action_t
xupnpd_stale_restart_decide(int generation_state, pid_t pidfile_pid,
                            unsigned long long pidfile_start_time,
                            int pidfile_missing, pid_t expected_pid,
                            unsigned long long expected_start_time)
{
    if (expected_pid <= 0 || expected_start_time == 0ULL ||
        generation_state != 0)
        return XUPNPD_STALE_RESTART_NONE;
    if (pidfile_pid == expected_pid &&
        pidfile_start_time == expected_start_time)
        return XUPNPD_STALE_RESTART_UNLINK_PIDFILE;
    if (pidfile_missing && pidfile_pid < 0)
        return XUPNPD_STALE_RESTART_WITH_MISSING_PIDFILE;
    return XUPNPD_STALE_RESTART_NONE;
}


/*
 * A signal is safe only for the exact live /proc generation. The PID file
 * may already have been unlinked by the daemon while it completes shutdown;
 * in that case the independently verified start time remains authoritative.
 */
static inline int
xupnpd_restart_signal_allowed(int generation_state, int pidfile_status,
                              int pidfile_matches)
{
    if (generation_state != 1)
        return 0;
    if (pidfile_status == 0)
        return pidfile_matches != 0;
    return pidfile_status == ENOENT;
}

/* Process-group shutdown is safe only after setsid() returns a valid session ID. */
static inline int
xupnpd_session_group_shutdown_allowed(int session_id)
{
    return session_id > 0;
}

#endif /* XUPNPD_RESTART_PIDFILE_POLICY_H */
