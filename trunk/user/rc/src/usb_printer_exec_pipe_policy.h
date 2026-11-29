#ifndef USB_PRINTER_EXEC_PIPE_POLICY_H
#define USB_PRINTER_EXEC_PIPE_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES 8U

typedef ssize_t (*usb_printer_exec_pipe_read_fn)(void *context, int fd,
                                                 void *buffer, size_t count);
typedef ssize_t (*usb_printer_exec_pipe_write_fn)(void *context, int fd,
                                                  const void *buffer,
                                                  size_t count);

/*
 * Read an exec-error frame until it is complete or the close-on-exec pipe
 * reaches EOF. A persistent signal storm must not leave the RC process stuck
 * forever in this startup handshake. EOF is represented by a short frame;
 * callers decide whether that means exec success or a truncated error.
 */
static inline int
usb_printer_exec_pipe_read_status(int fd, void *buffer, size_t length,
                                  size_t *transferred,
                                  usb_printer_exec_pipe_read_fn read_fn,
                                  void *context)
{
    size_t completed = 0;
    unsigned int interruptions = 0;
    ssize_t count;
    int status;

    if (!buffer || length == 0 || !transferred || !read_fn) {
        errno = EINVAL;
        return EINVAL;
    }
    *transferred = 0;

    while (completed < length) {
        errno = 0;
        count = read_fn(context, fd, (char *)buffer + completed,
                        length - completed);
        if (count < 0) {
            status = errno > 0 ? errno : EIO;
            if (status == EINTR &&
                interruptions < USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES) {
                interruptions++;
                continue;
            }
            *transferred = completed;
            errno = status;
            return status;
        }
        if (count == 0)
            break;
        if ((size_t)count > length - completed) {
            *transferred = completed;
            errno = EIO;
            return EIO;
        }
        completed += (size_t)count;
        interruptions = 0;
    }

    *transferred = completed;
    return 0;
}

/* Complete the small exec-error frame or return a bounded I/O failure. */
static inline int
usb_printer_exec_pipe_write_status(int fd, const void *buffer, size_t length,
                                   size_t *transferred,
                                   usb_printer_exec_pipe_write_fn write_fn,
                                   void *context)
{
    size_t completed = 0;
    unsigned int interruptions = 0;
    ssize_t count;
    int status;

    if (!buffer || length == 0 || !transferred || !write_fn) {
        errno = EINVAL;
        return EINVAL;
    }
    *transferred = 0;

    while (completed < length) {
        errno = 0;
        count = write_fn(context, fd, (const char *)buffer + completed,
                         length - completed);
        if (count < 0) {
            status = errno > 0 ? errno : EIO;
            if (status == EINTR &&
                interruptions < USB_PRINTER_EXEC_PIPE_MAX_EINTR_RETRIES) {
                interruptions++;
                continue;
            }
            *transferred = completed;
            errno = status;
            return status;
        }
        if (count == 0 || (size_t)count > length - completed) {
            *transferred = completed;
            errno = EIO;
            return EIO;
        }
        completed += (size_t)count;
        interruptions = 0;
    }

    *transferred = completed;
    return 0;
}

#endif /* USB_PRINTER_EXEC_PIPE_POLICY_H */
