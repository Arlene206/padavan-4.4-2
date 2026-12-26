#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "../src/mtd_rollover_policy.h"

static ssize_t mock_write_result;
static int mock_write_error, mock_write_error_call, mock_write_overreport;
static int mock_close_result, mock_close_error;
static int mock_write_calls, mock_close_calls, mock_fd;
static int mock_persistent_eintr;
static size_t mock_total_written;
static char mock_data[32];

static ssize_t
mock_write(int fd, const void *buffer, size_t length)
{
    ssize_t result;

    mock_write_calls++;
    mock_fd = fd;
    if (mock_persistent_eintr) {
        errno = EINTR;
        return -1;
    }
    if (mock_write_error && mock_write_calls == mock_write_error_call) {
        errno = mock_write_error;
        return -1;
    }
    if (mock_write_overreport)
        return (ssize_t)length + 1;

    result = mock_write_result < 0 || (size_t)mock_write_result > length ?
             (ssize_t)length : mock_write_result;
    if (result > 0) {
        if (mock_total_written + (size_t)result > sizeof(mock_data)) {
            errno = EOVERFLOW;
            return -1;
        }
        memcpy(mock_data + mock_total_written, buffer, (size_t)result);
        mock_total_written += (size_t)result;
    }
    return result;
}


static ssize_t
mock_write_progress_after_interruptions(int fd, const void *buffer,
                                        size_t length)
{
    int call = mock_write_calls++;
    ssize_t result;

    mock_fd = fd;
    if ((unsigned int)call < MTD_IO_MAX_INTERRUPTS ||
        ((unsigned int)call > MTD_IO_MAX_INTERRUPTS &&
         (unsigned int)call <= MTD_IO_MAX_INTERRUPTS * 2U)) {
        errno = EINTR;
        return -1;
    }

    result = call == (int)MTD_IO_MAX_INTERRUPTS ? 2 : (ssize_t)length;
    if (result <= 0 || (size_t)result > length) {
        errno = EIO;
        return -1;
    }
    if (mock_total_written + (size_t)result > sizeof(mock_data)) {
        errno = EOVERFLOW;
        return -1;
    }
    memcpy(mock_data + mock_total_written, buffer, (size_t)result);
    mock_total_written += (size_t)result;
    return result;
}

static int
mock_close(int fd)
{
    mock_close_calls++;
    mock_fd = fd;
    if (mock_close_error) {
        errno = mock_close_error;
        return -1;
    }
    return mock_close_result;
}

static int
fail(const char *message)
{
    fprintf(stderr,
            "MTD partition rollover failure propagation regression: FAIL: %s\n",
            message);
    return 1;
}

static void
reset_mocks(void)
{
    mock_write_result = -1;
    mock_write_error = 0;
    mock_write_error_call = 1;
    mock_write_overreport = 0;
    mock_close_result = 0;
    mock_close_error = 0;
    mock_persistent_eintr = 0;
    mock_write_calls = 0;
    mock_close_calls = 0;
    mock_fd = -1;
    mock_total_written = 0;
    memset(mock_data, 0, sizeof(mock_data));
}

int
main(void)
{
    int status;
    const char tail[] = "tail!";
    const size_t tail_length = sizeof(tail) - 1;

    reset_mocks();
    status = mtd_rollover_finish_partition(mock_write, mock_close, 21,
                                           tail, tail_length);
    if (status != 0 || mock_write_calls != 1 || mock_close_calls != 1 ||
        mock_fd != 21 || mock_total_written != tail_length ||
        memcmp(mock_data, tail, tail_length) != 0)
        return fail("successful tail write and close did not complete");

    reset_mocks();
    mock_write_error = ENOSPC;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 22,
                                           tail, tail_length);
    if (status != -1 || errno != ENOSPC || mock_write_calls != 1 ||
        mock_close_calls != 1)
        return fail("failed rollover tail write was accepted or descriptor leaked");

    reset_mocks();
    mock_write_result = 2;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 23,
                                           tail, tail_length);
    if (status != 0 || errno != 0 || mock_write_calls != 3 ||
        mock_close_calls != 1 || mock_total_written != tail_length ||
        memcmp(mock_data, tail, tail_length) != 0)
        return fail("partial rollover tail write was not completed");

    reset_mocks();
    mock_write_error = EINTR;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 24,
                                           tail, tail_length);
    if (status != 0 || mock_write_calls != 2 || mock_close_calls != 1 ||
        mock_total_written != tail_length ||
        memcmp(mock_data, tail, tail_length) != 0)
        return fail("interrupted rollover tail write was not retried");


    reset_mocks();
    mock_persistent_eintr = 1;
    mock_close_error = EBADF;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 31,
                                           tail, tail_length);
    if (status != -1 || errno != EINTR ||
        mock_write_calls != (int)MTD_IO_MAX_INTERRUPTS + 1 ||
        mock_close_calls != 1)
        return fail("persistent rollover tail EINTR was not bounded or descriptor leaked");

    reset_mocks();
    errno = 0;
    status = mtd_rollover_finish_partition(
        mock_write_progress_after_interruptions, mock_close, 32,
        tail, tail_length);
    if (status != 0 ||
        mock_write_calls != (int)(MTD_IO_MAX_INTERRUPTS * 2U + 2U) ||
        mock_close_calls != 1 || mock_total_written != tail_length ||
        memcmp(mock_data, tail, tail_length) != 0)
        return fail("rollover retry budget was not reset after progress");

    reset_mocks();
    mock_write_result = 2;
    mock_write_error = ENOSPC;
    mock_write_error_call = 2;
    mock_close_error = EBADF;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 25,
                                           tail, tail_length);
    if (status != -1 || errno != ENOSPC || mock_write_calls != 2 ||
        mock_total_written != 2 || mock_close_calls != 1)
        return fail("primary write error was overwritten by close");

    reset_mocks();
    mock_write_result = 0;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 26,
                                           tail, tail_length);
    if (status != -1 || errno != EIO || mock_write_calls != 1 ||
        mock_close_calls != 1)
        return fail("zero-progress rollover tail write was accepted");

    reset_mocks();
    mock_write_overreport = 1;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 27,
                                           tail, tail_length);
    if (status != -1 || errno != EIO || mock_write_calls != 1 ||
        mock_close_calls != 1)
        return fail("over-reported rollover tail write was accepted");

    reset_mocks();
    mock_close_error = EBADF;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 28,
                                           tail, tail_length);
    if (status != -1 || errno != EBADF || mock_close_calls != 1)
        return fail("rollover descriptor close failure was ignored");

    reset_mocks();
    status = mtd_rollover_finish_partition(mock_write, mock_close, 29,
                                           NULL, 0);
    if (status != 0 || mock_write_calls != 0 || mock_close_calls != 1)
        return fail("rollover without a tail did not close exactly once");

    reset_mocks();
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 30,
                                           NULL, 1);
    if (status != -1 || errno != EINVAL || mock_write_calls != 0 ||
        mock_close_calls != 1)
        return fail("invalid tail did not fail and close the old descriptor");

    if (!mtd_rollover_is_partition_exhausted(16, 16, 1))
        return fail("end-of-partition erase failure did not permit rollover");
    if (mtd_rollover_is_partition_exhausted(16, 12, 1))
        return fail("mid-partition erase failure incorrectly permitted rollover");
    if (mtd_rollover_is_partition_exhausted(16, 16, 0))
        return fail("last partition incorrectly permitted rollover");
    if (mtd_rollover_is_partition_exhausted(0, 0, 1))
        return fail("zero-size partition incorrectly permitted rollover");

    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 0, 64) != 0)
        return fail("full good-block partition progress was rejected");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 16, 48) != 0)
        return fail("one skipped bad block was not excluded from rollover progress");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 32, 32) != 0)
        return fail("multiple skipped bad blocks were not excluded from rollover progress");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 16, 32) != -1 ||
        errno != EIO)
        return fail("premature rollover with unwritten good blocks was accepted");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 65, 0) != -1 ||
        errno != EINVAL)
        return fail("bad-block byte count beyond partition size was accepted");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(64, 16, 16, 49) != -1 ||
        errno != EINVAL)
        return fail("unaligned rollover write progress was accepted");
    errno = 0;
    if (mtd_rollover_partition_progress_valid(65, 16, 0, 65) != -1 ||
        errno != EINVAL)
        return fail("non-erase-aligned partition was accepted for rollover");

    puts("MTD partition rollover failure propagation regression: PASS");
    return 0;
}
