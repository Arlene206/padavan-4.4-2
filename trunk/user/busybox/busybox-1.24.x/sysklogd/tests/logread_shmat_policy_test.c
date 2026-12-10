#include <assert.h>
#include <stddef.h>
#include <stdio.h>

#include "logread_shmat_policy.h"

static void
test_shmat_failure_sentinel_is_rejected(void)
{
    assert(!logread_shmat_result_is_valid((void *)-1));
}

static void
test_null_and_normal_mappings_are_not_misclassified(void)
{
    assert(logread_shmat_result_is_valid(NULL));
    assert(logread_shmat_result_is_valid((void *)0x1000));
}

int
main(void)
{
    test_shmat_failure_sentinel_is_rejected();
    test_null_and_normal_mappings_are_not_misclassified();
    puts("BusyBox logread shmat sentinel policy: PASS");
    return 0;
}
