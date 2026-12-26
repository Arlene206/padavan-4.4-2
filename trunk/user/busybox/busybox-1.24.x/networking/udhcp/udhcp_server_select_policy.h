/* SPDX-License-Identifier: GPL-2.0 */
#ifndef UDHCP_SERVER_SELECT_POLICY_H
#define UDHCP_SERVER_SELECT_POLICY_H

#include <errno.h>

/*
 * select() does not leave fd_set contents usable after EINTR. The caller
 * must rebuild its read set and wait again so queued self-pipe signals are
 * consumed through the normal ready-descriptor path.
 */
static inline int
udhcp_server_select_interrupted(int select_result, int error_number)
{
    return select_result < 0 && error_number == EINTR;
}

/* A non-EINTR select failure is not recoverable by rebuilding fd_set. */
static inline int
udhcp_server_select_requires_shutdown(int select_result, int error_number)
{
    return select_result < 0 && error_number != EINTR;
}

#endif /* UDHCP_SERVER_SELECT_POLICY_H */
