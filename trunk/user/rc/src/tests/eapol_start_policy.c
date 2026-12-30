#include <stdio.h>
#include <errno.h>

#include "eapol_start_policy.h"
#include "service_start_status.h"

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

struct fake_pair_operations {
    int supplicant_status, supplicant_errno;
    int cli_status, cli_errno;
    int stop_status, stop_errno;
    int sequence[4], sequence_count, stop_calls;
};

static int fake_supplicant_start(void *context) {
    struct fake_pair_operations *ops = (struct fake_pair_operations *)context;
    ops->sequence[ops->sequence_count++] = 1;
    errno = ops->supplicant_errno;
    return ops->supplicant_status;
}

static int fake_cli_start(void *context) {
    struct fake_pair_operations *ops = (struct fake_pair_operations *)context;
    ops->sequence[ops->sequence_count++] = 2;
    errno = ops->cli_errno;
    return ops->cli_status;
}

static int fake_pair_stop(void *context) {
    struct fake_pair_operations *ops = (struct fake_pair_operations *)context;
    ++ops->stop_calls;
    ops->sequence[ops->sequence_count++] = 3;
    errno = ops->stop_errno;
    return ops->stop_status;
}

static int test_previous_service_pair_restores_in_order(void) {
    struct fake_pair_operations ops = { 0, 0, 0, 0, EBUSY, EBUSY, { 0 }, 0, 0 };
    int supplicant_cleanup = -1, cli_cleanup = -1;
    int status = wpa_eapol_restore_service_pair(
        fake_supplicant_start, &ops, fake_cli_start, &ops, fake_pair_stop,
        &supplicant_cleanup, &cli_cleanup);
    CHECK(status == 0);
    CHECK(supplicant_cleanup == 0 && cli_cleanup == 0);
    CHECK(ops.sequence_count == 2);
    CHECK(ops.sequence[0] == 1 && ops.sequence[1] == 2);
    CHECK(ops.stop_calls == 0);
    return 0;
}

static int test_supplicant_restore_failure_skips_cli_and_rolls_back(void) {
    struct fake_pair_operations ops = { EIO, EACCES, 0, 0, EBUSY, EBUSY, { 0 }, 0, 0 };
    int supplicant_cleanup = -1, cli_cleanup = -1;
    int status = wpa_eapol_restore_service_pair(
        fake_supplicant_start, &ops, fake_cli_start, &ops, fake_pair_stop,
        &supplicant_cleanup, &cli_cleanup);
    CHECK(status == EIO && errno == EACCES);
    CHECK(supplicant_cleanup == EBUSY && cli_cleanup == 0);
    CHECK(ops.sequence_count == 2);
    CHECK(ops.sequence[0] == 1 && ops.sequence[1] == 3);
    CHECK(ops.stop_calls == 1);
    return 0;
}

static int test_cli_restore_failure_rolls_back_both_daemons(void) {
    struct fake_pair_operations ops = { 0, 0, 23, ENOEXEC, EBUSY, EBUSY, { 0 }, 0, 0 };
    int supplicant_cleanup = -1, cli_cleanup = -1;
    int status = wpa_eapol_restore_service_pair(
        fake_supplicant_start, &ops, fake_cli_start, &ops, fake_pair_stop,
        &supplicant_cleanup, &cli_cleanup);
    CHECK(status == 23 && errno == ENOEXEC);
    CHECK(supplicant_cleanup == 0 && cli_cleanup == EBUSY);
    CHECK(ops.sequence_count == 3);
    CHECK(ops.sequence[0] == 1 && ops.sequence[1] == 2 &&
          ops.sequence[2] == 3);
    CHECK(ops.stop_calls == 1);
    return 0;
}

static int test_previous_service_restore_rejects_invalid_callbacks(void) {
    struct fake_pair_operations ops = { 0, 0, 0, 0, 0, 0, { 0 }, 0, 0 };
    int supplicant_cleanup = -1, cli_cleanup = -1;
    errno = 0;
    CHECK(wpa_eapol_restore_service_pair(
        NULL, &ops, fake_cli_start, &ops, fake_pair_stop,
        &supplicant_cleanup, &cli_cleanup) == EINVAL);
    CHECK(errno == EINVAL);
    CHECK(ops.sequence_count == 0 && ops.stop_calls == 0);
    return 0;
}


static int
test_failed_start_recovery_requires_confirmed_cleanup(void)
{
    CHECK(wpa_eapol_should_restore_previous_after_cleanup(0) == 1);
    CHECK(wpa_eapol_should_restore_previous_after_cleanup(EBUSY) == 0);
    CHECK(wpa_eapol_should_restore_previous_after_cleanup(-1) == 0);

    CHECK(wpa_eapol_failed_start_result(EIO, 0, 0) == EIO);
    CHECK(wpa_eapol_failed_start_result(EIO, EBUSY, 0) == EBUSY);
    CHECK(wpa_eapol_failed_start_result(EIO, 0, EACCES) == EACCES);
    CHECK(wpa_eapol_failed_start_result(EIO, EBUSY, EACCES) == EBUSY);
    CHECK(wpa_eapol_failed_start_result(0, 0, 0) == EINVAL);
    return 0;
}

static int
test_eapol_eval_wait_status_errno_normalization(void)
{
    CHECK(rc_service_eval_failure_errno(0, 0) == 0);
    CHECK(rc_service_eval_failure_errno(1, 0) == EIO);
    CHECK(rc_service_eval_failure_errno(256, 0) == EIO);
    CHECK(rc_service_eval_failure_errno(1, ENOENT) == ENOENT);
    CHECK(rc_service_eval_failure_errno(-1, 0) == EIO);
    CHECK(rc_service_eval_failure_errno(-1, ECHILD) == ECHILD);
    return 0;
}

int main(void) {
    CHECK(test_failed_start_recovery_requires_confirmed_cleanup() == 0);
    CHECK(test_eapol_eval_wait_status_errno_normalization() == 0);
    CHECK(test_failed_launch_cleans_up_and_preserves_errno() == 0);
    CHECK(test_cleanup_failure_does_not_mask_launch_error() == 0);
    CHECK(test_success_skips_cleanup() == 0);
    CHECK(test_invalid_callbacks_are_rejected() == 0);
    CHECK(test_previous_service_pair_restores_in_order() == 0);
    CHECK(test_supplicant_restore_failure_skips_cli_and_rolls_back() == 0);
    CHECK(test_cli_restore_failure_rolls_back_both_daemons() == 0);
    CHECK(test_previous_service_restore_rejects_invalid_callbacks() == 0);
    puts("EAPoL failed-start and previous-service restore policy: PASS"); return 0;
}
