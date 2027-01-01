#include <assert.h>
#include <stdio.h>

#include "lpd_busy_request_policy.h"

static void
test_busy_session_accepts_only_open_for_occupied_reply(void)
{
    assert(lpd_busy_reject_non_open_packet(1, 1, 0) == 1);
    assert(lpd_busy_reject_non_open_packet(1, 0, 0) == 1);
    assert(lpd_busy_reject_non_open_packet(1, 1, 1) == 0);
    assert(lpd_busy_printer_open_allowed(1, 0) == 0);
    assert(lpd_busy_printer_open_allowed(1, 1) == 0);
}

static void
test_busy_parent_cannot_cancel_the_active_print_worker(void)
{
    assert(lpd_remove_request_allowed(1) == 0);
    assert(lpd_remove_request_allowed(0) == 1);
}

static void
test_worker_open_requires_no_other_local_owner(void)
{
    assert(lpd_busy_reject_non_open_packet(0, 1, 0) == 0);
    assert(lpd_busy_reject_non_open_packet(0, 0, 0) == 0);
    assert(lpd_busy_printer_open_allowed(0, 0) == 1);
    assert(lpd_busy_printer_open_allowed(0, 1) == 0);
}

int
main(void)
{
    test_busy_session_accepts_only_open_for_occupied_reply();
    test_busy_parent_cannot_cancel_the_active_print_worker();
    test_worker_open_requires_no_other_local_owner();
    puts("LPD busy-request admission policy: PASS");
    return 0;
}
