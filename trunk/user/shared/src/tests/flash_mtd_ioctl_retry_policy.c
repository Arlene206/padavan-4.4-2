#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include "process_io_retry_policy.h"
#include "flash_mtd_proc_policy.h"

#include "flash_mtd_ioctl_retry_policy.h"

struct fake_ioctl {
    int calls;
    int interrupted_calls;
    int failure_errno;
    int fail_without_errno;
    int result;
    int fd;
    unsigned long request;
    void *argument;
    int clean_errno_calls;
};

static int
fake_ioctl_call(int fd, unsigned long request, void *argument, void *context)
{
    struct fake_ioctl *fake = (struct fake_ioctl *)context;

    ++fake->calls;
    if (errno == 0)
        ++fake->clean_errno_calls;
    fake->fd = fd;
    fake->request = request;
    fake->argument = argument;
    if (fake->calls <= fake->interrupted_calls) {
        errno = EINTR;
        return -1;
    }
    if (fake->fail_without_errno) {
        errno = 0;
        return -1;
    }
    if (fake->failure_errno) {
        errno = fake->failure_errno;
        return -1;
    }
    return fake->result;
}

static void
test_success_without_retry(void)
{
    struct fake_ioctl fake = { 0, 0, 0, 0, 0, 0, 0, NULL, 0 };
    int argument = 7;

    errno = EBUSY;
    assert(flash_mtd_readonly_ioctl_with_retry(
        13, 0x1234UL, &argument, fake_ioctl_call, &fake) == 0);
    assert(fake.calls == 1);
    assert(fake.fd == 13 && fake.request == 0x1234UL);
    assert(fake.argument == &argument);
    assert(fake.clean_errno_calls == 1);
    assert(errno == 0);
}

static void
test_transient_interruptions_are_retried(void)
{
    struct fake_ioctl fake = { 0, 3, 0, 0, 1, 0, 0, NULL, 0 };

    assert(flash_mtd_readonly_ioctl_with_retry(
        5, 0x5678UL, NULL, fake_ioctl_call, &fake) == 1);
    assert(fake.calls == 4);
    assert(fake.clean_errno_calls == 4);
}

static void
test_retry_budget_is_bounded(void)
{
    struct fake_ioctl fake = { 0, 99, 0, 0, 0, 0, 0, NULL, 0 };

    errno = EBUSY;
    assert(flash_mtd_readonly_ioctl_with_retry(
        9, 0x9abcUL, NULL, fake_ioctl_call, &fake) == -1);
    assert(fake.calls == FLASH_MTD_IOCTL_MAX_EINTR_RETRIES + 1U);
    assert(errno == EINTR);
}

static void
test_hard_error_is_not_retried(void)
{
    struct fake_ioctl fake = { 0, 0, EIO, 0, 0, 0, 0, NULL, 0 };

    assert(flash_mtd_readonly_ioctl_with_retry(
        2, 0x4321UL, NULL, fake_ioctl_call, &fake) == -1);
    assert(fake.calls == 1);
    assert(errno == EIO);
}

static void
test_missing_callback_is_rejected(void)
{
    errno = 0;
    assert(flash_mtd_readonly_ioctl_with_retry(
        2, 0x4321UL, NULL, NULL, NULL) == -1);
    assert(errno == EINVAL);
}


static void
test_errno_less_failure_is_normalized(void)
{
    struct fake_ioctl fake = { 0, 0, 0, 1, 0, 0, 0, NULL, 0 };

    errno = EBUSY;
    assert(flash_mtd_readonly_ioctl_with_retry(
        3, 0x2468UL, NULL, fake_ioctl_call, &fake) == -1);
    assert(fake.calls == 1);
    assert(errno == EIO);
}


struct fake_open {
    int calls;
    int interrupted_calls;
    int failure_errno;
    int result_fd;
    const char *expected_path;
    int expected_flags;
};

static int
fake_open_call(const char *path, int flags, void *context)
{
    struct fake_open *fake = (struct fake_open *)context;

    ++fake->calls;
    assert(strcmp(path, fake->expected_path) == 0);
    assert(flags == fake->expected_flags);
    if (fake->calls <= fake->interrupted_calls) {
        errno = EINTR;
        return -1;
    }
    if (fake->failure_errno) {
        errno = fake->failure_errno;
        return -1;
    }
    return fake->result_fd;
}

static void
test_mtd_device_open_retries_transient_interruptions(void)
{
    struct fake_open fake = { 0, 2, 0, 21, "/dev/mtd7", O_RDWR };

    assert(process_io_open_with_retry(fake.expected_path, fake.expected_flags,
                                      fake_open_call, &fake) == 21);
    assert(fake.calls == 3);
}

static void
test_mtd_device_open_retry_budget_is_bounded(void)
{
    struct fake_open fake = { 0, 99, 0, 21, "/dev/mtd0", O_RDONLY };

    errno = EBUSY;
    assert(process_io_open_with_retry(fake.expected_path, fake.expected_flags,
                                      fake_open_call, &fake) == -1);
    assert(fake.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
    assert(errno == EINTR);
}

static void
test_mtd_device_open_hard_error_is_not_retried(void)
{
    struct fake_open fake = { 0, 0, EACCES, 21, "/dev/mtd1", O_RDWR };

    assert(process_io_open_with_retry(fake.expected_path, fake.expected_flags,
                                      fake_open_call, &fake) == -1);
    assert(fake.calls == 1);
    assert(errno == EACCES);
}


struct fake_lseek {
    int calls;
    int interrupted_calls;
    int failure_errno;
    int fd;
    off_t expected_offset;
};

static off_t
fake_lseek_call(int fd, off_t offset, void *context)
{
    struct fake_lseek *fake = (struct fake_lseek *)context;

    ++fake->calls;
    assert(fd == fake->fd);
    assert(offset == fake->expected_offset);
    if (fake->calls <= fake->interrupted_calls) {
        errno = EINTR;
        return (off_t)-1;
    }
    if (fake->failure_errno) {
        errno = fake->failure_errno;
        return (off_t)-1;
    }
    return offset;
}

static void
test_absolute_mtd_seek_retries_transient_interruptions(void)
{
    struct fake_lseek fake = { 0, 3, 0, 17, (off_t)0x24000 };

    assert(process_io_lseek_set_with_retry(fake.fd, fake.expected_offset,
                                            fake_lseek_call, &fake) ==
           fake.expected_offset);
    assert(fake.calls == 4);
}

static void
test_absolute_mtd_seek_retry_budget_is_bounded(void)
{
    struct fake_lseek fake = { 0, 99, 0, 18, (off_t)0x18000 };

    errno = EBUSY;
    assert(process_io_lseek_set_with_retry(fake.fd, fake.expected_offset,
                                            fake_lseek_call, &fake) ==
           (off_t)-1);
    assert(fake.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
    assert(errno == EINTR);
}

static void
test_absolute_mtd_seek_hard_error_is_not_retried(void)
{
    struct fake_lseek fake = { 0, 0, EIO, 19, (off_t)0x1000 };

    assert(process_io_lseek_set_with_retry(fake.fd, fake.expected_offset,
                                            fake_lseek_call, &fake) ==
           (off_t)-1);
    assert(fake.calls == 1);
    assert(errno == EIO);
}

static void
test_absolute_mtd_seek_rejects_missing_callback(void)
{
    errno = 0;
    assert(process_io_lseek_set_with_retry(20, (off_t)0, NULL, NULL) ==
           (off_t)-1);
    assert(errno == EINVAL);
}


struct fake_proc_reader {
    const char *data;
    size_t length;
    size_t offset;
    size_t max_chunk;
    int interruptions_remaining;
    int failure_errno;
    int calls;
    int expected_fd;
};

static ssize_t
fake_proc_read(int fd, void *buffer, size_t length, void *context)
{
    struct fake_proc_reader *fake = (struct fake_proc_reader *)context;
    size_t copied;

    ++fake->calls;
    assert(fd == fake->expected_fd);
    if (fake->interruptions_remaining > 0) {
        --fake->interruptions_remaining;
        errno = EINTR;
        return -1;
    }
    if (fake->failure_errno) {
        errno = fake->failure_errno;
        return -1;
    }
    if (fake->offset >= fake->length)
        return 0;

    copied = fake->length - fake->offset;
    if (copied > length)
        copied = length;
    if (fake->max_chunk > 0 && copied > fake->max_chunk)
        copied = fake->max_chunk;
    memcpy(buffer, fake->data + fake->offset, copied);
    fake->offset += copied;
    return (ssize_t)copied;
}

static void
test_proc_mtd_index_retries_eintr_and_reassembles_chunks(void)
{
    static const char fixture[] =
        "dev:    size   erasesize  name\n"
        "mtd0: 00040000 00010000 \"bootloader\"\n"
        "mtd10: 01000000 00020000 \"rootfs\"\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 7, 2, 0, 0, 31
    };

    errno = EBUSY;
    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "rootfs", fake_proc_read, &fake) == 10);
    assert(fake.calls > 3);
    assert(errno == 0);
}

static void
test_proc_mtd_index_skips_overlong_line(void)
{
    static const char header[] = "dev: size erasesize name\n";
    static const char row[] = "mtd12: 01000000 00020000 \"data\"\n";
    char fixture[320];
    size_t length = 0;
    struct fake_proc_reader fake;

    memcpy(fixture + length, header, sizeof(header) - 1U);
    length += sizeof(header) - 1U;
    memset(fixture + length, 'x', 160);
    length += 160;
    fixture[length++] = '\n';
    memcpy(fixture + length, row, sizeof(row) - 1U);
    length += sizeof(row) - 1U;

    fake.data = fixture;
    fake.length = length;
    fake.offset = 0;
    fake.max_chunk = 13;
    fake.interruptions_remaining = 0;
    fake.failure_errno = 0;
    fake.calls = 0;
    fake.expected_fd = 32;

    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "data", fake_proc_read, &fake) == 12);
}

static void
test_proc_mtd_index_rejects_integer_overflow(void)
{
    static const char fixture[] =
        "dev: size erasesize name\n"
        "mtd2147483648: 01000000 00020000 \"rootfs\"\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 0, 0, 0, 0, 37
    };

    errno = 0;
    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "rootfs", fake_proc_read, &fake) == -1);
    assert(errno == ERANGE);
}

static void
test_proc_mtd_index_accepts_int_max(void)
{
    static const char line[] =
        "mtd2147483647: 01000000 00020000 \"rootfs\"";

    errno = EBUSY;
    assert(flash_mtd_proc_parse_line(line, "rootfs") == INT_MAX);
    assert(errno == 0);
}

static void
test_proc_mtd_index_rejects_malformed_number(void)
{
    static const char fixture[] =
        "dev: size erasesize name\n"
        "mtd12x: 01000000 00020000 \"rootfs\"\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 0, 0, 0, 0, 38
    };

    errno = 0;
    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "rootfs", fake_proc_read, &fake) == -1);
    assert(errno == EINVAL);
}

static void
test_proc_mtd_index_reports_missing_partition(void)
{
    static const char fixture[] =
        "dev: size erasesize name\n"
        "mtd0: 00040000 00010000 \"bootloader\"\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 0, 0, 0, 0, 33
    };

    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "missing", fake_proc_read, &fake) == -1);
    assert(errno == ENOENT);
}

static void
test_proc_mtd_index_preserves_hard_read_error(void)
{
    static const char fixture[] = "dev: size erasesize name\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 0, 0, EIO, 0, 34
    };

    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "rootfs", fake_proc_read, &fake) == -1);
    assert(fake.calls == 1);
    assert(errno == EIO);
}

static void
test_proc_mtd_index_bounds_interrupted_read_retries(void)
{
    static const char fixture[] = "dev: size erasesize name\n";
    struct fake_proc_reader fake = {
        fixture, sizeof(fixture) - 1U, 0, 0, 99, 0, 0, 35
    };

    assert(flash_mtd_proc_mtd_index_with_reader(
        fake.expected_fd, "rootfs", fake_proc_read, &fake) == -1);
    assert(fake.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
    assert(errno == EINTR);
}

static void
test_proc_mtd_index_rejects_missing_reader(void)
{
    errno = 0;
    assert(flash_mtd_proc_mtd_index_with_reader(36, "rootfs", NULL, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_success_without_retry();
    test_transient_interruptions_are_retried();
    test_retry_budget_is_bounded();
    test_hard_error_is_not_retried();
    test_missing_callback_is_rejected();
    test_errno_less_failure_is_normalized();
    test_mtd_device_open_retries_transient_interruptions();
    test_mtd_device_open_retry_budget_is_bounded();
    test_mtd_device_open_hard_error_is_not_retried();
    test_absolute_mtd_seek_retries_transient_interruptions();
    test_absolute_mtd_seek_retry_budget_is_bounded();
    test_absolute_mtd_seek_hard_error_is_not_retried();
    test_absolute_mtd_seek_rejects_missing_callback();
    test_proc_mtd_index_retries_eintr_and_reassembles_chunks();
    test_proc_mtd_index_skips_overlong_line();
    test_proc_mtd_index_rejects_integer_overflow();
    test_proc_mtd_index_accepts_int_max();
    test_proc_mtd_index_rejects_malformed_number();
    test_proc_mtd_index_reports_missing_partition();
    test_proc_mtd_index_preserves_hard_read_error();
    test_proc_mtd_index_bounds_interrupted_read_retries();
    test_proc_mtd_index_rejects_missing_reader();
    puts("flash MTD read-only ioctl bounded EINTR retry regression: PASS");
    return 0;
}
