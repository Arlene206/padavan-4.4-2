#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "../src/mtd_rollover_policy.h"
static ssize_t mock_write_result;
static int mock_write_error, mock_close_result, mock_close_error;
static int mock_write_calls, mock_close_calls, mock_fd;
static size_t mock_length;
static char mock_data[32];
static ssize_t mock_write(int fd, const void *buffer, size_t length)
{
    mock_write_calls++;
    mock_fd = fd;
    mock_length = length;
    if (length <= sizeof(mock_data))
        memcpy(mock_data, buffer, length);
    if (mock_write_error) {
        errno = mock_write_error;
        return -1;
    }
    return mock_write_result;
}
static int mock_close(int fd)
{
    mock_close_calls++;
    mock_fd = fd;
    if (mock_close_error) {
        errno = mock_close_error;
        return -1;
    }
    return mock_close_result;
}
static int fail(const char *message)
{
    fprintf(stderr, "MTD partition rollover failure propagation regression: FAIL: %s\n", message);
    return 1;
}
static void reset_mocks(void)
{
    mock_write_result = 0;
    mock_write_error = 0;
    mock_close_result = 0;
    mock_close_error = 0;
    mock_write_calls = 0;
    mock_close_calls = 0;
    mock_fd = -1;
    mock_length = 0;
    memset(mock_data, 0, sizeof(mock_data));
}
int main(void)
{
    int status;
    const char tail[] = "tail!";
    reset_mocks();
    mock_write_result = (ssize_t)(sizeof(tail) - 1);
    status = mtd_rollover_finish_partition(mock_write, mock_close, 21, tail, sizeof(tail) - 1);
    if (status != 0 || mock_write_calls != 1 || mock_close_calls != 1 ||
        mock_fd != 21 || mock_length != sizeof(tail) - 1 ||
        memcmp(mock_data, tail, sizeof(tail) - 1) != 0)
        return fail("successful tail write and close did not complete");
    reset_mocks();
    mock_write_error = ENOSPC;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 22, tail, sizeof(tail) - 1);
    if (status != -1 || errno != ENOSPC || mock_write_calls != 1 || mock_close_calls != 1)
        return fail("failed rollover tail write was accepted or descriptor leaked");
    reset_mocks();
    mock_write_result = 2;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 23, tail, sizeof(tail) - 1);
    if (status != -1 || errno != EIO || mock_close_calls != 1)
        return fail("short rollover tail write was accepted");
    reset_mocks();
    mock_write_result = (ssize_t)(sizeof(tail) - 1);
    mock_close_error = EBADF;
    errno = 0;
    status = mtd_rollover_finish_partition(mock_write, mock_close, 24, tail, sizeof(tail) - 1);
    if (status != -1 || errno != EBADF || mock_close_calls != 1)
        return fail("rollover descriptor close failure was ignored");
    reset_mocks();
    status = mtd_rollover_finish_partition(mock_write, mock_close, 25, NULL, 0);
    if (status != 0 || mock_write_calls != 0 || mock_close_calls != 1)
        return fail("rollover without a tail did not close exactly once");

    if (!mtd_rollover_is_partition_exhausted(16, 16, 1))
        return fail("end-of-partition erase failure did not permit rollover");
    if (mtd_rollover_is_partition_exhausted(16, 12, 1))
        return fail("mid-partition erase failure incorrectly permitted rollover");
    if (mtd_rollover_is_partition_exhausted(16, 16, 0))
        return fail("last partition incorrectly permitted rollover");
    if (mtd_rollover_is_partition_exhausted(0, 0, 1))
        return fail("zero-size partition incorrectly permitted rollover");

    puts("MTD partition rollover failure propagation regression: PASS");
    return 0;
}
