#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../comgt_get_buffer_policy.h"
#include "../comgt_string_policy.h"

struct guarded_buffer {
    unsigned char before;
    char data[8];
    unsigned char after;
};

static void test_modem_buffer_boundaries(void)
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
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'd') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'e') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'f') == 1);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'g') == 1);
    assert(used == 7 && strcmp(guarded.data, "abcdefg") == 0);
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'h') == 0);
    assert(used == 7 && truncated == 1 && guarded.data[7] == '\0');
    assert(comgt_get_buffer_append(guarded.data, sizeof(guarded.data),
                                  &used, &truncated, 'i') == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);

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
}

static void test_string_append_overflow_is_atomic(void)
{
    struct guarded_buffer guarded;

    guarded.before = 0xa5;
    guarded.after = 0x5a;
    strcpy(guarded.data, "abcdef");
    assert(comgt_string_append_char(guarded.data, sizeof(guarded.data), 'g') == 0);
    assert(strcmp(guarded.data, "abcdefg") == 0);
    errno = 0;
    assert(comgt_string_append_char(guarded.data, sizeof(guarded.data), 'h') == -1);
    assert(errno == EOVERFLOW && strcmp(guarded.data, "abcdefg") == 0);
    assert(guarded.before == 0xa5 && guarded.after == 0x5a);
}

static void test_string_copy_append_and_overlap(void)
{
    char value[16] = "router";
    char replacement[8] = "old";

    assert(comgt_string_append_n(value, sizeof(value), value + 2, 4) == 0);
    assert(strcmp(value, "routeruter") == 0);
    assert(comgt_string_copy(replacement, sizeof(replacement), "1234567") == 0);
    assert(strcmp(replacement, "1234567") == 0);
    errno = 0;
    assert(comgt_string_copy(replacement, sizeof(replacement), "12345678") == -1);
    assert(errno == EOVERFLOW && replacement[0] == '\0');
}

static void test_formatted_append(void)
{
    char value[16] = "prefix";
    char small[8] = "base";

    assert(comgt_string_appendf(value, sizeof(value), "-%02d", 42) == 0);
    assert(strcmp(value, "prefix-42") == 0);
    errno = 0;
    assert(comgt_string_appendf(small, sizeof(small), "-%s", "long") == -1);
    assert(errno == EOVERFLOW && strcmp(small, "base") == 0);
}

static void test_string_policy_rejects_invalid_inputs(void)
{
    char bytes[3] = {'a', 'b', 'c'};

    errno = 0;
    assert(comgt_string_append(NULL, 1, "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_append(bytes, sizeof(bytes), "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_append(bytes, 0, "x") == -1 && errno == EINVAL);
    errno = 0;
    assert(comgt_string_appendf(bytes, sizeof(bytes), "%s", "x") == -1 && errno == EINVAL);
}

int main(void)
{
    test_modem_buffer_boundaries();
    test_string_append_overflow_is_atomic();
    test_string_copy_append_and_overlap();
    test_formatted_append();
    test_string_policy_rejects_invalid_inputs();
    puts("comgt bounded modem GET buffer regression: PASS");
    puts("comgt bounded string composition policy regression: PASS");
    return 0;
}
