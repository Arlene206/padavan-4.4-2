#include <assert.h>
#include <stdio.h>

#include "lpd_printer_lock_policy.h"

static void
apply_printer_state_change_if_locked(int lock_fd, int *state)
{
    if (!lpd_printer_lock_is_held(lock_fd))
        return;
    *state = 1;
}

static void
test_failed_lock_never_authorizes_shared_state_changes(void)
{
    int state = 0;

    apply_printer_state_change_if_locked(-1, &state);
    assert(state == 0);
    apply_printer_state_change_if_locked(-2, &state);
    assert(state == 0);
}

static void
test_descriptor_zero_is_a_valid_lock(void)
{
    int state = 0;

    apply_printer_state_change_if_locked(0, &state);
    assert(state == 1);
    assert(lpd_printer_lock_is_held(1));
}

int
main(void)
{
    test_failed_lock_never_authorizes_shared_state_changes();
    test_descriptor_zero_is_a_valid_lock();
    puts("LPRng printer-state lock fail-closed policy: PASS");
    return 0;
}
