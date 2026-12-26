#ifndef RSTATS_WISP_HISTORY_POLICY_H
#define RSTATS_WISP_HISTORY_POLICY_H

#include <errno.h>

/*
 * WISP traffic history is only meaningful when the checked router-side
 * classification is known. Preserve UNKNOWN as an error instead of treating
 * the legacy boolean wrapper's fail-closed value as an active WISP.
 */
static inline int
rstats_wisp_history_status(int query_status, int wisp_is_active,
                           int *history_eligible)
{
    if (!history_eligible)
        return EINVAL;
    *history_eligible = 0;
    if (query_status != 0)
        return query_status > 0 ? query_status : EIO;
    if (wisp_is_active != 0 && wisp_is_active != 1)
        return EINVAL;

    *history_eligible = wisp_is_active;
    return 0;
}

#endif /* RSTATS_WISP_HISTORY_POLICY_H */
