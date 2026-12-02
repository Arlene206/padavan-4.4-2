#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "mtd_jffs2_io.h"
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
static void reset(void)
{
    erase_calls = erase_fd = erase_offset = erase_error = 0;
    write_calls = write_error_at = write_error = seek_calls = seek_error = 0;
    memset(write_results, 0, sizeof(write_results));
    memset(write_lengths, 0, sizeof(write_lengths));
    memset(received, 0, sizeof(received));
    write_bytes = 0; seek_offset = 0; seek_whence = 0; seek_fd = -1;
}
static int fail(const char *message)
{
    fprintf(stderr, "JFFS2 MTD output failure propagation regression: FAIL: %s\n", message);
    return 1;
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
    puts("JFFS2 MTD output failure propagation regression: PASS");
    return 0;
}
