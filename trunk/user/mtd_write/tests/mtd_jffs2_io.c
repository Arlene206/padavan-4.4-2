#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "mtd_jffs2_io.h"
#include "mtd_io_retry_policy.h"
static int erase_calls, erase_fd, erase_offset, erase_error;
static int write_calls, write_error_at, write_error, seek_calls, seek_error;
static ssize_t write_results[8];
static size_t write_lengths[8], write_bytes;
static char received[64];
static off_t seek_offset;
static int seek_whence, seek_fd;
static int mock_erase(int fd, int offset)
{
    erase_calls++; erase_fd = fd; erase_offset = offset;
    if (erase_error) { errno = erase_error; return -1; }
    return 0;
}
static ssize_t mock_write(int fd, const void *buffer, size_t length)
{
    int call = write_calls++;
    (void)fd;
    write_lengths[call] = length;
    if (call == write_error_at && write_error) { errno = write_error; return -1; }
    if (write_results[call] > 0 && (size_t)write_results[call] <= length) {
        memcpy(received + write_bytes, buffer, (size_t)write_results[call]);
        write_bytes += (size_t)write_results[call];
    }
    return write_results[call];
}
static off_t mock_lseek(int fd, off_t offset, int whence)
{
    seek_calls++; seek_fd = fd; seek_offset = offset; seek_whence = whence;
    if (seek_error) { errno = seek_error; return (off_t)-1; }
    return (off_t)1000 + offset;
}
static int open_calls, open_error_at, open_error, open_fd, open_flags;
static int open_repeat_errors, read_repeat_errors;
static int open_results[4], open_errors[4];
static int fstat_calls, fstat_error, fstat_result;
static off_t fstat_size;
static mode_t fstat_mode;
static int read_calls, read_error_at, read_error;
static ssize_t read_results[8];
static int close_calls, close_error, close_fd;

static void reset(void)
{
    erase_calls = erase_fd = erase_offset = erase_error = 0;
    write_calls = write_error_at = write_error = seek_calls = seek_error = 0;
    memset(write_results, 0, sizeof(write_results));
    memset(write_lengths, 0, sizeof(write_lengths));
    memset(received, 0, sizeof(received));
    write_bytes = 0; seek_offset = 0; seek_whence = 0; seek_fd = -1;
    open_calls = 0; open_error_at = -1; open_error = 0; open_fd = 7; open_flags = 0;
    open_repeat_errors = read_repeat_errors = 0;
    memset(open_results, 0, sizeof(open_results));
    memset(open_errors, 0, sizeof(open_errors));
    fstat_calls = 0; fstat_error = 0; fstat_result = 0; fstat_size = 0; fstat_mode = S_IFREG | 0644;
    read_calls = 0; read_error_at = -1; read_error = 0;
    memset(read_results, 0, sizeof(read_results));
    close_calls = 0; close_error = 0; close_fd = -1;
    errno = 0;
}
static int fail(const char *message)
{
    fprintf(stderr, "JFFS2 MTD output failure propagation regression: FAIL: %s\n", message);
    return 1;
}

static int mock_open(const char *path, int flags, ...)
{
    int call = open_calls++;
    (void)path;
    open_flags = flags;
    if (open_repeat_errors > 0) {
        --open_repeat_errors; errno = open_error; return -1;
    }
    if (open_error_at >= 0 && call == open_error_at && open_error) {
        errno = open_error;
        return -1;
    }
    if (call < 4 && open_errors[call]) {
        errno = open_errors[call];
        return open_results[call];
    }
    return call < 4 ? open_results[call] : open_fd;
}

static int mock_fstat(int fd, struct stat *status)
{
    fstat_calls++;
    (void)fd;
    if (fstat_error) {
        errno = fstat_error;
        return -1;
    }
    if (fstat_result < 0)
        return -1;
    memset(status, 0, sizeof(*status));
    status->st_size = fstat_size;
    status->st_mode = fstat_mode;
    return 0;
}

static ssize_t mock_read(int fd, void *buffer, size_t length)
{
    int call = read_calls++;
    (void)fd;
    (void)buffer;
    (void)length;
    if (read_repeat_errors > 0) {
        --read_repeat_errors; errno = read_error; return -1;
    }
    if (read_error_at >= 0 && call == read_error_at && read_error) {
        errno = read_error;
        return -1;
    }
    return read_results[call];
}

static int mock_close(int fd)
{
    close_calls++;
    close_fd = fd;
    if (close_error) {
        errno = close_error;
        return -1;
    }
    return 0;
}


static int ioctl_calls, ioctl_fd, ioctl_request;
static int ioctl_interruptions, ioctl_error, ioctl_result, ioctl_output;
static void
reset_ioctl(void)
{
    ioctl_calls = ioctl_fd = ioctl_request = 0;
    ioctl_interruptions = ioctl_error = ioctl_result = ioctl_output = 0;
    errno = 0;
}

static int
mock_ioctl(int fd, unsigned long request, ...)
{
    va_list arguments;
    void *argument;

    ++ioctl_calls;
    ioctl_fd = fd;
    ioctl_request = (int)request;
    va_start(arguments, request);
    argument = va_arg(arguments, void *);
    va_end(arguments);

    if (ioctl_interruptions > 0) {
        --ioctl_interruptions;
        errno = EINTR;
        return -1;
    }
    if (ioctl_error) {
        errno = ioctl_error;
        return -1;
    }
    if (argument)
        *(int *)argument = ioctl_output;
    return ioctl_result;
}


static int proc_fopen_calls, proc_fopen_interrupts, proc_fopen_error;
static const char *proc_fopen_path, *proc_fopen_mode;
static FILE *proc_fopen_result;
static int proc_fgets_calls, proc_fgets_interrupts, proc_fgets_error;
static int proc_fgets_eof, proc_ferror_state, proc_clearerr_calls;

static void reset_proc_stream(void)
{
    proc_fopen_calls = proc_fopen_interrupts = proc_fopen_error = 0;
    proc_fopen_path = proc_fopen_mode = NULL;
    proc_fopen_result = NULL;
    proc_fgets_calls = proc_fgets_interrupts = proc_fgets_error = 0;
    proc_fgets_eof = proc_ferror_state = proc_clearerr_calls = 0;
    errno = 0;
}

static FILE *mock_proc_fopen(const char *path, const char *mode)
{
    ++proc_fopen_calls;
    proc_fopen_path = path;
    proc_fopen_mode = mode;
    if (proc_fopen_interrupts > 0) {
        --proc_fopen_interrupts;
        errno = EINTR;
        return NULL;
    }
    if (proc_fopen_error) {
        errno = proc_fopen_error;
        return NULL;
    }
    return proc_fopen_result;
}

static char *mock_proc_fgets(char *buffer, int capacity, FILE *stream)
{
    (void)stream;
    ++proc_fgets_calls;
    if (proc_fgets_interrupts > 0) {
        --proc_fgets_interrupts;
        proc_ferror_state = 1;
        errno = EINTR;
        return NULL;
    }
    if (proc_fgets_error) {
        proc_ferror_state = 1;
        errno = proc_fgets_error;
        return NULL;
    }
    if (proc_fgets_eof) {
        proc_ferror_state = 0;
        return NULL;
    }
    if (capacity < 5) {
        proc_ferror_state = 1;
        errno = ERANGE;
        return NULL;
    }
    proc_ferror_state = 0;
    strcpy(buffer, "mtd0: 00010000 \"rootfs\"\n");
    return buffer;
}

static int mock_proc_ferror(FILE *stream)
{
    (void)stream;
    return proc_ferror_state;
}

static void mock_proc_clearerr(FILE *stream)
{
    (void)stream;
    ++proc_clearerr_calls;
    proc_ferror_state = 0;
}

int main(void)
{
    char buffer[16] = {'a','b','c','d','e','f','g','h','i','j','k','l','m','n','o','p'};
    int status;
    reset();
    write_results[0] = 16;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 7, 32, buffer, 16, 0, 16);
    if (status != 0 || erase_calls != 1 || erase_fd != 7 || erase_offset != 32 ||
        write_calls != 1 || write_lengths[0] != 16 || write_bytes != 16 || memcmp(received, buffer, 16) != 0)
        return fail("full-block erase/write did not complete");
    reset();
    write_results[0] = 2; write_results[1] = 2;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 8, 48, buffer, 16, 4, 4);
    if (status != 0 || erase_calls != 1 || write_calls != 2 ||
        write_lengths[0] != 4 || write_lengths[1] != 2 || write_bytes != 4 ||
        seek_calls != 3 || seek_offset != 4 || seek_whence != SEEK_CUR || seek_fd != 8)
        return fail("page writes and erased-page seeks did not preserve legacy layout");
    reset(); erase_error = EIO; errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 9, 64, buffer, 16, 0, 16);
    if (status != -1 || errno != EIO || erase_calls != 1 || write_calls != 0 || seek_calls != 0)
        return fail("erase failure was ignored or followed by a write");
    reset(); write_error_at = 0; write_error = ENOSPC; errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 10, 80, buffer, 16, 0, 16);
    if (status != -1 || errno != ENOSPC || erase_calls != 1 || write_calls != 1)
        return fail("hard output write failure was reported as success");
    reset(); write_results[0] = 2; write_error_at = 1; write_error = EIO; errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 11, 96, buffer, 16, 4, 4);
    if (status != -1 || errno != EIO || write_calls != 2 || seek_calls != 0)
        return fail("partial page write followed by failure was accepted");
    reset(); write_results[0] = 4; seek_error = ESPIPE; errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 12, 112, buffer, 16, 4, 4);
    if (status != -1 || errno != ESPIPE || write_calls != 1 || seek_calls != 1)
        return fail("failed skip over unwritten NAND page was ignored");
    reset(); write_results[0] = 0; errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 13, 128, buffer, 16, 4, 4);
    if (status != -1 || errno != EIO || write_calls != 1)
        return fail("zero-progress MTD page write was accepted");
    reset(); errno = 0;
    status = mtd_jffs2_flush_eraseblock(mock_erase, mock_write, mock_lseek, 14, 144, buffer, 16, 6, 4);
    if (status != -1 || errno != EINVAL || erase_calls != 0)
        return fail("invalid NAND page geometry erased a block");

    reset();
    open_repeat_errors = 2;
    open_error = EINTR;
    open_results[2] = 23;
    if (mtd_io_open_with_retry(mock_open, "/dev/mtd0", O_RDWR | O_SYNC) != 23 ||
        open_calls != 3 || open_flags != (O_RDWR | O_SYNC))
        return fail("MTD device open did not retry EINTR with original flags");

    reset();
    open_repeat_errors = (int)MTD_IO_MAX_INTERRUPTS + 1;
    open_error = EINTR;
    errno = 0;
    if (mtd_io_open_with_retry(mock_open, "/dev/mtd0", O_RDWR | O_SYNC) != -1 ||
        errno != EINTR || open_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent MTD device-open EINTR was not bounded");

    reset();
    open_error_at = 0;
    open_error = EACCES;
    errno = 0;
    if (mtd_io_open_with_retry(mock_open, "/dev/mtd0", O_RDWR | O_SYNC) != -1 ||
        errno != EACCES || open_calls != 1)
        return fail("non-EINTR MTD open error was retried or overwritten");

    reset();
    errno = 0;
    if (mtd_io_open_with_retry(NULL, "/dev/mtd0", O_RDWR | O_SYNC) != -1 ||
        errno != EINVAL)
        return fail("missing MTD open callback was accepted");

    reset();
    open_results[0] = -1; open_errors[0] = EINTR;
    open_results[1] = 21;
    if (mtd_jffs2_open_source(mock_open, "/input.bin") != 21 ||
        open_calls != 2 || open_flags != (O_RDONLY | O_NONBLOCK))
        return fail("interrupted source open was not retried read-only");

    reset();
    open_repeat_errors = (int)MTD_IO_MAX_INTERRUPTS + 1;
    open_error = EINTR;
    if (mtd_jffs2_open_source(mock_open, "/interrupted.bin") != -1 ||
        errno != EINTR || open_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent JFFS2 source-open interruption was not bounded");

    reset();
    open_results[0] = -1; open_errors[0] = ENOENT;
    if (mtd_jffs2_open_source(mock_open, "/missing.bin") != -1 ||
        errno != ENOENT || open_calls != 1)
        return fail("source open failure was not preserved");

    reset();
    open_results[0] = -1;
    errno = 0;
    if (mtd_jffs2_open_source(mock_open, "/broken.bin") != -1 ||
        errno != EIO)
        return fail("source open failure without errno was not normalized");

    reset();
    fstat_size = 1234;
    {
        struct stat status;
        uint32_t source_size = 0;
        if (mtd_jffs2_get_source_size(mock_fstat, 22, &status, &source_size) != 0 ||
            fstat_calls != 1 || source_size != 1234)
            return fail("source fstat size was not captured");
    }

    reset();
    fstat_error = EACCES;
    {
        struct stat status;
        uint32_t source_size = 0;
        if (mtd_jffs2_get_source_size(mock_fstat, 23, &status, &source_size) != -1 ||
            errno != EACCES)
            return fail("source fstat error was not preserved");
    }

    reset();
    fstat_size = (off_t)0xffffffffULL;
    {
        struct stat status;
        uint32_t source_size = 0;
        if (mtd_jffs2_get_source_size(mock_fstat, 24, &status, &source_size) != 0 ||
            source_size != 0xffffffffU)
            return fail("maximum unsigned JFFS2 inode size was rejected");
    }

    reset();
    fstat_size = (off_t)0x100000000ULL;
    {
        struct stat status;
        uint32_t source_size = 0;
        if (mtd_jffs2_get_source_size(mock_fstat, 25, &status, &source_size) != -1 ||
            errno != EFBIG)
            return fail("oversized JFFS2 inode length was truncated");
    }

    reset();
    fstat_mode = S_IFIFO | 0600;
    fstat_size = 0;
    {
        struct stat status;
        uint32_t source_size = 0;
        if (mtd_jffs2_get_source_size(mock_fstat, 38, &status, &source_size) != -1 ||
            errno != EINVAL || source_size != 0)
            return fail("non-regular JFFS2 source was accepted");
    }

    reset();
    read_results[0] = -1;
    read_results[1] = 3;
    read_results[2] = 0;
    read_error_at = 0;
    read_error = EINTR;
    {
        char bytes[8];
        if (mtd_jffs2_read_source(mock_read, 26, bytes, sizeof(bytes)) != 3 ||
            mtd_jffs2_read_source(mock_read, 26, bytes, sizeof(bytes)) != 0 ||
            read_calls != 3)
            return fail("source read did not retry EINTR or distinguish EOF");
    }

    /* Existing partition reads must fill across legal short reads. */
    reset();
    read_results[0] = 3;
    read_results[1] = 5;
    if (mtd_jffs2_read_eraseblock(mock_read, 33, buffer, 8) != 0 ||
        read_calls != 2)
        return fail("existing JFFS2 eraseblock short reads were not completed");

    reset();
    read_error_at = 0;
    read_error = EINTR;
    read_results[1] = 3;
    read_results[2] = 5;
    if (mtd_jffs2_read_eraseblock(mock_read, 34, buffer, 8) != 0 ||
        read_calls != 3)
        return fail("existing JFFS2 eraseblock read did not retry EINTR");

    reset();
    read_results[0] = 3;
    read_results[1] = 0;
    errno = 0;
    if (mtd_jffs2_read_eraseblock(mock_read, 35, buffer, 8) != 1 ||
        errno != ENOSPC || read_calls != 2)
        return fail("partial eraseblock EOF was not distinguished from read failure");

    reset();
    read_error_at = 0;
    read_error = EIO;
    errno = 0;
    if (mtd_jffs2_read_eraseblock(mock_read, 36, buffer, 8) != -1 ||
        errno != EIO || read_calls != 1)
        return fail("existing partition read error was treated as end-of-space");

    reset();
    read_repeat_errors = (int)MTD_IO_MAX_INTERRUPTS + 1;
    read_error = EINTR;
    errno = 0;
    if (mtd_jffs2_read_eraseblock(mock_read, 37, buffer, 8) != -1 ||
        errno != EINTR || read_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent partition-read EINTR was not bounded");

    reset();
    read_repeat_errors = (int)MTD_IO_MAX_INTERRUPTS + 1;
    read_error = EINTR;
    {
        char bytes[8]; errno = 0;
        if (mtd_jffs2_read_source(mock_read, 32, bytes, sizeof(bytes)) != -1 ||
            errno != EINTR || read_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
            return fail("persistent JFFS2 source-read interruption was not bounded");
    }

    reset();
    read_error_at = 0;
    read_error = EIO;
    {
        char bytes[8];
        if (mtd_jffs2_read_source(mock_read, 27, bytes, sizeof(bytes)) != -1 ||
            errno != EIO)
            return fail("hard source read error was treated as EOF");
    }

    reset();
    read_error_at = 0;
    read_results[0] = -1;
    errno = 0;
    {
        char bytes[8];
        if (mtd_jffs2_read_source(mock_read, 28, bytes, sizeof(bytes)) != -1 ||
            errno != EIO)
            return fail("source read failure without errno was not normalized");
    }

    reset();
    if (mtd_jffs2_close_source(mock_close, 29, 0) != 0 ||
        close_calls != 1 || close_fd != 29)
        return fail("source descriptor was not closed");

    reset();
    close_error = EBADF;
    if (mtd_jffs2_close_source(mock_close, 30, 0) != -1 ||
        errno != EBADF || close_calls != 1)
        return fail("source close failure was ignored");

    reset();
    close_error = EBADF;
    if (mtd_jffs2_close_source(mock_close, 31, ENOSPC) != -1 ||
        errno != ENOSPC || close_calls != 1)
        return fail("source close failure replaced the earlier read error");


    reset_ioctl();
    ioctl_interruptions = 2;
    ioctl_result = 1;
    ioctl_output = 0x1234;
    {
        int value = 0;
        status = mtd_io_ioctl_with_retry(mock_ioctl, 12, 0x1000UL, &value);
        if (status != 1 || value != 0x1234 || ioctl_calls != 3 ||
            ioctl_fd != 12 || ioctl_request != 0x1000)
            return fail("safe MTD ioctl did not retry EINTR or preserve positive result");
    }

    reset_ioctl();
    ioctl_interruptions = (int)MTD_IO_MAX_INTERRUPTS + 1;
    errno = 0;
    {
        int value = 0;
        status = mtd_io_ioctl_with_retry(mock_ioctl, 13, 0x1001UL, &value);
        if (status != -1 || errno != EINTR ||
            ioctl_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
            return fail("persistent safe MTD ioctl EINTR was not bounded");
    }

    reset_ioctl();
    ioctl_error = EIO;
    errno = 0;
    {
        int value = 0;
        status = mtd_io_ioctl_with_retry(mock_ioctl, 14, 0x1002UL, &value);
        if (status != -1 || errno != EIO || ioctl_calls != 1)
            return fail("hard MTD ioctl error was retried or overwritten");
    }

    reset_ioctl();
    errno = 0;
    status = mtd_io_ioctl_with_retry(NULL, 15, 0x1003UL, &ioctl_output);
    if (status != -1 || errno != EINVAL || ioctl_calls != 0)
        return fail("missing MTD ioctl callback was accepted");


    reset_proc_stream();
    proc_fopen_interrupts = 2;
    proc_fopen_result = (FILE *)1;
    {
        FILE *stream = mtd_io_fopen_with_retry(mock_proc_fopen, "/proc/mtd", "r");
        if (stream != (FILE *)1 || proc_fopen_calls != 3 ||
            strcmp(proc_fopen_path, "/proc/mtd") != 0 ||
            strcmp(proc_fopen_mode, "r") != 0)
            return fail("procfs table open did not retry EINTR with original path and mode");
    }

    reset_proc_stream();
    proc_fopen_interrupts = (int)MTD_IO_MAX_INTERRUPTS + 1;
    errno = 0;
    if (mtd_io_fopen_with_retry(mock_proc_fopen, "/proc/mtd", "r") != NULL ||
        errno != EINTR || proc_fopen_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
        return fail("persistent procfs table open EINTR was not bounded");

    reset_proc_stream();
    proc_fopen_error = EACCES;
    errno = 0;
    if (mtd_io_fopen_with_retry(mock_proc_fopen, "/proc/mtd", "r") != NULL ||
        errno != EACCES || proc_fopen_calls != 1)
        return fail("hard procfs table open error was retried or overwritten");

    reset_proc_stream();
    proc_fgets_interrupts = 1;
    {
        char line[64];
        int read_status = mtd_io_fgets_with_retry(
            mock_proc_fgets, mock_proc_ferror, mock_proc_clearerr,
            line, (int)sizeof(line), (FILE *)1);
        if (read_status != 1 || proc_fgets_calls != 2 ||
            proc_clearerr_calls != 1 ||
            strcmp(line, "mtd0: 00010000 \"rootfs\"\n") != 0)
            return fail("procfs table read did not clear and retry EINTR");
    }

    reset_proc_stream();
    proc_fgets_interrupts = (int)MTD_IO_MAX_INTERRUPTS + 1;
    errno = 0;
    {
        char line[64];
        int read_status = mtd_io_fgets_with_retry(
            mock_proc_fgets, mock_proc_ferror, mock_proc_clearerr,
            line, (int)sizeof(line), (FILE *)1);
        if (read_status != -1 || errno != EINTR ||
            proc_fgets_calls != (int)MTD_IO_MAX_INTERRUPTS + 1)
            return fail("persistent procfs table read EINTR was not bounded");
    }

    reset_proc_stream();
    proc_fgets_error = EIO;
    errno = 0;
    {
        char line[64];
        int read_status = mtd_io_fgets_with_retry(
            mock_proc_fgets, mock_proc_ferror, mock_proc_clearerr,
            line, (int)sizeof(line), (FILE *)1);
        if (read_status != -1 || errno != EIO || proc_fgets_calls != 1)
            return fail("hard procfs table read error was treated as EOF");
    }

    reset_proc_stream();
    proc_fgets_eof = 1;
    errno = EACCES;
    {
        char line[64];
        int read_status = mtd_io_fgets_with_retry(
            mock_proc_fgets, mock_proc_ferror, mock_proc_clearerr,
            line, (int)sizeof(line), (FILE *)1);
        if (read_status != 0 || errno != 0 || proc_fgets_calls != 1)
            return fail("clean procfs table EOF inherited stale errno");
    }

    reset_proc_stream();
    errno = EACCES;
    {
        char line[64];
        int read_status = mtd_io_fgets_with_retry(
            mock_proc_fgets, mock_proc_ferror, mock_proc_clearerr,
            line, (int)sizeof(line), (FILE *)1);
        if (read_status != 1 || errno != 0)
            return fail("successful procfs table read retained stale errno");
    }

    errno = 0;
    if (mtd_io_fgets_with_retry(NULL, mock_proc_ferror, mock_proc_clearerr,
                                buffer, (int)sizeof(buffer), (FILE *)1) != -1 ||
        errno != EINVAL)
        return fail("missing procfs read callback was accepted");

    puts("JFFS2 MTD output failure propagation regression: PASS");
    return 0;
}
