#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../comgt_get_buffer_policy.h"

struct guarded_buffer {
    unsigned char before;
    char data[4];
    unsigned char after;
};

int main(void)
{
    struct guarded_buffer guarded;
    size_t used = 0;
    int truncated = 0;
    char one[1] = {'x'};
    size_t one_used = 0;
    int one_truncated = 0;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    memset(guarded.data, 'x', sizeof(guarded.data));
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'a') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'b') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'c') == 1);
    assert(used == 3 && strcmp(guarded.data, "abc") == 0 && truncated == 0);

    /* Overflow is discarded; the buffer remains NUL-terminated. */
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'd') == 0);
    assert(used == 3 && truncated == 1 && guarded.data[3] == '\0');
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'e') == 0);
    assert(guarded.data[3] == '\0');
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

    /* A one-byte buffer can hold only its terminating NUL. */
    assert(comgt_get_buffer_append(one, sizeof(one), &one_used,
                                   &one_truncated, 'z') == 0);
    assert(one[0] == '\0' && one_used == 0 && one_truncated == 1);

    errno = 0;
    assert(comgt_get_buffer_append(NULL, 1, &one_used, &one_truncated,
                                   'x') == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(comgt_get_buffer_append(one, 0, &one_used, &one_truncated,
                                   'x') == -1);
    assert(errno == EINVAL);
    one_used = sizeof(one);
    errno = 0;
    assert(comgt_get_buffer_append(one, sizeof(one), &one_used,
                                   &one_truncated, 'x') == -1);
    assert(errno == EINVAL);

    puts("comgt bounded modem GET buffer regression: PASS");
    return 0;
}
