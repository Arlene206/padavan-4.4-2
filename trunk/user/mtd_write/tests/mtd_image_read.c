#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "../src/mtd_image_read.h"

#define TEST_BLOCK_SIZE 8

static int mock_calls;
static int persistent_interrupt_calls;
static int persistent_interrupt_error;
static int image_open_calls, image_open_interrupts, image_open_error;
static int image_open_flags, image_open_fd;
static int image_fstat_calls, image_fstat_error;
static int image_close_calls, image_close_error;
static mode_t image_file_mode;

static void
reset_image_open(void)
{
    image_open_calls = image_open_interrupts = image_open_error = 0;
    image_open_flags = 0;
    image_open_fd = 42;
    image_fstat_calls = image_fstat_error = 0;
    image_close_calls = image_close_error = 0;
    image_file_mode = S_IFREG | 0644;
    errno = 0;
}

static int
mock_image_open(const char *path, int flags, ...)
{
    (void)path;
    ++image_open_calls;
    image_open_flags = flags;
    if (image_open_interrupts > 0) {
        --image_open_interrupts;
        errno = EINTR;
        return -1;
    }
    if (image_open_error) {
        errno = image_open_error;
        return -1;
    }
    return image_open_fd;
}

static int
mock_image_fstat(int fd, struct stat *status)
{
    (void)fd;
    ++image_fstat_calls;
    if (image_fstat_error) {
        errno = image_fstat_error;
        return -1;
    }
    memset(status, 0, sizeof(*status));
    status->st_mode = image_file_mode;
    return 0;
}

static int
mock_image_close(int fd)
{
    (void)fd;
    ++image_close_calls;
    if (image_close_error) {
        errno = image_close_error;
        return -1;
    }
    return 0;
}

static ssize_t
read_partial_then_eio(int fd, void *buffer, size_t length)
{
    (void)fd;
    if (mock_calls++ == 0) {
        if (length < 3) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "abc", 3);
        return 3;
    }
    errno = EIO;
    return -1;
}

static ssize_t
read_eio(int fd, void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    errno = EIO;
    return -1;
}

static ssize_t
read_interrupted_then_short_eof(int fd, void *buffer, size_t length)
{
    int call;

    (void)fd;
    call = mock_calls++;
    if (call == 0) {
        errno = EINTR;
        return -1;
    }
    if (call == 1) {
        errno = EAGAIN;
        return -1;
    }
    if (call == 2) {
        if (length < 3) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "xyz", 3);
        return 3;
    }
    return 0;
}

static ssize_t
read_empty_eof(int fd, void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return 0;
}


static ssize_t
read_prefix_interrupted_then_short(int fd, void *buffer, size_t length)
{
    int call = mock_calls++;

    (void)fd;
    if (call == 0) {
        errno = EINTR;
        return -1;
    }
    if (call == 1) {
        errno = EAGAIN;
        return -1;
    }
    if (call == 2) {
        if (length < 2) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "TR", 2);
        return 2;
    }
    if (call == 3) {
        if (length < 2) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "X!", 2);
        return 2;
    }
    return 0;
}

static ssize_t
read_persistent_interrupt(int fd, void *buffer, size_t length)
{
    (void)fd; (void)buffer; (void)length;
    ++persistent_interrupt_calls;
    errno = persistent_interrupt_error;
    return -1;
}
static ssize_t
read_prefix_progress_then_eintr(int fd, void *buffer, size_t length)
{
    int call = mock_calls++;
    (void)fd;
    if (call == 0) {
        if (length < 1) { errno = EINVAL; return -1; }
        memcpy(buffer, "T", 1);
        return 1;
    }
    if (call <= (int)MTD_IO_MAX_INTERRUPTS) { errno = EINTR; return -1; }
    if (call == (int)MTD_IO_MAX_INTERRUPTS + 1) {
        if (length < 3) { errno = EINVAL; return -1; }
        memcpy(buffer, "RX!", 3);
        return 3;
    }
    errno = EIO;
    return -1;
}

static ssize_t
read_prefix_partial_then_error(int fd, void *buffer, size_t length)
{
    (void)fd;
    if (mock_calls++ == 0) {
        if (length < 2) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "TR", 2);
        return 2;
    }
    errno = EIO;
    return -1;
}

static ssize_t
read_prefix_short_eof(int fd, void *buffer, size_t length)
{
    (void)fd;
    if (mock_calls++ == 0) {
        if (length < 2) {
            errno = EINVAL;
            return -1;
        }
        memcpy(buffer, "TR", 2);
        return 2;
    }
    return 0;
}

static int
fail(const char *message)
{
    fprintf(stderr, "MTD image read failure propagation regression: FAIL: %s\n",
            message);
    return 1;
}

int
main(void)
{
    char buffer[TEST_BLOCK_SIZE];
    size_t length;
    int status;
    size_t index;

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    mock_calls = 0;
    errno = 0;
    status = mtd_image_read_block(read_partial_then_eio, 0, buffer,
                                  sizeof(buffer), &length);
    if (status != -1 || errno != EIO || length != 3 ||
        memcmp(buffer, "abc", 3) != 0)
        return fail("partial image read followed by EIO was not rejected");
    for (index = 3; index < sizeof(buffer); index++) {
        if ((unsigned char)buffer[index] != 0x5a)
            return fail("failed partial read was padded or modified");
    }

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    errno = 0;
    status = mtd_image_read_block(read_eio, 0, buffer,
                                  sizeof(buffer), &length);
    if (status != -1 || errno != EIO || length != 0)
        return fail("immediate EIO was confused with EOF");

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    mock_calls = 0;
    status = mtd_image_read_block(read_interrupted_then_short_eof, 0,
                                  buffer, sizeof(buffer), &length);
    if (status != 1 || length != sizeof(buffer) ||
        memcmp(buffer, "xyz", 3) != 0)
        return fail("EINTR/EAGAIN retry and short final block handling failed");
    for (index = 3; index < sizeof(buffer); index++) {
        if ((unsigned char)buffer[index] != 0xff)
            return fail("short final block was not padded with erased bytes");
    }

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    status = mtd_image_read_block(read_empty_eof, 0, buffer,
                                  sizeof(buffer), &length);
    if (status != 0 || length != 0 || (unsigned char)buffer[0] != 0x5a)
        return fail("empty EOF was not preserved as a clean end-of-image");


    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    mock_calls = 0;
    status = mtd_image_read_exact_prefix(read_prefix_interrupted_then_short,
                                         0, buffer, 4, &length);
    if (status != 1 || length != 4 || memcmp(buffer, "TRX!", 4) != 0)
        return fail("header prefix read did not retry EINTR/EAGAIN and short reads");

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    mock_calls = 0;
    errno = 0;
    status = mtd_image_read_exact_prefix(read_prefix_partial_then_error,
                                         0, buffer, 4, &length);
    if (status != -1 || errno != EIO || length != 2 ||
        memcmp(buffer, "TR", 2) != 0)
        return fail("header prefix hard error was confused with clean EOF");

    memset(buffer, 0x5a, sizeof(buffer));
    length = 0;
    mock_calls = 0;
    status = mtd_image_read_exact_prefix(read_prefix_short_eof,
                                         0, buffer, 4, &length);
    if (status != 0 || length != 2 || memcmp(buffer, "TR", 2) != 0)
        return fail("short header EOF was not distinguished from a hard error");

    persistent_interrupt_calls = 0;
    persistent_interrupt_error = EINTR;
    memset(buffer, 0x5a, sizeof(buffer)); length = 0; errno = 0;
    status = mtd_image_read_block(read_persistent_interrupt, 0, buffer,
                                  sizeof(buffer), &length);
    if (status != -1 || errno != EINTR ||
        persistent_interrupt_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent MTD image read interruption was not bounded");

    persistent_interrupt_calls = 0;
    persistent_interrupt_error = EAGAIN; length = 0; errno = 0;
    status = mtd_image_read_exact_prefix(read_persistent_interrupt, 0,
                                         buffer, 4, &length);
    if (status != -1 || errno != EAGAIN ||
        persistent_interrupt_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent MTD image EAGAIN loop was not bounded");

    mock_calls = 0; length = 0;
    status = mtd_image_read_exact_prefix(read_prefix_progress_then_eintr,
                                         0, buffer, 4, &length);
    if (status != 1 || length != 4 || memcmp(buffer, "TRX!", 4) != 0 ||
        mock_calls != (int)MTD_IO_MAX_INTERRUPTS + 2)
        return fail("image header retry budget was not reset after progress");


    reset_image_open();
    image_open_interrupts = 1;
    status = mtd_image_open_regular_file(mock_image_open, mock_image_fstat,
                                         mock_image_close, "/tmp/image.trx");
    if (status != 42 || image_open_calls != 2 ||
        image_open_flags != (O_RDONLY | O_NONBLOCK) ||
        image_fstat_calls != 1 || image_close_calls != 0)
        return fail("image open did not retry EINTR with nonblocking regular-file validation");

    reset_image_open();
    image_file_mode = S_IFIFO | 0600;
    image_close_error = EBADF;
    errno = 0;
    status = mtd_image_open_regular_file(mock_image_open, mock_image_fstat,
                                         mock_image_close, "/tmp/image.pipe");
    if (status != -1 || errno != EINVAL || image_open_calls != 1 ||
        image_fstat_calls != 1 || image_close_calls != 1)
        return fail("non-regular image input was accepted or cleanup hid its error");

    reset_image_open();
    image_fstat_error = EACCES;
    image_close_error = EBADF;
    errno = 0;
    status = mtd_image_open_regular_file(mock_image_open, mock_image_fstat,
                                         mock_image_close, "/tmp/image.trx");
    if (status != -1 || errno != EACCES || image_close_calls != 1)
        return fail("image fstat failure was hidden by descriptor cleanup");

    reset_image_open();
    image_open_error = EINTR;
    errno = 0;
    status = mtd_image_open_regular_file(mock_image_open, mock_image_fstat,
                                         mock_image_close, "/tmp/image.trx");
    if (status != -1 || errno != EINTR ||
        image_open_calls != (int)MTD_IO_MAX_INTERRUPTS + 1 ||
        image_fstat_calls != 0 || image_close_calls != 0)
        return fail("persistent image open EINTR was not bounded");

    reset_image_open();
    image_open_error = EACCES;
    errno = 0;
    status = mtd_image_open_regular_file(mock_image_open, mock_image_fstat,
                                         mock_image_close, "/tmp/image.trx");
    if (status != -1 || errno != EACCES || image_open_calls != 1 ||
        image_fstat_calls != 0)
        return fail("hard image open error was retried or overwritten");

    puts("MTD image read failure propagation regression: PASS");
    return 0;
}
