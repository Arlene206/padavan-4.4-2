/* GNU89 regression tests for ordered RTL8367C hardware status handling. */
#include <assert.h>
#include <stdio.h>

#include "rtl8367c_status_steps_policy.h"

struct mock_steps {
    int statuses[5];
    unsigned int calls;
    unsigned int seen[5];
};

static int
mock_apply_step(void *context, unsigned int step)
{
    struct mock_steps *mock = (struct mock_steps *)context;
    unsigned int call = mock->calls;

    assert(call < 5U);
    mock->seen[call] = step;
    mock->calls++;
    return mock->statuses[step];
}

static void
test_success_runs_all_steps_in_order(void)
{
    struct mock_steps mock = {0};

    assert(rtl8367c_apply_steps_status(&mock, 4U,
               mock_apply_step) == 0);
    assert(mock.calls == 4U);
    assert(mock.seen[0] == 0U);
    assert(mock.seen[1] == 1U);
    assert(mock.seen[2] == 2U);
    assert(mock.seen[3] == 3U);
}

static void
test_first_failure_stops_before_later_writes(void)
{
    struct mock_steps mock = {0};
    mock.statuses[0] = -7;

    assert(rtl8367c_apply_steps_status(&mock, 4U,
               mock_apply_step) == -7);
    assert(mock.calls == 1U);
    assert(mock.seen[0] == 0U);
}

static void
test_middle_failure_preserves_exact_status_and_stops(void)
{
    struct mock_steps mock = {0};
    mock.statuses[2] = -19;

    assert(rtl8367c_apply_steps_status(&mock, 5U,
               mock_apply_step) == -19);
    assert(mock.calls == 3U);
    assert(mock.seen[0] == 0U);
    assert(mock.seen[1] == 1U);
    assert(mock.seen[2] == 2U);
}

static void
test_last_failure_is_not_masked(void)
{
    struct mock_steps mock = {0};
    mock.statuses[3] = 23;

    assert(rtl8367c_apply_steps_status(&mock, 4U,
               mock_apply_step) == 23);
    assert(mock.calls == 4U);
}

static void
test_empty_sequence_and_missing_callback(void)
{
    struct mock_steps mock = {0};

    assert(rtl8367c_apply_steps_status(&mock, 0U,
               mock_apply_step) == 0);
    assert(mock.calls == 0U);
    assert(rtl8367c_apply_steps_status(&mock, 2U, NULL) == -1);
    assert(mock.calls == 0U);
}

int
main(void)
{
    test_success_runs_all_steps_in_order();
    test_first_failure_stops_before_later_writes();
    test_middle_failure_preserves_exact_status_and_stops();
    test_last_failure_is_not_masked();
    test_empty_sequence_and_missing_callback();
    puts("RTL8367C ordered hardware status policy: PASS");
    return 0;
}
