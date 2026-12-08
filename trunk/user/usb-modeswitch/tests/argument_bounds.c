#include <stdio.h>
#include <string.h>

#include "usb_modeswitch_argument_policy.h"

#define MESSAGE_CAPACITY 1024

struct guarded_message {
    unsigned char before;
    char value[MESSAGE_CAPACITY];
    unsigned char after;
};

static int
fail(const char *message)
{
    fprintf(stderr, "USB modeswitch argument bounds regression: FAIL: %s\n",
            message);
    return 1;
}

int
main(void)
{
    struct guarded_message guarded;
    struct guarded_message original;
    char maximum[MESSAGE_CAPACITY];
    char oversized[MESSAGE_CAPACITY + 1];
    char small[8];

    memset(&guarded, 0, sizeof(guarded));
    guarded.before = 0xa5;
    guarded.after = 0x5a;
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), "") != 0 ||
        guarded.value[0] != '\0')
        return fail("empty message argument was rejected");

    memset(maximum, 'M', sizeof(maximum) - 1);
    maximum[sizeof(maximum) - 1] = '\0';
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), maximum) != 0)
        return fail("maximum 1023-byte argument was rejected");
    if (memcmp(guarded.value, maximum, sizeof(maximum)) != 0)
        return fail("maximum-size copy was not NUL-terminated exactly at the boundary");
    if (guarded.before != 0xa5 || guarded.after != 0x5a)
        return fail("maximum-size copy crossed a destination guard");

    memset(oversized, 'X', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';
    memset(guarded.value, 0x6b, sizeof(guarded.value));
    original = guarded;
    if (usb_modeswitch_copy_message_argument(guarded.value,
                                             sizeof(guarded.value), oversized) == 0)
        return fail("1024-byte argument was accepted by a 1024-byte destination");
    if (memcmp(&guarded, &original, sizeof(guarded)) != 0)
        return fail("rejected oversized argument modified destination or guards");

    memset(small, 'S', sizeof(small));
    if (usb_modeswitch_copy_message_argument(small, sizeof(small), "1234567") != 0 ||
        small[7] != '\0')
        return fail("small destination maximum was not handled");
    memset(small, 'S', sizeof(small));
    if (usb_modeswitch_copy_message_argument(small, sizeof(small), "12345678") == 0)
        return fail("small destination overflow was accepted");
    if (small[0] != 'S' || small[7] != 'S')
        return fail("small rejected argument modified destination");

    if (usb_modeswitch_copy_message_argument(NULL, sizeof(small), "x") == 0 ||
        usb_modeswitch_copy_message_argument(small, 0, "x") == 0 ||
        usb_modeswitch_copy_message_argument(small, sizeof(small), NULL) == 0)
        return fail("invalid destination/source arguments were accepted");

    puts("USB modeswitch message-argument bounds regression: PASS");
    return 0;
}
