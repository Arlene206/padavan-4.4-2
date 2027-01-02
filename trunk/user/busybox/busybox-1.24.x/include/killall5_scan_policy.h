#ifndef KILLALL5_SCAN_POLICY_H
#define KILLALL5_SCAN_POLICY_H

#include <errno.h>

/* -o accepts exactly one positive, representable PID token. */
static inline int
killall5_omit_pid_is_valid(int parsed, int parse_error, int consumed_all)
{
    return parse_error == 0 && consumed_all && parsed > 0;
}

enum killall5_generation_decision {
    KILLALL5_GENERATION_ERROR = -1,
    KILLALL5_GENERATION_SKIP = 0,
    KILLALL5_GENERATION_SIGNAL = 1
};

/* An empty or PID-1-only /proc view cannot prove the target inventory. */
static inline int
killall5_inventory_is_complete(int scan_error, int non_init_pid_seen)
{
    return scan_error == 0 && non_init_pid_seen != 0;
}

/* Only undo a cohort stop that this invocation successfully established. */
static inline int
killall5_should_resume_cohort(int stop_requested, int stop_succeeded)
{
    return stop_requested != 0 && stop_succeeded != 0;
}

/* Normalize a failed checked-growth errno before leaving the stopped cohort. */
static inline int killall5_stage_allocation_error(int allocation_error)
{
    return allocation_error > 0 ? allocation_error : ENOMEM;
}

static inline enum killall5_generation_decision
killall5_generation_decision(int identity_status, int identity_error)
{
    if (identity_status > 0)
        return KILLALL5_GENERATION_SIGNAL;
    if (identity_status == 0 ||
        (identity_status < 0 && identity_error == EAGAIN))
        return KILLALL5_GENERATION_SKIP;
    return KILLALL5_GENERATION_ERROR;
}

#endif
