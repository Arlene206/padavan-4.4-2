#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "../src/mtd_dump_policy.h"

static char source_data[64], output_data[64];
static size_t source_position, source_length, output_length, max_read, max_write;
static int bad_block_offset, bad_query_error, read_error_once;
static int read_hard_error, write_error, seek_error;
static int seek_calls, read_calls, write_calls, bad_calls;
static int persistent_read_calls;

static void reset(void)
{
    memset(source_data, 0, sizeof(source_data));
    memset(output_data, 0, sizeof(output_data));
    source_position = output_length = max_read = max_write = 0;
    source_length = sizeof(source_data);
    bad_block_offset = -1;
    bad_query_error = read_error_once = read_hard_error = 0;
    write_error = seek_error = 0;
    seek_calls = read_calls = write_calls = bad_calls = 0;
}
static int fail(const char *message)
{
    fprintf(stderr, "MTD dump read/seek/write failure regression: FAIL: %s\n", message);
    return 1;
}
static int mock_bad_block(void *context, size_t offset)
{
    (void)context;
    bad_calls++;
    if (bad_query_error) { errno = bad_query_error; return -1; }
    return (int)offset == bad_block_offset;
}
static off_t mock_lseek(int fd, off_t offset, int whence)
{
    (void)fd;
    seek_calls++;
    if (seek_error && whence == SEEK_CUR) { errno = seek_error; return (off_t)-1; }
    if (whence == SEEK_SET) source_position = (size_t)offset;
    else if (whence == SEEK_CUR) source_position += (size_t)offset;
    else { errno = EINVAL; return (off_t)-1; }
    return (off_t)source_position;
}
static ssize_t mock_read(int fd, void *buffer, size_t length)
{
    size_t count;
    (void)fd;
    read_calls++;
    if (read_error_once) { read_error_once = 0; errno = EINTR; return -1; }
    if (read_hard_error) { errno = read_hard_error; return -1; }
    if (source_position >= source_length) return 0;
    count = length;
    if (max_read && count > max_read) count = max_read;
    if (count > source_length - source_position)
        count = source_length - source_position;
    memcpy(buffer, source_data + source_position, count);
    source_position += count;
    return (ssize_t)count;
}
static ssize_t mock_write(int fd, const void *buffer, size_t length)
{
    size_t count = length;
    (void)fd;
    write_calls++;
    if (write_error) { errno = write_error; return -1; }
    if (max_write && count > max_write) count = max_write;
    if (count > sizeof(output_data) - output_length) { errno = ENOSPC; return -1; }
    memcpy(output_data + output_length, buffer, count);
    output_length += count;
    return (ssize_t)count;
}
static ssize_t read_persistent_eintr(int fd, void *buffer, size_t length)
{
    (void)fd; (void)buffer; (void)length;
    ++persistent_read_calls; errno = EINTR; return -1;
}
static int dump(size_t part_size, size_t erase_size,
                size_t start, size_t length, int to_end)
{
    char buffer[8];
    return mtd_dump_copy_range(mock_bad_block, mock_lseek, mock_read,
                               mock_write, NULL, 40, 1, part_size,
                               erase_size, start, length, to_end,
                               buffer, sizeof(buffer));
}
int main(void)
{
    int status;
    reset(); memcpy(source_data, "ABCDEFGH", 8);
    status = dump(8, 4, 0, 0, 1);
    if (status != 0 || output_length != 8 || memcmp(output_data, "ABCDEFGH", 8) != 0 ||
        source_position != 8 || seek_calls != 1)
        return fail("default dump did not copy the complete partition");

    reset(); memcpy(source_data, "ABCDEFGH", 8); bad_block_offset = 4;
    status = dump(8, 4, 0, 0, 1);
    if (status != 0 || output_length != 4 || memcmp(output_data, "ABCD", 4) != 0 ||
        source_position != 8 || seek_calls != 2)
        return fail("default dump did not skip a bad eraseblock");

    reset(); memcpy(source_data, "ABCDEFGH", 8); bad_block_offset = 4; errno = 0;
    status = dump(8, 4, 0, 6, 0);
    if (status != -1 || errno != ENOSPC || output_length != 4)
        return fail("explicit dump length silently truncated at a bad block");

    reset(); memcpy(source_data, "ABCDEFGH", 8);
    status = dump(8, 4, 1, 0, 1);
    if (status != 0 || output_length != 7 || memcmp(output_data, "BCDEFGH", 7) != 0)
        return fail("unaligned partition offset copied the wrong bytes");

    reset(); memcpy(source_data, "ABCDEFGH", 8);
    max_read = 2; max_write = 2; read_error_once = 1;
    status = dump(8, 4, 0, 8, 0);
    if (status != 0 || output_length != 8 || read_calls < 5 ||
        write_calls < 4 || memcmp(output_data, "ABCDEFGH", 8) != 0)
        return fail("EINTR and short input/output operations were not retried");

    reset(); memcpy(source_data, "ABCDEFGH", 8); read_hard_error = EIO; errno = 0;
    status = dump(8, 4, 0, 8, 0);
    if (status != -1 || errno != EIO || output_length != 0)
        return fail("hard MTD read error was reported as success");

    reset(); memcpy(source_data, "ABCDEFGH", 8); source_length = 2; errno = 0;
    status = dump(8, 4, 0, 4, 0);
    if (status != -1 || errno != EIO)
        return fail("short EOF did not fail the requested dump");

    reset(); memcpy(source_data, "ABCDEFGH", 8); write_error = ENOSPC; errno = 0;
    status = dump(8, 4, 0, 4, 0);
    if (status != -1 || errno != ENOSPC)
        return fail("stdout write error was ignored");

    reset(); memcpy(source_data, "ABCDEFGH", 8);
    bad_block_offset = 4; seek_error = ESPIPE; errno = 0;
    status = dump(8, 4, 0, 0, 1);
    if (status != -1 || errno != ESPIPE)
        return fail("failed seek over a bad eraseblock was ignored");

    reset(); memcpy(source_data, "ABCDEFGH", 8); bad_query_error = EIO; errno = 0;
    status = dump(8, 4, 0, 0, 1);
    if (status != -1 || errno != EIO)
        return fail("bad-block query failure was not propagated");

    reset(); errno = 0;
    status = dump(8, 4, 9, 0, 1);
    if (status != -1 || errno != EINVAL)
        return fail("out-of-range dump offset was accepted");

    reset(); errno = 0;
    status = dump(8, 4, 4, 5, 0);
    if (status != -1 || errno != ENOSPC)
        return fail("dump length beyond partition was accepted");

    reset();
    {
        char buffer[8];
        persistent_read_calls = 0; errno = 0;
        status = mtd_dump_copy_range(mock_bad_block, mock_lseek,
            read_persistent_eintr, mock_write, NULL, 40, 1,
            8, 4, 0, 4, 0, buffer, sizeof(buffer));
        if (status != -1 || errno != EINTR ||
            persistent_read_calls != (int)MTD_IO_MAX_INTERRUPTS + 1 ||
            write_calls != 0)
            return fail("persistent MTD dump read interruption was not bounded");
    }

    puts("MTD dump read/seek/write failure regression: PASS");
    return 0;
}
