#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>

#include "../comgt_integer_policy.h"

static void test_atol_compatible_decimal_prefixes(void)
{
    unsigned long value = 99UL;

    assert(comgt_atol_parse("123", &value) == 0 && value == 123UL);
    assert(comgt_atol_parse("123tail", &value) == 0 && value == 123UL);
    assert(comgt_atol_parse("  -42tail", &value) == 0 &&
           value == (unsigned long)-42L);
    assert(comgt_atol_parse("nondigit", &value) == 0 && value == 0UL);
    assert(comgt_atol_parse("", &value) == 0 && value == 0UL);
    assert(comgt_atol_parse("0x10", &value) == 0 && value == 0UL);
}

static void test_long_boundaries(void)
{
    char text[96];
    unsigned long value = 7UL;

    assert(snprintf(text, sizeof(text), "%ld", LONG_MAX) > 0);
    assert(comgt_atol_parse(text, &value) == 0);
    assert(value == (unsigned long)LONG_MAX);

    assert(snprintf(text, sizeof(text), "%ld", LONG_MIN) > 0);
    assert(comgt_atol_parse(text, &value) == 0);
    assert(value == (unsigned long)LONG_MIN);
}

static void test_overflow_fails_without_changing_output(void)
{
    char text[96];
    unsigned long value = 0x55UL;

    assert(snprintf(text, sizeof(text), "%ld0", LONG_MAX) > 0);
    errno = 0;
    assert(comgt_atol_parse(text, &value) == -1);
    assert(errno == ERANGE && value == 0x55UL);

    assert(snprintf(text, sizeof(text), "%ld0", LONG_MIN) > 0);
    errno = 0;
    assert(comgt_atol_parse(text, &value) == -1);
    assert(errno == ERANGE && value == 0x55UL);
}

static void test_invalid_arguments(void)
{
    unsigned long value = 123UL;

    errno = 0;
    assert(comgt_atol_parse(NULL, &value) == -1);
    assert(errno == EINVAL && value == 123UL);
    errno = 0;
    assert(comgt_atol_parse("123", NULL) == -1);
    assert(errno == EINVAL);
}

int main(void)
{
    test_atol_compatible_decimal_prefixes();
    test_long_boundaries();
    test_overflow_fails_without_changing_output();
    test_invalid_arguments();
    puts("COMGT checked string-to-integer conversion regression: PASS");
    return 0;
}
