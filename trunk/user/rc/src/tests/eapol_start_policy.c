#include <stdio.h>
#include <errno.h>

#include "eapol_start_policy.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

struct fake_operations { int start_status, start_errno, stop_status, stop_errno, start_calls, stop_calls; };

static int fake_start(void *context) {
    struct fake_operations *ops = (struct fake_operations *)context;
    ++ops->start_calls; errno = ops->start_errno; return ops->start_status;
}

static int fake_stop(void *context) {
    struct fake_operations *ops = (struct fake_operations *)context;
    ++ops->stop_calls; errno = ops->stop_errno; return ops->stop_status;
}

static int test_failed_launch_cleans_up_and_preserves_errno(void) {
    struct fake_operations ops = { 17, EACCES, 0, 0, 0, 0 };
    int rollback_status = -1;
    int status = wpa_eapol_start_with_rollback(fake_start, fake_stop, &ops, &rollback_status);
    CHECK(status == 17); CHECK(rollback_status == 0);
    CHECK(ops.start_calls == 1); CHECK(ops.stop_calls == 1); CHECK(errno == EACCES);
    return 0;
}

static int test_cleanup_failure_does_not_mask_launch_error(void) {
    struct fake_operations ops = { EIO, 0, EBUSY, EBUSY, 0, 0 };
    int rollback_status = 0;
    int status = wpa_eapol_start_with_rollback(fake_start, fake_stop, &ops, &rollback_status);
    CHECK(status == EIO); CHECK(rollback_status == EBUSY);
    CHECK(ops.start_calls == 1); CHECK(ops.stop_calls == 1); CHECK(errno == EIO);
    return 0;
}

static int test_success_skips_cleanup(void) {
    struct fake_operations ops = { 0, 0, EBUSY, EBUSY, 0, 0 };
    int rollback_status = -1;
    int status = wpa_eapol_start_with_rollback(fake_start, fake_stop, &ops, &rollback_status);
    CHECK(status == 0); CHECK(rollback_status == 0);
    CHECK(ops.start_calls == 1); CHECK(ops.stop_calls == 0);
    return 0;
}

static int test_invalid_callbacks_are_rejected(void) {
    struct fake_operations ops = { 0, 0, 0, 0, 0, 0 }; int rollback_status;
    errno = 0;
    CHECK(wpa_eapol_start_with_rollback(NULL, fake_stop, &ops, &rollback_status) == EINVAL);
    CHECK(errno == EINVAL); errno = 0;
    CHECK(wpa_eapol_start_with_rollback(fake_start, fake_stop, &ops, NULL) == EINVAL);
    CHECK(errno == EINVAL); CHECK(ops.start_calls == 0); CHECK(ops.stop_calls == 0);
    return 0;
}

int main(void) {
    CHECK(test_failed_launch_cleans_up_and_preserves_errno() == 0);
    CHECK(test_cleanup_failure_does_not_mask_launch_error() == 0);
    CHECK(test_success_skips_cleanup() == 0);
    CHECK(test_invalid_callbacks_are_rejected() == 0);
    puts("EAPoL failed-start rollback policy: PASS"); return 0;
}
