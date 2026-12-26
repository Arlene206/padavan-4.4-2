#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "../src/mtd_write_all.h"
static ssize_t results[24];
static int errors[24];
static int call_count, received_fd;
static size_t requested[24];
static char received[32];
static size_t received_length;
static void reset(void)
{
    memset(results, 0, sizeof(results));
    memset(errors, 0, sizeof(errors));
    memset(requested, 0, sizeof(requested));
    memset(received, 0, sizeof(received));
    call_count = 0;
    received_fd = -1;
    received_length = 0;
}
static ssize_t mock_write(int fd, const void *buffer, size_t length)
{
    int index = call_count++;
    received_fd = fd;
    requested[index] = length;
    if (errors[index]) {
        errno = errors[index];
        return -1;
    }
    if (results[index] > 0 && (size_t)results[index] <= length) {
        memcpy(received + received_length, buffer, (size_t)results[index]);
        received_length += (size_t)results[index];
    }
    return results[index];
}
static int fail(const char *message)
{
    fprintf(stderr, "MTD buffer write failure propagation regression: FAIL: %s\n", message);
    return 1;
}
int main(void)
{
    int status;
    int i;
    const char payload[] = "abcde";
    reset();
    results[0] = 5;
    status = mtd_write_all(mock_write, 31, payload, 5);
    if (status != 0 || call_count != 1 || received_fd != 31 ||
        received_length != 5 || memcmp(received, payload, 5) != 0)
        return fail("complete write was not reported successful");
    reset();
    results[0] = 2;
    results[1] = 3;
    status = mtd_write_all(mock_write, 32, payload, 5);
    if (status != 0 || call_count != 2 || requested[1] != 3 ||
        received_length != 5 || memcmp(received, payload, 5) != 0)
        return fail("short writes did not continue from the remaining buffer");
    reset();
    errors[0] = EINTR;
    results[1] = 5;
    status = mtd_write_all(mock_write, 33, payload, 5);
    if (status != 0 || call_count != 2 || received_length != 5)
        return fail("interrupted write was not retried");
    reset();
    errors[0] = ENOSPC;
    errno = 0;
    status = mtd_write_all(mock_write, 34, payload, 5);
    if (status != -1 || errno != ENOSPC || call_count != 1)
        return fail("hard write error was ignored");
    reset();
    results[0] = 0;
    errno = 0;
    status = mtd_write_all(mock_write, 35, payload, 5);
    if (status != -1 || errno != EIO)
        return fail("zero-progress write was accepted");
    reset();
    for (i = 0; i < (int)MTD_IO_MAX_INTERRUPTS + 1; ++i) errors[i] = EINTR;
    errno = 0;
    status = mtd_write_all(mock_write, 38, payload, 5);
    if (status != -1 || errno != EINTR ||
        call_count != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent MTD write interruption was not bounded");

    reset();
    for (i = 0; i < (int)MTD_IO_MAX_INTERRUPTS; ++i) errors[i] = EINTR;
    results[MTD_IO_MAX_INTERRUPTS] = 2;
    for (i = (int)MTD_IO_MAX_INTERRUPTS + 1;
         i < (int)MTD_IO_MAX_INTERRUPTS * 2 + 1; ++i) errors[i] = EINTR;
    results[(int)MTD_IO_MAX_INTERRUPTS * 2 + 1] = 3;
    status = mtd_write_all(mock_write, 39, payload, 5);
    if (status != 0 || call_count != (int)MTD_IO_MAX_INTERRUPTS * 2 + 2 ||
        received_length != 5 || memcmp(received, payload, 5) != 0)
        return fail("partial write did not reset the consecutive retry budget");

    reset();
    results[0] = 6;
    errno = 0;
    status = mtd_write_all(mock_write, 36, payload, 5);
    if (status != -1 || errno != EIO)
        return fail("write result larger than requested length was accepted");
    errno = 0;
    status = mtd_write_all(mock_write, 37, NULL, 1);
    if (status != -1 || errno != EINVAL)
        return fail("null nonempty write buffer was accepted");
    puts("MTD buffer write failure propagation regression: PASS");
    return 0;
}
