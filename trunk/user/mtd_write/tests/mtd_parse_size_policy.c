#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stddef.h>
#include "../src/mtd_parse_size_policy.h"

static int fail(const char *message)
{
    fprintf(stderr, "MTD numeric argument parsing regression: FAIL: %s\n",
            message);
    return 1;
}

int main(void)
{
    size_t size_value;
    int int_value;
    static const char *invalid[] = {
        "", "abc", "12junk", "-1", " -1", "08", "0x", "12 ", NULL
    };
    unsigned long long index;

    size_value = 999;
    if (mtd_parse_size("123", &size_value) < 0 || size_value != 123)
        return fail("decimal value was not parsed");
    if (mtd_parse_size("0x10", &size_value) < 0 || size_value != 16)
        return fail("hexadecimal base-0 value was not parsed");
    if (mtd_parse_size("077", &size_value) < 0 || size_value != 63)
        return fail("octal base-0 value was not parsed");
    if (mtd_parse_size("  +42", &size_value) < 0 || size_value != 42)
        return fail("legacy leading whitespace or plus sign was rejected");

    for (index = 0; invalid[index] != NULL; ++index) {
        size_value = 777;
        errno = 0;
        if (mtd_parse_size(invalid[index], &size_value) != -1 ||
            errno != EINVAL || size_value != 777)
            return fail("invalid or negative numeric input was accepted");
    }

    size_value = 888;
    errno = 0;
    if (mtd_parse_size("999999999999999999999999999999999999", &size_value) != -1 ||
        errno != ERANGE || size_value != 888)
        return fail("unsigned-long overflow was not rejected");

    int_value = 17;
    if (mtd_parse_nonnegative_int("2147483647", &int_value) < 0 ||
        int_value != INT_MAX)
        return fail("INT_MAX boundary was not accepted");
    errno = 0;
    if (mtd_parse_nonnegative_int("2147483648", &int_value) != -1 ||
        errno != ERANGE || int_value != INT_MAX)
        return fail("integer overflow or truncation was accepted");

    puts("MTD numeric argument parsing regression: PASS");
    return 0;
}
