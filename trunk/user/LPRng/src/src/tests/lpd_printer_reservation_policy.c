#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "lpd_printer_reservation_policy.h"

struct fake_nvram {
    int busy;
    char owner[32];
    int busy_calls;
    int owner_calls;
    int fail_busy_call;
    int fail_owner_call;
    int busy_error;
    int owner_error;
};

static int
fake_set_busy(int value, void *context)
{
    struct fake_nvram *fake = (struct fake_nvram *)context;

    ++fake->busy_calls;
    if (fake->busy_calls == fake->fail_busy_call) {
        errno = fake->busy_error;
        return -1;
    }
    fake->busy = value;
    return 0;
}

static int
fake_set_owner(const char *value, void *context)
{
    struct fake_nvram *fake = (struct fake_nvram *)context;

    ++fake->owner_calls;
    if (fake->owner_calls == fake->fail_owner_call) {
        errno = fake->owner_error;
        return -1;
    }
    snprintf(fake->owner, sizeof(fake->owner), "%s", value);
    return 0;
}

static void
test_complete_reservation_publishes_busy_then_owner(void)
{
    struct fake_nvram fake = {0};
    int rollback_error = -1;

    assert(lpd_printer_reservation_publish(fake_set_busy, fake_set_owner,
                                           "192.0.2.10", &fake,
                                           &rollback_error) == 0);
    assert(rollback_error == 0);
    assert(fake.busy == 1);
    assert(strcmp(fake.owner, "192.0.2.10") == 0);
    assert(fake.busy_calls == 1);
    assert(fake.owner_calls == 1);
}

static void
test_busy_publication_failure_rolls_back_uncertain_marker(void)
{
    struct fake_nvram fake = {0};
    int rollback_error = -1;

    fake.fail_busy_call = 1;
    fake.busy_error = EACCES;
    errno = 0;
    assert(lpd_printer_reservation_publish(fake_set_busy, fake_set_owner,
                                           "192.0.2.11", &fake,
                                           &rollback_error) == -1);
    assert(errno == EACCES);
    assert(rollback_error == 0);
    assert(fake.busy == 0);
    assert(fake.owner[0] == '\0');
    assert(fake.busy_calls == 2);
    assert(fake.owner_calls == 1);
}

static void
test_owner_publication_failure_rolls_back_busy_marker(void)
{
    struct fake_nvram fake = {0};
    int rollback_error = -1;

    fake.fail_owner_call = 1;
    fake.owner_error = EIO;
    errno = 0;
    assert(lpd_printer_reservation_publish(fake_set_busy, fake_set_owner,
                                           "192.0.2.12", &fake,
                                           &rollback_error) == -1);
    assert(errno == EIO);
    assert(rollback_error == 0);
    assert(fake.busy == 0);
    assert(fake.owner[0] == '\0');
    assert(fake.busy_calls == 2);
    assert(fake.owner_calls == 2);
}

static void
test_failed_busy_rollback_retains_fail_closed_marker(void)
{
    struct fake_nvram fake = {0};
    int rollback_error = 0;

    fake.fail_owner_call = 1;
    fake.owner_error = EIO;
    fake.fail_busy_call = 2;
    fake.busy_error = EBUSY;
    errno = 0;
    assert(lpd_printer_reservation_publish(fake_set_busy, fake_set_owner,
                                           "192.0.2.13", &fake,
                                           &rollback_error) == -1);
    assert(errno == EIO);
    assert(rollback_error == EBUSY);
    assert(fake.busy == 1);
    assert(fake.owner[0] == '\0');
    assert(fake.busy_calls == 2);
    assert(fake.owner_calls == 1);
}

static void
test_invalid_callbacks_fail_without_side_effects(void)
{
    struct fake_nvram fake = {0};
    int rollback_error = 123;

    errno = 0;
    assert(lpd_printer_reservation_publish(NULL, fake_set_owner, "x",
                                           &fake, &rollback_error) == -1);
    assert(errno == EINVAL);
    assert(rollback_error == 0);
    assert(fake.busy_calls == 0 && fake.owner_calls == 0);
}

int
main(void)
{
    test_complete_reservation_publishes_busy_then_owner();
    test_busy_publication_failure_rolls_back_uncertain_marker();
    test_owner_publication_failure_rolls_back_busy_marker();
    test_failed_busy_rollback_retains_fail_closed_marker();
    test_invalid_callbacks_fail_without_side_effects();
    puts("LPRng printer reservation publication policy: PASS");
    return 0;
}
