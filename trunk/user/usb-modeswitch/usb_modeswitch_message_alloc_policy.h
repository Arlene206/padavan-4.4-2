#ifndef USB_MODESWITCH_MESSAGE_ALLOC_POLICY_H
#define USB_MODESWITCH_MESSAGE_ALLOC_POLICY_H

#include <errno.h>
#include <stddef.h>

typedef void *(*usb_modeswitch_calloc_fn)(size_t count, size_t size);
typedef void (*usb_modeswitch_free_fn)(void *pointer);

/*
 * Allocate the complete message vector before publishing it to the caller.
 * calloc keeps unfilled slots NULL, and any partial allocation is released
 * before returning so close_all() never sees a half-built global vector.
 */
static int
usb_modeswitch_allocate_message_buffers(char ***messages, size_t count,
                                        size_t buffer_size,
                                        usb_modeswitch_calloc_fn allocate,
                                        usb_modeswitch_free_fn release)
{
    char **allocated;
    size_t i;
    int saved_error;

    if (messages == NULL) {
        errno = EINVAL;
        return -1;
    }
    *messages = NULL;
    if (count == 0 || buffer_size == 0 || allocate == NULL || release == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (count > ((size_t)-1) / sizeof(*allocated)) {
        errno = EOVERFLOW;
        return -1;
    }

    errno = 0;
    allocated = (char **)allocate(count, sizeof(*allocated));
    if (allocated == NULL) {
        if (errno == 0)
            errno = ENOMEM;
        return -1;
    }

    for (i = 0; i < count; i++) {
        errno = 0;
        allocated[i] = (char *)allocate(1U, buffer_size);
        if (allocated[i] == NULL) {
            saved_error = errno ? errno : ENOMEM;
            while (i > 0)
                release(allocated[--i]);
            release(allocated);
            errno = saved_error;
            return -1;
        }
    }

    *messages = allocated;
    return 0;
}

#endif /* USB_MODESWITCH_MESSAGE_ALLOC_POLICY_H */
