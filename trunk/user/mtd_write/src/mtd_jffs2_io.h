#ifndef MTD_JFFS2_IO_H
#define MTD_JFFS2_IO_H
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include "mtd_write_all.h"
#include "mtd_io_retry_policy.h"
typedef off_t (*mtd_jffs2_seek_fn)(int, off_t, int);
typedef int (*mtd_jffs2_erase_fn)(int, int);
/* Erase one JFFS2 output block and check every write/skip used to fill it. */
static int
mtd_jffs2_flush_eraseblock(mtd_jffs2_erase_fn erase_block,
                           mtd_write_fn write_file,
                           mtd_jffs2_seek_fn seek_file,
                           int fd, int device_offset,
                           const void *buffer, size_t erase_size,
                           size_t write_size, size_t data_size)
{
    size_t offset;
    if (!erase_block || !write_file || !seek_file || !buffer ||
        device_offset < 0 || erase_size == 0 ||
        (write_size != 0 && erase_size % write_size != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (erase_block(fd, device_offset) < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (write_size == 0)
        return mtd_write_all(write_file, fd, buffer, erase_size);
    for (offset = 0; offset < erase_size; offset += write_size) {
        if (offset < data_size) {
            if (mtd_write_all(write_file, fd,
                              (const char *)buffer + offset,
                              write_size) < 0)
                return -1;
        } else if (seek_file(fd, (off_t)write_size, SEEK_CUR) < 0) {
            return -1;
        }
    }
    return 0;
}
typedef int (*mtd_jffs2_open_fn)(const char *, int, ...);
typedef int (*mtd_jffs2_fstat_fn)(int, struct stat *);
typedef ssize_t (*mtd_jffs2_read_fn)(int, void *, size_t);
typedef int (*mtd_jffs2_close_fn)(int);

/* Open the exact source object that will be inspected and streamed. */
static int
mtd_jffs2_open_source(mtd_jffs2_open_fn open_file, const char *path)
{
    int fd;

    if (!open_file || !path) {
        errno = EINVAL;
        return -1;
    }
    {
        unsigned int interruptions = 0;
        for (;;) {
            errno = 0;
            fd = open_file(path, O_RDONLY);
            if (fd >= 0) return fd;
            if (!mtd_io_should_retry(&interruptions, 0)) break;
        }
    }
    if (errno == 0) errno = EIO;
    return -1;
}

/* JFFS2 raw inode isize is an unsigned 32-bit field. */
static int
mtd_jffs2_get_source_size(mtd_jffs2_fstat_fn stat_file, int fd,
                          struct stat *status, uint32_t *file_size)
{
    if (!stat_file || !status || !file_size) {
        errno = EINVAL;
        return -1;
    }
    errno = 0;
    if (stat_file(fd, status) < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    if (status->st_size < 0 || (uint64_t)status->st_size > 0xffffffffULL) {
        errno = EFBIG;
        return -1;
    }
    *file_size = (uint32_t)status->st_size;
    return 0;
}

/* A transient EINTR must not be confused with EOF or a hard read failure. */
static ssize_t
mtd_jffs2_read_source(mtd_jffs2_read_fn read_file, int fd,
                      void *buffer, size_t length)
{
    ssize_t bytes_read;

    if (!read_file || (!buffer && length != 0)) {
        errno = EINVAL;
        return -1;
    }
    {
        unsigned int interruptions = 0;
        for (;;) {
            errno = 0;
            bytes_read = read_file(fd, buffer, length);
            if (bytes_read >= 0) return bytes_read;
            if (!mtd_io_should_retry(&interruptions, 0)) break;
        }
    }
    if (errno == 0) errno = EIO;
    return -1;
}

/*
 * Read a complete erase block from the existing JFFS2 partition. read(2) may
 * legally return short data, and EINTR must not be mistaken for end-of-space.
 * Return 0 on a full block, 1 on clean EOF before it, and -1 on hard error.
 */
static int
mtd_jffs2_read_eraseblock(mtd_jffs2_read_fn read_file, int fd,
                          void *buffer, size_t length)
{
    size_t received = 0;
    unsigned int interruptions = 0;

    if (!read_file || (!buffer && length != 0) || length == 0) {
        errno = EINVAL;
        return -1;
    }
    while (received < length) {
        size_t remaining = length - received;
        ssize_t count;

        errno = 0;
        count = read_file(fd, (char *)buffer + received, remaining);
        if (count < 0) {
            if (mtd_io_should_retry(&interruptions, 0))
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (count == 0) {
            errno = ENOSPC;
            return 1;
        }
        if ((size_t)count > remaining) {
            errno = EIO;
            return -1;
        }
        received += (size_t)count;
        mtd_io_retry_progress(&interruptions);
    }
    return 0;
}

/* Always close, while retaining an earlier stat/read/output error. */
static int
mtd_jffs2_close_source(mtd_jffs2_close_fn close_file, int fd,
                       int primary_error)
{
    int close_status;
    int close_error;

    if (!close_file) {
        errno = primary_error ? primary_error : EINVAL;
        return -1;
    }
    errno = 0;
    close_status = close_file(fd);
    close_error = errno;
    if (primary_error) {
        errno = primary_error;
        return -1;
    }
    if (close_status < 0) {
        errno = close_error ? close_error : EIO;
        return -1;
    }
    return 0;
}

#endif
