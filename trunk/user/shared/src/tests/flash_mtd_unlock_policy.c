#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "flash_mtd_unlock_policy.h"

static void
test_supported_unlock_succeeds(void)
{
    errno = EBUSY;
    assert(flash_mtd_optional_unlock_status(0, EBUSY) == 0);
    assert(errno == 0);
}

static void
test_unsupported_unlock_is_optional(void)
{
    errno = 0;
    assert(flash_mtd_optional_unlock_status(-1, EOPNOTSUPP) == 0);
    assert(errno == 0);
}

static void
test_real_unlock_failure_aborts_with_original_errno(void)
{
    assert(flash_mtd_optional_unlock_status(-1, EIO) == -1);
    assert(errno == EIO);
}

static void
test_errno_less_unlock_failure_becomes_eio(void)
{
    errno = 0;
    assert(flash_mtd_optional_unlock_status(-1, 0) == -1);
    assert(errno == EIO);
}

static void
test_interrupted_unlock_is_not_silently_ignored(void)
{
    assert(flash_mtd_optional_unlock_status(-1, EINTR) == -1);
    assert(errno == EINTR);
}

int
main(void)
{
    test_supported_unlock_succeeds();
    test_unsupported_unlock_is_optional();
    test_real_unlock_failure_aborts_with_original_errno();
    test_errno_less_unlock_failure_becomes_eio();
    test_interrupted_unlock_is_not_silently_ignored();
    puts("optional MTD unlock fail-closed policy regression: PASS");
    return 0;
}
